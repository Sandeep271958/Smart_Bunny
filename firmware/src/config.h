#pragma once

#include <Arduino.h>

// =============================================================================
// SMART BUNNY - FIRMWARE METADATA
// =============================================================================
#define SMART_BUNNY_VERSION "1.0.0"
#define SMART_BUNNY_HOSTNAME "smart-bunny"

// =============================================================================
// HARDWARE PIN DEFINITIONS (ESCLabs Bunny Buddy Kit - ESP32-C3 SuperMini)
// =============================================================================
#define TFT_SCK     4   // Display SCL -> GPIO 4
#define TFT_MOSI    6   // Display SDA -> GPIO 6
#define TFT_RST     1   // Display RES -> GPIO 1
#define TFT_DC      5   // Display DC  -> GPIO 5
#define TFT_CS      10  // Display CS  -> GPIO 10
#define TFT_BL      3   // Display BLK -> GPIO 3 (PWM backlight)

#define FACE_BTN    0   // 6x6 tactile button on head -> GPIO 0 to GND (active LOW)
#define BOOT_BTN    9   // On-board BOOT button -> GPIO 9 to GND (active LOW)

// =============================================================================
// DISPLAY CANVAS GEOMETRY (GC9A01 1.28" 240x240 Round TFT)
// =============================================================================
// Skip top 2 and bottom 2 pixel rows (hidden by round glass bezel):
// 240 x 236 x 2 bytes = 113,280 bytes contiguous RAM, leaving room for WiFi
// on ESP32-C3 without PSRAM.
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
constexpr uint32_t BTN_VLONG_MS         = 3000;  // Hold 3s = secondary action (fires while held)

constexpr uint32_t AUTO_CYCLE_MS        = 8000;  // Auto expression rotation interval
constexpr uint32_t IDLE_SLEEP_MS        = 5UL * 60UL * 1000UL;   // Sleepy after 5 min idle
constexpr uint32_t TIMER_START_DELAY_MS = 3000;  // Quick timer auto-starts 3s after tap
constexpr uint32_t HYDRATE_NUDGE_MS     = 45UL * 60UL * 1000UL;  // Hydration/stretch nudge every 45m
constexpr uint32_t HYDRATE_SHOW_MS      = 12000; // Nudge toast duration
constexpr uint32_t FACE_BADGE_MS        = 1300;  // Brief expression name pill after tap

constexpr uint32_t WIFI_START_DELAY_MS  = 3500;  // Boot face displays smoothly before WiFi starts
constexpr uint32_t WEATHER_REFRESH_MS   = 15UL * 60UL * 1000UL;  // Open-Meteo / OWM refresh (15m)
constexpr uint32_t AURA_POLL_MS         = 4000;  // Poll Aura Studio state every 4s

constexpr uint8_t BL_NORMAL             = 245;
constexpr uint8_t BL_DIM_SLEEPY         = 65;
constexpr uint8_t BL_DIM_NIGHT          = 55;

// Quick Timer options in minutes
constexpr uint8_t TIMER_OPTIONS[] = {1, 3, 5, 10, 15};
constexpr int NUM_TIMER_OPTIONS   = sizeof(TIMER_OPTIONS) / sizeof(TIMER_OPTIONS[0]);

// Pomodoro presets: focus minutes / break minutes
constexpr uint8_t POMO_FOCUS_MIN[2] = {25, 50};
constexpr uint8_t POMO_BREAK_MIN[2] = {5, 10};

// Box breathing phase duration (seconds): Inhale, Hold, Exhale, Hold
constexpr uint8_t BREATHE_PHASE_SEC = 4;

// Target frame interval (33ms ~ 30 FPS over 40MHz SPI for rock-solid smooth motion)
constexpr uint32_t FRAME_INTERVAL_MS = 28;
