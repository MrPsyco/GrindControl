#pragma once

#include <math.h>
#include <stdint.h>
#include <stdlib.h>

namespace GrinderMath {

struct MechanicsParams {
  float ringTeeth;
  float pulleyTeeth;
  float dialUnitsPerRev;
  bool invertMotorDir;
  int32_t microstepsPerRev;
};

struct RecoveryInput {
  float savedDial;
  uint16_t savedEncAng;
  int64_t savedZeroCnt;
  int64_t savedLastCnt;
  bool savedEncValid;
  bool savedHasZeroCnt;
  uint16_t currentEncAng;
  int64_t currentTotalCounts;
  double countsPerDialUnit;
  float minSetting;
  float maxSetting;
};

struct RecoveryOutput {
  float dial;
  int64_t zeroOffsetCounts;
  bool usedMultiTurn;
  bool needsPersist;
};

struct BacklashPlan {
  bool needOvershoot;
  float overshootTarget;
};

inline float clampFloat(float v, float lo, float hi) {
  if (!isfinite(v)) {
    return lo;
  }
  if (v < lo) {
    return lo;
  }
  if (v > hi) {
    return hi;
  }
  return v;
}

inline float roundTenth(float v) {
  if (!isfinite(v)) {
    return 0.0f;
  }
  return roundf(v * 10.0f) / 10.0f;
}

inline double countsPerDialUnit(const MechanicsParams &p) {
  if (!isfinite(p.ringTeeth) || !isfinite(p.pulleyTeeth) || !isfinite(p.dialUnitsPerRev) ||
      p.ringTeeth <= 0.0f || p.pulleyTeeth <= 0.0f || p.dialUnitsPerRev <= 0.0f) {
    return 0.0;
  }
  const double sign = p.invertMotorDir ? -1.0 : 1.0;
  const double ratio = static_cast<double>(p.ringTeeth) / static_cast<double>(p.pulleyTeeth);
  return sign * (65536.0 * ratio) / static_cast<double>(p.dialUnitsPerRev);
}

inline float burrGapUm(float dialSetting, float threadPitchMm, float dialUnitsPerRev) {
  if (!isfinite(dialSetting) || !isfinite(threadPitchMm) || !isfinite(dialUnitsPerRev) ||
      threadPitchMm <= 0.0f || dialUnitsPerRev <= 0.0f) {
    return 0.0f;
  }
  const float pos = (dialSetting < 0.0f) ? 0.0f : dialSetting;
  return (pos / dialUnitsPerRev) * threadPitchMm * 1000.0f;
}

inline float countsToDial(int64_t totalCounts,
                          int64_t zeroOffsetCounts,
                          double countsPerUnit,
                          float minDial,
                          float maxDial) {
  if (!isfinite(countsPerUnit) || fabs(countsPerUnit) < 1e-6) {
    return clampFloat(minDial, minDial, maxDial);
  }
  const double rawDial = static_cast<double>(totalCounts - zeroOffsetCounts) / countsPerUnit;
  return clampFloat(static_cast<float>(rawDial), minDial, maxDial);
}

inline int64_t dialToTargetCounts(int64_t zeroOffsetCounts, float dialSetting, double countsPerUnit) {
  if (!isfinite(dialSetting) || !isfinite(countsPerUnit)) {
    return zeroOffsetCounts;
  }
  return zeroOffsetCounts + llround(static_cast<double>(dialSetting) * countsPerUnit);
}

inline int32_t deltaCountsToPulses(int64_t deltaCounts, int32_t microstepsPerRev) {
  if (microstepsPerRev <= 0) {
    return 0;
  }
  return static_cast<int32_t>(
      llround(static_cast<double>(deltaCounts) * (static_cast<double>(microstepsPerRev) / 65536.0)));
}

inline RecoveryOutput recoverPosition(const RecoveryInput &in) {
  RecoveryOutput out{};
  const int64_t cntDiff = (in.currentTotalCounts >= in.savedLastCnt)
                              ? (in.currentTotalCounts - in.savedLastCnt)
                              : (in.savedLastCnt - in.currentTotalCounts);
  const bool servoHasCarry = (in.currentTotalCounts < 0 || in.currentTotalCounts >= 65536LL);
  const bool savedHadCarry = (in.savedLastCnt < 0 || in.savedLastCnt >= 65536LL);
  const bool carryResetSuspected = savedHadCarry && !servoHasCarry;
  const bool singleTurnJumpSuspected = !savedHadCarry && !servoHasCarry && (cntDiff >= 16384LL);
  const bool canUseMultiTurn =
      in.savedHasZeroCnt && !carryResetSuspected && !singleTurnJumpSuspected &&
      (cntDiff < 500000LL) && isfinite(in.countsPerDialUnit) && fabs(in.countsPerDialUnit) >= 1e-6;

  if (canUseMultiTurn) {
    out.zeroOffsetCounts = in.savedZeroCnt;
    const double rawDial =
        static_cast<double>(in.currentTotalCounts - out.zeroOffsetCounts) / in.countsPerDialUnit;
    out.dial = clampFloat(roundTenth(static_cast<float>(rawDial)), in.minSetting, in.maxSetting);
    out.usedMultiTurn = true;
    out.needsPersist = false;
    return out;
  }

  float recovered = clampFloat(in.savedDial, in.minSetting, in.maxSetting);
  if (in.savedEncValid && isfinite(in.countsPerDialUnit) && fabs(in.countsPerDialUnit) >= 1e-6) {
    int32_t diff = static_cast<int32_t>(in.currentEncAng) - static_cast<int32_t>(in.savedEncAng);
    if (diff > 32767) diff -= 65536;
    if (diff < -32768) diff += 65536;
    if (abs(diff) < 16384) {
      const float deltaUnits = static_cast<float>(static_cast<double>(diff) / in.countsPerDialUnit);
      recovered = clampFloat(roundTenth(recovered + deltaUnits), in.minSetting, in.maxSetting);
    }
  }
  out.dial = recovered;
  out.zeroOffsetCounts =
      in.currentTotalCounts - llround(static_cast<double>(out.dial) * in.countsPerDialUnit);
  out.usedMultiTurn = false;
  out.needsPersist = true;
  return out;
}

inline BacklashPlan planBacklashMove(float currentMeasured,
                                     float clampedTarget,
                                     float backlashUnits,
                                     float maxSetting) {
  BacklashPlan plan{false, clampedTarget};
  if (!isfinite(currentMeasured) || !isfinite(clampedTarget) || !isfinite(backlashUnits) ||
      !isfinite(maxSetting) || backlashUnits < 0.05f) {
    return plan;
  }
  const float rawOvershoot = roundTenth(clampedTarget + backlashUnits);
  const float overshootTarget = (rawOvershoot < maxSetting) ? rawOvershoot : maxSetting;
  if ((clampedTarget > currentMeasured + 0.04f) && (overshootTarget > clampedTarget + 0.05f)) {
    plan.needOvershoot = true;
    plan.overshootTarget = overshootTarget;
  }
  return plan;
}

} // namespace GrinderMath
