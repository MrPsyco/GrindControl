#include "gaggimate_sync.h"
#include "board_crowpanel21.h"
#include "config.h"

#include <WiFiClientSecure.h>
#include <WebSocketsClient.h>
#include <ArduinoJson.h>
#include <ESPmDNS.h>
#include <Preferences.h>
#include <string.h>

namespace {
constexpr size_t MAX_FRAG_BYTES = 24576;

WebSocketsClient gWs;
Preferences gPrefs;

String gHost = NetworkDefaults::DEFAULT_GAGGIMATE_HOST;
uint16_t gPort = NetworkDefaults::DEFAULT_GAGGIMATE_PORT;
bool gWsStarted = false;
bool gSyncToGm = true;
unsigned long gLastReconnectMs = 0;

GaggiMateState gState;
std::vector<GaggiMateProfile> gProfiles;
String gFragBuf;
bool gFragOverflow = false;

void appendFragment(const uint8_t *payload, size_t length) {
  if (payload == nullptr || length == 0 || gFragOverflow) {
    return;
  }
  if (gFragBuf.length() + length > MAX_FRAG_BYTES) {
    gFragOverflow = true;
    gFragBuf = "";
    Serial.println("[GM] Fragment buffer overflow");
    return;
  }
  char tmp[129];
  size_t off = 0;
  while (off < length) {
    const size_t chunk = min(length - off, sizeof(tmp) - 1);
    memcpy(tmp, payload + off, chunk);
    tmp[chunk] = '\0';
    gFragBuf += tmp;
    off += chunk;
  }
}

void handlePayload(const char *payload, size_t len) {
  JsonDocument doc;
  DeserializationError err = deserializeJson(doc, payload, len);
  if (err) {
    return;
  }

  const char *tp = doc["tp"];
  if (!tp) {
    return;
  }

  gState.lastMsgMs = millis();

  if (strcmp(tp, "evt:status") == 0) {
    if (!doc["m"].isNull()) gState.mode = doc["m"].as<int>();
    if (!doc["ct"].isNull()) gState.currentTemp = doc["ct"].as<float>();
    if (!doc["tt"].isNull()) gState.targetTemp = doc["tt"].as<float>();
    if (!doc["p"].isNull()) gState.activeProfileLabel = doc["p"].as<String>();
    if (!doc["puid"].isNull()) {
      String puid = doc["puid"].as<String>();
      if (puid != gState.activeProfileId) {
        gState.activeProfileId = puid;
        Serial.printf("[GM] Active profile -> %s (%s)\n",
                      gState.activeProfileLabel.c_str(), puid.c_str());
      }
    }
  } else if (strcmp(tp, "res:profiles:list") == 0) {
    JsonArray arr = doc["profiles"].as<JsonArray>();
    if (!arr.isNull()) {
      gProfiles.clear();
      for (JsonObject obj : arr) {
        if (obj["utility"] | false) {
          continue;
        }
        GaggiMateProfile p;
        p.id = obj["id"] | "";
        p.label = obj["label"] | "Unnamed";
        p.favorite = obj["favorite"] | false;
        p.selected = obj["selected"] | false;
        if (!p.id.isEmpty()) {
          gProfiles.push_back(p);
        }
        if (gProfiles.size() >= 24) {
          break;
        }
      }
      Serial.printf("[GM] Loaded %u profiles\n", static_cast<unsigned>(gProfiles.size()));
    }
  }
}

void wsEvent(WStype_t type, uint8_t *payload, size_t length) {
  switch (type) {
    case WStype_DISCONNECTED:
      gState.connected = false;
      gFragBuf = "";
      gFragOverflow = false;
      Serial.println("[GM] WebSocket disconnected");
      break;
    case WStype_CONNECTED:
      gState.connected = true;
      gFragBuf = "";
      gFragOverflow = false;
      Serial.printf("[GM] WebSocket connected -> %s:%u/ws\n", gHost.c_str(), gPort);
      GaggiMateSync::requestProfilesRefresh();
      break;
    case WStype_TEXT:
      handlePayload(reinterpret_cast<const char *>(payload), length);
      break;
    case WStype_FRAGMENT_TEXT_START:
      gFragBuf = "";
      gFragOverflow = false;
      gFragBuf.reserve(9216);
      appendFragment(payload, length);
      break;
    case WStype_FRAGMENT:
      appendFragment(payload, length);
      break;
    case WStype_FRAGMENT_FIN:
      appendFragment(payload, length);
      if (!gFragOverflow && gFragBuf.length() > 0) {
        handlePayload(gFragBuf.c_str(), gFragBuf.length());
      }
      gFragBuf = "";
      gFragOverflow = false;
      break;
    default:
      break;
  }
}
} // namespace

