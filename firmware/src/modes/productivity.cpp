#include "productivity.h"
#include "../config.h"
#include "../app_state.h"
#include "../display/gfx_primitives.h"
#include "../animation/themes.h"
#include <cstdio>

static const char* kFocusQuotes[] = {
    "STAY IN FLOW",
    "SHIP IT",
    "DEEP WORK",
    "ONE STEP AT A TIME",
    "BUILD GREAT THINGS",
    "FOCUS & BREATHE"
};
static constexpr int kNumQuotes = sizeof(kFocusQuotes) / sizeof(kFocusQuotes[0]);

const char* getFocusQuote(uint32_t index) {
    return kFocusQuotes[index % kNumQuotes];
}

// ---------- Pomodoro ----------

void pomoApplyPreset(PomodoroState& ps, uint8_t presetIdx) {
    uint8_t idx = presetIdx & 1;
    ps.phase = PomoPhase::IDLE;
    ps.running = false;
    ps.totalSec = static_cast<uint32_t>(POMO_FOCUS_MIN[idx]) * 60UL;
    ps.remainingSec = ps.totalSec;
}

void pomoToggle(PomodoroState& ps, uint32_t nowMs) {
    if (ps.phase == PomoPhase::IDLE) {
        ps.phase = PomoPhase::FOCUS;
        ps.totalSec = static_cast<uint32_t>(POMO_FOCUS_MIN[AppState.cfg.pomoPreset & 1]) * 60UL;
        ps.remainingSec = ps.totalSec;
        ps.running = true;
        ps.lastTickMs = nowMs;
    } else {
        ps.running = !ps.running;
        if (ps.running) ps.lastTickMs = nowMs;
    }
}

void pomoReset(PomodoroState& ps) {
    pomoApplyPreset(ps, AppState.cfg.pomoPreset);
}

bool pomoUpdate(
    PomodoroState& ps, uint32_t nowMs,
    const struct tm& localTime, bool timeValid,
    bool& enteredFocusOut, bool& enteredBreakOut
) {
    enteredFocusOut = false;
    enteredBreakOut = false;
    if (!ps.running || ps.phase == PomoPhase::IDLE) return false;
    if (nowMs - ps.lastTickMs < 1000) return false;

    uint32_t ticks = (nowMs - ps.lastTickMs) / 1000;
    ps.lastTickMs += ticks * 1000;

    if (ticks < ps.remainingSec) {
        ps.remainingSec -= ticks;
        return false;
    }

    // Phase completed!
    ps.remainingSec = 0;
    uint8_t idx = AppState.cfg.pomoPreset & 1;
    if (ps.phase == PomoPhase::FOCUS) {
        uint32_t todayKey = AppState.dateKeyFromTm(&localTime, timeValid);
        applyCompletedFocusSession(
            todayKey,
            AppState.cfg.lastFocusDateKey,
            AppState.cfg.todayFocusCount,
            AppState.cfg.streakDays,
            AppState.cfg.totalFocusSessions
        );
        AppState.saveStats();

        ps.phase = PomoPhase::BREAK;
        ps.totalSec = static_cast<uint32_t>(POMO_BREAK_MIN[idx]) * 60UL;
        ps.remainingSec = ps.totalSec;
        ps.running = true;
        enteredBreakOut = true;
        return true;
    } else {
        ps.phase = PomoPhase::FOCUS;
        ps.totalSec = static_cast<uint32_t>(POMO_FOCUS_MIN[idx]) * 60UL;
        ps.remainingSec = ps.totalSec;
        ps.running = true;
        enteredFocusOut = true;
        return false;
    }
}

