#pragma once

#include <Arduino.h>
#include <vector>

struct GaggiMateProfile {
  String id;
  String label;
  bool favorite = false;
  bool selected = false;
};

struct GaggiMateState {
  bool connected = false;
  int mode = 0;
  float currentTemp = 0.0f;
  float targetTemp = 0.0f;
  String activeProfileId;
  String activeProfileLabel = "Offline";
  unsigned long lastMsgMs = 0;
};

namespace GaggiMateSync {
void begin(const String &host, uint16_t port = 80);
void reconfigure(const String &host, uint16_t port = 80);
void update(bool wifiStaConnected);

const GaggiMateState &getState();
const std::vector<GaggiMateProfile> &getProfiles();
String getProfileLabelById(const String &id);

bool selectProfile(const String &profileId);
void setSyncToGmEnabled(bool enabled);
bool isSyncToGmEnabled();
String discoverHost();

void requestProfilesRefresh();
} // namespace GaggiMateSync
