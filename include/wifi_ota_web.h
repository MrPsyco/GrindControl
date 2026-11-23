#pragma once

#include <Arduino.h>

enum class NetStatus : uint8_t {
  SETUP_AP = 0,
  CONNECTING = 1,
  STA_CONNECTED = 2,
};

namespace WifiOtaWeb {
void begin();
void update();

NetStatus getStatus();
String getIpString();
String getSsid();
String getGaggiMateHost();
bool isOtaUpdating();
uint8_t getOtaProgress();

void setWifiCredentials(const String &ssid, const String &pass);
void setGaggiMateHost(const String &host);
} // namespace WifiOtaWeb
