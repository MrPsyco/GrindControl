#include "ui_cf64v.h"
#include "ui_internal.h"
#include "ui_icons.h"
#include "config.h"
#include "grinder_math.h"
#include "board_crowpanel21.h"
#include "font_mu.h"
#include "servo42c.h"
#include "profile_store.h"
#include "gaggimate_sync.h"
#include "wifi_ota_web.h"

#include <lvgl.h>
#include <Preferences.h>
#include <math.h>
#include <stdint.h>

namespace UiInternal {
lv_obj_t *gScrMain = nullptr;
lv_obj_t *gScrProfiles = nullptr;
lv_obj_t *gScrSetup = nullptr;
lv_obj_t *gScrGm = nullptr;
lv_obj_t *gScrCal = nullptr;
lv_obj_t *gScrInfo = nullptr;
lv_obj_t *gScrStandby = nullptr;
} // namespace UiInternal

using namespace UiInternal;

namespace {
lv_obj_t *gArcZones[5] = {nullptr, nullptr, nullptr, nullptr, nullptr};
lv_obj_t *gArcTarget = nullptr;
lv_obj_t *gArcActual = nullptr;
lv_obj_t *gLblGm = nullptr;
lv_obj_t *gBtnPrimary = nullptr;
lv_obj_t *gLblRowTop = nullptr;
lv_obj_t *gLblRowMain = nullptr;
lv_obj_t *gLblRowSub = nullptr;
lv_obj_t *gLblRowMethod = nullptr;
lv_obj_t *gBtnActiveProfile = nullptr;
lv_obj_t *gLblActiveProfile = nullptr;
lv_obj_t *gBtnQuickSave = nullptr;
lv_obj_t *gLblQuickSave = nullptr;

Preferences gUiPrefs;
UiCf64v::PrimaryDisplayMode gPrimaryMode = UiCf64v::PrimaryDisplayMode::DIAL;
UiCf64v::PrimaryDisplayMode gSavedPrimaryMode = UiCf64v::PrimaryDisplayMode::DIAL;
UiCf64v::UiLanguage gLanguage = UiCf64v::UiLanguage::EN;
bool gPendingModeSave = false;
unsigned long gLastModeChangeMs = 0;
constexpr unsigned long MODE_SAVE_DEBOUNCE_MS = 5000UL;
constexpr uint8_t ACTIVE_BACKLIGHT_PCT = 80;
constexpr uint8_t STANDBY_BACKLIGHT_PCT = 10;
constexpr unsigned long DISPLAY_STANDBY_TIMEOUT_MS = 300000UL; // 5 min
constexpr unsigned long GM_STANDBY_GRACE_MS = 60000UL;         // 60 s after GM standby
float gThreadPitchMm = GrinderMechanics::DEFAULT_THREAD_PITCH_MM;

bool gStandbyActive = false;
unsigned long gLastActivityMs = 0;
int gPrevGmMode = -1;
bool gGmEnteredStandbyPending = false;
unsigned long gGmStandbySinceMs = 0;

float gTargetDial = 14.0f;
bool gPendingMotorCommit = false;
unsigned long gLastDialEditMs = 0;
unsigned long gLastStepMs = 0;
int gLastStepDir = 0;
uint8_t gFastStepStreak = 0;
unsigned long gLastUiRefreshMs = 0;
uint32_t gLastProfileRev = 0;
unsigned long gQuickSaveFlashUntilMs = 0;

// Dirty-check caches
int32_t gLastActualDeci = -1;
uint32_t gLastActualArcColor = 0;
int8_t gLastActiveZone = -1;
String gLastGmText;
bool gLastGmConnected = false;
bool gGmLabelInit = false;
String gLastProfilePillText;
uint32_t gLastQuickSaveColor = 0;
String gLastRowTopText;
String gLastRowMainText;
String gLastRowSubText;
String gLastRowMethodText;

struct BrewZoneSpec {
  uint32_t dimColor;
  uint32_t activeColor;
};

constexpr BrewZoneSpec BREW_ZONES[5] = {
    {0x2D1010, 0xF62C2C}, // 0: Turkish (0..6) - Red
    {0x0C2233, 0x2CA4F6}, // 1: Espresso (6..30) - Cyan
    {0x09241B, 0x1FFBA3}, // 2: Filter / Moka (30..68) - Mint
    {0x2D2108, 0xFBBE23}, // 3: French Press (68..82) - Amber
    {0x1B222D, 0xCBD5E1}, // 4: Cold Brew (82..90) - Silver
};

constexpr uint16_t ZONE_ANGLES[5][2] = {
    {0, 17},    // 0..6
    {19, 89},   // 6..30
    {91, 203},  // 30..68
    {205, 245}, // 68..82
    {247, 270}, // 82..90
};

int getBrewZoneIndex(float dial) {
  if (dial < 6.0f) return 0;
  if (dial < 30.0f) return 1;
  if (dial < 68.0f) return 2;
  if (dial < 82.0f) return 3;
  return 4;
}

void updateActiveProfilePill() {
  if (gLblActiveProfile == nullptr) {
    return;
  }
  const BeanProfile *p = ProfileStore::getActive();
  char buf[64];
  bool modified = false;
  const bool de = (gLanguage == UiCf64v::UiLanguage::DE);
  if (p == nullptr) {
    snprintf(buf, sizeof(buf), "%s", de ? LV_SYMBOL_LIST "  Kein Profil" : LV_SYMBOL_LIST "  No profile");
  } else {
    modified = fabsf(gTargetDial - p->grind) >= 0.05f;
    snprintf(buf, sizeof(buf), LV_SYMBOL_LIST "  %s%s", p->name.c_str(), modified ? "*" : "");
  }
  if (gLastProfilePillText != buf) {
    gLastProfilePillText = buf;
    lv_label_set_text(gLblActiveProfile, buf);
  }
  if (gLblQuickSave != nullptr) {
    uint32_t saveCol = modified ? COL_ACCENT : 0x475569;
    if (gQuickSaveFlashUntilMs != 0 && static_cast<long>(millis() - gQuickSaveFlashUntilMs) < 0) {
      saveCol = COL_GREEN;
    }
    if (gLastQuickSaveColor != saveCol) {
      gLastQuickSaveColor = saveCol;
      lv_obj_set_style_text_color(gLblQuickSave, lv_color_hex(saveCol), 0);
    }
  }
}

void updateArcScaleGeometry() {
  const float maxS = Servo42C::getMaxSetting();
  const float b[6] = {0.0f, 6.0f, 30.0f, 68.0f, 82.0f, maxS};
  for (int i = 0; i < 5; ++i) {
    if (gArcZones[i] == nullptr) {
      continue;
    }
    const int a0 = static_cast<int>(lroundf((b[i] / maxS) * 270.0f));
    const int a1 = static_cast<int>(lroundf((b[i + 1] / maxS) * 270.0f));
    const uint16_t s = static_cast<uint16_t>(i == 0 ? 0 : (a0 + 1));
    uint16_t e = static_cast<uint16_t>(i == 4 ? 270 : (a1 - 1));
    if (e <= s) {
      e = s + 1;
    }
    lv_arc_set_bg_angles(gArcZones[i], s, e);
  }
  const int32_t maxDeci = static_cast<int32_t>(lroundf(maxS * 10.0f));
  if (gArcTarget != nullptr) {
    lv_arc_set_range(gArcTarget, 0, maxDeci);
  }
  if (gArcActual != nullptr) {
    lv_arc_set_range(gArcActual, 0, maxDeci);
  }
}

void updateDialLabels() {
  const int gapUm = static_cast<int>(lroundf(UiCf64v::getBurrGapUm(gTargetDial)));
  const int partUm = static_cast<int>(lroundf(UiCf64v::getParticleSizeUm(gTargetDial)));
  const char *method = UiCf64v::getPrimaryBrewMethod(gTargetDial);

  char topBuf[32];
  char mainBuf[32];
  char subBuf[32];
  const bool de = (gLanguage == UiCf64v::UiLanguage::DE);
  if (gPrimaryMode == UiCf64v::PrimaryDisplayMode::BURR_GAP) {
    snprintf(topBuf, sizeof(topBuf), de ? "Partikel ~%d \xC2\xB5m" : "Particle ~%d \xC2\xB5m", partUm);
    snprintf(mainBuf, sizeof(mainBuf), "%d \xC2\xB5m", gapUm);
    snprintf(subBuf, sizeof(subBuf), de ? "Skala %.1f" : "Scale %.1f", gTargetDial);
  } else if (gPrimaryMode == UiCf64v::PrimaryDisplayMode::PARTICLE) {
    snprintf(topBuf, sizeof(topBuf), de ? "Skala %.1f" : "Scale %.1f", gTargetDial);
    snprintf(mainBuf, sizeof(mainBuf), "~%d \xC2\xB5m", partUm);
    snprintf(subBuf, sizeof(subBuf), "Burr Gap %d \xC2\xB5m", gapUm);
  } else {
    snprintf(topBuf, sizeof(topBuf), "Burr Gap %d \xC2\xB5m", gapUm);
    snprintf(mainBuf, sizeof(mainBuf), "%.1f", gTargetDial);
    snprintf(subBuf, sizeof(subBuf), de ? "Partikel ~%d \xC2\xB5m" : "Particle ~%d \xC2\xB5m", partUm);
  }

  if (gLblRowTop != nullptr && gLastRowTopText != topBuf) {
    gLastRowTopText = topBuf;
    lv_label_set_text(gLblRowTop, topBuf);
  }
  if (gLblRowMain != nullptr && gLastRowMainText != mainBuf) {
    gLastRowMainText = mainBuf;
    lv_label_set_text(gLblRowMain, mainBuf);
  }
  if (gLblRowSub != nullptr && gLastRowSubText != subBuf) {
    gLastRowSubText = subBuf;
    lv_label_set_text(gLblRowSub, subBuf);
  }
  if (gLblRowMethod != nullptr && !WifiOtaWeb::isOtaUpdating() && gLastRowMethodText != method) {
    gLastRowMethodText = method;
    lv_label_set_text(gLblRowMethod, method);
  }

  if (gArcTarget != nullptr) {
    lv_arc_set_value(gArcTarget, static_cast<int32_t>(lroundf(gTargetDial * 10.0f)));
  }
  const int zone = getBrewZoneIndex(gTargetDial);
  if (zone != gLastActiveZone) {
    if (gLastActiveZone >= 0 && gLastActiveZone < 5 && gArcZones[gLastActiveZone] != nullptr) {
      lv_obj_set_style_arc_color(
          gArcZones[gLastActiveZone], lv_color_hex(BREW_ZONES[gLastActiveZone].dimColor), LV_PART_MAIN);
    }
    if (gArcZones[zone] != nullptr) {
      lv_obj_set_style_arc_color(gArcZones[zone], lv_color_hex(BREW_ZONES[zone].activeColor), LV_PART_MAIN);
    }
    gLastActiveZone = static_cast<int8_t>(zone);
    if (gLblRowMethod != nullptr) {
      lv_obj_set_style_text_color(gLblRowMethod, lv_color_hex(BREW_ZONES[zone].activeColor), 0);
    }
  }
  updateActiveProfilePill();
}

void buildMainScreen() {
  gScrMain = lv_obj_create(nullptr);
  lv_obj_set_style_bg_color(gScrMain, lv_color_hex(COL_BG), 0);
  lv_obj_remove_flag(gScrMain, LV_OBJ_FLAG_SCROLLABLE);

  for (int i = 0; i < 5; ++i) {
    lv_obj_t *za = lv_arc_create(gScrMain);
    lv_obj_set_size(za, 458, 458);
    lv_obj_center(za);
    lv_obj_remove_flag(za, LV_OBJ_FLAG_CLICKABLE);
    lv_arc_set_rotation(za, 135);
    lv_arc_set_bg_angles(za, ZONE_ANGLES[i][0], ZONE_ANGLES[i][1]);
    lv_arc_set_range(za, 0, 100);
    lv_arc_set_value(za, 0);
    lv_obj_set_style_arc_width(za, 4, LV_PART_MAIN);
    lv_obj_set_style_arc_rounded(za, false, LV_PART_MAIN);
    lv_obj_set_style_arc_color(za, lv_color_hex(BREW_ZONES[i].dimColor), LV_PART_MAIN);
    lv_obj_set_style_arc_opa(za, LV_OPA_COVER, LV_PART_MAIN);
    lv_obj_set_style_arc_opa(za, LV_OPA_TRANSP, LV_PART_INDICATOR);
    lv_obj_set_style_opa(za, LV_OPA_TRANSP, LV_PART_KNOB);
    gArcZones[i] = za;
  }

  gArcTarget = lv_arc_create(gScrMain);
  lv_obj_set_size(gArcTarget, 434, 434);
  lv_obj_center(gArcTarget);
  lv_arc_set_rotation(gArcTarget, 135);
  lv_arc_set_bg_angles(gArcTarget, 0, 270);
  lv_arc_set_range(gArcTarget, 0, 900);
  lv_arc_set_value(gArcTarget, 140);
  lv_obj_set_style_arc_width(gArcTarget, 14, LV_PART_MAIN);
  lv_obj_set_style_arc_rounded(gArcTarget, true, LV_PART_MAIN);
  lv_obj_set_style_arc_color(gArcTarget, lv_color_hex(COL_SURFACE), LV_PART_MAIN);
  lv_obj_set_style_arc_opa(gArcTarget, LV_OPA_COVER, LV_PART_MAIN);
  lv_obj_set_style_arc_width(gArcTarget, 14, LV_PART_INDICATOR);
  lv_obj_set_style_arc_rounded(gArcTarget, true, LV_PART_INDICATOR);
  lv_obj_set_style_arc_color(gArcTarget, lv_color_hex(COL_ACCENT), LV_PART_INDICATOR);
  lv_obj_set_style_arc_opa(gArcTarget, LV_OPA_COVER, LV_PART_INDICATOR);
  lv_obj_set_style_opa(gArcTarget, LV_OPA_COVER, LV_PART_KNOB);
  lv_obj_set_style_bg_opa(gArcTarget, LV_OPA_COVER, LV_PART_KNOB);
  lv_obj_set_style_bg_color(gArcTarget, lv_color_hex(COL_TEXT), LV_PART_KNOB);
  lv_obj_set_style_radius(gArcTarget, LV_RADIUS_CIRCLE, LV_PART_KNOB);
  lv_obj_set_style_pad_all(gArcTarget, 3, LV_PART_KNOB);
  lv_obj_set_style_border_width(gArcTarget, 0, LV_PART_KNOB);
  lv_obj_add_event_cb(
      gArcTarget,
      [](lv_event_t *e) {
        if (lv_event_get_code(e) == LV_EVENT_VALUE_CHANGED) {
          const int32_t v = lv_arc_get_value(lv_event_get_target_obj(e));
          gTargetDial = static_cast<float>(v) / 10.0f;
          gLastDialEditMs = millis();
          gPendingMotorCommit = true;
          updateDialLabels();
        }
      },
      LV_EVENT_VALUE_CHANGED, nullptr);

  gArcActual = lv_arc_create(gScrMain);
  lv_obj_set_size(gArcActual, 392, 392);
  lv_obj_center(gArcActual);
  lv_obj_remove_flag(gArcActual, LV_OBJ_FLAG_CLICKABLE);
  lv_arc_set_rotation(gArcActual, 135);
  lv_arc_set_bg_angles(gArcActual, 0, 270);
  lv_arc_set_range(gArcActual, 0, 900);
  lv_arc_set_value(gArcActual, 140);
  lv_obj_set_style_arc_width(gArcActual, 4, LV_PART_MAIN);
  lv_obj_set_style_arc_width(gArcActual, 4, LV_PART_INDICATOR);
  lv_obj_set_style_arc_color(gArcActual, lv_color_hex(0x0E1219), LV_PART_MAIN);
  lv_obj_set_style_arc_color(gArcActual, lv_color_hex(COL_GREEN), LV_PART_INDICATOR);
  lv_obj_set_style_opa(gArcActual, LV_OPA_TRANSP, LV_PART_KNOB);

  updateArcScaleGeometry();

  gLblGm = lv_label_create(gScrMain);
  lv_obj_set_width(gLblGm, 250);
  lv_label_set_long_mode(gLblGm, LV_LABEL_LONG_DOT);
  lv_obj_set_style_text_align(gLblGm, LV_TEXT_ALIGN_CENTER, 0);
  lv_label_set_text(gLblGm, "GaggiMate: Offline");
  lv_obj_set_style_text_color(gLblGm, lv_color_hex(COL_MUTED), 0);
  lv_obj_set_style_text_font(gLblGm, &lv_font_montserrat_14, 0);
  lv_obj_align(gLblGm, LV_ALIGN_TOP_MID, 0, 74);

  gBtnPrimary = lv_obj_create(gScrMain);
  lv_obj_remove_style_all(gBtnPrimary);
  lv_obj_set_size(gBtnPrimary, 304, 136);
  lv_obj_align(gBtnPrimary, LV_ALIGN_CENTER, 0, -8);
  lv_obj_set_style_pad_row(gBtnPrimary, 3, 0);
  lv_obj_add_flag(gBtnPrimary, LV_OBJ_FLAG_CLICKABLE);
  lv_obj_remove_flag(gBtnPrimary, LV_OBJ_FLAG_SCROLLABLE);
  lv_obj_set_flex_flow(gBtnPrimary, LV_FLEX_FLOW_COLUMN);
  lv_obj_set_flex_align(gBtnPrimary, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER);
  lv_obj_add_event_cb(
      gBtnPrimary,
      [](lv_event_t *e) {
        if (lv_event_get_code(e) == LV_EVENT_CLICKED) {
          UiCf64v::cyclePrimaryDisplayMode();
        }
      },
      LV_EVENT_CLICKED, nullptr);

  gLblRowTop = lv_label_create(gBtnPrimary);
  lv_obj_set_width(gLblRowTop, 296);
  lv_label_set_long_mode(gLblRowTop, LV_LABEL_LONG_DOT);
  lv_obj_set_style_text_align(gLblRowTop, LV_TEXT_ALIGN_CENTER, 0);
  lv_obj_set_style_text_color(gLblRowTop, lv_color_hex(COL_MUTED), 0);
  lv_obj_set_style_text_font(gLblRowTop, &gFontMont14Mu, 0);
  lv_label_set_text(gLblRowTop, "Burr Gap 88 \xC2\xB5m");

  gLblRowMain = lv_label_create(gBtnPrimary);
  lv_obj_set_width(gLblRowMain, 296);
  lv_label_set_long_mode(gLblRowMain, LV_LABEL_LONG_DOT);
  lv_obj_set_style_text_align(gLblRowMain, LV_TEXT_ALIGN_CENTER, 0);
  lv_obj_set_style_text_color(gLblRowMain, lv_color_hex(COL_TEXT), 0);
  lv_obj_set_style_text_font(gLblRowMain, &gFontMont48Mu, 0);
  lv_label_set_text(gLblRowMain, "14.0");

  gLblRowSub = lv_label_create(gBtnPrimary);
  lv_obj_set_width(gLblRowSub, 296);
  lv_label_set_long_mode(gLblRowSub, LV_LABEL_LONG_DOT);
  lv_obj_set_style_text_align(gLblRowSub, LV_TEXT_ALIGN_CENTER, 0);
  lv_obj_set_style_text_color(gLblRowSub, lv_color_hex(COL_MUTED), 0);
  lv_obj_set_style_text_font(gLblRowSub, &gFontMont14Mu, 0);
  lv_label_set_text(gLblRowSub, "Partikel ~249 \xC2\xB5m");

  gLblRowMethod = lv_label_create(gBtnPrimary);
  lv_obj_set_width(gLblRowMethod, 296);
  lv_label_set_long_mode(gLblRowMethod, LV_LABEL_LONG_DOT);
  lv_obj_set_style_text_align(gLblRowMethod, LV_TEXT_ALIGN_CENTER, 0);
  lv_obj_set_style_text_color(gLblRowMethod, lv_color_hex(COL_ACCENT), 0);
  lv_obj_set_style_text_font(gLblRowMethod, &lv_font_montserrat_16, 0);
  lv_label_set_text(gLblRowMethod, "Espresso");

  gBtnActiveProfile = lv_obj_create(gScrMain);
  lv_obj_remove_style_all(gBtnActiveProfile);
  lv_obj_set_size(gBtnActiveProfile, 216, 44);
  lv_obj_align(gBtnActiveProfile, LV_ALIGN_CENTER, -24, 106);
  lv_obj_add_flag(gBtnActiveProfile, LV_OBJ_FLAG_CLICKABLE);
  lv_obj_remove_flag(gBtnActiveProfile, LV_OBJ_FLAG_SCROLLABLE);

  gLblActiveProfile = lv_label_create(gBtnActiveProfile);
  lv_obj_set_width(gLblActiveProfile, 212);
  lv_label_set_long_mode(gLblActiveProfile, LV_LABEL_LONG_DOT);
  lv_obj_set_style_text_align(gLblActiveProfile, LV_TEXT_ALIGN_CENTER, 0);
  lv_obj_set_style_text_color(gLblActiveProfile, lv_color_hex(COL_TEXT), 0);
  lv_obj_set_style_text_font(gLblActiveProfile, &lv_font_montserrat_16, 0);
  lv_label_set_text(gLblActiveProfile, LV_SYMBOL_LIST "  Kein Profil");
  lv_obj_center(gLblActiveProfile);
  lv_obj_add_event_cb(
      gBtnActiveProfile,
      [](lv_event_t *e) {
        if (lv_event_get_code(e) == LV_EVENT_CLICKED) {
          UiCf64v::showProfilesScreen();
        }
      },
      LV_EVENT_CLICKED, nullptr);

  gBtnQuickSave = lv_obj_create(gScrMain);
  lv_obj_remove_style_all(gBtnQuickSave);
  lv_obj_set_size(gBtnQuickSave, 54, 44);
  lv_obj_align(gBtnQuickSave, LV_ALIGN_CENTER, 104, 106);
  lv_obj_add_flag(gBtnQuickSave, LV_OBJ_FLAG_CLICKABLE);
  lv_obj_remove_flag(gBtnQuickSave, LV_OBJ_FLAG_SCROLLABLE);

  gLblQuickSave = lv_label_create(gBtnQuickSave);
  lv_label_set_text(gLblQuickSave, LV_SYMBOL_SAVE);
  lv_obj_set_style_text_font(gLblQuickSave, &lv_font_montserrat_20, 0);
  lv_obj_set_style_text_color(gLblQuickSave, lv_color_hex(0x475569), 0);
  lv_obj_center(gLblQuickSave);
  lv_obj_add_event_cb(
      gBtnQuickSave,
      [](lv_event_t *e) {
        if (lv_event_get_code(e) == LV_EVENT_CLICKED) {
          if (ProfileStore::updateActiveGrind(gTargetDial)) {
            gQuickSaveFlashUntilMs = millis() + 1500UL;
            updateActiveProfilePill();
          }
        }
      },
      LV_EVENT_CLICKED, nullptr);

  makeBottomIconBtn(
      gScrMain, LV_SYMBOL_UP, [](lv_event_t *) { UiCf64v::showSetupScreen(true); });
}

void ensureActiveDisplay() {
  gLastActivityMs = millis();
  gGmEnteredStandbyPending = false;
  if (gStandbyActive) {
    gStandbyActive = false;
    BoardCrowPanel::setBacklight(ACTIVE_BACKLIGHT_PCT);
  }
}
} // namespace

