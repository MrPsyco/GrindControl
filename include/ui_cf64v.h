#pragma once

#include <Arduino.h>

namespace UiCf64v {
void begin();
void update();

void setDialTarget(float grindSetting, bool commitMotor = true);
float getDialTarget();
void stepDial(int direction); // +1 or -1
void showSetupScreen(bool show);
void showInfoScreen();
void showGmScreen();
void showCalScreen();
void navigateBack();
void enterStandby();
void wakeFromStandby();
bool isStandbyActive();
void notifyUserActivity();

void showProfilesScreen();
void showMainScreen();
bool isProfilesScreenActive();
bool isSetupScreenActive();
void profilesScreenStep(int direction);
void profilesScreenConfirm();

void applyActiveProfile(bool commitMotor = true);
void calibrateZero();
void onExternalManualPosition(float dialSetting);

enum class PrimaryDisplayMode : uint8_t {
  DIAL = 0,
  BURR_GAP = 1,
  PARTICLE = 2,
};

enum class UiLanguage : uint8_t {
  EN = 0,
  DE = 1,
};

UiLanguage getLanguage();
const char *getLanguageCode();
void setLanguage(UiLanguage lang, bool persist = true);

PrimaryDisplayMode getPrimaryDisplayMode();
void setPrimaryDisplayMode(PrimaryDisplayMode mode, bool persist = true);
void cyclePrimaryDisplayMode();
float getThreadPitchMm();
void setThreadPitchMm(float pitchMm, bool persist = true);
void applyScaleLimit();
float getBurrGapUm(float dialSetting);
float getParticleSizeUm(float dialSetting);
const char *getPrimaryBrewMethod(float dialSetting);
} // namespace UiCf64v