void drawPomodoroScreen(const PomodoroState& ps, uint32_t nowMs, const ColorTheme& th) {
    bool isBreak = (ps.phase == PomoPhase::BREAK);
    bool blinkOff = (ps.phase != PomoPhase::IDLE && !ps.running && ((nowMs / 450) % 2));
    uint16_t ringC = isBreak ? th.accent2 : (ps.phase == PomoPhase::FOCUS ? th.accent : th.muted);

    float frac = ps.totalSec ? static_cast<float>(ps.remainingSec) / static_cast<float>(ps.totalSec) : 0.0f;
    Gfx::ring(0, 360, 119, 109, th.track);
    if (!blinkOff && frac > 0.0f) {
        Gfx::ring(270, 270 + 360.0f * frac, 119, 109, ringC);
    }

    uint8_t idx = AppState.cfg.pomoPreset & 1;
    char hdr[20];
    if (ps.phase == PomoPhase::IDLE) snprintf(hdr, sizeof(hdr), "FOCUS %u/%u", POMO_FOCUS_MIN[idx], POMO_BREAK_MIN[idx]);
    else if (ps.phase == PomoPhase::FOCUS) snprintf(hdr, sizeof(hdr), "DEEP FOCUS");
    else snprintf(hdr, sizeof(hdr), "REST BREAK");
    Gfx::textC(hdr, SCREEN_CX, 48, 2, ringC);

    if (!blinkOff) {
        uint32_t m = ps.remainingSec / 60;
        uint32_t s = ps.remainingSec % 60;
        Gfx::digits4(static_cast<int>(m), static_cast<int>(s), SCREEN_CX, 84, 34, 62, 9, th.ink, true, false);
    }

    // Today's session dots (up to 8 dots visible)
    int dotCount = AppState.cfg.todayFocusCount;
    if (dotCount > 8) dotCount = 8;
    if (dotCount > 0) {
        int x0 = SCREEN_CX - ((dotCount - 1) * 12) / 2;
        for (int i = 0; i < dotCount; i++) {
            Gfx::canvas()->fillCircle(x0 + i * 12, 164, 4, th.green);
        }
    } else {
        Gfx::textC(getFocusQuote(nowMs / 10000), SCREEN_CX, 164, 1, th.muted);
    }

    char stats[28];
    snprintf(stats, sizeof(stats), "TODAY %u  STREAK %ud", AppState.cfg.todayFocusCount, AppState.cfg.streakDays);
    Gfx::textC(stats, SCREEN_CX, 184, 1, th.ink);

    const char* hint = (ps.phase == PomoPhase::IDLE)
        ? "tap: start  3s: 25/50"
        : (ps.running ? "tap: pause  3s: reset" : "tap: resume  3s: reset");
    Gfx::textC(hint, SCREEN_CX, 204, 1, th.muted);
}

// ---------- Quick Timer ----------

uint32_t timerLeftMs(const TimerState& ts, uint32_t nowMs) {
    if (ts.paused) return ts.leftAtPauseMs;
    return (static_cast<int32_t>(ts.endMs - nowMs) > 0) ? (ts.endMs - nowMs) : 0;
}

void timerStart(TimerState& ts, uint8_t optIdx, uint32_t nowMs) {
    uint8_t m = TIMER_OPTIONS[optIdx % NUM_TIMER_OPTIONS];
    ts.totalMs = static_cast<uint32_t>(m) * 60000UL;
    ts.endMs = nowMs + ts.totalMs;
    ts.paused = false;
}

void drawTimerSetScreen(const TimerState& ts, uint8_t optIdx, bool btnDown, uint32_t nowMs, const ColorTheme& th) {
    Gfx::textC("TIMER", SCREEN_CX, 48, 2, th.accent);
    int m = TIMER_OPTIONS[optIdx % NUM_TIMER_OPTIONS];
    if (m >= 10) {
        Gfx::seg7(72, 76, 42, 72, 10, m / 10, th.ink);
        Gfx::seg7(126, 76, 42, 72, 10, m % 10, th.ink);
    } else {
        Gfx::seg7(99, 76, 42, 72, 10, m, th.ink);
    }
    Gfx::textC("MIN", SCREEN_CX, 166, 2, th.muted);
    Gfx::statusDots(SCREEN_CX, 188, NUM_TIMER_OPTIONS, optIdx % NUM_TIMER_OPTIONS, 16, th.accent, th.muted);
    Gfx::textC("tap: change (auto start)", SCREEN_CX, 206, 1, th.muted);

    float p = btnDown ? 0.0f : static_cast<float>(nowMs - ts.lastSetTapMs) / static_cast<float>(TIMER_START_DELAY_MS);
    if (p > 1.0f) p = 1.0f;
    Gfx::ring(0, 360, 119, 111, th.track);
    Gfx::ring(270, 270 + 360.0f * p, 119, 111, th.green);
}

void drawTimerRunScreen(const TimerState& ts, uint8_t optIdx, uint32_t nowMs, const ColorTheme& th) {
    uint32_t left = timerLeftMs(ts, nowMs);
    float f = ts.totalMs ? static_cast<float>(left) / static_cast<float>(ts.totalMs) : 0.0f;
    bool blinkOff = ts.paused && ((nowMs / 400) % 2);
    uint16_t c = (f > 0.5f) ? th.green : ((f > 0.2f) ? th.gold : th.danger);
    if (left < 10000 && !ts.paused && ((nowMs / 250) % 2)) c = th.ink;

    Gfx::ring(0, 360, 119, 109, th.track);
    if (!blinkOff) Gfx::ring(270, 270 + 360.0f * f, 119, 109, c);
    Gfx::textC("TIMER", SCREEN_CX, 48, 2, th.accent);

    uint32_t s = (left + 999) / 1000;
    if (!blinkOff) Gfx::digits4(static_cast<int>(s / 60), static_cast<int>(s % 60), SCREEN_CX, 84, 34, 62, 9, th.ink, true, false);

    char b[20];
    if (ts.paused) Gfx::textC("PAUSED", SCREEN_CX, 170, 2, th.accent2);
    else {
        snprintf(b, sizeof(b), "OF %u MIN", TIMER_OPTIONS[optIdx % NUM_TIMER_OPTIONS]);
        Gfx::textC(b, SCREEN_CX, 170, 2, th.muted);
    }
    Gfx::textC(ts.paused ? "tap: resume" : "tap: pause", SCREEN_CX, 200, 1, th.muted);
}

