#include "servo42c.h"
#include "board_crowpanel21.h"
#include "config.h"

#include <Preferences.h>
#include <math.h>

namespace {
constexpr double DIR_SIGN = GrinderMechanics::INVERT_MOTOR_DIR ? -1.0 : 1.0;
constexpr double COUNTS_PER_DIAL_UNIT =
    DIR_SIGN * (65536.0 * GrinderMechanics::BELT_RATIO) / GrinderMechanics::DIAL_UNITS_PER_REV;

HardwareSerial gServoSerial(1);
Preferences gCalPrefs;

MotorLinkState gLinkState = MotorLinkState::SIMULATED;
bool gHardwareDetected = false;
bool gCalibrated = false;
bool gHoldTorque = true;
bool gMotorEnergized = false;
unsigned long gMotorActiveUntilMs = 0;
constexpr unsigned long MOTOR_HOLD_TIMEOUT_MS = 180000UL; // 3 min active session hold

float gCurrentSetting = 14.0f;
float gTargetSetting = 14.0f;
float gLastSavedDial = 14.0f;
float gMaxSetting = GrinderMechanics::DEFAULT_MAX_SETTING;
uint8_t gMotorSpeed = GrinderMechanics::DEFAULT_MOTOR_SPEED;
float gBacklashUnits = GrinderMechanics::DEFAULT_BACKLASH_UNITS;
enum class BacklashStage : uint8_t { NONE = 0, OVERSHOOT = 1, SETTLE = 2 };
BacklashStage gBacklashStage = BacklashStage::NONE;
float gStageTarget = 14.0f;
unsigned long gBacklashSettleUntilMs = 0;
bool gMoving = false;
bool gDirtyPos = false;

int64_t gLastTotalCounts = 0;
uint16_t gLastEncValue = 0;
int64_t gZeroOffsetCounts = 0;

unsigned long gLastStepMs = 0;
unsigned long gLastEncPollMs = 0;
unsigned long gMoveStartMs = 0;
unsigned long gMoveTimeoutMs = 15000UL;
unsigned long gLastMotionChangeMs = 0;
unsigned long gLastReprobeMs = 0;

Servo42C::ExternalPositionCallback gExtPosCb = nullptr;

uint8_t checksum(const uint8_t *buf, size_t len) {
  uint16_t sum = 0;
  for (size_t i = 0; i < len; ++i) {
    sum += buf[i];
  }
  return static_cast<uint8_t>(sum & 0xFF);
}

void sendFrame(const uint8_t *payload, size_t len) {
  while (gServoSerial.available()) {
    gServoSerial.read();
  }
  gServoSerial.write(payload, len);
  gServoSerial.write(checksum(payload, len));
  gServoSerial.flush();
}

bool readResponse(uint8_t *outBuf, size_t expectedLen, uint32_t timeoutMs) {
  const unsigned long start = millis();
  size_t idx = 0;
  while (millis() - start < timeoutMs && idx < expectedLen) {
    if (gServoSerial.available()) {
      outBuf[idx++] = static_cast<uint8_t>(gServoSerial.read());
    } else {
      delay(1);
    }
  }
  if (idx != expectedLen) {
    return false;
  }
  return checksum(outBuf, expectedLen - 1) == outBuf[expectedLen - 1];
}

// MKS SERVO42C V1.1.2 command 0x30: [0xE0, carry(int32 BE), value(uint16 BE), chk]
bool readEncoder(int32_t &outCarry, uint16_t &outValue) {
  const uint8_t cmd[2] = {0xE0, 0x30};
  sendFrame(cmd, sizeof(cmd));
  uint8_t resp[8] = {0};
  if (!readResponse(resp, sizeof(resp), 25) || resp[0] != 0xE0) {
    return false;
  }
  outCarry = static_cast<int32_t>(
      (static_cast<uint32_t>(resp[1]) << 24) |
      (static_cast<uint32_t>(resp[2]) << 16) |
      (static_cast<uint32_t>(resp[3]) << 8) |
      static_cast<uint32_t>(resp[4]));
  outValue = static_cast<uint16_t>(
      (static_cast<uint16_t>(resp[5]) << 8) |
      static_cast<uint16_t>(resp[6]));
  return true;
}

void sendMotorEnable(bool enable) {
  if (!gHardwareDetected) {
    return;
  }
  const uint8_t cmd[3] = {0xE0, 0xF3, static_cast<uint8_t>(enable ? 0x01 : 0x00)};
  sendFrame(cmd, sizeof(cmd));
  uint8_t ack[3] = {0};
  readResponse(ack, sizeof(ack), 20);
}

void sendMoveDeltaPulses(int32_t pulses) {
  if (!gHardwareDetected || pulses == 0) {
    return;
  }
  const int32_t hwPulses = GrinderMechanics::INVERT_MOTOR_DIR ? -pulses : pulses;
  const uint8_t dirBit = (hwPulses >= 0) ? 0x80 : 0x00;
  const uint32_t absPulses = static_cast<uint32_t>(abs(hwPulses));
  const uint8_t speed = constrain(gMotorSpeed, GrinderMechanics::MIN_MOTOR_SPEED, GrinderMechanics::MAX_MOTOR_SPEED);
  const uint8_t dirSpeed = static_cast<uint8_t>(dirBit | (speed & 0x7F));
  const uint8_t frame[7] = {
      0xE0, 0xFD, dirSpeed,
      static_cast<uint8_t>((absPulses >> 24) & 0xFF),
      static_cast<uint8_t>((absPulses >> 16) & 0xFF),
      static_cast<uint8_t>((absPulses >> 8) & 0xFF),
      static_cast<uint8_t>(absPulses & 0xFF)};
  sendFrame(frame, sizeof(frame));
  uint8_t ack[3] = {0};
  readResponse(ack, sizeof(ack), 20);
}
} // namespace

