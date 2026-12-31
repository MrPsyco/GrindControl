#pragma once

#include <Arduino.h>
#include <lvgl.h>
#include <stdint.h>

namespace UiInternal {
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

extern lv_obj_t *gScrMain;
extern lv_obj_t *gScrProfiles;
extern lv_obj_t *gScrSetup;
extern lv_obj_t *gScrGm;
extern lv_obj_t *gScrCal;
extern lv_obj_t *gScrInfo;
extern lv_obj_t *gScrStandby;

extern lv_obj_t *gProfileListCont;
extern int gFocusedProfileIdx;

extern lv_obj_t *gImgSetupGm;
extern lv_obj_t *gLblSetupCal;
extern lv_obj_t *gImgSetupHold;
extern lv_obj_t *gLblSetupHold;
extern lv_obj_t *gImgSetupWebUi;

extern lv_obj_t *gImgGmHeader;
extern lv_obj_t *gLblGmStatus;
extern lv_obj_t *gLblGmFindCap;
extern lv_obj_t *gBtnGmSync;
extern lv_obj_t *gImgGmSync;
extern lv_obj_t *gLblGmSyncCap;
extern lv_obj_t *gLblGmNotice;

extern lv_obj_t *gLblCalLive;
extern lv_obj_t *gBtnCalHold;
extern lv_obj_t *gImgCalHold;
extern lv_obj_t *gLblCalHoldCap;
extern lv_obj_t *gLblCalZeroCap;
extern lv_obj_t *gLblCalNotice;

extern lv_obj_t *gLblInfoVer;
extern lv_obj_t *gLblInfoIp;
extern lv_obj_t *gQrWebUi;

extern lv_obj_t *gLblStandbyWake;

extern bool gSetupCacheInit;
extern int8_t gLastCalHoldState;

lv_obj_t *makeAlphaIcon(lv_obj_t *parent, const lv_image_dsc_t *src, uint32_t colorHex);
void setIconColor(lv_obj_t *img, uint32_t colorHex);
lv_obj_t *makeBottomIconBtn(lv_obj_t *parent, const char *symbol, lv_event_cb_t cb);
lv_obj_t *makeCircleIconBtn(lv_obj_t *parent, int32_t offsetX, int32_t offsetY);
lv_obj_t *makeSetupTile(lv_obj_t *parent, int32_t offsetX, int32_t offsetY, const char *caption);

void setGmNotice(const char *msg, uint32_t colorHex = COL_ACCENT, unsigned long durationMs = 3000UL);
void setCalNotice(const char *msg, uint32_t colorHex = COL_GREEN, unsigned long durationMs = 3000UL);

void applyLanguageToScreens();
void refreshSetupHubIcons();
void refreshGmScreen(unsigned long now);
void refreshCalScreen(unsigned long now);
void refreshInfoScreen();
void applyProfileCardHighlights();
void rebuildProfileList();

void buildProfilesScreen();
void buildSetupScreen();
void buildGmScreen();
void buildCalScreen();
void buildInfoScreen();
void buildStandbyScreen();
} // namespace UiInternal
