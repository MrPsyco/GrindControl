#include "wifi_ota_web.h"
#include "board_crowpanel21.h"
#include "config.h"
#include "gaggimate_sync.h"
#include "github_ota.h"
#include "profile_store.h"
#include "servo42c.h"
#include "ui_cf64v.h"
#include "web_ui_html.h"

#include <WiFi.h>
#include <ESPmDNS.h>
#include <ArduinoOTA.h>
#include <Update.h>
#include <WebServer.h>
#include <Preferences.h>
#include <ArduinoJson.h>
#include <esp_heap_caps.h>
#include <esp_system.h>

namespace {
WebServer gServer(80);
Preferences gNetPrefs;

String gSsid;
String gPass;
String gGmHost = NetworkDefaults::DEFAULT_GAGGIMATE_HOST;

NetStatus gNetStatus = NetStatus::SETUP_AP;
unsigned long gConnectStartedMs = 0;
unsigned long gLastStaRetryMs = 0;
bool gApStarted = false;
bool gOtaStarted = false;
bool gWebStarted = false;
bool gOtaBusy = false;
uint8_t gOtaPct = 0;
String gHttpOtaErr;
bool gHttpOtaStarted = false;
size_t gHttpOtaBytes = 0;

bool parseBoolArg(const String &val) {
  return val == "1" || val == "true" || val == "on";
}

bool parseStrictFloatArg(const String &raw, float &out) {
  String s = raw;
  s.trim();
  if (s.isEmpty()) {
    return false;
  }
  char *endPtr = nullptr;
  const float val = strtof(s.c_str(), &endPtr);
  if (endPtr == s.c_str() || *endPtr != '\0' || !isfinite(val)) {
    return false;
  }
  out = val;
  return true;
}

void startFallbackAp() {
  if (gApStarted) {
    return;
  }
  WiFi.persistent(false);
  WiFi.mode(gSsid.length() > 0 ? WIFI_AP_STA : WIFI_AP);
  WiFi.softAP(NetworkDefaults::SETUP_AP_SSID);
  gApStarted = true;
  gLastStaRetryMs = millis();
  if (gNetStatus != NetStatus::STA_CONNECTED) {
    gNetStatus = NetStatus::SETUP_AP;
  }
  Serial.printf("[NET] Setup AP active: SSID=%s IP=%s\n",
                NetworkDefaults::SETUP_AP_SSID,
                WiFi.softAPIP().toString().c_str());
}

void startOtaAndMdns() {
  if (gOtaStarted) {
    return;
  }
  if (MDNS.begin(NetworkDefaults::MDNS_HOSTNAME)) {
    MDNS.addService("http", "tcp", 80);
    Serial.printf("[NET] mDNS ready: http://%s.local\n", NetworkDefaults::MDNS_HOSTNAME);
  }
  ArduinoOTA.setHostname(NetworkDefaults::MDNS_HOSTNAME);
  ArduinoOTA.onStart([]() {
    gOtaBusy = true;
    gOtaPct = 0;
    Serial.println("[OTA] Start -> stopping display DMA & saving dial pos");
    Serial.flush();
    BoardCrowPanel::stopForOta();
    Servo42C::savePositionNow();
  });
  ArduinoOTA.onProgress([](unsigned int progress, unsigned int total) {
    if (total > 0) {
      gOtaPct = static_cast<uint8_t>((progress * 100U) / total);
    }
  });
  ArduinoOTA.onEnd([]() {
    gOtaPct = 100;
    Serial.println("\n[OTA] Done");
  });
  ArduinoOTA.onError([](ota_error_t err) {
    gOtaBusy = false;
    Serial.printf("[OTA] Error[%u]\n", static_cast<unsigned>(err));
    delay(200);
    ESP.restart();
  });
  ArduinoOTA.begin();
  gOtaStarted = true;
}

void startWebServer() {
  if (gWebStarted) {
    return;
  }

  gServer.on("/", HTTP_GET, []() {
    gServer.send_P(200, "text/html; charset=utf-8", WEB_UI_HTML);
  });

  gServer.on("/api/status", HTTP_GET, []() {
    JsonDocument doc;
    const BeanProfile *active = ProfileStore::getActive();
    const auto &gm = GaggiMateSync::getState();

    doc["firmwareVersion"] = FirmwareInfo::VERSION;
    doc["dialCurrent"] = Servo42C::getCurrentSetting();
    doc["dialTarget"] = Servo42C::getTargetSetting();
    doc["savedDial"] = Servo42C::getLastSavedDial();
    doc["isMoving"] = Servo42C::isMoving();
    doc["motorDetected"] = Servo42C::isHardwareDetected();
    doc["calibrated"] = Servo42C::isCalibrated();
    doc["holdTorque"] = Servo42C::isHoldTorqueEnabled();
    doc["motorEnergized"] = Servo42C::isMotorEnergized();
    doc["rawEncoder"] = static_cast<long long>(Servo42C::getRawEncoderCounts());
    doc["standby"] = UiCf64v::isStandbyActive();
    doc["backlight"] = BoardCrowPanel::getBacklight();
    doc["ip"] = WifiOtaWeb::getIpString();
    const bool staConnected = (gNetStatus == NetStatus::STA_CONNECTED);
    String activeSsid = staConnected ? WiFi.SSID() : (gNetStatus == NetStatus::SETUP_AP ? String(NetworkDefaults::SETUP_AP_SSID) : gSsid);
    if (staConnected && activeSsid.isEmpty()) {
      activeSsid = gSsid;
    }
    doc["wifiSsid"] = activeSsid;
    doc["wifiRssi"] = staConnected ? WiFi.RSSI() : 0;
    doc["wifiMode"] = staConnected ? "sta" : (gNetStatus == NetStatus::SETUP_AP ? "ap" : "connecting");

    doc["activeProfileId"] = active ? active->id : "";
    doc["activeProfileName"] = active ? active->name : "";
    doc["activeProfileGrind"] = active ? active->grind : 0.0f;
    doc["activeProfileNote"] = active ? active->note : "";
    doc["activeProfileGm"] = active ? active->gmProfileId : "";
    doc["profilesCount"] = ProfileStore::getAll().size();

    doc["gmHost"] = gGmHost;
    doc["gmConnected"] = gm.connected;
    doc["gmProfile"] = gm.activeProfileLabel;
    doc["gmProfileId"] = gm.activeProfileId;
    doc["gmTemp"] = gm.currentTemp;
    doc["gmProfilesCount"] = GaggiMateSync::getProfiles().size();
    doc["syncToGm"] = GaggiMateSync::isSyncToGmEnabled();

    doc["uptimeMs"] = millis();
    doc["resetReason"] = static_cast<int>(esp_reset_reason());
    doc["freeInternalHeap"] = heap_caps_get_free_size(MALLOC_CAP_INTERNAL);
    doc["freePsram"] = heap_caps_get_free_size(MALLOC_CAP_SPIRAM);
    const auto lcdDiag = BoardCrowPanel::getLcdDiagnostics();
    doc["lcdRestartErr"] = lcdDiag.lastRestartErr;
    doc["lcdStructVerified"] = lcdDiag.structVerified;
    doc["lcdVsyncCount"] = lcdDiag.vsyncCount;
    doc["lcdLastFrameEofs"] = lcdDiag.lastFrameEofs;
    doc["lcdDesyncCount"] = lcdDiag.desyncCount;

    doc["burrGapUm"] = static_cast<int>(lroundf(UiCf64v::getBurrGapUm(Servo42C::getCurrentSetting())));
    doc["burrGapTargetUm"] = static_cast<int>(lroundf(UiCf64v::getBurrGapUm(UiCf64v::getDialTarget())));
    doc["particleUm"] = static_cast<int>(lroundf(UiCf64v::getParticleSizeUm(Servo42C::getCurrentSetting())));
    doc["particleTargetUm"] = static_cast<int>(lroundf(UiCf64v::getParticleSizeUm(UiCf64v::getDialTarget())));
    doc["threadPitchMm"] = UiCf64v::getThreadPitchMm();
    doc["maxSetting"] = Servo42C::getMaxSetting();
    doc["motorSpeed"] = Servo42C::getMotorSpeed();
    doc["backlashUnits"] = Servo42C::getBacklashUnits();
    doc["ringTeeth"] = Servo42C::getRingTeeth();
    doc["pulleyTeeth"] = Servo42C::getPulleyTeeth();
    doc["unitsPerRev"] = Servo42C::getDialUnitsPerRev();
    doc["invertDir"] = Servo42C::isMotorDirInverted();
    doc["brewMethod"] = UiCf64v::getPrimaryBrewMethod(UiCf64v::getDialTarget());
    doc["displayMode"] = static_cast<int>(UiCf64v::getPrimaryDisplayMode());
    doc["language"] = UiCf64v::getLanguageCode();

    const GithubOta::Status otaSt = GithubOta::getStatus();
    doc["otaChannel"] = otaSt.channel;
    doc["otaRepo"] = otaSt.repo;
    doc["otaUpdateAvailable"] = otaSt.updateAvailable;
    doc["otaLatestVersion"] = otaSt.latestVersion;

    String out;
    serializeJson(doc, out);
    gServer.send(200, "application/json", out);
  });

  gServer.on("/api/profiles", HTTP_GET, []() {
    JsonDocument doc;
    doc["activeIndex"] = ProfileStore::getActiveIndex();
    JsonArray arr = doc["profiles"].to<JsonArray>();
    for (const auto &p : ProfileStore::getAll()) {
      JsonObject obj = arr.add<JsonObject>();
      obj["id"] = p.id;
      obj["name"] = p.name;
      obj["grind"] = p.grind;
      obj["note"] = p.note;
      obj["gm"] = p.gmProfileId;
    }

    JsonArray gmArr = doc["gmProfiles"].to<JsonArray>();
    for (const auto &gp : GaggiMateSync::getProfiles()) {
      JsonObject obj = gmArr.add<JsonObject>();
      obj["id"] = gp.id;
      obj["label"] = gp.label;
    }

    String out;
    serializeJson(doc, out);
    gServer.send(200, "application/json", out);
  });

  gServer.on("/api/move", HTTP_GET, []() {
    UiCf64v::notifyUserActivity();
    if (gServer.hasArg("grind")) {
      float val = gServer.arg("grind").toFloat();
      UiCf64v::setDialTarget(val, true);
    }
    gServer.send(200, "application/json", "{\"ok\":true}");
  });

  gServer.on("/api/zero", HTTP_POST, []() {
    UiCf64v::notifyUserActivity();
    UiCf64v::calibrateZero();
    gServer.send(200, "application/json", "{\"ok\":true}");
  });

  gServer.on("/api/profiles/save", HTTP_POST, []() {
    String id = gServer.arg("id");
    String name = gServer.arg("name");
    float grind = gServer.hasArg("grind") ? gServer.arg("grind").toFloat() : UiCf64v::getDialTarget();
    String note = gServer.arg("note");
    String gm = gServer.arg("gm");
    bool activate = parseBoolArg(gServer.arg("activate"));

    String savedId;
    const bool ok = ProfileStore::addOrUpdate(id, name, grind, note, gm, &savedId);
    if (!ok) {
      gServer.send(400, "application/json", "{\"ok\":false,\"error\":\"invalid_or_full\"}");
      return;
    }
    if (activate) {
      ProfileStore::selectById(savedId);
      UiCf64v::applyActiveProfile(true);
    } else {
      const BeanProfile *active = ProfileStore::getActive();
      if (active != nullptr && active->id == savedId) {
        UiCf64v::applyActiveProfile(true);
      }
    }

    JsonDocument doc;
    doc["ok"] = true;
    doc["id"] = savedId;
    String out;
    serializeJson(doc, out);
    gServer.send(200, "application/json", out);
  });

  gServer.on("/api/profiles/select", HTTP_POST, []() {
    UiCf64v::notifyUserActivity();
    String id = gServer.arg("id");
    const bool ok = ProfileStore::selectById(id);
    if (ok) {
      UiCf64v::applyActiveProfile(true);
    }
    gServer.send(ok ? 200 : 404, "application/json", ok ? "{\"ok\":true}" : "{\"ok\":false}");
  });

  gServer.on("/api/profiles/delete", HTTP_POST, []() {
    String id = gServer.arg("id");
    const BeanProfile *prevActive = ProfileStore::getActive();
    const bool wasActive = (prevActive != nullptr && prevActive->id == id);
    const bool ok = ProfileStore::removeById(id);
    if (ok && wasActive) {
      UiCf64v::applyActiveProfile(true);
    }
    gServer.send(ok ? 200 : 400, "application/json", ok ? "{\"ok\":true}" : "{\"ok\":false}");
  });

  gServer.on("/api/profiles/save-current", HTTP_POST, []() {
    const bool ok = ProfileStore::updateActiveGrind(UiCf64v::getDialTarget());
    gServer.send(ok ? 200 : 400, "application/json", ok ? "{\"ok\":true}" : "{\"ok\":false}");
  });

  gServer.on("/api/gm/config", HTTP_POST, []() {
    if (gServer.hasArg("host")) {
      String h = gServer.arg("host");
      h.trim();
      if (h.length() > 0) {
        WifiOtaWeb::setGaggiMateHost(h);
      }
    }
    if (gServer.hasArg("syncToGm")) {
      GaggiMateSync::setSyncToGmEnabled(parseBoolArg(gServer.arg("syncToGm")));
    }

    JsonDocument doc;
    doc["ok"] = true;
    doc["host"] = gGmHost;
    doc["syncToGm"] = GaggiMateSync::isSyncToGmEnabled();
    String out;
    serializeJson(doc, out);
    gServer.send(200, "application/json", out);
  });

  gServer.on("/api/gm/discover", HTTP_POST, []() {
    String found = GaggiMateSync::discoverHost();
    const bool ok = (found.length() > 0);
    if (ok) {
      WifiOtaWeb::setGaggiMateHost(found);
    }
    JsonDocument doc;
    doc["ok"] = true;
    doc["found"] = ok;
    doc["host"] = found;
    String out;
    serializeJson(doc, out);
    gServer.send(200, "application/json", out);
  });

  gServer.on("/api/motor/hold", HTTP_POST, []() {
    UiCf64v::notifyUserActivity();
    if (gServer.hasArg("hold")) {
      Servo42C::setHoldTorque(parseBoolArg(gServer.arg("hold")));
    }
    JsonDocument doc;
    doc["ok"] = true;
    doc["holdTorque"] = Servo42C::isHoldTorqueEnabled();
    String out;
    serializeJson(doc, out);
    gServer.send(200, "application/json", out);
  });

  gServer.on("/api/motor/speed", HTTP_POST, []() {
    UiCf64v::notifyUserActivity();
    if (gServer.hasArg("speed")) {
      const long raw = gServer.arg("speed").toInt();
      const long clamped = constrain(
          raw,
          static_cast<long>(GrinderMechanics::MIN_MOTOR_SPEED),
          static_cast<long>(GrinderMechanics::MAX_MOTOR_SPEED));
      Servo42C::setMotorSpeed(static_cast<uint8_t>(clamped), true);
    }
    JsonDocument doc;
    doc["ok"] = true;
    doc["motorSpeed"] = Servo42C::getMotorSpeed();
    String out;
    serializeJson(doc, out);
    gServer.send(200, "application/json", out);
  });

  gServer.on("/api/motor/backlash", HTTP_POST, []() {
    UiCf64v::notifyUserActivity();
    if (gServer.hasArg("backlash")) {
      const float val = gServer.arg("backlash").toFloat();
      Servo42C::setBacklashUnits(val, true);
    }
    JsonDocument doc;
    doc["ok"] = true;
    doc["backlashUnits"] = Servo42C::getBacklashUnits();
    String out;
    serializeJson(doc, out);
    gServer.send(200, "application/json", out);
  });

  gServer.on("/api/wifi", HTTP_POST, []() {
    String s = gServer.arg("ssid");
    String p = gServer.arg("pass");
    if (s.length() > 0) {
      WifiOtaWeb::setWifiCredentials(s, p);
    }
    gServer.send(200, "application/json", "{\"ok\":true}");
  });

  gServer.on("/api/display/mode", HTTP_POST, []() {
    String m = gServer.arg("mode");
    m.trim();
    m.toLowerCase();
    UiCf64v::PrimaryDisplayMode parsed = UiCf64v::PrimaryDisplayMode::DIAL;
    if (m == "1" || m == "gap") {
      parsed = UiCf64v::PrimaryDisplayMode::BURR_GAP;
    } else if (m == "2" || m == "particle" || m == "partikel") {
      parsed = UiCf64v::PrimaryDisplayMode::PARTICLE;
    }
    UiCf64v::setPrimaryDisplayMode(parsed, true);

    JsonDocument doc;
    doc["ok"] = true;
    doc["displayMode"] = static_cast<int>(UiCf64v::getPrimaryDisplayMode());
    String out;
    serializeJson(doc, out);
    gServer.send(200, "application/json", out);
  });

  gServer.on("/api/display/language", HTTP_POST, []() {
    String lang = gServer.arg("lang");
    lang.trim();
    lang.toLowerCase();
    UiCf64v::UiLanguage parsed = UiCf64v::UiLanguage::EN;
    if (lang == "en") {
      parsed = UiCf64v::UiLanguage::EN;
    } else if (lang == "de") {
      parsed = UiCf64v::UiLanguage::DE;
    } else {
      gServer.send(400, "application/json", "{\"ok\":false,\"error\":\"invalid_language\"}");
      return;
    }
    UiCf64v::setLanguage(parsed, true);

    JsonDocument doc;
    doc["ok"] = true;
    doc["language"] = UiCf64v::getLanguageCode();
    String out;
    serializeJson(doc, out);
    gServer.send(200, "application/json", out);
  });

  gServer.on("/api/cal/pitch", HTTP_POST, []() {
    if (gServer.hasArg("pitchMm")) {
      const float val = gServer.arg("pitchMm").toFloat();
      UiCf64v::setThreadPitchMm(val, true);
    }
    JsonDocument doc;
    doc["ok"] = true;
    doc["threadPitchMm"] = UiCf64v::getThreadPitchMm();
    String out;
    serializeJson(doc, out);
    gServer.send(200, "application/json", out);
  });

  gServer.on("/api/cal/max-scale", HTTP_POST, []() {
    if (gServer.hasArg("maxSetting")) {
      const float val = gServer.arg("maxSetting").toFloat();
      Servo42C::setMaxSetting(val, true);
      UiCf64v::applyScaleLimit();
    }
    JsonDocument doc;
    doc["ok"] = true;
    doc["maxSetting"] = Servo42C::getMaxSetting();
    String out;
    serializeJson(doc, out);
    gServer.send(200, "application/json", out);
  });

  gServer.on("/api/cal/mechanics", HTTP_POST, []() {
    UiCf64v::notifyUserActivity();
    float ringT = Servo42C::getRingTeeth();
    float pulleyT = Servo42C::getPulleyTeeth();
    float unitsRev = Servo42C::getDialUnitsPerRev();
    if (gServer.hasArg("ringTeeth") && !parseStrictFloatArg(gServer.arg("ringTeeth"), ringT)) {
      gServer.send(400, "application/json", "{\"ok\":false,\"error\":\"invalid_ringTeeth\"}");
      return;
    }
    if (gServer.hasArg("pulleyTeeth") && !parseStrictFloatArg(gServer.arg("pulleyTeeth"), pulleyT)) {
      gServer.send(400, "application/json", "{\"ok\":false,\"error\":\"invalid_pulleyTeeth\"}");
      return;
    }
    if (gServer.hasArg("unitsPerRev") && !parseStrictFloatArg(gServer.arg("unitsPerRev"), unitsRev)) {
      gServer.send(400, "application/json", "{\"ok\":false,\"error\":\"invalid_unitsPerRev\"}");
      return;
    }
    const bool invDir = gServer.hasArg("invertDir") ? parseBoolArg(gServer.arg("invertDir")) : Servo42C::isMotorDirInverted();
    if (!Servo42C::setMechanics(ringT, pulleyT, unitsRev, invDir, true)) {
      gServer.send(409, "application/json", "{\"ok\":false,\"error\":\"motor_moving_or_invalid\"}");
      return;
    }
    UiCf64v::applyScaleLimit();
    JsonDocument doc;
    doc["ok"] = true;
    doc["ringTeeth"] = Servo42C::getRingTeeth();
    doc["pulleyTeeth"] = Servo42C::getPulleyTeeth();
    doc["beltRatio"] = Servo42C::getRingTeeth() / Servo42C::getPulleyTeeth();
    doc["unitsPerRev"] = Servo42C::getDialUnitsPerRev();
    doc["invertDir"] = Servo42C::isMotorDirInverted();
    String out;
    serializeJson(doc, out);
    gServer.send(200, "application/json", out);
  });

  gServer.on("/api/ota/status", HTTP_GET, []() {
    const GithubOta::Status st = GithubOta::getStatus();
    JsonDocument doc;
    doc["ok"] = true;
    doc["currentVersion"] = FirmwareInfo::VERSION;
    doc["channel"] = st.channel;
    doc["repo"] = st.repo;
    doc["checking"] = st.checking;
    doc["installing"] = st.installing;
    doc["progress"] = st.progress;
    doc["stage"] = st.stage;
    doc["error"] = st.error;
    doc["checked"] = st.checked;
    doc["updateAvailable"] = st.updateAvailable;
    doc["latestVersion"] = st.latestVersion;
    doc["latestTag"] = st.latestTag;
    doc["latestSha256"] = st.latestSha256;
    doc["latestUrl"] = st.latestUrl;
    doc["latestNotes"] = st.latestNotes;
    doc["latestBuiltAt"] = st.latestBuiltAt;
    doc["latestSize"] = static_cast<unsigned long>(st.latestSize);
    String out;
    serializeJson(doc, out);
    gServer.send(200, "application/json", out);
  });

  gServer.on("/api/ota/config", HTTP_POST, []() {
    UiCf64v::notifyUserActivity();
    const String channel = gServer.hasArg("channel") ? gServer.arg("channel") : "";
    const String repo = gServer.hasArg("repo") ? gServer.arg("repo") : "";
    String err;
    if (!GithubOta::setConfig(channel, repo, &err)) {
      const int code = (err == "ota_busy") ? 409 : 400;
      JsonDocument doc;
      doc["ok"] = false;
      doc["error"] = err;
      String out;
      serializeJson(doc, out);
      gServer.send(code, "application/json", out);
      return;
    }
    const GithubOta::Status st = GithubOta::getStatus();
    JsonDocument doc;
    doc["ok"] = true;
    doc["channel"] = st.channel;
    doc["repo"] = st.repo;
    String out;
    serializeJson(doc, out);
    gServer.send(200, "application/json", out);
  });

  gServer.on("/api/ota/check", HTTP_POST, []() {
    UiCf64v::notifyUserActivity();
    if (gOtaBusy) {
      gServer.send(409, "application/json", "{\"ok\":false,\"error\":\"ota_busy\"}");
      return;
    }
    String err;
    if (!GithubOta::startCheck(&err)) {
      const int code = (err == "wifi_offline") ? 503 : 409;
      JsonDocument doc;
      doc["ok"] = false;
      doc["error"] = err;
      String out;
      serializeJson(doc, out);
      gServer.send(code, "application/json", out);
      return;
    }
    gServer.send(202, "application/json", "{\"ok\":true,\"checking\":true}");
  });

  gServer.on("/api/ota/github/install", HTTP_POST, []() {
    UiCf64v::notifyUserActivity();
    if (gOtaBusy) {
      gServer.send(409, "application/json", "{\"ok\":false,\"error\":\"ota_busy\"}");
      return;
    }
    String err;
    if (!GithubOta::startInstall(&err)) {
      const int code = (err == "wifi_offline") ? 503 : 409;
      JsonDocument doc;
      doc["ok"] = false;
      doc["error"] = err;
      String out;
      serializeJson(doc, out);
      gServer.send(code, "application/json", out);
      return;
    }
    gServer.send(202, "application/json", "{\"ok\":true,\"started\":true}");
  });

  gServer.on(
      "/api/ota/upload",
      HTTP_POST,
      []() {
        const bool ok = gHttpOtaErr.isEmpty() && gHttpOtaStarted && !Update.hasError();
        const String err = gHttpOtaErr.isEmpty() ? String("update_failed") : gHttpOtaErr;
        const bool shouldRestart = ok || (gOtaBusy && gHttpOtaErr != "ota_busy");
        const int code = ok ? 200 : (err == "motor_moving" || err == "ota_busy" ? 409 : 400);
        JsonDocument doc;
        doc["ok"] = ok;
        if (ok) {
          doc["bytes"] = static_cast<unsigned long>(gHttpOtaBytes);
          doc["rebooting"] = true;
        } else {
          doc["error"] = err;
        }
        String out;
        serializeJson(doc, out);
        gServer.sendHeader("Connection", "close");
        gServer.send(code, "application/json", out);
        delay(100);
        gServer.client().stop();
        gHttpOtaErr = "";
        gHttpOtaStarted = false;
        gHttpOtaBytes = 0;
        if (shouldRestart) {
          delay(300);
          ESP.restart();
        }
      },
      []() {
        HTTPUpload &upload = gServer.upload();
        if (upload.status == UPLOAD_FILE_START) {
          gHttpOtaErr = "";
          gHttpOtaStarted = false;
          gHttpOtaBytes = 0;
          if (gOtaBusy || GithubOta::isInstalling() || GithubOta::isChecking()) {
            gHttpOtaErr = "ota_busy";
            return;
          }
          String fname = upload.filename;
          fname.toLowerCase();
          if (Servo42C::isMoving()) {
            gHttpOtaErr = "motor_moving";
            return;
          }
          if (!fname.endsWith(".bin")) {
            gHttpOtaErr = "invalid_filename";
            return;
          }
          gOtaBusy = true;
          gOtaPct = 0;
          Serial.printf("[HTTP-OTA] Start: %s\n", upload.filename.c_str());
          Serial.flush();
          BoardCrowPanel::stopForOta();
          Servo42C::savePositionNow();
          if (!Update.begin(UPDATE_SIZE_UNKNOWN, U_FLASH)) {
            gHttpOtaErr = Update.errorString();
          } else {
            gHttpOtaStarted = true;
          }
        } else if (upload.status == UPLOAD_FILE_WRITE) {
          if (!gHttpOtaStarted || !gHttpOtaErr.isEmpty()) {
            return;
          }
          if (gHttpOtaBytes == 0 && upload.currentSize > 0 && upload.buf[0] != 0xE9) {
            gHttpOtaErr = "invalid_esp_image";
            Update.abort();
            gHttpOtaStarted = false;
            return;
          }
          const size_t written = Update.write(upload.buf, upload.currentSize);
          if (written != upload.currentSize) {
            gHttpOtaErr = Update.errorString();
            Update.abort();
            gHttpOtaStarted = false;
            return;
          }
          gHttpOtaBytes += written;
        } else if (upload.status == UPLOAD_FILE_END) {
          if (gHttpOtaStarted && gHttpOtaErr.isEmpty()) {
            if (gHttpOtaBytes < 100000U) {
              gHttpOtaErr = "too_small";
              Update.abort();
              gHttpOtaStarted = false;
            } else if (!Update.end(true)) {
              gHttpOtaErr = Update.errorString();
              gHttpOtaStarted = false;
            } else {
              gOtaPct = 100;
              Serial.printf("[HTTP-OTA] Done (%lu bytes)\n", static_cast<unsigned long>(gHttpOtaBytes));
            }
          }
        } else if (upload.status == UPLOAD_FILE_ABORTED) {
          if (gHttpOtaStarted) {
            Update.abort();
            gHttpOtaStarted = false;
          }
          gHttpOtaErr = "aborted";
          if (gOtaBusy) {
            gOtaBusy = false;
            delay(200);
            ESP.restart();
          }
        }
      });

  gServer.on("/api/ui/screen", HTTP_GET, []() {
    String name = gServer.arg("name");
    name.trim();
    name.toLowerCase();
    if (name == "setup") {
      UiCf64v::showSetupScreen(true);
    } else if (name == "gm" || name == "gaggimate") {
      name = "gm";
      UiCf64v::showGmScreen();
    } else if (name == "cal" || name == "calibrate") {
      name = "cal";
      UiCf64v::showCalScreen();
    } else if (name == "info" || name == "webui" || name == "qr") {
      name = "info";
      UiCf64v::showInfoScreen();
    } else if (name == "profiles" || name == "beans" || name == "bohnen") {
      name = "profiles";
      UiCf64v::showProfilesScreen();
    } else if (name == "standby") {
      name = "standby";
      UiCf64v::enterStandby();
    } else {
      name = "main";
      UiCf64v::showMainScreen();
    }
    lv_refr_now(nullptr);

    JsonDocument doc;
    doc["ok"] = true;
    doc["screen"] = name;
    String out;
    serializeJson(doc, out);
    gServer.send(200, "application/json", out);
  });

  gServer.on("/api/screen.raw", HTTP_GET, []() {
    const uint16_t *fb = BoardCrowPanel::getFramebuffer();
    if (fb == nullptr) {
      gServer.send(503, "text/plain", "Framebuffer unavailable");
      return;
    }
    lv_refr_now(nullptr);

    constexpr size_t TOTAL_BYTES =
        static_cast<size_t>(HardwareConfig::SCREEN_WIDTH) * HardwareConfig::SCREEN_HEIGHT * sizeof(uint16_t);
    gServer.sendHeader("X-Width", String(HardwareConfig::SCREEN_WIDTH));
    gServer.sendHeader("X-Height", String(HardwareConfig::SCREEN_HEIGHT));
    gServer.sendHeader("X-SwapRB", BoardCrowPanel::getColorSwapRB() ? "1" : "0");
    gServer.sendHeader("X-Rotation", String(HardwareConfig::DISPLAY_ROTATION_DEG));
    gServer.setContentLength(TOTAL_BYTES);
    gServer.send(200, "application/octet-stream", "");

    WiFiClient client = gServer.client();
    const uint8_t *raw = reinterpret_cast<const uint8_t *>(fb);
    size_t sent = 0;
    const unsigned long startMs = millis();
    while (sent < TOTAL_BYTES && client.connected() && (millis() - startMs < 5000UL)) {
      const size_t chunk = min<size_t>(4096U, TOTAL_BYTES - sent);
      const size_t written = client.write(raw + sent, chunk);
      if (written > 0) {
        sent += written;
      } else {
        delay(1);
      }
      yield();
    }
  });

  gServer.begin();
  gWebStarted = true;
}

void beginStaConnect() {
  if (gSsid.isEmpty()) {
    startFallbackAp();
    return;
  }
  WiFi.persistent(false);
  WiFi.mode(WIFI_STA);
  WiFi.setSleep(false);
  WiFi.setHostname(NetworkDefaults::MDNS_HOSTNAME);
  WiFi.begin(gSsid.c_str(), gPass.c_str());
  gNetStatus = NetStatus::CONNECTING;
  gConnectStartedMs = millis();
  Serial.printf("[NET] Connecting to SSID=%s ...\n", gSsid.c_str());
}
} // namespace

