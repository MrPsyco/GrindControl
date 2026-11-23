#pragma once

#include <Arduino.h>
#include <lvgl.h>

enum class EncoderEventType : uint8_t {
  ROTATE_CW = 1,
  ROTATE_CCW = 2,
  CLICK = 3,
  DOUBLE_CLICK = 4,
  LONG_PRESS = 5,
};

struct EncoderEvent {
  EncoderEventType type;
  int32_t cumulativeTicks;
};

namespace BoardCrowPanel {
bool begin();
void update();
void stopForOta();
void beginFlashWrite();
void endFlashWrite();
int getLastLcdRestartErr();

struct LcdDiagnostics {
  int lastRestartErr;
  bool structVerified;
  uint32_t vsyncCount;
  uint32_t lastFrameEofs;
  uint32_t desyncCount;
};
LcdDiagnostics getLcdDiagnostics();

bool pollEncoderEvent(EncoderEvent &outEvent);
void setBacklight(uint8_t brightnessPercent);
uint8_t getBacklight();

void setColorSwapRB(bool enable);
bool getColorSwapRB();
const uint16_t *getFramebuffer();

void getTouchState(int16_t &x, int16_t &y, bool &pressed);
int32_t getEncoderPosition();
} // namespace BoardCrowPanel
