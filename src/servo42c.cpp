#include "servo42c.h"
#include "board_crowpanel21.h"
#include "config.h"
#include "grinder_math.h"

#include <Preferences.h>
#include <math.h>

namespace {
HardwareSerial gServoSerial(1);
Preferences gCalPrefs;

float gRingTeeth = GrinderMechanics::DEFAULT_RING_TEETH;
float gPulleyTeeth = GrinderMechanics::DEFAULT_PULLEY_TEETH;
float gDialUnitsPerRev = GrinderMechanics::DEFAULT_DIAL_UNITS_PER_REV;
bool gInvertMotorDir = GrinderMechanics::DEFAULT_INVERT_MOTOR_DIR;

double currentCountsPerDialUnit() {
  const GrinderMath::MechanicsParams p{
      gRingTeeth, gPulleyTeeth, gDialUnitsPerRev, gInvertMotorDir, GrinderMechanics::MICROSTEPS_PER_REV};
  return GrinderMath::countsPerDialUnit(p);
}

MotorLinkState gLinkState = MotorLinkState::SIMULATED;
bool gHardwareDetected = false;
bool gCalibrated = false;
bool gHoldTorque = true;
bool gMotorEnergized = false;
unsigned long gMotorActiveUntilMs = 0;
constexpr unsigned long MOTOR_HOLD_TIMEOUT_MS = 180000UL; // 3 min active session hold
constexpr unsigned long POS_AUTOSAVE_IDLE_MS = 60000UL;    // 60 s idle before NVS position auto-save

float gCurrentSetting = 14.0f;
float gTargetSetting = 14.0f;
float gLastSavedDial = 14.0f;
float gSavedDial = 14.0f;
uint16_t gSavedEncAng = 0;
int64_t gSavedZeroCnt = 0;
int64_t gSavedLastCnt = 0;
bool gSavedEncValid = false;
bool gSavedHasZeroCnt = false;
uint16_t gLastSavedEncValue = 0;
float gMaxSetting = GrinderMechanics::DEFAULT_MAX_SETTING;
uint8_t gMotorSpeed = GrinderMechanics::DEFAULT_MOTOR_SPEED;
float gBacklashUnits = GrinderMechanics::DEFAULT_BACKLASH_UNITS;
enum class BacklashStage : uint8_t { NONE = 0, OVERSHOOT = 1, SETTLE = 2 };
BacklashStage gBacklashStage = BacklashStage::NONE;
float gStageTarget = 14.0f;
unsigned long gBacklashSettleUntilMs = 0;
bool gHasPendingTarget = false;
float gPendingTarget = 14.0f;
uint8_t gTrimRetries = 0;
int64_t gLastProgressCounts = 0;
unsigned long gLastProgressMs = 0;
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

bool refreshEncoderNow() {
  int32_t carry = 0;
  uint16_t val = 0;
  if (!readEncoder(carry, val)) {
    return false;
  }
  gLinkState = MotorLinkState::ONLINE;
  gLastEncValue = val;
  gLastTotalCounts = (static_cast<int64_t>(carry) * 65536LL) + static_cast<int64_t>(val);
  return true;
}

void recoverPositionFromHardware() {
  const double countsPerUnit = currentCountsPerDialUnit();
  const GrinderMath::RecoveryInput in{
      gSavedDial,
      gSavedEncAng,
      gSavedZeroCnt,
      gSavedLastCnt,
      gSavedEncValid,
      gSavedHasZeroCnt,
      gLastEncValue,
      gLastTotalCounts,
      countsPerUnit,
      GrinderMechanics::MIN_SETTING,
      gMaxSetting};
  const GrinderMath::RecoveryOutput rec = GrinderMath::recoverPosition(in);
  gCurrentSetting = rec.dial;
  gZeroOffsetCounts = rec.zeroOffsetCounts;
  if (rec.needsPersist) {
    gDirtyPos = true;
    gLastMotionChangeMs = millis();
  }
  Serial.printf("[SERVO] Recovered %s pos: dial=%.1f (cnt=%lld, zero=%lld)\n",
                rec.usedMultiTurn ? "multi-turn" : "power-cycle",
                gCurrentSetting,
                static_cast<long long>(gLastTotalCounts),
                static_cast<long long>(gZeroOffsetCounts));
  gTargetSetting = gCurrentSetting;
  gStageTarget = gCurrentSetting;
}

void sendMoveRawPulses(int32_t hwPulses) {
  if (!gHardwareDetected || hwPulses == 0) {
    return;
  }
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

bool dispatchStageMove(float stageTarget) {
  gStageTarget = stageTarget;
  if (!gHardwareDetected) {
    gMoving = (fabsf(stageTarget - gCurrentSetting) > 0.04f);
    if (gMoving) {
      gMoveStartMs = millis();
    }
    return gMoving;
  }
  refreshEncoderNow();
  const double countsPerUnit = currentCountsPerDialUnit();
  const int64_t targetCounts = GrinderMath::dialToTargetCounts(gZeroOffsetCounts, stageTarget, countsPerUnit);
  const int64_t deltaCounts = targetCounts - gLastTotalCounts;
  const int32_t hwPulses = GrinderMath::deltaCountsToPulses(deltaCounts, GrinderMechanics::MICROSTEPS_PER_REV);
  if (abs(hwPulses) < 2) {
    return false;
  }
  const unsigned long now = millis();
  gMoving = true;
  gMoveStartMs = now;
  gLastProgressCounts = gLastTotalCounts;
  gLastProgressMs = now;
  const float travelUnits = fabsf(static_cast<float>(static_cast<double>(deltaCounts) / countsPerUnit));
  const unsigned long estMs = static_cast<unsigned long>((travelUnits * 1500.0f) / static_cast<float>(gMotorSpeed));
  gMoveTimeoutMs = constrain(6000UL + estMs, 10000UL, 60000UL);
  gMotorActiveUntilMs = now + MOTOR_HOLD_TIMEOUT_MS;
  gMotorEnergized = true;
  sendMotorEnable(true);
  sendMoveRawPulses(hwPulses);
  return true;
}

void startPlannedMove(float targetSetting) {
  const float clamped = constrain(targetSetting, GrinderMechanics::MIN_SETTING, gMaxSetting);
  const unsigned long now = millis();
  gTargetSetting = clamped;
  gHasPendingTarget = false;
  gTrimRetries = 0;
  gDirtyPos = true;
  gLastMotionChangeMs = now;
  gMotorActiveUntilMs = now + MOTOR_HOLD_TIMEOUT_MS;
  gMotorEnergized = true;

  float currentMeasured = gCurrentSetting;
  if (gHardwareDetected) {
    refreshEncoderNow();
    currentMeasured = GrinderMath::countsToDial(
        gLastTotalCounts, gZeroOffsetCounts, currentCountsPerDialUnit(), GrinderMechanics::MIN_SETTING, gMaxSetting);
  }

  const GrinderMath::BacklashPlan bp =
      GrinderMath::planBacklashMove(currentMeasured, clamped, gBacklashUnits, gMaxSetting);
  if (bp.needOvershoot) {
    gBacklashStage = BacklashStage::OVERSHOOT;
    if (!dispatchStageMove(bp.overshootTarget)) {
      gBacklashStage = BacklashStage::SETTLE;
      gBacklashSettleUntilMs = now + 150UL;
      gMoving = true;
    }
  } else {
    gBacklashStage = BacklashStage::NONE;
    if (!dispatchStageMove(clamped)) {
      gCurrentSetting = clamped;
      gMoving = false;
      if (gHardwareDetected && !gHoldTorque) {
        Servo42C::releaseMotorNow();
      }
    }
  }
}
} // namespace

namespace Servo42C {

void begin() {
  loadPersistedScaleLimit();
  if (gCalPrefs.begin("cf64v-cal", true)) {
    gSavedDial = gCalPrefs.getFloat("dial", 14.0f);
    gSavedEncAng = gCalPrefs.getUShort("enc_ang", 0);
    gSavedEncValid = gCalPrefs.getBool("enc_ok", false);
    gSavedZeroCnt = gCalPrefs.getLong64("zero_cnt", 0);
    gSavedLastCnt = gCalPrefs.getLong64("last_cnt", 0);
    gSavedHasZeroCnt = gCalPrefs.getBool("zero_ok", false);
    gCalibrated = gCalPrefs.getBool("cal", false);
    gHoldTorque = gCalPrefs.getBool("hold", true);
    gMotorSpeed = constrain(
        gCalPrefs.getUChar("speed", GrinderMechanics::DEFAULT_MOTOR_SPEED),
        GrinderMechanics::MIN_MOTOR_SPEED,
        GrinderMechanics::MAX_MOTOR_SPEED);
    gBacklashUnits = GrinderMath::roundTenth(GrinderMath::clampFloat(
        gCalPrefs.getFloat("backlash", GrinderMechanics::DEFAULT_BACKLASH_UNITS),
        GrinderMechanics::MIN_BACKLASH_UNITS,
        GrinderMechanics::MAX_BACKLASH_UNITS));
    gRingTeeth = GrinderMath::clampFloat(
        gCalPrefs.getFloat("ring_t", GrinderMechanics::DEFAULT_RING_TEETH),
        GrinderMechanics::MIN_RING_TEETH,
        GrinderMechanics::MAX_RING_TEETH);
    gPulleyTeeth = GrinderMath::clampFloat(
        gCalPrefs.getFloat("pulley_t", GrinderMechanics::DEFAULT_PULLEY_TEETH),
        GrinderMechanics::MIN_PULLEY_TEETH,
        GrinderMechanics::MAX_PULLEY_TEETH);
    gDialUnitsPerRev = GrinderMath::clampFloat(
        gCalPrefs.getFloat("u_rev", GrinderMechanics::DEFAULT_DIAL_UNITS_PER_REV),
        GrinderMechanics::MIN_DIAL_UNITS_PER_REV,
        GrinderMechanics::MAX_DIAL_UNITS_PER_REV);
    gInvertMotorDir = gCalPrefs.getBool("inv_dir", GrinderMechanics::DEFAULT_INVERT_MOTOR_DIR);
    gCalPrefs.end();
  }

  gCurrentSetting = constrain(gSavedDial, GrinderMechanics::MIN_SETTING, gMaxSetting);
  gTargetSetting = gCurrentSetting;
  gStageTarget = gCurrentSetting;
  gBacklashStage = BacklashStage::NONE;
  gHasPendingTarget = false;
  gLastSavedDial = gCurrentSetting;
  gLastSavedEncValue = gSavedEncAng;

  gServoSerial.begin(
      HardwareConfig::SERVO_UART_BAUD,
      SERIAL_8N1,
      HardwareConfig::SERVO_UART_RX,
      HardwareConfig::SERVO_UART_TX);

  for (int attempt = 0; attempt < 3 && !gHardwareDetected; ++attempt) {
    if (attempt > 0) {
      delay(100);
    }
    probeHardware();
  }

  if (gHardwareDetected) {
    recoverPositionFromHardware();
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
    const unsigned long pollInterval = gMoving ? 100UL : 150UL;
    if (now - gLastEncPollMs >= pollInterval) {
      gLastEncPollMs = now;
      if (refreshEncoderNow()) {
        const float measured = GrinderMath::countsToDial(
            gLastTotalCounts, gZeroOffsetCounts, currentCountsPerDialUnit(), GrinderMechanics::MIN_SETTING, gMaxSetting);
        if (!gMoving) {
          if (fabsf(measured - gCurrentSetting) >= 0.09f) {
            gCurrentSetting = roundf(measured * 10.0f) / 10.0f;
            gTargetSetting = gCurrentSetting;
            gStageTarget = gCurrentSetting;
            gDirtyPos = true;
            gLastMotionChangeMs = now;
            if (gExtPosCb != nullptr) {
              gExtPosCb(gCurrentSetting);
            }
          }
        } else {
          if (llabs(gLastTotalCounts - gLastProgressCounts) >= 15) {
            gLastProgressCounts = gLastTotalCounts;
            gLastProgressMs = now;
          }
          gCurrentSetting = roundf(measured * 10.0f) / 10.0f;
          if (gBacklashStage == BacklashStage::SETTLE) {
            if (static_cast<long>(now - gBacklashSettleUntilMs) >= 0) {
              if (gHasPendingTarget) {
                const float next = gPendingTarget;
                gHasPendingTarget = false;
                startPlannedMove(next);
              } else {
                gBacklashStage = BacklashStage::NONE;
                if (!dispatchStageMove(gTargetSetting)) {
                  gCurrentSetting = gTargetSetting;
                  gMoving = false;
                  gDirtyPos = true;
                  gLastMotionChangeMs = now;
                  if (!gHoldTorque) {
                    releaseMotorNow();
                  }
                }
              }
            }
          } else {
            const bool motorStill = (now - gMoveStartMs >= 200UL) && (now - gLastProgressMs >= 180UL);
            const bool arrived = (fabsf(gStageTarget - measured) < 0.04f) && motorStill;
            const bool stationary = (now - gMoveStartMs >= 300UL) && (now - gLastProgressMs >= 300UL);
            const bool timedOut = (now - gMoveStartMs > gMoveTimeoutMs);
            if (arrived || stationary || timedOut) {
              if (gHasPendingTarget) {
                gBacklashStage = BacklashStage::SETTLE;
                gBacklashSettleUntilMs = now + 120UL;
              } else if (gBacklashStage == BacklashStage::OVERSHOOT) {
                gBacklashStage = BacklashStage::SETTLE;
                gBacklashSettleUntilMs = now + 150UL;
              } else if (!timedOut && gTrimRetries < 1 && fabsf(gTargetSetting - measured) >= 0.045f) {
                gTrimRetries++;
                if (!dispatchStageMove(gTargetSetting)) {
                  gCurrentSetting = roundf(measured * 10.0f) / 10.0f;
                  gMoving = false;
                  gDirtyPos = true;
                  gLastMotionChangeMs = now;
                  if (!gHoldTorque) {
                    releaseMotorNow();
                  }
                }
              } else {
                gCurrentSetting = arrived ? gTargetSetting : (roundf(measured * 10.0f) / 10.0f);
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
            gBacklashSettleUntilMs = now + 150UL;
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
        recoverPositionFromHardware();
        if (gExtPosCb != nullptr) {
          gExtPosCb(gCurrentSetting);
        }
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

  if (gHardwareDetected && !gMoving && (gDirtyPos || !gSavedHasZeroCnt) &&
      (now >= 10000UL) && (now - gLastMotionChangeMs >= POS_AUTOSAVE_IDLE_MS)) {
    savePositionIfDirty();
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
  gTargetSetting = clamped;
  gDirtyPos = true;
  gLastMotionChangeMs = millis();
  if (gHardwareDetected && gMoving) {
    gPendingTarget = clamped;
    gHasPendingTarget = true;
    return;
  }
  startPlannedMove(clamped);
}

void setZeroHome(float currentCalibrationSetting) {
  const float clamped = constrain(currentCalibrationSetting, GrinderMechanics::MIN_SETTING, gMaxSetting);
  gCurrentSetting = clamped;
  gTargetSetting = clamped;
  gStageTarget = clamped;
  gBacklashStage = BacklashStage::NONE;
  gHasPendingTarget = false;
  gTrimRetries = 0;
  gMoving = false;
  gCalibrated = true;
  gDirtyPos = false;
  if (gHardwareDetected) {
    const uint8_t cmd[2] = {0xE0, 0x92};
    sendFrame(cmd, sizeof(cmd));
    uint8_t ack[3] = {0};
    readResponse(ack, sizeof(ack), 20);
    delay(10);
    refreshEncoderNow();
  }
  gZeroOffsetCounts = gLastTotalCounts - llround(static_cast<double>(clamped) * currentCountsPerDialUnit());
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
  if (gHardwareDetected && !gMoving && refreshEncoderNow()) {
    const double rawDial = static_cast<double>(gLastTotalCounts - gZeroOffsetCounts) / currentCountsPerDialUnit();
    gCurrentSetting = GrinderMath::clampFloat(
        GrinderMath::roundTenth(static_cast<float>(rawDial)),
        GrinderMechanics::MIN_SETTING,
        gMaxSetting);
  }
  BoardCrowPanel::beginFlashWrite();
  gCalPrefs.begin("cf64v-cal", false);
  gCalPrefs.putFloat("dial", gCurrentSetting);
  gCalPrefs.putUShort("enc_ang", gLastEncValue);
  gCalPrefs.putBool("enc_ok", gHardwareDetected);
  gCalPrefs.putLong64("zero_cnt", gZeroOffsetCounts);
  gCalPrefs.putLong64("last_cnt", gLastTotalCounts);
  gCalPrefs.putBool("zero_ok", gHardwareDetected);
  gCalPrefs.putBool("cal", gCalibrated);
  gCalPrefs.putBool("hold", gHoldTorque);
  gCalPrefs.end();
  BoardCrowPanel::endFlashWrite();
  gLastSavedDial = gCurrentSetting;
  gLastSavedEncValue = gLastEncValue;
  gSavedDial = gCurrentSetting;
  gSavedEncAng = gLastEncValue;
  gSavedZeroCnt = gZeroOffsetCounts;
  gSavedLastCnt = gLastTotalCounts;
  gDirtyPos = false;
  if (gHardwareDetected) {
    gSavedEncValid = true;
    gSavedHasZeroCnt = true;
  }
}

bool savePositionIfDirty() {
  if (!gHardwareDetected || gMoving) {
    return false;
  }
  if (!gDirtyPos && gSavedHasZeroCnt) {
    return false;
  }
  gDirtyPos = false;
  const bool dialChanged = fabsf(gCurrentSetting - gLastSavedDial) >= 0.05f;
  const bool encChanged = abs(static_cast<int32_t>(gLastEncValue) - static_cast<int32_t>(gLastSavedEncValue)) >= 30;
  const bool countsChanged = llabs(gLastTotalCounts - gSavedLastCnt) >= 30;
  const bool zeroChanged = (gZeroOffsetCounts != gSavedZeroCnt);
  if (dialChanged || encChanged || countsChanged || zeroChanged || !gSavedHasZeroCnt) {
    savePositionNow();
    return true;
  }
  return false;
}

float getLastSavedDial() {
  return gLastSavedDial;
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

float getRingTeeth() {
  return gRingTeeth;
}

float getPulleyTeeth() {
  return gPulleyTeeth;
}

float getDialUnitsPerRev() {
  return gDialUnitsPerRev;
}

bool isMotorDirInverted() {
  return gInvertMotorDir;
}

bool setMechanics(float ringTeeth, float pulleyTeeth, float dialUnitsPerRev, bool invertDir, bool persist) {
  if (gMoving || !isfinite(ringTeeth) || !isfinite(pulleyTeeth) || !isfinite(dialUnitsPerRev)) {
    return false;
  }
  gRingTeeth = GrinderMath::clampFloat(
      ringTeeth, GrinderMechanics::MIN_RING_TEETH, GrinderMechanics::MAX_RING_TEETH);
  gPulleyTeeth = GrinderMath::clampFloat(
      pulleyTeeth, GrinderMechanics::MIN_PULLEY_TEETH, GrinderMechanics::MAX_PULLEY_TEETH);
  gDialUnitsPerRev = GrinderMath::clampFloat(
      dialUnitsPerRev, GrinderMechanics::MIN_DIAL_UNITS_PER_REV, GrinderMechanics::MAX_DIAL_UNITS_PER_REV);
  gInvertMotorDir = invertDir;

  if (gHardwareDetected) {
    refreshEncoderNow();
  }
  gZeroOffsetCounts = gLastTotalCounts - llround(static_cast<double>(gCurrentSetting) * currentCountsPerDialUnit());

  if (persist) {
    BoardCrowPanel::beginFlashWrite();
    gCalPrefs.begin("cf64v-cal", false);
    gCalPrefs.putFloat("ring_t", gRingTeeth);
    gCalPrefs.putFloat("pulley_t", gPulleyTeeth);
    gCalPrefs.putFloat("u_rev", gDialUnitsPerRev);
    gCalPrefs.putBool("inv_dir", gInvertMotorDir);
    if (!gHardwareDetected) {
      gCalPrefs.putBool("zero_ok", false);
      gCalPrefs.putBool("enc_ok", false);
    }
    gCalPrefs.end();
    BoardCrowPanel::endFlashWrite();
    if (gHardwareDetected) {
      savePositionNow();
    } else {
      gSavedZeroCnt = gZeroOffsetCounts;
      gSavedHasZeroCnt = false;
      gSavedEncValid = false;
    }
  }
  return true;
}

} // namespace Servo42C
