#pragma once

#include <Arduino.h>

enum class MotorLinkState : uint8_t {
  SIMULATED = 0, // SERVO42C not wired yet (desk testing)
  ONLINE = 1,    // SERVO42C responding over UART1
  FAULT = 2,     // Timeout / stall / communication error
};

namespace Servo42C {
using ExternalPositionCallback = void (*)(float newDialSetting);

void begin();
void update();

bool isHardwareDetected();
MotorLinkState getLinkState();

float getCurrentSetting();
float getTargetSetting();
bool isMoving();

void moveToSetting(float targetSetting);
void setZeroHome(float currentCalibrationSetting = 0.0f);
void probeHardware();
void loadPersistedScaleLimit();
float getMaxSetting();
void setMaxSetting(float maxSetting, bool persist = true);
uint8_t getMotorSpeed();
void setMotorSpeed(uint8_t speed, bool persist = true);
float getBacklashUnits();
void setBacklashUnits(float units, bool persist = true);
float getRingTeeth();
float getPulleyTeeth();
float getDialUnitsPerRev();
bool isMotorDirInverted();
bool setMechanics(float ringTeeth, float pulleyTeeth, float dialUnitsPerRev, bool invertDir, bool persist = true);

void setExternalPositionCallback(ExternalPositionCallback cb);
void setHoldTorque(bool enable);
bool isHoldTorqueEnabled();
bool isMotorEnergized();
void releaseMotorNow();
void refreshHoldTimer();
bool isCalibrated();
int64_t getRawEncoderCounts();
void savePositionNow();
bool savePositionIfDirty();
float getLastSavedDial();
} // namespace Servo42C
