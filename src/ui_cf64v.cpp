#include "ui_cf64v.h"
#include "ui_icons.h"
#include "config.h"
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

namespace {
constexpr uint32_t COL_BG = 0x000000;
constexpr uint32_t COL_SURFACE = 0x161B24;
constexpr uint32_t COL_FOCUS = 0x10273A;
constexpr uint32_t COL_BORDER = 0x2B3340;
constexpr uint32_t COL_ACCENT = 0x2CA4F6;
constexpr uint32_t COL_GREEN = 0x1FFBA3;
constexpr uint32_t COL_AMBER = 0xFBBE23;
constexpr uint32_t COL_RED = 0xF62C2C;
constexpr uint32_t COL_TEXT = 0xFAFAFA;
constexpr uint32_t COL_MUTED = 0xA8B0BC;

lv_obj_t *gScrMain = nullptr;
lv_obj_t *gScrProfiles = nullptr;
lv_obj_t *gScrSetup = nullptr;
lv_obj_t *gScrGm = nullptr;
lv_obj_t *gScrCal = nullptr;
lv_obj_t *gScrInfo = nullptr;
lv_obj_t *gScrStandby = nullptr;

// Main screen widgets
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

// Profiles list screen
lv_obj_t *gProfileListCont = nullptr;
int gFocusedProfileIdx = 0;

// Setup Hub widgets (2x2 clean layout)
lv_obj_t *gImgSetupGm = nullptr;
lv_obj_t *gImgSetupHold = nullptr;
lv_obj_t *gLblSetupHold = nullptr;
lv_obj_t *gImgSetupWebUi = nullptr;

// GaggiMate submenu widgets
lv_obj_t *gImgGmHeader = nullptr;
lv_obj_t *gLblGmStatus = nullptr;
lv_obj_t *gBtnGmSync = nullptr;
lv_obj_t *gImgGmSync = nullptr;
lv_obj_t *gLblGmSyncCap = nullptr;
lv_obj_t *gLblGmNotice = nullptr;

// Calibration submenu widgets
lv_obj_t *gLblCalLive = nullptr;
lv_obj_t *gBtnCalHold = nullptr;
lv_obj_t *gImgCalHold = nullptr;
lv_obj_t *gLblCalHoldCap = nullptr;
lv_obj_t *gLblCalNotice = nullptr;

// Info / QR screen widgets
lv_obj_t *gLblInfoVer = nullptr;
lv_obj_t *gLblInfoIp = nullptr;
lv_obj_t *gQrWebUi = nullptr;

Preferences gUiPrefs;
UiCf64v::PrimaryDisplayMode gPrimaryMode = UiCf64v::PrimaryDisplayMode::DIAL;
UiCf64v::PrimaryDisplayMode gSavedPrimaryMode = UiCf64v::PrimaryDisplayMode::DIAL;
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

String gGmNotice;
uint32_t gGmNoticeColor = COL_ACCENT;
unsigned long gGmNoticeUntilMs = 0;

String gCalNotice;
uint32_t gCalNoticeColor = COL_GREEN;
unsigned long gCalNoticeUntilMs = 0;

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

bool gLastSetupGmConnected = false;
bool gLastSetupHoldLocked = false;
bool gLastSetupApMode = false;
bool gSetupCacheInit = false;

int8_t gLastGmHeaderConnected = -1;
String gLastGmStatusText;
int8_t gLastGmSyncState = -1;
String gLastGmNoticeText;
uint32_t gLastGmNoticeColor = 0;

String gLastCalLiveText;
int8_t gLastCalHoldState = -1;
String gLastCalNoticeText;
uint32_t gLastCalNoticeColor = 0;

String gLastInfoVerText;
String gLastInfoIpText;
String gLastQrUrl;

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

lv_obj_t *makeAlphaIcon(lv_obj_t *parent, const lv_image_dsc_t *src, uint32_t colorHex) {
  lv_obj_t *img = lv_image_create(parent);
  lv_image_set_src(img, src);
  lv_obj_set_style_image_recolor(img, lv_color_hex(colorHex), 0);
  lv_obj_set_style_image_recolor_opa(img, LV_OPA_COVER, 0);
  lv_obj_set_style_image_opa(img, LV_OPA_COVER, 0);
  lv_obj_remove_flag(img, LV_OBJ_FLAG_CLICKABLE);
  return img;
}

void setIconColor(lv_obj_t *img, uint32_t colorHex) {
  if (img != nullptr) {
    lv_obj_set_style_image_recolor(img, lv_color_hex(colorHex), 0);
  }
}

lv_obj_t *makeBottomIconBtn(lv_obj_t *parent, const char *symbol, lv_event_cb_t cb) {
  lv_obj_t *btn = lv_obj_create(parent);
  lv_obj_remove_style_all(btn);
  lv_obj_set_size(btn, 180, 68);
  lv_obj_align(btn, LV_ALIGN_CENTER, 0, 184);
  lv_obj_add_flag(btn, LV_OBJ_FLAG_CLICKABLE);
  lv_obj_remove_flag(btn, LV_OBJ_FLAG_SCROLLABLE);
  lv_obj_t *lbl = lv_label_create(btn);
  lv_label_set_text(lbl, symbol);
  lv_obj_set_style_text_font(lbl, &lv_font_montserrat_20, 0);
  lv_obj_set_style_text_color(lbl, lv_color_hex(COL_TEXT), 0);
  lv_obj_center(lbl);
  lv_obj_add_event_cb(btn, cb, LV_EVENT_CLICKED, nullptr);
  return btn;
}

lv_obj_t *makeCircleIconBtn(lv_obj_t *parent, int32_t offsetX, int32_t offsetY) {
  lv_obj_t *btn = lv_obj_create(parent);
  lv_obj_remove_style_all(btn);
  lv_obj_set_size(btn, 96, 96);
  lv_obj_align(btn, LV_ALIGN_CENTER, offsetX, offsetY);
  lv_obj_add_flag(btn, LV_OBJ_FLAG_CLICKABLE);
  lv_obj_remove_flag(btn, LV_OBJ_FLAG_SCROLLABLE);
  lv_obj_set_style_radius(btn, LV_RADIUS_CIRCLE, 0);
  lv_obj_set_style_bg_color(btn, lv_color_hex(COL_SURFACE), 0);
  lv_obj_set_style_bg_opa(btn, LV_OPA_COVER, 0);
  lv_obj_set_style_border_color(btn, lv_color_hex(COL_BORDER), 0);
  lv_obj_set_style_border_width(btn, 1, 0);
  lv_obj_set_style_border_opa(btn, LV_OPA_COVER, 0);
  return btn;
}

lv_obj_t *makeSetupTile(lv_obj_t *parent, int32_t offsetX, int32_t offsetY, const char *caption) {
  lv_obj_t *btn = lv_obj_create(parent);
  lv_obj_remove_style_all(btn);
  lv_obj_set_size(btn, 118, 108);
  lv_obj_align(btn, LV_ALIGN_CENTER, offsetX, offsetY);
  lv_obj_add_flag(btn, LV_OBJ_FLAG_CLICKABLE);
  lv_obj_remove_flag(btn, LV_OBJ_FLAG_SCROLLABLE);

  lv_obj_t *lbl = lv_label_create(btn);
  lv_label_set_text(lbl, caption);
  lv_obj_set_style_text_font(lbl, &lv_font_montserrat_14, 0);
  lv_obj_set_style_text_color(lbl, lv_color_hex(COL_MUTED), 0);
  lv_obj_align(lbl, LV_ALIGN_BOTTOM_MID, 0, -4);
  return btn;
}

void updateActiveProfilePill() {
  if (gLblActiveProfile == nullptr) {
    return;
  }
  const BeanProfile *p = ProfileStore::getActive();
  char buf[64];
  bool modified = false;
  if (p == nullptr) {
    snprintf(buf, sizeof(buf), LV_SYMBOL_LIST "  Kein Profil");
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
  if (gPrimaryMode == UiCf64v::PrimaryDisplayMode::BURR_GAP) {
    snprintf(topBuf, sizeof(topBuf), "Partikel ~%d \xC2\xB5m", partUm);
    snprintf(mainBuf, sizeof(mainBuf), "%d \xC2\xB5m", gapUm);
    snprintf(subBuf, sizeof(subBuf), "Skala %.1f", gTargetDial);
  } else if (gPrimaryMode == UiCf64v::PrimaryDisplayMode::PARTICLE) {
    snprintf(topBuf, sizeof(topBuf), "Skala %.1f", gTargetDial);
    snprintf(mainBuf, sizeof(mainBuf), "~%d \xC2\xB5m", partUm);
    snprintf(subBuf, sizeof(subBuf), "Burr Gap %d \xC2\xB5m", gapUm);
  } else {
    snprintf(topBuf, sizeof(topBuf), "Burr Gap %d \xC2\xB5m", gapUm);
    snprintf(mainBuf, sizeof(mainBuf), "%.1f", gTargetDial);
    snprintf(subBuf, sizeof(subBuf), "Partikel ~%d \xC2\xB5m", partUm);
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

  lv_arc_set_value(gArcTarget, static_cast<int32_t>(lroundf(gTargetDial * 10.0f)));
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

void setGmNotice(const char *msg, uint32_t colorHex = COL_ACCENT, unsigned long durationMs = 3000UL) {
  gGmNotice = msg;
  gGmNoticeColor = colorHex;
  gGmNoticeUntilMs = millis() + durationMs;
}

void setCalNotice(const char *msg, uint32_t colorHex = COL_GREEN, unsigned long durationMs = 3000UL) {
  gCalNotice = msg;
  gCalNoticeColor = colorHex;
  gCalNoticeUntilMs = millis() + durationMs;
}

void refreshSetupHubIcons() {
  const bool gmOnline = GaggiMateSync::getState().connected;
  const bool holdLocked = Servo42C::isHoldTorqueEnabled();
  const bool apMode = (WifiOtaWeb::getStatus() == NetStatus::SETUP_AP);

  if (!gSetupCacheInit || gmOnline != gLastSetupGmConnected) {
    gLastSetupGmConnected = gmOnline;
    setIconColor(gImgSetupGm, gmOnline ? COL_ACCENT : COL_TEXT);
  }
  if (!gSetupCacheInit || holdLocked != gLastSetupHoldLocked) {
    gLastSetupHoldLocked = holdLocked;
    if (gImgSetupHold != nullptr) {
      lv_image_set_src(gImgSetupHold, holdLocked ? &gIconLockClosed64 : &gIconLockOpen64);
      setIconColor(gImgSetupHold, holdLocked ? COL_GREEN : COL_MUTED);
    }
    if (gLblSetupHold != nullptr) {
      lv_label_set_text(gLblSetupHold, holdLocked ? "Hold AN" : "Freilauf");
      lv_obj_set_style_text_color(gLblSetupHold, lv_color_hex(holdLocked ? COL_GREEN : COL_MUTED), 0);
    }
  }
  if (!gSetupCacheInit || apMode != gLastSetupApMode) {
    gLastSetupApMode = apMode;
    setIconColor(gImgSetupWebUi, apMode ? COL_AMBER : COL_TEXT);
  }
  gSetupCacheInit = true;
}

void refreshGmScreen(unsigned long now) {
  const auto &gm = GaggiMateSync::getState();
  const String host = WifiOtaWeb::getGaggiMateHost();
  const bool gmOnline = gm.connected;

  const int8_t gmConnVal = gmOnline ? 1 : 0;
  if (gImgGmHeader != nullptr && gLastGmHeaderConnected != gmConnVal) {
    gLastGmHeaderConnected = gmConnVal;
    setIconColor(gImgGmHeader, gmOnline ? COL_ACCENT : COL_MUTED);
  }

  char statusBuf[96];
  if (gmOnline) {
    snprintf(statusBuf, sizeof(statusBuf), "%s | %s",
             host.length() > 0 ? host.c_str() : "GM", gm.activeProfileLabel.c_str());
  } else {
    snprintf(statusBuf, sizeof(statusBuf), "Offline | %s",
             host.length() > 0 ? host.c_str() : "Kein Host");
  }
  if (gLblGmStatus != nullptr && gLastGmStatusText != statusBuf) {
    gLastGmStatusText = statusBuf;
    lv_label_set_text(gLblGmStatus, statusBuf);
    lv_obj_set_style_text_color(gLblGmStatus, lv_color_hex(gmOnline ? COL_ACCENT : COL_MUTED), 0);
  }

  const int8_t syncOn = GaggiMateSync::isSyncToGmEnabled() ? 1 : 0;
  if (syncOn != gLastGmSyncState) {
    gLastGmSyncState = syncOn;
    if (gBtnGmSync != nullptr) {
      lv_obj_set_style_bg_color(gBtnGmSync, lv_color_hex(syncOn ? 0x0B2B22 : COL_SURFACE), 0);
      lv_obj_set_style_border_color(gBtnGmSync, lv_color_hex(syncOn ? COL_GREEN : COL_BORDER), 0);
      lv_obj_set_style_border_width(gBtnGmSync, syncOn ? 2 : 1, 0);
    }
    setIconColor(gImgGmSync, syncOn ? COL_GREEN : COL_MUTED);
    if (gLblGmSyncCap != nullptr) {
      lv_label_set_text(gLblGmSyncCap, syncOn ? "Sync AN" : "Sync AUS");
      lv_obj_set_style_text_color(gLblGmSyncCap, lv_color_hex(syncOn ? COL_GREEN : COL_MUTED), 0);
    }
  }

  char noticeBuf[64];
  uint32_t noticeCol = COL_MUTED;
  if (gGmNotice.length() > 0 && static_cast<long>(now - gGmNoticeUntilMs) < 0) {
    snprintf(noticeBuf, sizeof(noticeBuf), "%s", gGmNotice.c_str());
    noticeCol = gGmNoticeColor;
  } else {
    noticeBuf[0] = '\0';
  }
  if (gLblGmNotice != nullptr && gLastGmNoticeText != noticeBuf) {
    gLastGmNoticeText = noticeBuf;
    lv_label_set_text(gLblGmNotice, noticeBuf);
  }
  if (gLblGmNotice != nullptr && gLastGmNoticeColor != noticeCol) {
    gLastGmNoticeColor = noticeCol;
    lv_obj_set_style_text_color(gLblGmNotice, lv_color_hex(noticeCol), 0);
  }
}

void refreshCalScreen(unsigned long now) {
  char liveBuf[48];
  snprintf(liveBuf, sizeof(liveBuf), "%.1f  |  Enc %lld",
           Servo42C::getCurrentSetting(), static_cast<long long>(Servo42C::getRawEncoderCounts()));
  if (gLblCalLive != nullptr && gLastCalLiveText != liveBuf) {
    gLastCalLiveText = liveBuf;
    lv_label_set_text(gLblCalLive, liveBuf);
  }

  const int8_t holdOn = Servo42C::isHoldTorqueEnabled() ? 1 : 0;
  if (holdOn != gLastCalHoldState) {
    gLastCalHoldState = holdOn;
    if (gBtnCalHold != nullptr) {
      lv_obj_set_style_bg_color(gBtnCalHold, lv_color_hex(holdOn ? 0x0B2B22 : COL_SURFACE), 0);
      lv_obj_set_style_border_color(gBtnCalHold, lv_color_hex(holdOn ? COL_GREEN : COL_BORDER), 0);
      lv_obj_set_style_border_width(gBtnCalHold, holdOn ? 2 : 1, 0);
    }
    if (gImgCalHold != nullptr) {
      lv_image_set_src(gImgCalHold, holdOn ? &gIconLockClosed48 : &gIconLockOpen48);
      setIconColor(gImgCalHold, holdOn ? COL_GREEN : COL_MUTED);
    }
    if (gLblCalHoldCap != nullptr) {
      lv_label_set_text(gLblCalHoldCap, holdOn ? "Hold AN" : "Freilauf");
      lv_obj_set_style_text_color(gLblCalHoldCap, lv_color_hex(holdOn ? COL_GREEN : COL_MUTED), 0);
    }
  }

  char noticeBuf[64];
  uint32_t noticeCol = COL_GREEN;
  if (gCalNotice.length() > 0 && static_cast<long>(now - gCalNoticeUntilMs) < 0) {
    snprintf(noticeBuf, sizeof(noticeBuf), "%s", gCalNotice.c_str());
    noticeCol = gCalNoticeColor;
  } else {
    noticeBuf[0] = '\0';
  }
  if (gLblCalNotice != nullptr && gLastCalNoticeText != noticeBuf) {
    gLastCalNoticeText = noticeBuf;
    lv_label_set_text(gLblCalNotice, noticeBuf);
  }
  if (gLblCalNotice != nullptr && gLastCalNoticeColor != noticeCol) {
    gLastCalNoticeColor = noticeCol;
    lv_obj_set_style_text_color(gLblCalNotice, lv_color_hex(noticeCol), 0);
  }
}

void refreshInfoScreen() {
  char verBuf[32];
  snprintf(verBuf, sizeof(verBuf), "%s | %s", FirmwareInfo::VERSION, Servo42C::isHardwareDetected() ? "SERVO" : "SIM");
  if (gLblInfoVer != nullptr && gLastInfoVerText != verBuf) {
    gLastInfoVerText = verBuf;
    lv_label_set_text(gLblInfoVer, verBuf);
  }

  const String ip = WifiOtaWeb::getIpString();
  char ipBuf[40];
  snprintf(ipBuf, sizeof(ipBuf), "IP: %s", ip.c_str());
  if (gLblInfoIp != nullptr && gLastInfoIpText != ipBuf) {
    gLastInfoIpText = ipBuf;
    lv_label_set_text(gLblInfoIp, ipBuf);
  }

  char urlBuf[64];
  snprintf(urlBuf, sizeof(urlBuf), "http://%s/", ip.c_str());
  if (gQrWebUi != nullptr && gLastQrUrl != urlBuf) {
    gLastQrUrl = urlBuf;
    lv_qrcode_update(gQrWebUi, urlBuf, strlen(urlBuf));
  }
}

void applyProfileCardHighlights() {
  if (gProfileListCont == nullptr) {
    return;
  }
  const uint32_t count = lv_obj_get_child_count(gProfileListCont);
  for (uint32_t i = 0; i < count; ++i) {
    lv_obj_t *card = lv_obj_get_child(gProfileListCont, i);
    const bool focused = (static_cast<int>(i) == gFocusedProfileIdx);
    lv_obj_set_style_bg_color(card, lv_color_hex(focused ? COL_FOCUS : COL_SURFACE), 0);
    lv_obj_set_style_border_width(card, focused ? 2 : 1, 0);
    lv_obj_set_style_border_color(card, lv_color_hex(focused ? COL_ACCENT : COL_BORDER), 0);
  }
}

void rebuildProfileList() {
  if (gProfileListCont == nullptr) {
    return;
  }
  lv_obj_clean(gProfileListCont);

  const auto &profiles = ProfileStore::getAll();
  gFocusedProfileIdx = ProfileStore::getActiveIndex();
  if (gFocusedProfileIdx < 0 || gFocusedProfileIdx >= static_cast<int>(profiles.size())) {
    gFocusedProfileIdx = 0;
  }

  for (size_t i = 0; i < profiles.size(); ++i) {
    const auto &p = profiles[i];
    const bool focused = (static_cast<int>(i) == gFocusedProfileIdx);

    lv_obj_t *card = lv_button_create(gProfileListCont);
    lv_obj_set_size(card, 304, 58);
    lv_obj_set_style_radius(card, 16, 0);
    lv_obj_set_style_bg_color(card, lv_color_hex(focused ? COL_FOCUS : COL_SURFACE), 0);
    lv_obj_set_style_border_width(card, focused ? 2 : 1, 0);
    lv_obj_set_style_border_color(card, lv_color_hex(focused ? COL_ACCENT : COL_BORDER), 0);
    lv_obj_set_style_shadow_width(card, 0, 0);
    lv_obj_set_style_pad_all(card, 0, 0);
    lv_obj_remove_flag(card, LV_OBJ_FLAG_SCROLLABLE);

    lv_obj_t *lblName = lv_label_create(card);
    lv_obj_set_width(lblName, 206);
    lv_label_set_long_mode(lblName, LV_LABEL_LONG_DOT);
    lv_label_set_text(lblName, p.name.c_str());
    lv_obj_set_style_text_color(lblName, lv_color_hex(COL_TEXT), 0);
    lv_obj_set_style_text_font(lblName, &lv_font_montserrat_16, 0);
    lv_obj_set_pos(lblName, 14, 9);

    String sub;
    if (p.note.length() > 0) {
      sub += p.note;
    }
    if (p.gmProfileId.length() > 0) {
      String gmLbl = GaggiMateSync::getProfileLabelById(p.gmProfileId);
      if (sub.length() > 0) sub += " | ";
      sub += "GM: ";
      sub += gmLbl;
    }
    if (sub.isEmpty()) {
      sub = "Kein GaggiMate-Profil";
    }

    lv_obj_t *lblSub = lv_label_create(card);
    lv_obj_set_width(lblSub, 206);
    lv_label_set_long_mode(lblSub, LV_LABEL_LONG_DOT);
    lv_label_set_text(lblSub, sub.c_str());
    lv_obj_set_style_text_color(lblSub, lv_color_hex(COL_MUTED), 0);
    lv_obj_set_style_text_font(lblSub, &lv_font_montserrat_12, 0);
    lv_obj_set_pos(lblSub, 14, 33);

    char grindBuf[12];
    snprintf(grindBuf, sizeof(grindBuf), "%.1f", p.grind);
    lv_obj_t *lblGrind = lv_label_create(card);
    lv_label_set_text(lblGrind, grindBuf);
    lv_obj_set_style_text_color(lblGrind, lv_color_hex(COL_ACCENT), 0);
    lv_obj_set_style_text_font(lblGrind, &lv_font_montserrat_20, 0);
    lv_obj_align(lblGrind, LV_ALIGN_RIGHT_MID, -14, 0);

    lv_obj_add_event_cb(
        card,
        [](lv_event_t *e) {
          if (lv_event_get_code(e) != LV_EVENT_CLICKED) {
            return;
          }
          const int idx = static_cast<int>(reinterpret_cast<intptr_t>(lv_event_get_user_data(e)));
          ProfileStore::selectByIndex(idx);
          UiCf64v::applyActiveProfile(true);
          UiCf64v::showMainScreen();
        },
        LV_EVENT_CLICKED,
        reinterpret_cast<void *>(static_cast<intptr_t>(i)));
  }

  if (lv_obj_get_child_count(gProfileListCont) > static_cast<uint32_t>(gFocusedProfileIdx)) {
    lv_obj_scroll_to_view(lv_obj_get_child(gProfileListCont, gFocusedProfileIdx), LV_ANIM_OFF);
  }
}

void buildMainScreen() {
  gScrMain = lv_obj_create(nullptr);
  lv_obj_set_style_bg_color(gScrMain, lv_color_hex(COL_BG), 0);
  lv_obj_remove_flag(gScrMain, LV_OBJ_FLAG_SCROLLABLE);

  // Outer 5-zone smooth thin rim (dim inactive zones so active zone stands out)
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

  // Smooth continuous target dial arc + touch-drag control (0..900 -> 0.0..90.0)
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

  // Inner trailing actual motor position arc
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

  // Live GaggiMate profile & temperature status
  gLblGm = lv_label_create(gScrMain);
  lv_obj_set_width(gLblGm, 250);
  lv_label_set_long_mode(gLblGm, LV_LABEL_LONG_DOT);
  lv_obj_set_style_text_align(gLblGm, LV_TEXT_ALIGN_CENTER, 0);
  lv_label_set_text(gLblGm, "GaggiMate: Offline");
  lv_obj_set_style_text_color(gLblGm, lv_color_hex(COL_MUTED), 0);
  lv_obj_set_style_text_font(gLblGm, &lv_font_montserrat_14, 0);
  lv_obj_align(gLblGm, LV_ALIGN_TOP_MID, 0, 74);

  // Tap-to-rotate fixed 4-row container (unstyled transparent hit-zone)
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
  lv_label_set_text(gLblRowTop, "Burr Gap 117 \xC2\xB5m");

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

  // Pill-less active profile + quick-save row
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
  lv_label_set_text(gLblActiveProfile, LV_SYMBOL_LIST "  Kimbo Espresso");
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

  // Bottom menu chevron ^ created AFTER gArcTarget for clean touch priority
  makeBottomIconBtn(
      gScrMain, LV_SYMBOL_UP, [](lv_event_t *) { UiCf64v::showSetupScreen(true); });
}

void buildProfilesScreen() {
  gScrProfiles = lv_obj_create(nullptr);
  lv_obj_set_style_bg_color(gScrProfiles, lv_color_hex(COL_BG), 0);
  lv_obj_remove_flag(gScrProfiles, LV_OBJ_FLAG_SCROLLABLE);

  lv_obj_t *hdrBean = makeAlphaIcon(gScrProfiles, &gIconBean48, COL_TEXT);
  lv_obj_align(hdrBean, LV_ALIGN_TOP_MID, 0, 36);

  gProfileListCont = lv_obj_create(gScrProfiles);
  lv_obj_set_size(gProfileListCont, 324, 262);
  lv_obj_align(gProfileListCont, LV_ALIGN_CENTER, 0, 6);
  lv_obj_set_style_bg_opa(gProfileListCont, LV_OPA_TRANSP, 0);
  lv_obj_set_style_border_width(gProfileListCont, 0, 0);
  lv_obj_set_style_pad_top(gProfileListCont, 8, 0);
  lv_obj_set_style_pad_bottom(gProfileListCont, 12, 0);
  lv_obj_set_style_pad_left(gProfileListCont, 8, 0);
  lv_obj_set_style_pad_right(gProfileListCont, 8, 0);
  lv_obj_set_style_pad_row(gProfileListCont, 10, 0);
  lv_obj_set_flex_flow(gProfileListCont, LV_FLEX_FLOW_COLUMN);
  lv_obj_set_flex_align(gProfileListCont, LV_FLEX_ALIGN_START, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER);
  lv_obj_set_scroll_dir(gProfileListCont, LV_DIR_VER);
  lv_obj_set_scrollbar_mode(gProfileListCont, LV_SCROLLBAR_MODE_AUTO);

  makeBottomIconBtn(
      gScrProfiles, LV_SYMBOL_CLOSE, [](lv_event_t *) { UiCf64v::showMainScreen(); });
}

void buildSetupScreen() {
  gScrSetup = lv_obj_create(nullptr);
  lv_obj_set_style_bg_color(gScrSetup, lv_color_hex(COL_BG), 0);
  lv_obj_remove_flag(gScrSetup, LV_OBJ_FLAG_SCROLLABLE);

  // Top-Left: GaggiMate Submenu (Espresso machine icon + caption)
  lv_obj_t *btnSetupGm = makeSetupTile(gScrSetup, -88, -64, "GaggiMate");
  gImgSetupGm = makeAlphaIcon(btnSetupGm, &gIconEspresso64, COL_TEXT);
  lv_obj_align(gImgSetupGm, LV_ALIGN_TOP_MID, 0, 8);
  lv_obj_add_event_cb(
      btnSetupGm, [](lv_event_t *) { UiCf64v::showGmScreen(); }, LV_EVENT_CLICKED, nullptr);

  // Top-Right: Calibration Submenu (Dial scale + red zero needle + caption)
  lv_obj_t *btnSetupCal = makeSetupTile(gScrSetup, 88, -64, "Kalibrieren");
  lv_obj_t *imgCalBase = makeAlphaIcon(btnSetupCal, &gIconCalBase64, COL_TEXT);
  lv_obj_align(imgCalBase, LV_ALIGN_TOP_MID, 0, 8);
  lv_obj_t *imgCalNeedle = makeAlphaIcon(btnSetupCal, &gIconCalNeedle64, COL_RED);
  lv_obj_align(imgCalNeedle, LV_ALIGN_TOP_MID, 0, 8);
  lv_obj_add_event_cb(
      btnSetupCal, [](lv_event_t *) { UiCf64v::showCalScreen(); }, LV_EVENT_CLICKED, nullptr);

  // Bottom-Left: Direct 1-tap Motor Hold / Freilauf toggle (Padlock + dynamic caption)
  lv_obj_t *btnSetupHold = makeSetupTile(gScrSetup, -88, 64, "Hold AN");
  gLblSetupHold = lv_obj_get_child(btnSetupHold, 0);
  gImgSetupHold = makeAlphaIcon(btnSetupHold, &gIconLockClosed64, COL_GREEN);
  lv_obj_align(gImgSetupHold, LV_ALIGN_TOP_MID, 0, 8);
  lv_obj_add_event_cb(
      btnSetupHold,
      [](lv_event_t *) {
        const bool next = !Servo42C::isHoldTorqueEnabled();
        Servo42C::setHoldTorque(next);
        refreshSetupHubIcons();
        gLastCalHoldState = -1;
      },
      LV_EVENT_CLICKED, nullptr);

  // Bottom-Right: WebUI / QR Code Screen (WiFi icon + caption)
  lv_obj_t *btnSetupWebUi = makeSetupTile(gScrSetup, 88, 64, "WebUI");
  gImgSetupWebUi = makeAlphaIcon(btnSetupWebUi, &gIconWifi64, COL_TEXT);
  lv_obj_align(gImgSetupWebUi, LV_ALIGN_TOP_MID, 0, 8);
  lv_obj_add_event_cb(
      btnSetupWebUi, [](lv_event_t *) { UiCf64v::showInfoScreen(); }, LV_EVENT_CLICKED, nullptr);

  makeBottomIconBtn(
      gScrSetup, LV_SYMBOL_CLOSE, [](lv_event_t *) { UiCf64v::showMainScreen(); });
}

void buildGmScreen() {
  gScrGm = lv_obj_create(nullptr);
  lv_obj_set_style_bg_color(gScrGm, lv_color_hex(COL_BG), 0);
  lv_obj_remove_flag(gScrGm, LV_OBJ_FLAG_SCROLLABLE);

  gImgGmHeader = makeAlphaIcon(gScrGm, &gIconEspresso48, COL_MUTED);
  lv_obj_align(gImgGmHeader, LV_ALIGN_CENTER, 0, -150);

  gLblGmStatus = lv_label_create(gScrGm);
  lv_obj_set_width(gLblGmStatus, 290);
  lv_label_set_long_mode(gLblGmStatus, LV_LABEL_LONG_DOT);
  lv_obj_set_style_text_align(gLblGmStatus, LV_TEXT_ALIGN_CENTER, 0);
  lv_obj_set_style_text_font(gLblGmStatus, &lv_font_montserrat_14, 0);
  lv_obj_set_style_text_color(gLblGmStatus, lv_color_hex(COL_MUTED), 0);
  lv_label_set_text(gLblGmStatus, "Offline");
  lv_obj_align(gLblGmStatus, LV_ALIGN_TOP_MID, 0, 122);

  // Left circular icon button: Discover GaggiMate (Search magnifying glass + caption)
  lv_obj_t *btnGmFind = makeCircleIconBtn(gScrGm, -78, 4);
  lv_obj_set_style_border_color(btnGmFind, lv_color_hex(COL_ACCENT), 0);
  lv_obj_set_style_border_width(btnGmFind, 2, 0);
  lv_obj_t *imgGmFind = makeAlphaIcon(btnGmFind, &gIconSearch48, COL_TEXT);
  lv_obj_center(imgGmFind);
  lv_obj_add_event_cb(
      btnGmFind,
      [](lv_event_t *) {
        setGmNotice("Suche...", COL_ACCENT, 8000UL);
        refreshGmScreen(millis());
        lv_timer_handler();
        String found = GaggiMateSync::discoverHost();
        if (found.length() > 0) {
          WifiOtaWeb::setGaggiMateHost(found);
          char msg[40];
          snprintf(msg, sizeof(msg), "OK: %s", found.c_str());
          setGmNotice(msg, COL_GREEN, 3500UL);
        } else {
          setGmNotice("Nicht gefunden", COL_RED, 3000UL);
        }
        refreshGmScreen(millis());
      },
      LV_EVENT_CLICKED, nullptr);

  lv_obj_t *lblFindCap = lv_label_create(gScrGm);
  lv_label_set_text(lblFindCap, "Suchen");
  lv_obj_set_style_text_font(lblFindCap, &lv_font_montserrat_14, 0);
  lv_obj_set_style_text_color(lblFindCap, lv_color_hex(COL_MUTED), 0);
  lv_obj_align(lblFindCap, LV_ALIGN_CENTER, -78, 72);

  // Right circular icon button: GM-Sync toggle (Sync arrows + dynamic caption)
  gBtnGmSync = makeCircleIconBtn(gScrGm, 78, 4);
  gImgGmSync = makeAlphaIcon(gBtnGmSync, &gIconSync48, COL_GREEN);
  lv_obj_center(gImgGmSync);
  lv_obj_add_event_cb(
      gBtnGmSync,
      [](lv_event_t *) {
        const bool next = !GaggiMateSync::isSyncToGmEnabled();
        GaggiMateSync::setSyncToGmEnabled(next);
        setGmNotice(next ? "Sync AN" : "Sync AUS", next ? COL_GREEN : COL_MUTED, 2500UL);
        refreshGmScreen(millis());
      },
      LV_EVENT_CLICKED, nullptr);

  gLblGmSyncCap = lv_label_create(gScrGm);
  lv_label_set_text(gLblGmSyncCap, "Sync AN");
  lv_obj_set_style_text_font(gLblGmSyncCap, &lv_font_montserrat_14, 0);
  lv_obj_set_style_text_color(gLblGmSyncCap, lv_color_hex(COL_GREEN), 0);
  lv_obj_align(gLblGmSyncCap, LV_ALIGN_CENTER, 78, 72);

  gLblGmNotice = lv_label_create(gScrGm);
  lv_obj_set_width(gLblGmNotice, 280);
  lv_label_set_long_mode(gLblGmNotice, LV_LABEL_LONG_DOT);
  lv_obj_set_style_text_align(gLblGmNotice, LV_TEXT_ALIGN_CENTER, 0);
  lv_obj_set_style_text_font(gLblGmNotice, &lv_font_montserrat_14, 0);
  lv_obj_set_style_text_color(gLblGmNotice, lv_color_hex(COL_MUTED), 0);
  lv_label_set_text(gLblGmNotice, "");
  lv_obj_align(gLblGmNotice, LV_ALIGN_CENTER, 0, 114);

  makeBottomIconBtn(
      gScrGm, LV_SYMBOL_LEFT, [](lv_event_t *) { UiCf64v::showSetupScreen(true); });
}

void buildCalScreen() {
  gScrCal = lv_obj_create(nullptr);
  lv_obj_set_style_bg_color(gScrCal, lv_color_hex(COL_BG), 0);
  lv_obj_remove_flag(gScrCal, LV_OBJ_FLAG_SCROLLABLE);

  lv_obj_t *imgCalHdrBase = makeAlphaIcon(gScrCal, &gIconCalBase48, COL_TEXT);
  lv_obj_align(imgCalHdrBase, LV_ALIGN_CENTER, 0, -150);
  lv_obj_t *imgCalHdrNeedle = makeAlphaIcon(gScrCal, &gIconCalNeedle48, COL_RED);
  lv_obj_align(imgCalHdrNeedle, LV_ALIGN_CENTER, 0, -150);

  gLblCalLive = lv_label_create(gScrCal);
  lv_obj_set_width(gLblCalLive, 290);
  lv_label_set_long_mode(gLblCalLive, LV_LABEL_LONG_DOT);
  lv_obj_set_style_text_align(gLblCalLive, LV_TEXT_ALIGN_CENTER, 0);
  lv_obj_set_style_text_font(gLblCalLive, &lv_font_montserrat_16, 0);
  lv_obj_set_style_text_color(gLblCalLive, lv_color_hex(COL_TEXT), 0);
  lv_label_set_text(gLblCalLive, "14.0  |  Enc 0");
  lv_obj_align(gLblCalLive, LV_ALIGN_TOP_MID, 0, 122);

  // Left circular icon button: Hold / Freilauf toggle
  gBtnCalHold = makeCircleIconBtn(gScrCal, -78, 4);
  gImgCalHold = makeAlphaIcon(gBtnCalHold, &gIconLockClosed48, COL_GREEN);
  lv_obj_center(gImgCalHold);
  lv_obj_add_event_cb(
      gBtnCalHold,
      [](lv_event_t *) {
        const bool next = !Servo42C::isHoldTorqueEnabled();
        Servo42C::setHoldTorque(next);
        gSetupCacheInit = false;
        setCalNotice(next ? "Hold AN" : "Freilauf", next ? COL_GREEN : COL_MUTED, 2500UL);
        refreshCalScreen(millis());
      },
      LV_EVENT_CLICKED, nullptr);

  gLblCalHoldCap = lv_label_create(gScrCal);
  lv_label_set_text(gLblCalHoldCap, "Hold AN");
  lv_obj_set_style_text_font(gLblCalHoldCap, &lv_font_montserrat_14, 0);
  lv_obj_set_style_text_color(gLblCalHoldCap, lv_color_hex(COL_GREEN), 0);
  lv_obj_align(gLblCalHoldCap, LV_ALIGN_CENTER, -78, 72);

  // Right circular action button: explicit red "0.0" zero calibration
  lv_obj_t *btnCalZero = makeCircleIconBtn(gScrCal, 78, 4);
  lv_obj_set_style_bg_color(btnCalZero, lv_color_hex(0x2A0D0D), 0);
  lv_obj_set_style_border_color(btnCalZero, lv_color_hex(COL_RED), 0);
  lv_obj_set_style_border_width(btnCalZero, 2, 0);
  lv_obj_t *lblCalZero = lv_label_create(btnCalZero);
  lv_label_set_text(lblCalZero, "0.0");
  lv_obj_set_style_text_font(lblCalZero, &lv_font_montserrat_28, 0);
  lv_obj_set_style_text_color(lblCalZero, lv_color_hex(COL_RED), 0);
  lv_obj_center(lblCalZero);
  lv_obj_add_event_cb(
      btnCalZero,
      [](lv_event_t *) {
        UiCf64v::calibrateZero();
        setCalNotice(LV_SYMBOL_OK " 0.0 gespeichert", COL_GREEN, 3000UL);
        refreshCalScreen(millis());
      },
      LV_EVENT_CLICKED, nullptr);

  lv_obj_t *lblCalZeroCap = lv_label_create(gScrCal);
  lv_label_set_text(lblCalZeroCap, "Nullpunkt");
  lv_obj_set_style_text_font(lblCalZeroCap, &lv_font_montserrat_14, 0);
  lv_obj_set_style_text_color(lblCalZeroCap, lv_color_hex(COL_RED), 0);
  lv_obj_align(lblCalZeroCap, LV_ALIGN_CENTER, 78, 72);

  gLblCalNotice = lv_label_create(gScrCal);
  lv_obj_set_width(gLblCalNotice, 280);
  lv_label_set_long_mode(gLblCalNotice, LV_LABEL_LONG_DOT);
  lv_obj_set_style_text_align(gLblCalNotice, LV_TEXT_ALIGN_CENTER, 0);
  lv_obj_set_style_text_font(gLblCalNotice, &lv_font_montserrat_14, 0);
  lv_obj_set_style_text_color(gLblCalNotice, lv_color_hex(COL_GREEN), 0);
  lv_label_set_text(gLblCalNotice, "");
  lv_obj_align(gLblCalNotice, LV_ALIGN_CENTER, 0, 114);

  makeBottomIconBtn(
      gScrCal, LV_SYMBOL_LEFT, [](lv_event_t *) { UiCf64v::showSetupScreen(true); });
}

void buildInfoScreen() {
  gScrInfo = lv_obj_create(nullptr);
  lv_obj_set_style_bg_color(gScrInfo, lv_color_hex(COL_BG), 0);
  lv_obj_remove_flag(gScrInfo, LV_OBJ_FLAG_SCROLLABLE);

  lv_obj_t *lblBrand = lv_label_create(gScrInfo);
  lv_label_set_text(lblBrand, "Grind Control");
  lv_obj_set_style_text_color(lblBrand, lv_color_hex(COL_TEXT), 0);
  lv_obj_set_style_text_font(lblBrand, &lv_font_montserrat_16, 0);
  lv_obj_align(lblBrand, LV_ALIGN_TOP_MID, 0, 48);

  gLblInfoVer = lv_label_create(gScrInfo);
  char verInitBuf[32];
  snprintf(verInitBuf, sizeof(verInitBuf), "%s | SIM", FirmwareInfo::VERSION);
  lv_label_set_text(gLblInfoVer, verInitBuf);
  lv_obj_set_style_text_color(gLblInfoVer, lv_color_hex(COL_MUTED), 0);
  lv_obj_set_style_text_font(gLblInfoVer, &lv_font_montserrat_12, 0);
  lv_obj_align(gLblInfoVer, LV_ALIGN_TOP_MID, 0, 70);

  gLblInfoIp = lv_label_create(gScrInfo);
  lv_label_set_text(gLblInfoIp, "IP: 192.168.4.1");
  lv_obj_set_style_text_color(gLblInfoIp, lv_color_hex(COL_ACCENT), 0);
  lv_obj_set_style_text_font(gLblInfoIp, &lv_font_montserrat_14, 0);
  lv_obj_align(gLblInfoIp, LV_ALIGN_TOP_MID, 0, 92);

  lv_obj_t *qrWrap = lv_obj_create(gScrInfo);
  lv_obj_set_size(qrWrap, 168, 168);
  lv_obj_align(qrWrap, LV_ALIGN_CENTER, 0, 18);
  lv_obj_set_style_bg_color(qrWrap, lv_color_hex(COL_TEXT), 0);
  lv_obj_set_style_bg_opa(qrWrap, LV_OPA_COVER, 0);
  lv_obj_set_style_radius(qrWrap, 8, 0);
  lv_obj_set_style_border_width(qrWrap, 0, 0);
  lv_obj_set_style_shadow_width(qrWrap, 0, 0);
  lv_obj_set_style_pad_all(qrWrap, 6, 0);
  lv_obj_remove_flag(qrWrap, LV_OBJ_FLAG_SCROLLABLE);

  gQrWebUi = lv_qrcode_create(qrWrap);
  lv_qrcode_set_size(gQrWebUi, 156);
  lv_qrcode_set_dark_color(gQrWebUi, lv_color_hex(0x000000));
  lv_qrcode_set_light_color(gQrWebUi, lv_color_hex(COL_TEXT));
  lv_obj_center(gQrWebUi);

  makeBottomIconBtn(
      gScrInfo, LV_SYMBOL_LEFT, [](lv_event_t *) { UiCf64v::showSetupScreen(true); });
}

void ensureActiveDisplay() {
  gLastActivityMs = millis();
  gGmEnteredStandbyPending = false;
  if (gStandbyActive) {
    gStandbyActive = false;
    BoardCrowPanel::setBacklight(ACTIVE_BACKLIGHT_PCT);
  }
}

void buildStandbyScreen() {
  gScrStandby = lv_obj_create(nullptr);
  lv_obj_set_style_bg_color(gScrStandby, lv_color_hex(COL_BG), 0);
  lv_obj_add_flag(gScrStandby, LV_OBJ_FLAG_CLICKABLE);
  lv_obj_remove_flag(gScrStandby, LV_OBJ_FLAG_SCROLLABLE);

  lv_obj_t *imgPower = makeAlphaIcon(gScrStandby, &gIconPower64, 0xCBD5E1);
  lv_obj_align(imgPower, LV_ALIGN_CENTER, 0, -16);

  lv_obj_t *lblWake = lv_label_create(gScrStandby);
  lv_label_set_text(lblWake, "Tippen zum Wecken");
  lv_obj_set_style_text_font(lblWake, &lv_font_montserrat_14, 0);
  lv_obj_set_style_text_color(lblWake, lv_color_hex(0x64748B), 0);
  lv_obj_align(lblWake, LV_ALIGN_CENTER, 0, 42);

  lv_obj_add_event_cb(
      gScrStandby,
      [](lv_event_t *e) {
        if (lv_event_get_code(e) == LV_EVENT_CLICKED) {
          UiCf64v::wakeFromStandby();
        }
      },
      LV_EVENT_CLICKED, nullptr);
}
} // namespace

namespace UiCf64v {

void begin() {
  fontMuInit();
  if (gUiPrefs.begin("cf64v-ui", true)) {
    const uint8_t savedMode = gUiPrefs.getUChar("pmode", 0);
    const float savedPitch = gUiPrefs.getFloat("pitch_mm", GrinderMechanics::DEFAULT_THREAD_PITCH_MM);
    gUiPrefs.end();
    if (savedMode <= 2) {
      gPrimaryMode = static_cast<PrimaryDisplayMode>(savedMode);
    }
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

  // Keep power-loss-safe position recovered by Servo42C::begin()
  gTargetDial = Servo42C::getCurrentSetting();
  gPendingMotorCommit = false;
  gLastProfileRev = ProfileStore::getRevision();
  updateDialLabels();
  lv_arc_set_value(gArcActual, static_cast<int32_t>(lroundf(gTargetDial * 10.0f)));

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
  if (gLastActualDeci < 0 || abs(actualDeci - gLastActualDeci) >= 3 ||
      (!Servo42C::isMoving() && actualDeci != gLastActualDeci)) {
    gLastActualDeci = actualDeci;
    lv_arc_set_value(gArcActual, actualDeci);
  }

  const uint32_t arcColor = (WifiOtaWeb::isOtaUpdating() || Servo42C::isMoving()) ? COL_ACCENT : COL_GREEN;
  if (gLastActualArcColor != arcColor) {
    gLastActualArcColor = arcColor;
    lv_obj_set_style_arc_color(gArcActual, lv_color_hex(arcColor), LV_PART_INDICATOR);
  }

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

  const auto &gm = GaggiMateSync::getState();
  bool gmOnline = false;
  if (WifiOtaWeb::getStatus() == NetStatus::SETUP_AP) {
    snprintf(buf, sizeof(buf), "AP: CF64V-Setup");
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

  lv_obj_t *activeScr = lv_screen_active();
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
  setCalNotice(LV_SYMBOL_OK " 0.0 gespeichert", COL_GREEN, 3000UL);
  Serial.println("[CAL] Nullpunkt 0.0 im NVS gespeichert");
}

void onExternalManualPosition(float dialSetting) {
  notifyUserActivity();
  gTargetDial = constrain(roundf(dialSetting * 10.0f) / 10.0f,
                          GrinderMechanics::MIN_SETTING,
                          Servo42C::getMaxSetting());
  gPendingMotorCommit = false;
  updateDialLabels();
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
  return clamped * ((gThreadPitchMm * 1000.0f) / GrinderMechanics::DIAL_UNITS_PER_REV);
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