namespace Servo42C {

void begin() {
  loadPersistedScaleLimit();
  gCalPrefs.begin("cf64v-cal", false);
  const float savedDial = gCalPrefs.getFloat("dial", 14.0f);
  const uint16_t savedEncAng = gCalPrefs.getUShort("enc_ang", 0);
  gCalibrated = gCalPrefs.getBool("cal", false);
  gHoldTorque = gCalPrefs.getBool("hold", true);
  gMotorSpeed = constrain(
      gCalPrefs.getUChar("speed", GrinderMechanics::DEFAULT_MOTOR_SPEED),
      GrinderMechanics::MIN_MOTOR_SPEED,
      GrinderMechanics::MAX_MOTOR_SPEED);
  gBacklashUnits = roundf(constrain(
      gCalPrefs.getFloat("backlash", GrinderMechanics::DEFAULT_BACKLASH_UNITS),
      GrinderMechanics::MIN_BACKLASH_UNITS,
      GrinderMechanics::MAX_BACKLASH_UNITS) * 10.0f) / 10.0f;
  gCalPrefs.end();

  gCurrentSetting = constrain(savedDial, GrinderMechanics::MIN_SETTING, gMaxSetting);
  gTargetSetting = gCurrentSetting;
  gStageTarget = gCurrentSetting;
  gBacklashStage = BacklashStage::NONE;
  gLastSavedDial = gCurrentSetting;

  gServoSerial.begin(
      HardwareConfig::SERVO_UART_BAUD,
      SERIAL_8N1,
      HardwareConfig::SERVO_UART_RX,
      HardwareConfig::SERVO_UART_TX);

  probeHardware();

  if (gHardwareDetected) {
    int32_t diff = static_cast<int32_t>(gLastEncValue) - static_cast<int32_t>(savedEncAng);
    if (diff > 32767) diff -= 65536;
    if (diff < -32768) diff += 65536;
    const float deltaUnits = static_cast<float>(static_cast<double>(diff) / COUNTS_PER_DIAL_UNIT);
    gCurrentSetting = constrain(
        roundf((gCurrentSetting + deltaUnits) * 10.0f) / 10.0f,
        GrinderMechanics::MIN_SETTING, gMaxSetting);
    gTargetSetting = gCurrentSetting;
    gZeroOffsetCounts = gLastTotalCounts - llround(static_cast<double>(gCurrentSetting) * COUNTS_PER_DIAL_UNIT);
  }
  if (gHoldTorque) {
    refreshHoldTimer();
  } else {
    releaseMotorNow();
  }
}

void probeHardware() {
  int32_t carry = 0;
  uint16_t val = 0;
  gHardwareDetected = readEncoder(carry, val);
  if (gHardwareDetected) {
    gLastEncValue = val;
    gLastTotalCounts = (static_cast<int64_t>(carry) * 65536LL) + static_cast<int64_t>(val);
    gLinkState = MotorLinkState::ONLINE;
  } else {
    gLinkState = MotorLinkState::SIMULATED;
  }
  Serial.printf("[SERVO] Probe TX=%d RX=%d @ %lu -> %s (dial=%.1f, cal=%s)\n",
                HardwareConfig::SERVO_UART_TX, HardwareConfig::SERVO_UART_RX,
                static_cast<unsigned long>(HardwareConfig::SERVO_UART_BAUD),
                gHardwareDetected ? "SERVO42C ONLINE" : "NO MOTOR (SIMULATION MODE)",
                gCurrentSetting,
                gCalibrated ? "yes" : "no");
}

void update() {
  const unsigned long now = millis();

  if (gHardwareDetected) {
    if (now - gLastEncPollMs >= 150) {
      gLastEncPollMs = now;
      int32_t carry = 0;
      uint16_t val = 0;
      if (readEncoder(carry, val)) {
        gLinkState = MotorLinkState::ONLINE;
        gLastEncValue = val;
        gLastTotalCounts = (static_cast<int64_t>(carry) * 65536LL) + static_cast<int64_t>(val);
        const double rawDial = static_cast<double>(gLastTotalCounts - gZeroOffsetCounts) / COUNTS_PER_DIAL_UNIT;
        const float measured = constrain(static_cast<float>(rawDial),
                                         GrinderMechanics::MIN_SETTING,
                                         gMaxSetting);
        if (!gMoving) {
          if (fabsf(measured - gCurrentSetting) >= 0.08f) {
            gCurrentSetting = roundf(measured * 10.0f) / 10.0f;
            gTargetSetting = gCurrentSetting;
            gDirtyPos = true;
            gLastMotionChangeMs = now;
            if (gExtPosCb != nullptr) {
              gExtPosCb(gCurrentSetting);
            }
          }
        } else {
          gCurrentSetting = roundf(measured * 10.0f) / 10.0f;
          if (gBacklashStage == BacklashStage::SETTLE) {
            if (static_cast<long>(now - gBacklashSettleUntilMs) >= 0) {
              gBacklashStage = BacklashStage::NONE;
              gStageTarget = gTargetSetting;
              const float backDelta = gTargetSetting - gCurrentSetting;
              if (fabsf(backDelta) > 0.04f) {
                gMoveStartMs = now;
                const unsigned long estMs = static_cast<unsigned long>((fabsf(backDelta) * 1500.0f) / static_cast<float>(gMotorSpeed));
                gMoveTimeoutMs = constrain(6000UL + estMs, 10000UL, 60000UL);
                gMotorActiveUntilMs = now + MOTOR_HOLD_TIMEOUT_MS;
                gMotorEnergized = true;
                sendMotorEnable(true);
                const int32_t pulses = static_cast<int32_t>(lround(static_cast<double>(backDelta) * GrinderMechanics::STEPS_PER_UNIT));
                sendMoveDeltaPulses(pulses);
              } else {
                gCurrentSetting = gTargetSetting;
                gMoving = false;
                gDirtyPos = true;
                gLastMotionChangeMs = now;
                if (!gHoldTorque) {
                  releaseMotorNow();
                }
              }
            }
          } else {
            const bool arrived = fabsf(gStageTarget - gCurrentSetting) < 0.08f;
            if (arrived || (now - gMoveStartMs > gMoveTimeoutMs)) {
              if (gBacklashStage == BacklashStage::OVERSHOOT) {
                gBacklashStage = BacklashStage::SETTLE;
                gBacklashSettleUntilMs = now + 100UL;
              } else {
                if (arrived) {
                  gCurrentSetting = gTargetSetting;
                }
                gMoving = false;
                gDirtyPos = true;
                gLastMotionChangeMs = now;
                if (!gHoldTorque) {
                  releaseMotorNow();
                }
              }
            }
          }
        }
      } else {
        gLinkState = MotorLinkState::FAULT;
      }
    }
  } else {
    if (now - gLastStepMs >= 20) {
      gLastStepMs = now;
      if (gBacklashStage == BacklashStage::SETTLE) {
        if (static_cast<long>(now - gBacklashSettleUntilMs) >= 0) {
          gBacklashStage = BacklashStage::NONE;
          gStageTarget = gTargetSetting;
        }
      } else {
        const float diff = gStageTarget - gCurrentSetting;
        if (fabsf(diff) <= 0.05f) {
          if (gBacklashStage == BacklashStage::OVERSHOOT) {
            gCurrentSetting = gStageTarget;
            gBacklashStage = BacklashStage::SETTLE;
            gBacklashSettleUntilMs = now + 100UL;
            gMoving = true;
          } else if (gMoving || fabsf(diff) > 0.001f) {
            gCurrentSetting = gTargetSetting;
            gMoving = false;
            gDirtyPos = true;
            gLastMotionChangeMs = now;
            if (!gHoldTorque) {
              releaseMotorNow();
            }
          }
        } else {
          gMoving = true;
          const float step = (diff > 0.0f) ? min(diff, 0.35f) : max(diff, -0.35f);
          gCurrentSetting += step;
        }
      }
    }
    if (now - gLastReprobeMs >= 3000UL) {
      gLastReprobeMs = now;
      probeHardware();
      if (gHardwareDetected) {
        gZeroOffsetCounts = gLastTotalCounts - llround(static_cast<double>(gCurrentSetting) * COUNTS_PER_DIAL_UNIT);
        if (gHoldTorque) {
          refreshHoldTimer();
        } else {
          releaseMotorNow();
        }
      }
    }
  }

  if (gMotorEnergized && !gMoving &&
      (!gHoldTorque || (gMotorActiveUntilMs != 0 && static_cast<long>(now - gMotorActiveUntilMs) >= 0))) {
    releaseMotorNow();
  }

  if (gHardwareDetected && gDirtyPos && !gMoving && (now - gLastMotionChangeMs >= 10000UL)) {
    gDirtyPos = false;
    if (fabsf(gCurrentSetting - gLastSavedDial) >= 0.05f) {
      savePositionNow();
    }
  }
}

bool isHardwareDetected() {
  return gHardwareDetected;
}

MotorLinkState getLinkState() {
  return gLinkState;
}

float getCurrentSetting() {
  return gCurrentSetting;
}

float getTargetSetting() {
  return gTargetSetting;
}

bool isMoving() {
  return gMoving;
}

void moveToSetting(float targetSetting) {
  const float clamped = constrain(targetSetting, GrinderMechanics::MIN_SETTING, gMaxSetting);
  const float prevRef = gMoving ? gStageTarget : gCurrentSetting;
  const float overshootTarget = min(gMaxSetting, roundf((clamped + gBacklashUnits) * 10.0f) / 10.0f);
  const bool needOvershoot = (gBacklashUnits >= 0.05f) &&
                             (clamped > gCurrentSetting + 0.05f) &&
                             (overshootTarget > clamped + 0.05f);
  gTargetSetting = clamped;
  if (needOvershoot) {
    gBacklashStage = BacklashStage::OVERSHOOT;
    gStageTarget = overshootTarget;
  } else {
    gBacklashStage = BacklashStage::NONE;
    gStageTarget = clamped;
  }
  const float deltaUnits = gStageTarget - prevRef;
  gMoving = (gBacklashStage != BacklashStage::NONE) || (fabsf(gStageTarget - gCurrentSetting) > 0.05f);
  if (gMoving) {
    gMoveStartMs = millis();
    const float travelUnits = fabsf(gStageTarget - gCurrentSetting);
    const unsigned long estMs = static_cast<unsigned long>((travelUnits * 1500.0f) / static_cast<float>(gMotorSpeed));
    gMoveTimeoutMs = constrain(6000UL + estMs, 10000UL, 60000UL);
  }
  gDirtyPos = true;
  gLastMotionChangeMs = millis();
  gMotorActiveUntilMs = millis() + MOTOR_HOLD_TIMEOUT_MS;
  gMotorEnergized = true;

  if (gHardwareDetected && fabsf(deltaUnits) > 0.01f) {
    sendMotorEnable(true);
    const int32_t pulses = static_cast<int32_t>(lround(static_cast<double>(deltaUnits) * GrinderMechanics::STEPS_PER_UNIT));
    sendMoveDeltaPulses(pulses);
  } else if (gHardwareDetected && !gMoving && !gHoldTorque) {
    releaseMotorNow();
  }
}

void setZeroHome(float currentCalibrationSetting) {
  const float clamped = constrain(currentCalibrationSetting, GrinderMechanics::MIN_SETTING, gMaxSetting);
  gCurrentSetting = clamped;
  gTargetSetting = clamped;
  gStageTarget = clamped;
  gBacklashStage = BacklashStage::NONE;
  gMoving = false;
  gCalibrated = true;
  gDirtyPos = false;
  if (gHardwareDetected) {
    int32_t carry = 0;
    uint16_t val = 0;
    if (readEncoder(carry, val)) {
      gLastEncValue = val;
      gLastTotalCounts = (static_cast<int64_t>(carry) * 65536LL) + static_cast<int64_t>(val);
    }
    const uint8_t cmd[2] = {0xE0, 0x92};
    sendFrame(cmd, sizeof(cmd));
    uint8_t ack[3] = {0};
    readResponse(ack, sizeof(ack), 20);
  }
  gZeroOffsetCounts = gLastTotalCounts - llround(static_cast<double>(clamped) * COUNTS_PER_DIAL_UNIT);
  savePositionNow();
  Serial.printf("[SERVO] Home zero calibrated at dial=%.1f (NVS saved)\n", clamped);
}

void setExternalPositionCallback(ExternalPositionCallback cb) {
  gExtPosCb = cb;
}

void setHoldTorque(bool enable) {
  gHoldTorque = enable;
  BoardCrowPanel::beginFlashWrite();
  gCalPrefs.begin("cf64v-cal", false);
  gCalPrefs.putBool("hold", gHoldTorque);
  gCalPrefs.end();
  BoardCrowPanel::endFlashWrite();
  if (gHoldTorque) {
    refreshHoldTimer();
  } else if (!gMoving) {
    releaseMotorNow();
  }
}

bool isHoldTorqueEnabled() {
  return gHoldTorque;
}

bool isMotorEnergized() {
  return gMotorEnergized;
}

void releaseMotorNow() {
  gMotorActiveUntilMs = 0;
  gMotorEnergized = false;
  if (gHardwareDetected) {
    sendMotorEnable(false);
  }
}

void refreshHoldTimer() {
  if (!gHoldTorque) {
    return;
  }
  gMotorActiveUntilMs = millis() + MOTOR_HOLD_TIMEOUT_MS;
  if (!gMotorEnergized) {
    gMotorEnergized = true;
    if (gHardwareDetected) {
      sendMotorEnable(true);
    }
  }
}

bool isCalibrated() {
  return gCalibrated;
}

int64_t getRawEncoderCounts() {
  return gLastTotalCounts;
}

void savePositionNow() {
  BoardCrowPanel::beginFlashWrite();
  gCalPrefs.begin("cf64v-cal", false);
  gCalPrefs.putFloat("dial", gCurrentSetting);
  gCalPrefs.putUShort("enc_ang", gLastEncValue);
  gCalPrefs.putBool("cal", gCalibrated);
  gCalPrefs.putBool("hold", gHoldTorque);
  gCalPrefs.end();
  BoardCrowPanel::endFlashWrite();
  gLastSavedDial = gCurrentSetting;
}

void loadPersistedScaleLimit() {
  float savedMax = GrinderMechanics::DEFAULT_MAX_SETTING;
  if (gCalPrefs.begin("cf64v-cal", true)) {
    savedMax = gCalPrefs.getFloat("max_dial", GrinderMechanics::DEFAULT_MAX_SETTING);
    gCalPrefs.end();
  }
  gMaxSetting = roundf(constrain(savedMax, GrinderMechanics::MIN_MAX_SETTING, GrinderMechanics::LIMIT_MAX_SETTING));
}

float getMaxSetting() {
  return gMaxSetting;
}

void setMaxSetting(float maxSetting, bool persist) {
  const float clamped = roundf(constrain(maxSetting, GrinderMechanics::MIN_MAX_SETTING, GrinderMechanics::LIMIT_MAX_SETTING));
  if (fabsf(clamped - gMaxSetting) < 0.5f) {
    return;
  }
  gMaxSetting = clamped;
  if (persist) {
    BoardCrowPanel::beginFlashWrite();
    gCalPrefs.begin("cf64v-cal", false);
    gCalPrefs.putFloat("max_dial", gMaxSetting);
    gCalPrefs.end();
    BoardCrowPanel::endFlashWrite();
  }
  if (gTargetSetting > gMaxSetting) {
    moveToSetting(gMaxSetting);
  } else if (!gMoving && gCurrentSetting > gMaxSetting) {
    gCurrentSetting = gMaxSetting;
  }
}

uint8_t getMotorSpeed() {
  return gMotorSpeed;
}

void setMotorSpeed(uint8_t speed, bool persist) {
  const uint8_t clamped = constrain(speed, GrinderMechanics::MIN_MOTOR_SPEED, GrinderMechanics::MAX_MOTOR_SPEED);
  gMotorSpeed = clamped;
  if (persist) {
    BoardCrowPanel::beginFlashWrite();
    gCalPrefs.begin("cf64v-cal", false);
    gCalPrefs.putUChar("speed", gMotorSpeed);
    gCalPrefs.end();
    BoardCrowPanel::endFlashWrite();
  }
}

float getBacklashUnits() {
  return gBacklashUnits;
}

void setBacklashUnits(float units, bool persist) {
  const float clamped = roundf(constrain(
      units,
      GrinderMechanics::MIN_BACKLASH_UNITS,
      GrinderMechanics::MAX_BACKLASH_UNITS) * 10.0f) / 10.0f;
  gBacklashUnits = clamped;
  if (persist) {
    BoardCrowPanel::beginFlashWrite();
    gCalPrefs.begin("cf64v-cal", false);
    gCalPrefs.putFloat("backlash", gBacklashUnits);
    gCalPrefs.end();
    BoardCrowPanel::endFlashWrite();
  }
}

} // namespace Servo42C
