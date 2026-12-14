#pragma once

#include <Arduino.h>
#include <stddef.h>
#include <stdint.h>

namespace GithubOta {

struct Status {
  String channel;
  String repo;
  bool checking = false;
  bool installing = false;
  uint8_t progress = 0;
  String stage;
  String error;
  bool checked = false;
  bool updateAvailable = false;
  String latestVersion;
  String latestTag;
  String latestSha256;
  String latestUrl;
  String latestNotes;
  String latestBuiltAt;
  size_t latestSize = 0;
};

void begin();
Status getStatus();
bool isInstalling();
bool isChecking();
bool isHardwareFrozen();
uint8_t getProgress();

bool sanitizeRepo(const String &raw, String &out);
bool isTrustedDownloadUrl(const String &url);
bool setConfig(const String &channel, const String &repo, String *errOut = nullptr);
bool startCheck(String *errOut = nullptr);
bool startInstall(String *errOut = nullptr);

} // namespace GithubOta
