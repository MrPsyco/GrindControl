#include "ui_internal.h"
#include "ui_cf64v.h"
#include "ui_icons.h"
#include "config.h"
#include "servo42c.h"
#include "profile_store.h"
#include "gaggimate_sync.h"
#include "wifi_ota_web.h"

#include <string.h>

namespace UiInternal {

lv_obj_t *gProfileListCont = nullptr;
int gFocusedProfileIdx = 0;

lv_obj_t *gImgSetupGm = nullptr;
lv_obj_t *gLblSetupCal = nullptr;
lv_obj_t *gImgSetupHold = nullptr;
lv_obj_t *gLblSetupHold = nullptr;
lv_obj_t *gImgSetupWebUi = nullptr;

lv_obj_t *gImgGmHeader = nullptr;
lv_obj_t *gLblGmStatus = nullptr;
lv_obj_t *gLblGmFindCap = nullptr;
lv_obj_t *gBtnGmSync = nullptr;
lv_obj_t *gImgGmSync = nullptr;
lv_obj_t *gLblGmSyncCap = nullptr;
lv_obj_t *gLblGmNotice = nullptr;

lv_obj_t *gLblCalLive = nullptr;
lv_obj_t *gBtnCalHold = nullptr;
lv_obj_t *gImgCalHold = nullptr;
lv_obj_t *gLblCalHoldCap = nullptr;
lv_obj_t *gLblCalZeroCap = nullptr;
lv_obj_t *gLblCalNotice = nullptr;

lv_obj_t *gLblInfoVer = nullptr;
lv_obj_t *gLblInfoIp = nullptr;
lv_obj_t *gQrWebUi = nullptr;

lv_obj_t *gLblStandbyWake = nullptr;

bool gSetupCacheInit = false;
int8_t gLastCalHoldState = -1;

namespace {
String gGmNotice;
uint32_t gGmNoticeColor = COL_ACCENT;
unsigned long gGmNoticeUntilMs = 0;

String gCalNotice;
uint32_t gCalNoticeColor = COL_GREEN;
unsigned long gCalNoticeUntilMs = 0;

bool gLastSetupGmConnected = false;
bool gLastSetupHoldLocked = false;
bool gLastSetupApMode = false;

int8_t gLastGmHeaderConnected = -1;
String gLastGmStatusText;
int8_t gLastGmSyncState = -1;
String gLastGmNoticeText;
uint32_t gLastGmNoticeColor = 0;

String gLastCalLiveText;
String gLastCalNoticeText;
uint32_t gLastCalNoticeColor = 0;

String gLastInfoVerText;
String gLastInfoIpText;
String gLastQrUrl;
} // namespace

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

void setGmNotice(const char *msg, uint32_t colorHex, unsigned long durationMs) {
  gGmNotice = msg;
  gGmNoticeColor = colorHex;
  gGmNoticeUntilMs = millis() + durationMs;
}

void setCalNotice(const char *msg, uint32_t colorHex, unsigned long durationMs) {
  gCalNotice = msg;
  gCalNoticeColor = colorHex;
  gCalNoticeUntilMs = millis() + durationMs;
}

void applyLanguageToScreens() {
  const bool de = (UiCf64v::getLanguage() == UiCf64v::UiLanguage::DE);
  if (gLblSetupCal != nullptr) {
    lv_label_set_text(gLblSetupCal, de ? "Kalibrieren" : "Calibrate");
  }
  if (gLblGmFindCap != nullptr) {
    lv_label_set_text(gLblGmFindCap, de ? "Suchen" : "Search");
  }
  if (gLblCalZeroCap != nullptr) {
    lv_label_set_text(gLblCalZeroCap, de ? "Nullpunkt" : "Set Zero");
  }
  if (gLblStandbyWake != nullptr) {
    lv_label_set_text(gLblStandbyWake, de ? "Tippen zum Wecken" : "Tap to wake");
  }
  gSetupCacheInit = false;
  gLastGmSyncState = -1;
  gLastCalHoldState = -1;
  gLastGmStatusText = "";
}

void refreshSetupHubIcons() {
  const bool de = (UiCf64v::getLanguage() == UiCf64v::UiLanguage::DE);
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
      lv_label_set_text(gLblSetupHold, holdLocked ? (de ? "Hold AN" : "Hold ON") : (de ? "Freilauf" : "Free"));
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
  const bool de = (UiCf64v::getLanguage() == UiCf64v::UiLanguage::DE);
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
             host.length() > 0 ? host.c_str() : (de ? "Kein Host" : "No host"));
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
      lv_label_set_text(gLblGmSyncCap, syncOn ? (de ? "Sync AN" : "Sync ON") : (de ? "Sync AUS" : "Sync OFF"));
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
      const bool de = (UiCf64v::getLanguage() == UiCf64v::UiLanguage::DE);
      lv_label_set_text(gLblCalHoldCap, holdOn ? (de ? "Hold AN" : "Hold ON") : (de ? "Freilauf" : "Free"));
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
  char ipBuf[64];
  if (WifiOtaWeb::getStatus() == NetStatus::SETUP_AP) {
    snprintf(ipBuf, sizeof(ipBuf), "%s | %s", NetworkDefaults::SETUP_AP_SSID, ip.c_str());
  } else {
    snprintf(ipBuf, sizeof(ipBuf), "IP: %s", ip.c_str());
  }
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
      sub = (UiCf64v::getLanguage() == UiCf64v::UiLanguage::DE) ? "Kein GaggiMate-Profil" : "No GaggiMate profile";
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