namespace GaggiMateSync {

void begin(const String &host, uint16_t port) {
  gPrefs.begin("cf64v-cfg", false);
  gSyncToGm = gPrefs.getBool("synctogm", true);
  gPrefs.end();

  reconfigure(host, port);
}

void reconfigure(const String &host, uint16_t port) {
  String clean = host;
  clean.trim();
  if (clean.startsWith("http://")) clean = clean.substring(7);
  if (clean.startsWith("https://")) clean = clean.substring(8);
  int slash = clean.indexOf('/');
  if (slash > 0) clean = clean.substring(0, slash);

  gHost = clean.length() ? clean : String(NetworkDefaults::DEFAULT_GAGGIMATE_HOST);
  gPort = port;
  gWsStarted = false;
  gState.connected = false;
  gState.activeProfileLabel = "Offline";
  gState.activeProfileId = "";
  gFragBuf = "";
  gFragOverflow = false;
  gWs.disconnect();
}

void update(bool wifiStaConnected) {
  if (!wifiStaConnected) {
    if (gWsStarted) {
      gWs.disconnect();
      gWsStarted = false;
      gState.connected = false;
    }
    return;
  }

  if (!gWsStarted && (millis() - gLastReconnectMs >= 2500)) {
    gLastReconnectMs = millis();
    gWs.begin(gHost, gPort, "/ws");
    gWs.onEvent(wsEvent);
    gWs.setReconnectInterval(5000);
    gWs.enableHeartbeat(15000, 4000, 2);
    gWsStarted = true;
  }

  if (gWsStarted) {
    gWs.loop();
  }
}

const GaggiMateState &getState() {
  return gState;
}

const std::vector<GaggiMateProfile> &getProfiles() {
  return gProfiles;
}

String getProfileLabelById(const String &id) {
  if (id.isEmpty()) {
    return "";
  }
  for (const auto &p : gProfiles) {
    if (p.id == id) {
      return p.label;
    }
  }
  return id;
}

bool selectProfile(const String &profileId) {
  if (!gState.connected || profileId.isEmpty()) {
    return false;
  }
  JsonDocument doc;
  doc["tp"] = "req:profiles:select";
  doc["id"] = profileId;
  String msg;
  serializeJson(doc, msg);
  Serial.printf("[GM] Selecting profile -> %s\n", profileId.c_str());
  return gWs.sendTXT(msg);
}

void setSyncToGmEnabled(bool enabled) {
  gSyncToGm = enabled;
  BoardCrowPanel::beginFlashWrite();
  gPrefs.begin("cf64v-cfg", false);
  gPrefs.putBool("synctogm", enabled);
  gPrefs.end();
  BoardCrowPanel::endFlashWrite();
}

bool isSyncToGmEnabled() {
  return gSyncToGm;
}

String discoverHost() {
  IPAddress ip = MDNS.queryHost("gaggimate", 1500);
  if (ip != IPAddress(0, 0, 0, 0)) {
    String found = ip.toString();
    Serial.printf("[GM] mDNS host found: %s\n", found.c_str());
    return found;
  }

  int n = MDNS.queryService("http", "tcp");
  for (int i = 0; i < n; ++i) {
    String h = MDNS.hostname(i);
    String inst = MDNS.instanceName(i);
    h.toLowerCase();
    inst.toLowerCase();
    if (h.indexOf("gaggimate") >= 0 || inst.indexOf("gaggimate") >= 0) {
      IPAddress svcIp = MDNS.address(i);
      if (svcIp != IPAddress(0, 0, 0, 0)) {
        String found = svcIp.toString();
        Serial.printf("[GM] mDNS http service found: %s\n", found.c_str());
        return found;
      }
    }
  }

  Serial.println("[GM] Discover: no gaggimate host found");
  return "";
}

void requestProfilesRefresh() {
  if (gState.connected) {
    const char *req = "{\"tp\":\"req:profiles:list\"}";
    gWs.sendTXT(req);
  }
}

} // namespace GaggiMateSync