namespace WifiOtaWeb {

void begin() {
  gNetPrefs.begin("cf64v-net", false);
  gSsid = gNetPrefs.getString("ssid", "");
  gPass = gNetPrefs.getString("pass", "");
  gGmHost = gNetPrefs.getString("gm_host", NetworkDefaults::DEFAULT_GAGGIMATE_HOST);
  gNetPrefs.end();

  GaggiMateSync::begin(gGmHost, NetworkDefaults::DEFAULT_GAGGIMATE_PORT);
  GithubOta::begin();
  beginStaConnect();
  startWebServer();
}

void update() {
  const bool ghFrozen = GithubOta::isHardwareFrozen();
  if (gNetStatus == NetStatus::CONNECTING) {
    if (WiFi.status() == WL_CONNECTED) {
      gNetStatus = NetStatus::STA_CONNECTED;
      Serial.printf("[NET] Connected! IP=%s\n", WiFi.localIP().toString().c_str());
      startOtaAndMdns();
    } else if (millis() - gConnectStartedMs > 20000UL) {
      Serial.println("[NET] STA connect timeout -> enabling Setup AP fallback");
      startFallbackAp();
    }
  } else if (gNetStatus == NetStatus::STA_CONNECTED) {
    if (WiFi.status() != WL_CONNECTED) {
      gNetStatus = NetStatus::CONNECTING;
      gConnectStartedMs = millis();
      WiFi.reconnect();
    } else {
      if (!gOtaStarted) {
        startOtaAndMdns();
      }
      if (!ghFrozen) {
        ArduinoOTA.handle();
      }
      if (gOtaBusy) {
        return;
      }
    }
  } else {
    if (gSsid.length() > 0 && WiFi.status() == WL_CONNECTED) {
      gNetStatus = NetStatus::STA_CONNECTED;
      startOtaAndMdns();
    } else if (gSsid.length() > 0 && (millis() - gLastStaRetryMs >= 30000UL)) {
      gLastStaRetryMs = millis();
      WiFi.begin(gSsid.c_str(), gPass.c_str());
    }
  }

  gServer.handleClient();
  if (!ghFrozen) {
    GaggiMateSync::update(gNetStatus == NetStatus::STA_CONNECTED);
  }
}

NetStatus getStatus() {
  return gNetStatus;
}

String getIpString() {
  if (gNetStatus == NetStatus::STA_CONNECTED) {
    return WiFi.localIP().toString();
  }
  return WiFi.softAPIP().toString();
}

String getSsid() {
  return gSsid;
}

String getGaggiMateHost() {
  return gGmHost;
}

bool isOtaUpdating() {
  return gOtaBusy || GithubOta::isHardwareFrozen();
}

uint8_t getOtaProgress() {
  return GithubOta::isInstalling() ? GithubOta::getProgress() : gOtaPct;
}

void setWifiCredentials(const String &ssid, const String &pass) {
  gSsid = ssid;
  gPass = pass;
  BoardCrowPanel::beginFlashWrite();
  gNetPrefs.begin("cf64v-net", false);
  gNetPrefs.putString("ssid", gSsid);
  gNetPrefs.putString("pass", gPass);
  gNetPrefs.end();
  BoardCrowPanel::endFlashWrite();
  beginStaConnect();
}

void setGaggiMateHost(const String &host) {
  String clean = host;
  clean.trim();
  if (clean.startsWith("http://")) clean = clean.substring(7);
  if (clean.startsWith("https://")) clean = clean.substring(8);
  int slash = clean.indexOf('/');
  if (slash > 0) clean = clean.substring(0, slash);
  if (clean.isEmpty()) {
    return;
  }

  gGmHost = clean;
  BoardCrowPanel::beginFlashWrite();
  gNetPrefs.begin("cf64v-net", false);
  gNetPrefs.putString("gm_host", gGmHost);
  gNetPrefs.end();
  BoardCrowPanel::endFlashWrite();

  GaggiMateSync::reconfigure(gGmHost, NetworkDefaults::DEFAULT_GAGGIMATE_PORT);
}

} // namespace WifiOtaWeb