void drawTimerDoneOverlay(uint32_t nowMs, const ColorTheme& th) {
    Gfx::ring(0, 360, 119, 109, ((nowMs / 280) % 2) ? th.gold : th.green);
    Gfx::pillBadge("TIME UP!", SCREEN_CX, 196, 2, th.surface, th.green, th.green);
}

// ---------- Stopwatch ----------

uint32_t swElapsedMs(const StopwatchState& sw, uint32_t nowMs) {
    return sw.accumMs + (sw.running ? (nowMs - sw.startMs) : 0);
}

void drawStopwatchScreen(const StopwatchState& sw, uint32_t nowMs, const ColorTheme& th) {
    uint32_t e = swElapsedMs(sw, nowMs);
    Gfx::ring(0, 360, 119, 109, th.track);
    Gfx::ring(270, 270 + 360.0f * (e % 60000) / 60000.0f, 119, 109, sw.running ? th.accent : th.muted);
    Gfx::textC("STOPWATCH", SCREEN_CX, 48, 2, th.accent);

    uint32_t sec = e / 1000;
    if (sec < 3600) {
        Gfx::digits4(static_cast<int>(sec / 60), static_cast<int>(sec % 60), SCREEN_CX, 76, 34, 62, 9, th.ink, true, false);
        int cs = static_cast<int>((e / 10) % 100);
        Gfx::seg7(98, 150, 18, 30, 5, cs / 10, th.accent2);
        Gfx::seg7(122, 150, 18, 30, 5, cs % 10, th.accent2);
    } else {
        Gfx::digits4(static_cast<int>(sec / 3600), static_cast<int>((sec / 60) % 60), SCREEN_CX, 76, 34, 62, 9, th.ink, true, false);
        int s = static_cast<int>(sec % 60);
        Gfx::seg7(98, 150, 18, 30, 5, s / 10, th.accent2);
        Gfx::seg7(122, 150, 18, 30, 5, s % 10, th.accent2);
    }
    const char* hint = sw.running ? "tap: stop" : (e ? "tap: go  3s: reset" : "tap: start");
    Gfx::textC(hint, SCREEN_CX, 202, 1, th.muted);
}

// ---------- Box Breathing (4-4-4-4) ----------

void drawBreatheScreen(const BreatheState& br, uint32_t nowMs, const ColorTheme& th) {
    uint32_t elapsed = br.running ? (nowMs - br.startMs) : br.pauseElapsedMs;
    BreatheFrame bf = computeBoxBreath(elapsed, BREATHE_PHASE_SEC);

    uint16_t c = (bf.phase == 0) ? th.accent :
                 (bf.phase == 1) ? th.gold :
                 (bf.phase == 2) ? th.green : th.muted;

    Gfx::ring(0, 360, 119, 113, th.track);
    Gfx::ring(270, 270 + 360.0f * bf.progress, 119, 113, c);

    // Expanding/contracting serene halo circles
    int outerR = static_cast<int>(30.0f + 44.0f * bf.radiusScale);
    int innerR = static_cast<int>(outerR * 0.68f);
    Gfx::canvas()->fillCircle(SCREEN_CX, SCREEN_CY - 4, outerR, lerp565(th.bg, c, 0.25f));
    Gfx::canvas()->fillCircle(SCREEN_CX, SCREEN_CY - 4, innerR, lerp565(th.bg, c, 0.50f));
    Gfx::canvas()->drawCircle(SCREEN_CX, SCREEN_CY - 4, outerR, c);

    int secLeft = BREATHE_PHASE_SEC - static_cast<int>(bf.progress * BREATHE_PHASE_SEC);
    if (secLeft < 1) secLeft = 1;
    if (secLeft > 99) secLeft = 99;
    char cnt[12];
    snprintf(cnt, sizeof(cnt), "%d", secLeft);
    Gfx::textC(br.running ? bf.label : "PAUSED", SCREEN_CX, 44, 2, c);
    Gfx::textC(cnt, SCREEN_CX, SCREEN_CY - 4, 3, th.highlight);

    char cyc[20];
    snprintf(cyc, sizeof(cyc), "CYCLE %u", bf.cycle + 1);
    Gfx::textC(cyc, SCREEN_CX, 190, 1, th.muted);
    Gfx::textC("tap: pause  3s: reset", SCREEN_CX, 206, 1, th.muted);
}
