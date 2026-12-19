#include "board_crowpanel21.h"
#include "config.h"

#include <Wire.h>
#include <PCF8574.h>
#include <Adafruit_CST8XX.h>
#include <Arduino_GFX_Library.h>
#include <esp_lcd_panel_ops.h>
#include <esp_lcd_panel_rgb.h>
#include <esp32s3/rom/cache.h>
#include <freertos/FreeRTOS.h>
#include <freertos/queue.h>
#include <freertos/task.h>
#include <soc/lcd_cam_struct.h>

extern "C" int Cache_WriteBack_Addr(uint32_t addr, uint32_t size);

namespace {
PCF8574 gPcf(HardwareConfig::PCF8574_ADDR);
Adafruit_CST8XX gTouch;

Arduino_DataBus *gPanelBus = nullptr;
esp_lcd_panel_handle_t gPanelHandle = nullptr;
uint16_t *gFramebuffer = nullptr;
int gLastLcdRestartErr = 0;

uint8_t *gBuf1 = nullptr;
lv_display_t *gDisplay = nullptr;

QueueHandle_t gEncQueue = nullptr;
TaskHandle_t gEncTaskHandle = nullptr;
volatile uint32_t gRotSeq = 0;
volatile int32_t gEncTicks = 0;

bool gSwapRB = true;
uint8_t gBacklightPct = 80;
int16_t gLastTouchX = 0;
int16_t gLastTouchY = 0;
bool gLastTouchPressed = false;
bool gBoardReady = false;
int gFlashLockDepth = 0;

constexpr uint32_t LCD_BB_LINES = 0;
constexpr uint32_t LCD_BB_PX = 0;
constexpr uint32_t LCD_BB_BYTES = 0;
constexpr uint32_t LCD_FB_BYTES =
    static_cast<uint32_t>(HardwareConfig::SCREEN_WIDTH) * HardwareConfig::SCREEN_HEIGHT * sizeof(uint16_t);
constexpr uint32_t LCD_EXPECTED_EOFS_PER_FRAME = 0;

// Verified from ESP-IDF 5.3.0 firmware.elf disassembly (workaround for esp-idf#19070):
constexpr size_t RGB_OFF_FB_SIZE = 132;
constexpr size_t RGB_OFF_BB_SIZE = 136;
constexpr size_t RGB_OFF_BOUNCE_POS_PX = 0x104;
constexpr size_t RGB_OFF_BB_EOF_COUNT = 0x108;

volatile bool gRgbStructVerified = false;
volatile uint32_t gLcdVsyncCount = 0;
volatile uint32_t gLcdLastFrameEofs = 0;
volatile uint32_t gLcdDesyncCount = 0;

bool IRAM_ATTR onLcdVsyncCb(esp_lcd_panel_handle_t panel,
                            const esp_lcd_rgb_panel_event_data_t *edata,
                            void *userCtx) {
  (void)edata;
  (void)userCtx;
  const uint32_t vsyncNum = ++gLcdVsyncCount;
  if constexpr (LCD_BB_PX > 0) {
    if (!gRgbStructVerified || panel == nullptr) {
      return false;
    }
    uint8_t *raw = reinterpret_cast<uint8_t *>(panel);
    volatile uint32_t *bouncePosPx = reinterpret_cast<volatile uint32_t *>(raw + RGB_OFF_BOUNCE_POS_PX);
    volatile uint32_t *bbEofCount = reinterpret_cast<volatile uint32_t *>(raw + RGB_OFF_BB_EOF_COUNT);
    const uint32_t eofs = *bbEofCount;
    gLcdLastFrameEofs = eofs;
    *bbEofCount = 0;
    if (eofs != LCD_EXPECTED_EOFS_PER_FRAME) {
      if (vsyncNum > 2) {
        gLcdDesyncCount++;
      }
      *bouncePosPx = 0;
    }
  } else {
    (void)panel;
    (void)vsyncNum;
  }
  return false;
}

void IRAM_ATTR pollButtonTaskSafe();

void displayFlushCb(lv_display_t *disp, const lv_area_t *area, uint8_t *pxMap) {
  if (gFramebuffer == nullptr) {
    lv_display_flush_ready(disp);
    return;
  }
  const int32_t x1 = max<int32_t>(0, area->x1);
  const int32_t y1 = max<int32_t>(0, area->y1);
  const int32_t x2 = min<int32_t>(HardwareConfig::SCREEN_WIDTH - 1, area->x2);
  const int32_t y2 = min<int32_t>(HardwareConfig::SCREEN_HEIGHT - 1, area->y2);
  if (x2 < x1 || y2 < y1) {
    lv_display_flush_ready(disp);
    return;
  }

  const uint32_t w = static_cast<uint32_t>(x2 - x1 + 1);
  const uint32_t h = static_cast<uint32_t>(y2 - y1 + 1);
  const uint32_t srcStride = static_cast<uint32_t>(area->x2 - area->x1 + 1);
  const uint16_t *srcBase = reinterpret_cast<const uint16_t *>(pxMap) +
                            static_cast<size_t>(y1 - area->y1) * srcStride +
                            static_cast<size_t>(x1 - area->x1);

  if constexpr (HardwareConfig::DISPLAY_ROTATION_DEG == 270) {
    const uint32_t rowSpanBytes = h * sizeof(uint16_t);
    for (uint32_t col = 0; col < w; ++col) {
      const int32_t py = (HardwareConfig::SCREEN_HEIGHT - 1) - (x1 + static_cast<int32_t>(col));
      uint16_t *dst = gFramebuffer + static_cast<size_t>(py) * HardwareConfig::SCREEN_WIDTH + y1;
      if (gSwapRB) {
        for (uint32_t row = 0; row < h; ++row) {
          const uint16_t c = srcBase[static_cast<size_t>(row) * srcStride + col];
          dst[row] = static_cast<uint16_t>((c & 0x07E0U) | ((c & 0x001FU) << 11) | ((c & 0xF800U) >> 11));
        }
      } else {
        for (uint32_t row = 0; row < h; ++row) {
          dst[row] = srcBase[static_cast<size_t>(row) * srcStride + col];
        }
      }
      const uint32_t rawAddr = reinterpret_cast<uint32_t>(dst);
      const uint32_t alignedAddr = rawAddr & ~63U;
      const uint32_t alignedLen = ((rawAddr - alignedAddr) + rowSpanBytes + 63U) & ~63U;
      Cache_WriteBack_Addr(alignedAddr, alignedLen);
    }
  } else {
    uint16_t *firstRow = gFramebuffer + static_cast<size_t>(y1) * HardwareConfig::SCREEN_WIDTH;
    for (uint32_t row = 0; row < h; ++row) {
      const uint16_t *src = srcBase + static_cast<size_t>(row) * srcStride;
      uint16_t *dst = firstRow + static_cast<size_t>(row) * HardwareConfig::SCREEN_WIDTH + x1;
      if (gSwapRB) {
        for (uint32_t col = 0; col < w; ++col) {
          const uint16_t c = src[col];
          dst[col] = static_cast<uint16_t>((c & 0x07E0U) | ((c & 0x001FU) << 11) | ((c & 0xF800U) >> 11));
        }
      } else {
        memcpy(dst, src, w * sizeof(uint16_t));
      }
    }

    Cache_WriteBack_Addr(reinterpret_cast<uint32_t>(firstRow),
                         static_cast<uint32_t>(HardwareConfig::SCREEN_WIDTH) * h * sizeof(uint16_t));
  }
  lv_display_flush_ready(disp);
}

void touchpadReadCb(lv_indev_t *indev, lv_indev_data_t *data) {
  (void)indev;
  if (gTouch.touched()) {
    CST_TS_Point p = gTouch.getPoint(0);
    static int16_t stableX = -1;
    static int16_t stableY = -1;
    const int16_t rawPx = constrain(p.x, 0, HardwareConfig::SCREEN_WIDTH - 1);
    const int16_t rawPy = constrain(p.y - 20, 0, HardwareConfig::SCREEN_HEIGHT - 1);
    int16_t tx = rawPx;
    int16_t ty = rawPy;
    if constexpr (HardwareConfig::DISPLAY_ROTATION_DEG == 270) {
      tx = static_cast<int16_t>((HardwareConfig::SCREEN_HEIGHT - 1) - rawPy);
      ty = rawPx;
    }
    if (stableX < 0 || abs(tx - stableX) >= 3 || abs(ty - stableY) >= 3) {
      stableX = tx;
      stableY = ty;
    }
    gLastTouchX = stableX;
    gLastTouchY = stableY;
    gLastTouchPressed = true;
    data->point.x = stableX;
    data->point.y = stableY;
    data->state = LV_INDEV_STATE_PRESSED;
  } else {
    gLastTouchPressed = false;
    data->state = LV_INDEV_STATE_RELEASED;
  }
}

void encoderSampleTask(void *pvParameters) {
  (void)pvParameters;
  int prevA = digitalRead(HardwareConfig::ENCODER_A_PIN);
  while (true) {
    const int curA = digitalRead(HardwareConfig::ENCODER_A_PIN);
    if (curA != prevA && curA == HIGH && gEncQueue != nullptr) {
      gRotSeq++;
      const bool cw = (digitalRead(HardwareConfig::ENCODER_B_PIN) == curA);
      if (cw) {
        gEncTicks++;
      } else {
        gEncTicks--;
      }
      EncoderEvent evt{};
      evt.type = cw ? EncoderEventType::ROTATE_CW : EncoderEventType::ROTATE_CCW;
      evt.cumulativeTicks = gEncTicks;
      xQueueSend(gEncQueue, &evt, 0);
    }
    prevA = curA;
    vTaskDelay(pdMS_TO_TICKS(2));
  }
}

void pollEncoderButton() {
  static constexpr unsigned long DEBOUNCE_MS = 45;
  static constexpr unsigned long DOUBLE_CLICK_MS = 280;
  static constexpr unsigned long LONG_PRESS_MS = 750;

  static uint8_t rawState = HIGH;
  static uint8_t stableState = HIGH;
  static unsigned long rawChangedMs = 0;
  static unsigned long pressedMs = 0;
  static bool longPressFired = false;
  static uint8_t pressCount = 0;
  static unsigned long singleClickDeadline = 0;
  static uint32_t pressRotSeq = 0;
  static uint32_t pendingRotSeq = 0;

  static unsigned long lastPollMs = 0;
  const unsigned long now = millis();
  if (now - lastPollMs < 20) {
    return;
  }
  lastPollMs = now;
  const uint8_t sampled = gPcf.digitalRead(P5, true);

  if (sampled != rawState) {
    rawState = sampled;
    rawChangedMs = now;
  }

  if (rawState != stableState && (now - rawChangedMs) >= DEBOUNCE_MS) {
    stableState = rawState;
    if (stableState == LOW) {
      pressedMs = now;
      longPressFired = false;
      pressRotSeq = gRotSeq;
    } else {
      const bool cleanGesture = (pressedMs != 0) && !longPressFired && (gRotSeq == pressRotSeq);
      pressedMs = 0;
      if (cleanGesture) {
        if (pressCount == 0) {
          pendingRotSeq = gRotSeq;
        }
        pressCount++;
        singleClickDeadline = now + DOUBLE_CLICK_MS;
      } else {
        pressCount = 0;
      }
    }
  }

  if (stableState == LOW && pressedMs != 0 && !longPressFired && (now - pressedMs) >= LONG_PRESS_MS) {
    if (gRotSeq == pressRotSeq && gEncQueue != nullptr) {
      longPressFired = true;
      pressCount = 0;
      EncoderEvent evt{EncoderEventType::LONG_PRESS, gEncTicks};
      xQueueSend(gEncQueue, &evt, 0);
    }
  }

  if (pressCount > 0 && gRotSeq != pendingRotSeq) {
    pressCount = 0;
  }

  if (pressCount >= 2 && gEncQueue != nullptr) {
    pressCount = 0;
    EncoderEvent evt{EncoderEventType::DOUBLE_CLICK, gEncTicks};
    xQueueSend(gEncQueue, &evt, 0);
  } else if (pressCount == 1 && static_cast<long>(now - singleClickDeadline) >= 0 && gEncQueue != nullptr) {
    pressCount = 0;
    EncoderEvent evt{EncoderEventType::CLICK, gEncTicks};
    xQueueSend(gEncQueue, &evt, 0);
  }
}
} // namespace

