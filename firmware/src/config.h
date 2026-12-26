#pragma once

#include <Arduino.h>

// =============================================================================
// SMART BUNNY - FIRMWARE METADATA
// =============================================================================
#define SMART_BUNNY_VERSION "2.3.0"
#define SMART_BUNNY_HOSTNAME "smart-bunny"

// =============================================================================
// HARDWARE PIN DEFINITIONS (ESP32-C3 SuperMini + GC9A01 1.28" Round TFT)
// =============================================================================
#define TFT_SCK     4   // Display SCL -> GPIO 4
#define TFT_MOSI    6   // Display SDA -> GPIO 6
#define TFT_RST     1   // Display RES -> GPIO 1
#define TFT_DC      5   // Display DC  -> GPIO 5
#define TFT_CS      10  // Display CS  -> GPIO 10
#define TFT_BL      3   // Display BLK -> GPIO 3 (PWM backlight)

#define FACE_BTN    0   // 6x6 tactile button on head -> GPIO 0 to GND (active LOW)
#define BOOT_BTN    9   // On-board BOOT button -> GPIO 9 to GND (active LOW)

// Optional capacitive touch sensors behind the case (1x or 2x TTP223 modules).
// - Touch 1 (Left cheek / Forehead): GPIO 7 (non-strapping, completely free).
// - Touch 2 (Right cheek, optional): GPIO 20 (UART0 RX, unused with USB-CDC; avoid GPIO 21 TX!).
// Power BOTH modules strictly from 3V3 (ESP32-C3 GPIOs are NOT 5V-tolerant).
#define DEFAULT_TOUCH_PIN          7
#define DEFAULT_TOUCH_ENABLED      false
#define DEFAULT_TOUCH_ACTIVE_HIGH  true

#define DEFAULT_TOUCH2_PIN         20
#define DEFAULT_TOUCH2_ENABLED     false
#define DEFAULT_TOUCH2_ACTIVE_HIGH true

// =============================================================================
// DISPLAY CANVAS GEOMETRY (GC9A01 1.28" 240x240 Round TFT)
// =============================================================================
constexpr int LCD_W      = 240;
constexpr int LCD_H      = 240;
constexpr int CANVAS_H   = 236;
constexpr int CANVAS_Y   = 2;
constexpr int SCREEN_CX  = 120;
constexpr int SCREEN_CY  = 120 - CANVAS_Y;  // Screen center in canvas coords

// =============================================================================
// TIMING & INTERACTION TUNING
// =============================================================================
constexpr uint32_t BTN_DEBOUNCE_MS      = 30;
constexpr uint32_t BTN_LONG_MS          = 650;   // Hold 0.65s+ & release = next mode
constexpr uint32_t BTN_VLONG_MS         = 3000;  // Hold 3s = secondary action

constexpr uint32_t AUTO_CYCLE_MS        = 9000;
constexpr uint32_t IDLE_SLEEP_MS        = 5UL * 60UL * 1000UL;
constexpr uint32_t TIMER_START_DELAY_MS = 3000;
constexpr uint32_t HYDRATE_NUDGE_MS     = 45UL * 60UL * 1000UL;
constexpr uint32_t HYDRATE_SHOW_MS      = 12000;
constexpr uint32_t FACE_BADGE_MS        = 1300;
constexpr uint32_t MODE_HUD_MS          = 1800;  // Brief top breadcrumb arc after mode change
constexpr uint32_t PAGE_TRANSITION_MS   = 290;   // Smooth spring-iris mode wipe duration
constexpr uint32_t THEME_FADE_MS        = 340;
constexpr uint32_t TOUCH_PEEK_MS        = 3200;  // Weather + room status peek toast duration

constexpr uint32_t WIFI_START_DELAY_MS  = 3500;
constexpr uint32_t WEATHER_REFRESH_MS   = 15UL * 60UL * 1000UL;
constexpr uint32_t AURA_POLL_MS         = 4000;  // HTTP fallback interval when WS unavailable
constexpr uint32_t AURA_WS_PING_MS      = 20000; // App-layer getState keepalive
constexpr uint32_t AURA_WS_TIMEOUT_MS   = 8000;  // Reconnect if hub silent after keepalive

constexpr uint8_t BL_NORMAL             = 245;
constexpr uint8_t BL_DIM_SLEEPY         = 96;
constexpr uint8_t BL_DIM_NIGHT          = 78;

// Quick Timer options in minutes
constexpr uint8_t TIMER_OPTIONS[] = {1, 3, 5, 10, 15};
constexpr int NUM_TIMER_OPTIONS   = sizeof(TIMER_OPTIONS) / sizeof(TIMER_OPTIONS[0]);

// Pomodoro presets: focus minutes / break minutes
constexpr uint8_t POMO_FOCUS_MIN[2] = {25, 50};
constexpr uint8_t POMO_BREAK_MIN[2] = {5, 10};

constexpr uint8_t BREATHE_PHASE_SEC = 4;
constexpr uint32_t FRAME_INTERVAL_MS = 28;
