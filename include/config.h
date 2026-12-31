#pragma once

#include <stdint.h>

#ifndef GRINDCONTROL_FW_VERSION
#define GRINDCONTROL_FW_VERSION "v0.9.8"
#endif

namespace FirmwareInfo {
static constexpr const char *VERSION = GRINDCONTROL_FW_VERSION;
static constexpr const char *DEFAULT_GITHUB_REPO = "MrPsyco/GrindControl";
static constexpr const char *DEFAULT_OTA_CHANNEL = "stable";
} // namespace FirmwareInfo

// Hardware pins - Elecrow CrowPanel 2.1" HMI ESP32-S3 Rotary Display (480x480)
namespace HardwareConfig {
static constexpr uint16_t SCREEN_WIDTH = 480;
static constexpr uint16_t SCREEN_HEIGHT = 480;
static constexpr uint16_t DISPLAY_ROTATION_DEG = 270;

static constexpr int I2C_SDA_PIN = 38;
static constexpr int I2C_SCL_PIN = 39;
static constexpr int PCF8574_ADDR = 0x21;
static constexpr int CST8XX_ADDR = 0x15;

static constexpr int BACKLIGHT_PIN = 6;
static constexpr int BACKLIGHT_PWM_FREQ = 20000;
static constexpr int BACKLIGHT_PWM_RES = 8;

static constexpr int ENCODER_A_PIN = 42;
static constexpr int ENCODER_B_PIN = 4;

// ST7701S 3-wire 9-bit SWSPI init bus
static constexpr int LCD_SWSPI_CS = 16;
static constexpr int LCD_SWSPI_SCK = 2;
static constexpr int LCD_SWSPI_SDA = 1;

// ST7701S RGB interface
static constexpr int LCD_DE = 40;
static constexpr int LCD_VSYNC = 7;
static constexpr int LCD_HSYNC = 15;
static constexpr int LCD_PCLK = 41;
static constexpr int LCD_R0 = 46;
static constexpr int LCD_R1 = 3;
static constexpr int LCD_R2 = 8;
static constexpr int LCD_R3 = 18;
static constexpr int LCD_R4 = 17;
static constexpr int LCD_G0 = 14;
static constexpr int LCD_G1 = 13;
static constexpr int LCD_G2 = 12;
static constexpr int LCD_G3 = 11;
static constexpr int LCD_G4 = 10;
static constexpr int LCD_G5 = 9;
static constexpr int LCD_B0 = 5;
static constexpr int LCD_B1 = 45;
static constexpr int LCD_B2 = 48;
static constexpr int LCD_B3 = 47;
static constexpr int LCD_B4 = 21;

// 4-pin external UART JST header (Note: GPIO 43 is shared with onboard LED; do NOT drive LED PWM if UART is used)
static constexpr int SERVO_UART_TX = 43;
static constexpr int SERVO_UART_RX = 44;
static constexpr uint32_t SERVO_UART_BAUD = 38400;
} // namespace HardwareConfig

namespace GrinderMechanics {
static constexpr float MIN_SETTING = 0.0f;
static constexpr float DEFAULT_MAX_SETTING = 90.0f;
static constexpr float MIN_MAX_SETTING = 90.0f;
static constexpr float LIMIT_MAX_SETTING = 180.0f;
static constexpr uint8_t DEFAULT_MOTOR_SPEED = 10;
static constexpr uint8_t MIN_MOTOR_SPEED = 1;
static constexpr uint8_t MAX_MOTOR_SPEED = 40;
static constexpr float DEFAULT_BACKLASH_UNITS = 0.8f;
static constexpr float MIN_BACKLASH_UNITS = 0.0f;
static constexpr float MAX_BACKLASH_UNITS = 3.0f;
static constexpr float FAST_STEP = 2.5f;
static constexpr float COARSE_STEP = 1.0f;
static constexpr float FINE_STEP = 0.1f;

// Mechanical defaults for CF64V V3 CAD (configurable in Web-UI/NVS for universal grinders)
static constexpr float DEFAULT_RING_TEETH = 110.0f;
static constexpr float MIN_RING_TEETH = 20.0f;
static constexpr float MAX_RING_TEETH = 300.0f;
static constexpr float DEFAULT_PULLEY_TEETH = 20.0f;
static constexpr float MIN_PULLEY_TEETH = 10.0f;
static constexpr float MAX_PULLEY_TEETH = 80.0f;
static constexpr float DEFAULT_DIAL_UNITS_PER_REV = 120.0f; // CF64V: 0..90 = 270 deg -> 360 deg = 120 units
static constexpr float MIN_DIAL_UNITS_PER_REV = 10.0f;
static constexpr float MAX_DIAL_UNITS_PER_REV = 360.0f;
static constexpr bool DEFAULT_INVERT_MOTOR_DIR = true;      // CF64V dial: CCW = coarser (+), CW = finer (-)

static constexpr float BELT_RATIO = DEFAULT_RING_TEETH / DEFAULT_PULLEY_TEETH; // 5.5 motor turns per 1 full dial revolution
static constexpr int32_t MICROSTEPS_PER_REV = 3200; // 200 * 16 microsteps
static constexpr float DIAL_UNITS_PER_REV = DEFAULT_DIAL_UNITS_PER_REV;
static constexpr bool INVERT_MOTOR_DIR = DEFAULT_INVERT_MOTOR_DIR;
static constexpr float STEPS_PER_UNIT = (BELT_RATIO * MICROSTEPS_PER_REV) / DIAL_UNITS_PER_REV;
// Default mechanical thread pitch (mm per 90-unit revolution, configurable via Web-UI/NVS)
static constexpr float DEFAULT_THREAD_PITCH_MM = 0.75f;
static constexpr float MIN_THREAD_PITCH_MM = 0.30f;
static constexpr float MAX_THREAD_PITCH_MM = 2.00f;

// Honest Coffee Guide Turin CF64V estimated particle size range (dial 0 -> 135 um, dial 90 -> 870 um)
static constexpr float PARTICLE_REF_DIAL = 90.0f;
static constexpr float PARTICLE_MIN_UM = 135.0f;
static constexpr float PARTICLE_MAX_UM = 870.0f;
} // namespace GrinderMechanics

namespace NetworkDefaults {
static constexpr const char *MDNS_HOSTNAME = "grindcontrol";
static constexpr const char *SETUP_AP_SSID = "GrindControl-Setup";
static constexpr const char *DEFAULT_GAGGIMATE_HOST = "gaggimate.local";
static constexpr uint16_t DEFAULT_GAGGIMATE_PORT = 80;
} // namespace NetworkDefaults