namespace BoardCrowPanel {

bool begin() {
  Wire.begin(HardwareConfig::I2C_SDA_PIN, HardwareConfig::I2C_SCL_PIN);

  gPcf.pinMode(P0, OUTPUT);       // Touch RST
  gPcf.pinMode(P2, OUTPUT);       // Touch INT
  gPcf.pinMode(P3, OUTPUT);       // LCD Power
  gPcf.pinMode(P4, OUTPUT);       // LCD Reset
  gPcf.pinMode(P5, INPUT_PULLUP); // Encoder Switch
  const bool pcfOk = gPcf.begin();
  Serial.printf("[BOARD] PCF8574 init: %s\n", pcfOk ? "OK" : "FAIL");

  gPcf.digitalWrite(P3, HIGH);
  delay(80);

  // LCD reset sequence
  gPcf.digitalWrite(P4, HIGH);
  delay(60);
  gPcf.digitalWrite(P4, LOW);
  delay(100);
  gPcf.digitalWrite(P4, HIGH);
  delay(100);

  // Touch reset sequence
  gPcf.digitalWrite(P0, HIGH);
  delay(60);
  gPcf.digitalWrite(P0, LOW);
  delay(100);
  gPcf.digitalWrite(P0, HIGH);
  delay(100);
  gPcf.digitalWrite(P2, HIGH);
  delay(80);

  gPanelBus = new Arduino_SWSPI(
      GFX_NOT_DEFINED, HardwareConfig::LCD_SWSPI_CS,
      HardwareConfig::LCD_SWSPI_SCK, HardwareConfig::LCD_SWSPI_SDA, GFX_NOT_DEFINED);
  gPanelBus->begin();
  gPanelBus->sendCommand(0x01);
  delay(120);
  gPanelBus->batchOperation(const_cast<uint8_t *>(st7701_type5_init_operations), sizeof(st7701_type5_init_operations));
  gPanelBus->beginWrite();
  gPanelBus->writeCommand(0x36);
  gPanelBus->write(0x08);
  gPanelBus->endWrite();

  esp_lcd_rgb_panel_config_t panelCfg = {};
  panelCfg.clk_src = LCD_CLK_SRC_DEFAULT;
  panelCfg.timings.pclk_hz = 7000000;
  panelCfg.timings.h_res = HardwareConfig::SCREEN_WIDTH;
  panelCfg.timings.v_res = HardwareConfig::SCREEN_HEIGHT;
  panelCfg.timings.hsync_pulse_width = 4;
  panelCfg.timings.hsync_back_porch = 20;
  panelCfg.timings.hsync_front_porch = 10;
  panelCfg.timings.vsync_pulse_width = 4;
  panelCfg.timings.vsync_back_porch = 20;
  panelCfg.timings.vsync_front_porch = 10;
  panelCfg.timings.flags.hsync_idle_low = 0;
  panelCfg.timings.flags.vsync_idle_low = 0;
  panelCfg.timings.flags.de_idle_high = 0;
  panelCfg.timings.flags.pclk_active_neg = 0;
  panelCfg.timings.flags.pclk_idle_high = 0;
  panelCfg.data_width = 16;
  panelCfg.bits_per_pixel = 16;
  panelCfg.num_fbs = 1;
  panelCfg.bounce_buffer_size_px = LCD_BB_PX;
  panelCfg.psram_trans_align = 64;
  panelCfg.hsync_gpio_num = HardwareConfig::LCD_HSYNC;
  panelCfg.vsync_gpio_num = HardwareConfig::LCD_VSYNC;
  panelCfg.de_gpio_num = HardwareConfig::LCD_DE;
  panelCfg.pclk_gpio_num = HardwareConfig::LCD_PCLK;
  panelCfg.disp_gpio_num = GPIO_NUM_NC;
  panelCfg.data_gpio_nums[0] = HardwareConfig::LCD_B0;
  panelCfg.data_gpio_nums[1] = HardwareConfig::LCD_B1;
  panelCfg.data_gpio_nums[2] = HardwareConfig::LCD_B2;
  panelCfg.data_gpio_nums[3] = HardwareConfig::LCD_B3;
  panelCfg.data_gpio_nums[4] = HardwareConfig::LCD_B4;
  panelCfg.data_gpio_nums[5] = HardwareConfig::LCD_G0;
  panelCfg.data_gpio_nums[6] = HardwareConfig::LCD_G1;
  panelCfg.data_gpio_nums[7] = HardwareConfig::LCD_G2;
  panelCfg.data_gpio_nums[8] = HardwareConfig::LCD_G3;
  panelCfg.data_gpio_nums[9] = HardwareConfig::LCD_G4;
  panelCfg.data_gpio_nums[10] = HardwareConfig::LCD_G5;
  panelCfg.data_gpio_nums[11] = HardwareConfig::LCD_R0;
  panelCfg.data_gpio_nums[12] = HardwareConfig::LCD_R1;
  panelCfg.data_gpio_nums[13] = HardwareConfig::LCD_R2;
  panelCfg.data_gpio_nums[14] = HardwareConfig::LCD_R3;
  panelCfg.data_gpio_nums[15] = HardwareConfig::LCD_R4;
  panelCfg.flags.disp_active_low = 1;
  panelCfg.flags.refresh_on_demand = 0;
  panelCfg.flags.fb_in_psram = 1;
  panelCfg.flags.double_fb = 0;
  panelCfg.flags.no_fb = 0;
  panelCfg.flags.bb_invalidate_cache = 0;

  if (esp_lcd_new_rgb_panel(&panelCfg, &gPanelHandle) != ESP_OK) {
    Serial.println("[BOARD] FATAL: esp_lcd_new_rgb_panel failed");
    return false;
  }

  if constexpr (LCD_BB_PX > 0) {
    const uint8_t *rawPanel = reinterpret_cast<const uint8_t *>(gPanelHandle);
    const uint32_t seenFbSize = *reinterpret_cast<const uint32_t *>(rawPanel + RGB_OFF_FB_SIZE);
    const uint32_t seenBbSize = *reinterpret_cast<const uint32_t *>(rawPanel + RGB_OFF_BB_SIZE);
    const uint32_t seenBouncePos = *reinterpret_cast<const uint32_t *>(rawPanel + RGB_OFF_BOUNCE_POS_PX);
    const uint32_t seenEofCount = *reinterpret_cast<const uint32_t *>(rawPanel + RGB_OFF_BB_EOF_COUNT);
    gRgbStructVerified = (seenFbSize == LCD_FB_BYTES &&
                          seenBbSize == LCD_BB_BYTES &&
                          seenBouncePos == 0 &&
                          seenEofCount == 0);
    Serial.printf("[BOARD] RGB struct check: %s (fb=%u bb=%u pos=%u eof=%u)\n",
                  gRgbStructVerified ? "OK" : "MISMATCH",
                  static_cast<unsigned>(seenFbSize),
                  static_cast<unsigned>(seenBbSize),
                  static_cast<unsigned>(seenBouncePos),
                  static_cast<unsigned>(seenEofCount));
  } else {
    gRgbStructVerified = true;
    Serial.println("[BOARD] Direct PSRAM GDMA RGB mode (pclk=7MHz, no bounce buffer)");
  }

  esp_lcd_rgb_panel_event_callbacks_t cbs = {};
  cbs.on_vsync = onLcdVsyncCb;
  esp_lcd_rgb_panel_register_event_callbacks(gPanelHandle, &cbs, nullptr);

  if (esp_lcd_panel_reset(gPanelHandle) != ESP_OK ||
      esp_lcd_panel_init(gPanelHandle) != ESP_OK) {
    Serial.println("[BOARD] FATAL: esp_lcd_panel init failed");
    return false;
  }
  void *fbPtr = nullptr;
  if (esp_lcd_rgb_panel_get_frame_buffer(gPanelHandle, 1, &fbPtr) != ESP_OK || fbPtr == nullptr) {
    Serial.println("[BOARD] FATAL: esp_lcd_rgb_panel_get_frame_buffer failed");
    return false;
  }
  gFramebuffer = static_cast<uint16_t *>(fbPtr);
  memset(gFramebuffer, 0, LCD_FB_BYTES);
  Cache_WriteBack_Addr(reinterpret_cast<uint32_t>(gFramebuffer), LCD_FB_BYTES);

  const bool touchOk = gTouch.begin(&Wire, HardwareConfig::CST8XX_ADDR);
  Serial.printf("[BOARD] CST8XX touch: %s\n", touchOk ? "OK" : "NOT FOUND");

  pinMode(HardwareConfig::ENCODER_A_PIN, INPUT);
  pinMode(HardwareConfig::ENCODER_B_PIN, INPUT);

  lv_init();
  lv_tick_set_cb(millis);

  const size_t bufBytes = sizeof(uint16_t) * HardwareConfig::SCREEN_WIDTH * 24;
  gBuf1 = static_cast<uint8_t *>(heap_caps_malloc(bufBytes, MALLOC_CAP_INTERNAL | MALLOC_CAP_8BIT));
  if (!gBuf1) {
    Serial.println("[BOARD] Internal SRAM draw buffer fallback to PSRAM");
    gBuf1 = static_cast<uint8_t *>(heap_caps_malloc(bufBytes, MALLOC_CAP_SPIRAM));
  }
  if (!gBuf1) {
    Serial.println("[BOARD] FATAL: LVGL buffer alloc failed");
    return false;
  }

  gDisplay = lv_display_create(HardwareConfig::SCREEN_WIDTH, HardwareConfig::SCREEN_HEIGHT);
  lv_display_set_color_format(gDisplay, LV_COLOR_FORMAT_RGB565);
  lv_display_set_flush_cb(gDisplay, displayFlushCb);
  lv_display_set_buffers(gDisplay, gBuf1, nullptr, bufBytes, LV_DISPLAY_RENDER_MODE_PARTIAL);

  lv_indev_t *touchIndev = lv_indev_create();
  lv_indev_set_type(touchIndev, LV_INDEV_TYPE_POINTER);
  lv_indev_set_read_cb(touchIndev, touchpadReadCb);
  lv_indev_set_display(touchIndev, gDisplay);

  pinMode(HardwareConfig::BACKLIGHT_PIN, OUTPUT);
  ledcAttach(HardwareConfig::BACKLIGHT_PIN, HardwareConfig::BACKLIGHT_PWM_FREQ, HardwareConfig::BACKLIGHT_PWM_RES);
  setBacklight(gBacklightPct);

  gEncQueue = xQueueCreate(32, sizeof(EncoderEvent));
  xTaskCreatePinnedToCore(encoderSampleTask, "enc_task", 3072, nullptr, 2, &gEncTaskHandle, 1);
  gBoardReady = true;

  return true;
}

void stopForOta() {
  ledcWrite(HardwareConfig::BACKLIGHT_PIN, 0);
  if (gEncTaskHandle != nullptr) {
    vTaskSuspend(gEncTaskHandle);
  }
  if (gBoardReady) {
    const uint32_t startVsync = gLcdVsyncCount;
    const unsigned long waitStart = millis();
    while (gLcdVsyncCount == startVsync && (millis() - waitStart) < 60UL) {
      delayMicroseconds(100);
    }
  }
  LCD_CAM.lc_dma_int_ena.val = 0;
  LCD_CAM.lc_dma_int_clr.val = 0xFFFFFFFF;
  LCD_CAM.lcd_user.lcd_start = 0;
  LCD_CAM.lcd_user.lcd_dout = 0;
  delay(2);
  gBoardReady = false;
}

void beginFlashWrite() {
  if (!gBoardReady) {
    return;
  }
  if (gFlashLockDepth++ > 0) {
    return;
  }
  if (gEncTaskHandle != nullptr) {
    vTaskSuspend(gEncTaskHandle);
  }
  const uint32_t startVsync = gLcdVsyncCount;
  const unsigned long waitStart = millis();
  while (gLcdVsyncCount == startVsync && (millis() - waitStart) < 60UL) {
    delayMicroseconds(100);
  }
  ledcWrite(HardwareConfig::BACKLIGHT_PIN, 0);
  LCD_CAM.lc_dma_int_ena.val = 0;
  LCD_CAM.lc_dma_int_clr.val = 0xFFFFFFFF;
  LCD_CAM.lcd_user.lcd_start = 0;
  LCD_CAM.lcd_user.lcd_dout = 0;
  delay(2);
}

void endFlashWrite() {
  if (!gBoardReady || gFlashLockDepth <= 0) {
    return;
  }
  if (--gFlashLockDepth > 0) {
    return;
  }
  if (gPanelHandle != nullptr) {
    if constexpr (LCD_BB_PX > 0) {
      if (gRgbStructVerified) {
        uint8_t *raw = reinterpret_cast<uint8_t *>(gPanelHandle);
        *reinterpret_cast<volatile uint32_t *>(raw + RGB_OFF_BOUNCE_POS_PX) = 0;
        *reinterpret_cast<volatile uint32_t *>(raw + RGB_OFF_BB_EOF_COUNT) = 0;
      }
    }
    const uint32_t restartVsync = gLcdVsyncCount;
    esp_err_t err = esp_lcd_panel_reset(gPanelHandle);
    if (err == ESP_OK) {
      err = esp_lcd_panel_init(gPanelHandle);
    }
    if (err == ESP_OK) {
      const unsigned long settleStart = millis();
      while ((gLcdVsyncCount - restartVsync) < 2U && (millis() - settleStart) < 120UL) {
        delayMicroseconds(200);
      }
    }
    gLastLcdRestartErr = static_cast<int>(err);
  }
  setBacklight(gBacklightPct);
  if (gEncTaskHandle != nullptr) {
    vTaskResume(gEncTaskHandle);
  }
}

int getLastLcdRestartErr() {
  return gLastLcdRestartErr;
}

LcdDiagnostics getLcdDiagnostics() {
  return {gLastLcdRestartErr, gRgbStructVerified, gLcdVsyncCount, gLcdLastFrameEofs, gLcdDesyncCount};
}

void update() {
  pollEncoderButton();
  lv_timer_handler();
}

bool pollEncoderEvent(EncoderEvent &outEvent) {
  if (gEncQueue == nullptr) {
    return false;
  }
  return xQueueReceive(gEncQueue, &outEvent, 0) == pdTRUE;
}

void setBacklight(uint8_t brightnessPercent) {
  gBacklightPct = constrain(brightnessPercent, 0, 100);
  const uint8_t pwmVal = static_cast<uint8_t>((static_cast<uint16_t>(gBacklightPct) * 255U) / 100U);
  ledcWrite(HardwareConfig::BACKLIGHT_PIN, pwmVal);
}

uint8_t getBacklight() {
  return gBacklightPct;
}

void setColorSwapRB(bool enable) {
  gSwapRB = enable;
  if (gDisplay != nullptr) {
    lv_obj_invalidate(lv_screen_active());
  }
}

bool getColorSwapRB() {
  return gSwapRB;
}

const uint16_t *getFramebuffer() {
  return gFramebuffer;
}

void getTouchState(int16_t &x, int16_t &y, bool &pressed) {
  x = gLastTouchX;
  y = gLastTouchY;
  pressed = gLastTouchPressed;
}

int32_t getEncoderPosition() {
  return gEncTicks;
}

} // namespace BoardCrowPanel