  lv_obj_t *btnSetupGm = makeSetupTile(gScrSetup, -88, -64, "GaggiMate");
  gImgSetupGm = makeAlphaIcon(btnSetupGm, &gIconEspresso64, COL_TEXT);
  lv_obj_align(gImgSetupGm, LV_ALIGN_TOP_MID, 0, 8);
  lv_obj_add_event_cb(
      btnSetupGm, [](lv_event_t *) { UiCf64v::showGmScreen(); }, LV_EVENT_CLICKED, nullptr);

  lv_obj_t *btnSetupCal = makeSetupTile(gScrSetup, 88, -64, "Calibrate");
  gLblSetupCal = lv_obj_get_child(btnSetupCal, 0);
  lv_obj_t *imgCalBase = makeAlphaIcon(btnSetupCal, &gIconCalBase64, COL_TEXT);
  lv_obj_align(imgCalBase, LV_ALIGN_TOP_MID, 0, 8);
  lv_obj_t *imgCalNeedle = makeAlphaIcon(btnSetupCal, &gIconCalNeedle64, COL_RED);
  lv_obj_align(imgCalNeedle, LV_ALIGN_TOP_MID, 0, 8);
  lv_obj_add_event_cb(
      btnSetupCal, [](lv_event_t *) { UiCf64v::showCalScreen(); }, LV_EVENT_CLICKED, nullptr);

  lv_obj_t *btnSetupHold = makeSetupTile(gScrSetup, -88, 64, "Hold ON");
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

  lv_obj_t *btnGmFind = makeCircleIconBtn(gScrGm, -78, 4);
  lv_obj_set_style_border_color(btnGmFind, lv_color_hex(COL_ACCENT), 0);
  lv_obj_set_style_border_width(btnGmFind, 2, 0);
  lv_obj_t *imgGmFind = makeAlphaIcon(btnGmFind, &gIconSearch48, COL_TEXT);
  lv_obj_center(imgGmFind);
  lv_obj_add_event_cb(
      btnGmFind,
      [](lv_event_t *) {
        const bool de = (UiCf64v::getLanguage() == UiCf64v::UiLanguage::DE);
        setGmNotice(de ? "Suche..." : "Searching...", COL_ACCENT, 8000UL);
        refreshGmScreen(millis());
        lv_refr_now(nullptr);
        String found = GaggiMateSync::discoverHost();
        if (found.length() > 0) {
          WifiOtaWeb::setGaggiMateHost(found);
          char msg[40];
          snprintf(msg, sizeof(msg), "OK: %s", found.c_str());
          setGmNotice(msg, COL_GREEN, 3500UL);
        } else {
          setGmNotice(de ? "Nicht gefunden" : "Not found", COL_RED, 3000UL);
        }
        refreshGmScreen(millis());
      },
      LV_EVENT_CLICKED, nullptr);

