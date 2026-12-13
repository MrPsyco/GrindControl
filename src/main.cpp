#include <Arduino.h>
#include "config.h"
#include "board_crowpanel21.h"
#include "servo42c.h"
#include "profile_store.h"
#include "gaggimate_sync.h"
#include "wifi_ota_web.h"
#include "ui_cf64v.h"

namespace {
String gSerialBuf;

void processSerialCli() {
  while (Serial.available()) {
    char c = static_cast<char>(Serial.read());
    if (c == '\r') {
      continue;
    }
    if (c == '\n') {
      gSerialBuf.trim();
      if (gSerialBuf.startsWith("wifi ")) {
        int sp1 = gSerialBuf.indexOf(' ', 5);
        if (sp1 > 5) {
          String ssid = gSerialBuf.substring(5, sp1);
          String pass = gSerialBuf.substring(sp1 + 1);
          WifiOtaWeb::setWifiCredentials(ssid, pass);
          Serial.printf("[CLI] WiFi credentials saved for SSID=%s\n", ssid.c_str());
        } else {
          Serial.println("[CLI] Usage: wifi <ssid> <password>");
        }
      } else if (gSerialBuf.startsWith("gm ")) {
        String host = gSerialBuf.substring(3);
        host.trim();
        WifiOtaWeb::setGaggiMateHost(host);
        Serial.printf("[CLI] GaggiMate host set to %s\n", host.c_str());
      } else if (gSerialBuf == "discover") {
        String found = GaggiMateSync::discoverHost();
        if (found.length() > 0) {
          WifiOtaWeb::setGaggiMateHost(found);
          Serial.printf("[CLI] Found GaggiMate at %s\n", found.c_str());
        } else {
          Serial.println("[CLI] No GaggiMate found via mDNS");
        }
      } else if (gSerialBuf.startsWith("move ")) {
        float val = gSerialBuf.substring(5).toFloat();
        UiCf64v::setDialTarget(val, true);
        Serial.printf("[CLI] Move -> %.1f\n", val);
      } else if (gSerialBuf == "zero") {
        UiCf64v::calibrateZero();
      } else if (gSerialBuf == "profiles") {
        const auto &all = ProfileStore::getAll();
        const int activeIdx = ProfileStore::getActiveIndex();
        for (size_t i = 0; i < all.size(); ++i) {
          Serial.printf("[%s] id=%s name=%s grind=%.1f gm=%s note=%s\n",
                        static_cast<int>(i) == activeIdx ? "*" : " ",
                        all[i].id.c_str(), all[i].name.c_str(),
                        all[i].grind, all[i].gmProfileId.c_str(), all[i].note.c_str());
        }
      } else if (gSerialBuf == "status") {
        const BeanProfile *active = ProfileStore::getActive();
        const auto &gm = GaggiMateSync::getState();
        Serial.printf("[STATUS] IP=%s GM=%s(%s, %.1fC) Profile=%s(%.1f) Dial=%.1f/%.1f Motor=%s Cal=%s\n",
                      WifiOtaWeb::getIpString().c_str(),
                      gm.connected ? "ON" : "OFF",
                      gm.activeProfileLabel.c_str(),
                      gm.currentTemp,
                      active ? active->name.c_str() : "-",
                      active ? active->grind : 0.0f,
                      Servo42C::getCurrentSetting(),
                      Servo42C::getTargetSetting(),
                      Servo42C::isHardwareDetected() ? "SERVO42C" : "SIM",
                      Servo42C::isCalibrated() ? "yes" : "no");
      } else if (gSerialBuf == "reboot") {
        Servo42C::savePositionNow();
        ESP.restart();
      } else if (gSerialBuf == "help") {
        Serial.println("Commands: status | profiles | move <0..90> | zero | gm <ip> | discover | wifi <ssid> <pass> | reboot");
      }
      gSerialBuf = "";
    } else if (gSerialBuf.length() < 160) {
      gSerialBuf += c;
    }
  }
}
} // namespace

void setup() {
  Serial.begin(115200);
  delay(200);
  Serial.println("\n=== CF64V Grind Control Booting ===");
  Serial.flush();

  Servo42C::loadPersistedScaleLimit();
  ProfileStore::begin();
  WifiOtaWeb::begin();

  Serial.println("[BOOT] Starting BoardCrowPanel...");
  Serial.flush();
  if (!BoardCrowPanel::begin()) {
    Serial.println("[BOOT] Display/Board init failed!");
    while (true) {
      delay(1000);
    }
  }

  Servo42C::setExternalPositionCallback(UiCf64v::onExternalManualPosition);
  Servo42C::begin();

  Serial.println("[BOOT] Starting UI...");
  Serial.flush();
  UiCf64v::begin();

  Serial.println("[BOOT] Ready. Type 'help' for serial commands.");
  Serial.flush();
}

void loop() {
  WifiOtaWeb::update();
  if (WifiOtaWeb::isOtaUpdating()) {
    delay(1);
    return;
  }

  BoardCrowPanel::update();

  EncoderEvent evt{};
  while (BoardCrowPanel::pollEncoderEvent(evt)) {
    if (UiCf64v::isStandbyActive()) {
      UiCf64v::wakeFromStandby();
      continue;
    }
    UiCf64v::notifyUserActivity();

    if (UiCf64v::isProfilesScreenActive()) {
      switch (evt.type) {
        case EncoderEventType::ROTATE_CW:
          UiCf64v::profilesScreenStep(1);
          break;
        case EncoderEventType::ROTATE_CCW:
          UiCf64v::profilesScreenStep(-1);
          break;
        case EncoderEventType::CLICK:
          UiCf64v::profilesScreenConfirm();
          break;
        default:
          break;
      }
    } else if (UiCf64v::isSetupScreenActive()) {
      switch (evt.type) {
        case EncoderEventType::CLICK:
          UiCf64v::navigateBack();
          break;
        default:
          break;
      }
    } else {
      switch (evt.type) {
        case EncoderEventType::ROTATE_CW:
          UiCf64v::stepDial(1);
          break;
        case EncoderEventType::ROTATE_CCW:
          UiCf64v::stepDial(-1);
          break;
        case EncoderEventType::CLICK:
          UiCf64v::showProfilesScreen();
          break;
        default:
          break;
      }
    }
  }

  Servo42C::update();
  UiCf64v::update();
  processSerialCli();

  delay(5);
}
