#pragma once

#include <stdint.h>
#include <ctime>
#include "../types.h"
#include "../animation/eye_physics.h"

// Pomodoro Focus State Machine (25/5 or 50/10 cycles + Aura Sync + daily streak)
struct PomodoroState {
    PomoPhase phase = PomoPhase::IDLE;
    bool running = false;
    uint32_t totalSec = 25 * 60;
    uint32_t remainingSec = 25 * 60;
    uint32_t lastTickMs = 0;
};

struct TimerState {
    uint32_t totalMs = 0;
    uint32_t endMs = 0;
    uint32_t leftAtPauseMs = 0;
    uint32_t lastSetTapMs = 0;
    bool paused = false;
};

struct StopwatchState {
    bool running = false;
    uint32_t startMs = 0;
    uint32_t accumMs = 0;
};

struct BreatheState {
    bool running = true;
    uint32_t startMs = 0;
    uint32_t pauseElapsedMs = 0;
};

// Pomodoro actions
void pomoApplyPreset(PomodoroState& ps, uint8_t presetIdx);
void pomoToggle(PomodoroState& ps, uint32_t nowMs);
void pomoReset(PomodoroState& ps);
// Returns true if a focus session just completed (triggers Victory + Aura break sync!)
bool pomoUpdate(PomodoroState& ps, uint32_t nowMs, const struct tm& localTime, bool timeValid, bool& enteredFocusOut, bool& enteredBreakOut);
void drawPomodoroScreen(const PomodoroState& ps, uint32_t nowMs, const ColorTheme& th);

// Quick Timer actions & UI
uint32_t timerLeftMs(const TimerState& ts, uint32_t nowMs);
void timerStart(TimerState& ts, uint8_t optIdx, uint32_t nowMs);
void drawTimerSetScreen(const TimerState& ts, uint8_t optIdx, bool btnDown, uint32_t nowMs, const ColorTheme& th);
void drawTimerRunScreen(const TimerState& ts, uint8_t optIdx, uint32_t nowMs, const ColorTheme& th);
void drawTimerDoneOverlay(uint32_t nowMs, const ColorTheme& th);

// Stopwatch actions & UI
uint32_t swElapsedMs(const StopwatchState& sw, uint32_t nowMs);
void drawStopwatchScreen(const StopwatchState& sw, uint32_t nowMs, const ColorTheme& th);

// Box Breathing (4-4-4-4) UI
void drawBreatheScreen(const BreatheState& br, uint32_t nowMs, const ColorTheme& th);

// Rotating micro-quote helper
const char* getFocusQuote(uint32_t index);