  lv_obj_t *lblFindCap = lv_label_create(gScrGm);
  gLblGmFindCap = lblFindCap;
  lv_label_set_text(lblFindCap, "Search");
  lv_obj_set_style_text_font(lblFindCap, &lv_font_montserrat_14, 0);
  lv_obj_set_style_text_color(lblFindCap, lv_color_hex(COL_MUTED), 0);
  lv_obj_align(lblFindCap, LV_ALIGN_CENTER, -78, 72);

  gBtnGmSync = makeCircleIconBtn(gScrGm, 78, 4);
  gImgGmSync = makeAlphaIcon(gBtnGmSync, &gIconSync48, COL_GREEN);
  lv_obj_center(gImgGmSync);
  lv_obj_add_event_cb(
      gBtnGmSync,
      [](lv_event_t *) {
        const bool de = (UiCf64v::getLanguage() == UiCf64v::UiLanguage::DE);
        const bool next = !GaggiMateSync::isSyncToGmEnabled();
        GaggiMateSync::setSyncToGmEnabled(next);
        setGmNotice(next ? (de ? "Sync AN" : "Sync ON") : (de ? "Sync AUS" : "Sync OFF"), next ? COL_GREEN : COL_MUTED, 2500UL);
        refreshGmScreen(millis());
      },
      LV_EVENT_CLICKED, nullptr);

  gLblGmSyncCap = lv_label_create(gScrGm);
  lv_label_set_text(gLblGmSyncCap, "Sync ON");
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

  gBtnCalHold = makeCircleIconBtn(gScrCal, -78, 4);
  gImgCalHold = makeAlphaIcon(gBtnCalHold, &gIconLockClosed48, COL_GREEN);
  lv_obj_center(gImgCalHold);
  lv_obj_add_event_cb(
      gBtnCalHold,
      [](lv_event_t *) {
        const bool de = (UiCf64v::getLanguage() == UiCf64v::UiLanguage::DE);
        const bool next = !Servo42C::isHoldTorqueEnabled();
        Servo42C::setHoldTorque(next);
        gSetupCacheInit = false;
        setCalNotice(next ? (de ? "Hold AN" : "Hold ON") : (de ? "Freilauf" : "Free"), next ? COL_GREEN : COL_MUTED, 2500UL);
        refreshCalScreen(millis());
      },
      LV_EVENT_CLICKED, nullptr);

  gLblCalHoldCap = lv_label_create(gScrCal);
  lv_label_set_text(gLblCalHoldCap, "Hold ON");
  lv_obj_set_style_text_font(gLblCalHoldCap, &lv_font_montserrat_14, 0);
  lv_obj_set_style_text_color(gLblCalHoldCap, lv_color_hex(COL_GREEN), 0);
  lv_obj_align(gLblCalHoldCap, LV_ALIGN_CENTER, -78, 72);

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
        const bool de = (UiCf64v::getLanguage() == UiCf64v::UiLanguage::DE);
        UiCf64v::calibrateZero();
        setCalNotice(de ? LV_SYMBOL_OK " 0.0 gespeichert" : LV_SYMBOL_OK " 0.0 saved", COL_GREEN, 3000UL);
        refreshCalScreen(millis());
      },
      LV_EVENT_CLICKED, nullptr);

  lv_obj_t *lblCalZeroCap = lv_label_create(gScrCal);
  gLblCalZeroCap = lblCalZeroCap;
  lv_label_set_text(lblCalZeroCap, "Set Zero");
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

void buildStandbyScreen() {
  gScrStandby = lv_obj_create(nullptr);
  lv_obj_set_style_bg_color(gScrStandby, lv_color_hex(COL_BG), 0);
  lv_obj_add_flag(gScrStandby, LV_OBJ_FLAG_CLICKABLE);
  lv_obj_remove_flag(gScrStandby, LV_OBJ_FLAG_SCROLLABLE);

  lv_obj_t *imgPower = makeAlphaIcon(gScrStandby, &gIconPower64, 0xCBD5E1);
  lv_obj_align(imgPower, LV_ALIGN_CENTER, 0, -16);

  lv_obj_t *lblWake = lv_label_create(gScrStandby);
  gLblStandbyWake = lblWake;
  lv_label_set_text(lblWake, "Tap to wake");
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

} // namespace UiInternal