namespace UiCf64v {

void begin() {
  fontMuInit();
  if (gUiPrefs.begin("cf64v-ui", true)) {
    const uint8_t savedMode = gUiPrefs.getUChar("pmode", 0);
    const uint8_t savedLang = gUiPrefs.getUChar("lang", 0);
    const float savedPitch = gUiPrefs.getFloat("pitch_mm", GrinderMechanics::DEFAULT_THREAD_PITCH_MM);
    gUiPrefs.end();
    if (savedMode <= 2) {
      gPrimaryMode = static_cast<PrimaryDisplayMode>(savedMode);
    }
    gLanguage = (savedLang == 1) ? UiLanguage::DE : UiLanguage::EN;
    gThreadPitchMm = constrain(savedPitch, GrinderMechanics::MIN_THREAD_PITCH_MM, GrinderMechanics::MAX_THREAD_PITCH_MM);
  }
  gSavedPrimaryMode = gPrimaryMode;
  gPendingModeSave = false;

  buildMainScreen();
  buildProfilesScreen();
  buildSetupScreen();
  buildGmScreen();
  buildCalScreen();
  buildInfoScreen();
  buildStandbyScreen();
  applyLanguageToScreens();

  gTargetDial = Servo42C::getCurrentSetting();
  gPendingMotorCommit = false;
  gLastProfileRev = ProfileStore::getRevision();
  updateDialLabels();
  if (gArcActual != nullptr) {
    lv_arc_set_value(gArcActual, static_cast<int32_t>(lroundf(gTargetDial * 10.0f)));
  }

  gLastActivityMs = millis();
  gStandbyActive = false;
  BoardCrowPanel::setBacklight(ACTIVE_BACKLIGHT_PCT);
  lv_screen_load(gScrMain);
}

void update() {
  const unsigned long now = millis();

  if (gPendingMotorCommit && (now - gLastDialEditMs >= 220)) {
    gPendingMotorCommit = false;
    Servo42C::moveToSetting(gTargetDial);
  }

  if (gPendingModeSave && (now - gLastModeChangeMs >= MODE_SAVE_DEBOUNCE_MS)) {
    gPendingModeSave = false;
    if (gPrimaryMode != gSavedPrimaryMode) {
      BoardCrowPanel::beginFlashWrite();
      gUiPrefs.begin("cf64v-ui", false);
      gUiPrefs.putUChar("pmode", static_cast<uint8_t>(gPrimaryMode));
      gUiPrefs.end();
      BoardCrowPanel::endFlashWrite();
      gSavedPrimaryMode = gPrimaryMode;
    }
  }

  const uint32_t rev = ProfileStore::getRevision();
  if (rev != gLastProfileRev) {
    gLastProfileRev = rev;
    updateActiveProfilePill();
    if (lv_screen_active() == gScrProfiles) {
      rebuildProfileList();
    }
  }

  if (gQuickSaveFlashUntilMs != 0 && static_cast<long>(now - gQuickSaveFlashUntilMs) >= 0) {
    gQuickSaveFlashUntilMs = 0;
    updateActiveProfilePill();
  }

  if (now - gLastUiRefreshMs < 80) {
    return;
  }
  gLastUiRefreshMs = now;

  const float actual = Servo42C::getCurrentSetting();
  const int32_t actualDeci = static_cast<int32_t>(lroundf(actual * 10.0f));
  if (gArcActual != nullptr &&
      (gLastActualDeci < 0 || abs(actualDeci - gLastActualDeci) >= 3 ||
       (!Servo42C::isMoving() && actualDeci != gLastActualDeci))) {
    gLastActualDeci = actualDeci;
    lv_arc_set_value(gArcActual, actualDeci);
  }

  const uint32_t arcColor = (WifiOtaWeb::isOtaUpdating() || Servo42C::isMoving()) ? COL_ACCENT : COL_GREEN;
  if (gArcActual != nullptr && gLastActualArcColor != arcColor) {
    gLastActualArcColor = arcColor;
    lv_obj_set_style_arc_color(gArcActual, lv_color_hex(arcColor), LV_PART_INDICATOR);
  }

  lv_obj_t *activeScr = lv_screen_active();
  const auto &gm = GaggiMateSync::getState();
  if (activeScr == gScrMain) {
    char buf[96];
    if (gLblRowMethod != nullptr) {
      if (WifiOtaWeb::isOtaUpdating()) {
        snprintf(buf, sizeof(buf), "OTA Update %u%%", WifiOtaWeb::getOtaProgress());
      } else {
        snprintf(buf, sizeof(buf), "%s", UiCf64v::getPrimaryBrewMethod(gTargetDial));
      }
      if (gLastRowMethodText != buf) {
        gLastRowMethodText = buf;
        lv_label_set_text(gLblRowMethod, buf);
      }
    }

    bool gmOnline = false;
    if (WifiOtaWeb::getStatus() == NetStatus::SETUP_AP) {
      snprintf(buf, sizeof(buf), "AP: %s", NetworkDefaults::SETUP_AP_SSID);
    } else if (gm.connected) {
      snprintf(buf, sizeof(buf), "%s | %.1f\xC2\xB0" "C",
               gm.activeProfileLabel.c_str(), gm.currentTemp);
      gmOnline = true;
    } else {
      snprintf(buf, sizeof(buf), "GaggiMate: Offline");
    }
    if (!gGmLabelInit || gLastGmText != buf) {
      gLastGmText = buf;
      lv_label_set_text(gLblGm, buf);
    }
    if (!gGmLabelInit || gLastGmConnected != gmOnline) {
      gLastGmConnected = gmOnline;
      lv_obj_set_style_text_color(gLblGm, lv_color_hex(gmOnline ? COL_ACCENT : COL_MUTED), 0);
    }
    gGmLabelInit = true;
  }

  if (activeScr == gScrSetup) {
    refreshSetupHubIcons();
  } else if (activeScr == gScrGm) {
    refreshGmScreen(now);
  } else if (activeScr == gScrCal) {
    refreshCalScreen(now);
  } else if (activeScr == gScrInfo) {
    refreshInfoScreen();
  }

  int16_t tx = 0;
  int16_t ty = 0;
  bool touched = false;
  BoardCrowPanel::getTouchState(tx, ty, touched);
  if (touched && !gStandbyActive) {
    gLastActivityMs = now;
    gGmEnteredStandbyPending = false;
    Servo42C::refreshHoldTimer();
  }

  if (gm.connected) {
    if (gPrevGmMode == 0 && gm.mode != 0) {
      wakeFromStandby();
    } else if (gPrevGmMode > 0 && gm.mode == 0) {
      gGmEnteredStandbyPending = true;
      gGmStandbySinceMs = now;
    }
    gPrevGmMode = gm.mode;
  } else {
    gPrevGmMode = -1;
    gGmEnteredStandbyPending = false;
  }

  if (!gStandbyActive && !WifiOtaWeb::isOtaUpdating()) {
    const bool idleTimeout =
        (!gm.connected || gm.mode == 0) && (now - gLastActivityMs >= DISPLAY_STANDBY_TIMEOUT_MS);
    const bool gmStandbyTimeout =
        gGmEnteredStandbyPending && (now - gGmStandbySinceMs >= GM_STANDBY_GRACE_MS) &&
        (now - gLastActivityMs >= GM_STANDBY_GRACE_MS);
    if (idleTimeout || gmStandbyTimeout) {
      enterStandby();
    }
  }
}

void setDialTarget(float grindSetting, bool commitMotor) {
  gTargetDial = constrain(grindSetting, GrinderMechanics::MIN_SETTING, Servo42C::getMaxSetting());
  gTargetDial = roundf(gTargetDial * 10.0f) / 10.0f;
  updateDialLabels();
  if (commitMotor) {
    gPendingMotorCommit = false;
    Servo42C::moveToSetting(gTargetDial);
  } else {
    gPendingMotorCommit = true;
    gLastDialEditMs = millis();
  }
}

float getDialTarget() {
  return gTargetDial;
}

void stepDial(int direction) {
  const int dir = (direction >= 0) ? 1 : -1;
  const unsigned long now = millis();
  const unsigned long dt = now - gLastStepMs;
  if (dir != gLastStepDir || dt > 130UL) {
    gFastStepStreak = 0;
  } else if (gFastStepStreak < 12) {
    gFastStepStreak++;
  }
  gLastStepMs = now;
  gLastStepDir = dir;

  float step = GrinderMechanics::FINE_STEP;
  if (gFastStepStreak >= 5 && dt <= 60UL) {
    step = GrinderMechanics::FAST_STEP;
  } else if (gFastStepStreak >= 2) {
    step = GrinderMechanics::COARSE_STEP;
  }
  setDialTarget(gTargetDial + static_cast<float>(dir) * step, false);
}

void showSetupScreen(bool show) {
  if (show) {
    ensureActiveDisplay();
    refreshSetupHubIcons();
    lv_screen_load(gScrSetup);
  } else {
    showMainScreen();
  }
}

void showGmScreen() {
  ensureActiveDisplay();
  refreshGmScreen(millis());
  lv_screen_load(gScrGm);
}

void showCalScreen() {
  ensureActiveDisplay();
  refreshCalScreen(millis());
  lv_screen_load(gScrCal);
}

void showInfoScreen() {
  ensureActiveDisplay();
  refreshInfoScreen();
  lv_screen_load(gScrInfo);
}

void navigateBack() {
  lv_obj_t *act = lv_screen_active();
  if (act == gScrGm || act == gScrCal || act == gScrInfo) {
    showSetupScreen(true);
  } else {
    showMainScreen();
  }
}

void enterStandby() {
  if (!gStandbyActive) {
    gStandbyActive = true;
    gGmEnteredStandbyPending = false;
    Servo42C::releaseMotorNow();
    BoardCrowPanel::setBacklight(STANDBY_BACKLIGHT_PCT);
    lv_screen_load(gScrStandby);
    Servo42C::savePositionIfDirty();
  }
}

void wakeFromStandby() {
  gLastActivityMs = millis();
  gGmEnteredStandbyPending = false;
  if (gStandbyActive) {
    gStandbyActive = false;
    BoardCrowPanel::setBacklight(ACTIVE_BACKLIGHT_PCT);
    showMainScreen();
    Servo42C::refreshHoldTimer();
  }
}

bool isStandbyActive() {
  return gStandbyActive;
}

void notifyUserActivity() {
  gLastActivityMs = millis();
  gGmEnteredStandbyPending = false;
  if (gStandbyActive) {
    wakeFromStandby();
  } else {
    Servo42C::refreshHoldTimer();
  }
}

void showProfilesScreen() {
  ensureActiveDisplay();
  rebuildProfileList();
  lv_screen_load(gScrProfiles);
}

void showMainScreen() {
  ensureActiveDisplay();
  updateActiveProfilePill();
  lv_screen_load(gScrMain);
}

bool isProfilesScreenActive() {
  return lv_screen_active() == gScrProfiles;
}

bool isSetupScreenActive() {
  lv_obj_t *act = lv_screen_active();
  return act == gScrSetup || act == gScrInfo || act == gScrGm || act == gScrCal;
}

void profilesScreenStep(int direction) {
  const int count = static_cast<int>(ProfileStore::getAll().size());
  if (count <= 0) {
    return;
  }
  gFocusedProfileIdx = (gFocusedProfileIdx + (direction >= 0 ? 1 : -1) + count) % count;
  applyProfileCardHighlights();
  if (gProfileListCont != nullptr &&
      lv_obj_get_child_count(gProfileListCont) > static_cast<uint32_t>(gFocusedProfileIdx)) {
    lv_obj_scroll_to_view(lv_obj_get_child(gProfileListCont, gFocusedProfileIdx), LV_ANIM_ON);
  }
}

void profilesScreenConfirm() {
  if (ProfileStore::selectByIndex(gFocusedProfileIdx)) {
    applyActiveProfile(true);
  }
  showMainScreen();
}

void applyActiveProfile(bool commitMotor) {
  const BeanProfile *p = ProfileStore::getActive();
  if (p == nullptr) {
    return;
  }
  setDialTarget(p->grind, commitMotor);
  gLastProfileRev = ProfileStore::getRevision();

  if (commitMotor && GaggiMateSync::isSyncToGmEnabled() && p->gmProfileId.length() > 0) {
    GaggiMateSync::selectProfile(p->gmProfileId);
  }
}

void calibrateZero() {
  Servo42C::setZeroHome(0.0f);
  gTargetDial = 0.0f;
  gPendingMotorCommit = false;
  gLastActualDeci = 0;
  updateDialLabels();
  if (gArcActual != nullptr) {
    lv_arc_set_value(gArcActual, 0);
  }
  const bool de = (gLanguage == UiCf64v::UiLanguage::DE);
  setCalNotice(de ? LV_SYMBOL_OK " 0.0 gespeichert" : LV_SYMBOL_OK " 0.0 saved", COL_GREEN, 3000UL);
  Serial.println("[CAL] Zero point 0.0 saved to NVS");
}

void onExternalManualPosition(float dialSetting) {
  notifyUserActivity();
  gTargetDial = constrain(roundf(dialSetting * 10.0f) / 10.0f,
                          GrinderMechanics::MIN_SETTING,
                          Servo42C::getMaxSetting());
  gPendingMotorCommit = false;
  updateDialLabels();
}

UiLanguage getLanguage() {
  return gLanguage;
}

const char *getLanguageCode() {
  return (gLanguage == UiLanguage::DE) ? "de" : "en";
}

void setLanguage(UiLanguage lang, bool persist) {
  if (lang != UiLanguage::EN && lang != UiLanguage::DE) {
    lang = UiLanguage::EN;
  }
  if (lang == gLanguage) {
    return;
  }
  gLanguage = lang;
  if (persist) {
    BoardCrowPanel::beginFlashWrite();
    gUiPrefs.begin("cf64v-ui", false);
    gUiPrefs.putUChar("lang", static_cast<uint8_t>(gLanguage));
    gUiPrefs.end();
    BoardCrowPanel::endFlashWrite();
  }
  gLastRowTopText = "";
  gLastRowMainText = "";
  gLastRowSubText = "";
  gLastProfilePillText = "";
  applyLanguageToScreens();
  updateDialLabels();
  rebuildProfileList();
  refreshSetupHubIcons();
  refreshGmScreen(millis());
  refreshCalScreen(millis());
}

PrimaryDisplayMode getPrimaryDisplayMode() {
  return gPrimaryMode;
}

void setPrimaryDisplayMode(PrimaryDisplayMode mode, bool persist) {
  if (static_cast<uint8_t>(mode) > 2) {
    mode = PrimaryDisplayMode::DIAL;
  }
  if (mode == gPrimaryMode) {
    return;
  }
  gPrimaryMode = mode;
  if (persist) {
    gPendingModeSave = (gPrimaryMode != gSavedPrimaryMode);
    gLastModeChangeMs = millis();
  }
  updateDialLabels();
}

void cyclePrimaryDisplayMode() {
  const uint8_t next = (static_cast<uint8_t>(gPrimaryMode) + 1) % 3;
  setPrimaryDisplayMode(static_cast<PrimaryDisplayMode>(next), true);
}

float getThreadPitchMm() {
  return gThreadPitchMm;
}

void setThreadPitchMm(float pitchMm, bool persist) {
  const float clamped = roundf(constrain(pitchMm, GrinderMechanics::MIN_THREAD_PITCH_MM, GrinderMechanics::MAX_THREAD_PITCH_MM) * 100.0f) / 100.0f;
  if (fabsf(clamped - gThreadPitchMm) < 0.005f) {
    return;
  }
  gThreadPitchMm = clamped;
  if (persist) {
    BoardCrowPanel::beginFlashWrite();
    gUiPrefs.begin("cf64v-ui", false);
    gUiPrefs.putFloat("pitch_mm", gThreadPitchMm);
    gUiPrefs.end();
    BoardCrowPanel::endFlashWrite();
  }
  updateDialLabels();
}

void applyScaleLimit() {
  updateArcScaleGeometry();
  gTargetDial = constrain(gTargetDial, GrinderMechanics::MIN_SETTING, Servo42C::getMaxSetting());
  const int32_t actualDeci = static_cast<int32_t>(lroundf(Servo42C::getCurrentSetting() * 10.0f));
  gLastActualDeci = -1;
  if (gArcActual != nullptr) {
    lv_arc_set_value(gArcActual, actualDeci);
  }
  updateDialLabels();
}

float getBurrGapUm(float dialSetting) {
  const float clamped = constrain(dialSetting, GrinderMechanics::MIN_SETTING, Servo42C::getMaxSetting());
  return GrinderMath::burrGapUm(clamped, gThreadPitchMm, Servo42C::getDialUnitsPerRev());
}

float getParticleSizeUm(float dialSetting) {
  const float clamped = constrain(dialSetting, GrinderMechanics::MIN_SETTING, Servo42C::getMaxSetting());
  return GrinderMechanics::PARTICLE_MIN_UM +
         (clamped / GrinderMechanics::PARTICLE_REF_DIAL) *
             (GrinderMechanics::PARTICLE_MAX_UM - GrinderMechanics::PARTICLE_MIN_UM);
}

const char *getPrimaryBrewMethod(float dialSetting) {
  if (dialSetting < 6.0f) {
    return "Turkish";
  }
  if (dialSetting < 30.0f) {
    return "Espresso";
  }
  if (dialSetting < 68.0f) {
    return "Filter / Moka";
  }
  if (dialSetting < 82.0f) {
    return "French Press";
  }
  return "Cold Brew";
}

} // namespace UiCf64v
