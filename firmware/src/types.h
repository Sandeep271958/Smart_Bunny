#pragma once

#include <stdint.h>

// =============================================================================
// PURE C++ SHARED TYPES (No Arduino dependency -> host-testable!)
// =============================================================================

enum class AppMode : uint8_t {
    FACES = 0,
    CLOCK,
    FOCUS,      // Pomodoro 25/5 or 50/10
    AURA,       // Aura Studio room scene dial
    TIMER_SET,
    TIMER_RUN,
    TIMER_DONE,
    STOPWATCH,
    BREATHE,    // Box breathing 4-4-4-4
    THEME,
    MODE_COUNT
};

enum class BtnEvent : uint8_t {
    NONE = 0,
    SHORT,
    LONG,
    VLONG
};

enum class ClockView : uint8_t {
    DIGITAL_FACE = 0,
    ANALOG_FACE,
    HYBRID_FACE, // Time on top + reactive bunny eyes peeking below
    VIEW_COUNT
};

enum class PomoPhase : uint8_t {
    IDLE = 0,
    FOCUS,
    BREAK
};

enum class ExprId : uint8_t {
    CHILL = 0,
    HAPPY,
    LAUGH,
    LOVE,
    WINK,
    CURIOUS,
    SURPRISED,
    STARSTRUCK,
    SLEEPY,
    SHY,
    ANGRY,
    DIZZY,
    SUSPICIOUS,
    SAD,
    DEEP_FOCUS,
    LATE_NIGHT,
    CAFFEINE,
    VICTORY,
    CARROT,
    EXPR_COUNT
};

enum class ThemeId : uint8_t {
    OBSIDIAN = 0,   // Matte dark + electric cyan / amber / coral (default)
    AMBER,          // Warm espresso study desk
    CYBER,          // Pitch black + neon magenta / cyan
    PINK,           // ESCLabs classic pastel pink
    LILAC,          // Soft lavender
    MINT,           // Fresh mint
    SKY,            // Crisp sky blue
    MONO,           // High-contrast monochrome
    THEME_COUNT
};

struct ColorTheme {
    const char* name;
    bool darkBg;
    uint16_t bg;
    uint16_t eye;
    uint16_t eyeCore;
    uint16_t accent;
    uint16_t accent2;
    uint16_t ink;
    uint16_t muted;
    uint16_t track;
    uint16_t nose;
    uint16_t blush;
    uint16_t heart;
    uint16_t gold;
    uint16_t green;
    uint16_t danger;
    uint16_t tear;
    uint16_t carrot;
    uint16_t carrotDark;
    uint16_t leaf;
    uint16_t surface;
    uint16_t highlight;
};

struct AuraScene {
    const char* id;
    const char* label;
    bool masterOn;
    uint8_t masterBri;
    int8_t contrast;
    const char* deskHex;
    uint8_t deskBri;
    const char* deskEffect;
    uint8_t deskSpeed;
    uint8_t deskIntensity;
    uint8_t wizBri;
    const char* wizMode;   // "rgb" or "cct"
    const char* wizHex;
    uint16_t wizKelvin;
    uint16_t swatch565;    // Ring/UI preview color
};

// Pure helper: RGB888 -> RGB565
constexpr uint16_t rgb565(uint8_t r, uint8_t g, uint8_t b) {
    return static_cast<uint16_t>(((r & 0xF8) << 8) | ((g & 0xFC) << 3) | (b >> 3));
}

// Pure helper: Night mode window check supporting midnight wrap-around (e.g. 23 -> 7)
inline bool isHourInWindow(int hour, int startHour, int endHour) {
    if (startHour == endHour) return false;
    hour = ((hour % 24) + 24) % 24;
    startHour = ((startHour % 24) + 24) % 24;
    endHour = ((endHour % 24) + 24) % 24;
    if (startHour < endHour) {
        return hour >= startHour && hour < endHour;
    }
    return hour >= startHour || hour < endHour;
}

// Pure helper: Update daily focus streak on a completed Pomodoro session
// dateKey format: YYYYMMDD (e.g. 20261224), prevDateKey = 0 if never recorded
// Returns true if date rolled over (session count reset to 1 for new day)
inline bool applyCompletedFocusSession(
    uint32_t todayKey,
    uint32_t& lastDateKey,
    uint16_t& todaySessions,
    uint16_t& streakDays,
    uint32_t& totalSessions
) {
    totalSessions++;
    if (todayKey == 0) {
        todaySessions++;
        return false;
    }
    if (lastDateKey == todayKey) {
        todaySessions++;
        return false;
    }
    // Check whether todayKey is exactly the day after lastDateKey
    auto isNextDay = [](uint32_t prev, uint32_t curr) -> bool {
        if (prev == 0 || curr <= prev) return false;
        int py = static_cast<int>(prev / 10000);
        int pm = static_cast<int>((prev / 100) % 100);
        int pd = static_cast<int>(prev % 100);
        auto isLeap = [](int y) { return (y % 4 == 0 && y % 100 != 0) || (y % 400 == 0); };
        static const int dim[12] = {31,28,31,30,31,30,31,31,30,31,30,31};
        int daysInMonth = (pm == 2 && isLeap(py)) ? 29 : ((pm >= 1 && pm <= 12) ? dim[pm - 1] : 31);
        pd++;
        if (pd > daysInMonth) {
            pd = 1;
            pm++;
            if (pm > 12) { pm = 1; py++; }
        }
        uint32_t expected = static_cast<uint32_t>(py * 10000 + pm * 100 + pd);
        return expected == curr;
    };

    if (isNextDay(lastDateKey, todayKey)) {
        streakDays = static_cast<uint16_t>(streakDays + 1);
    } else {
        streakDays = 1;
    }
    lastDateKey = todayKey;
    todaySessions = 1;
    return true;
}

// Pure helper: Box breathing phase calculation (0=INHALE, 1=HOLD, 2=EXHALE, 3=HOLD)
struct BreatheFrame {
    uint8_t phase;      // 0..3
    float progress;     // 0..1 within current phase
    float radiusScale;  // 0.35 (contracted) .. 1.0 (expanded)
    uint16_t cycle;     // completed full cycles
    const char* label;
};

inline BreatheFrame computeBoxBreath(uint32_t elapsedMs, uint8_t phaseSec = 4) {
    uint32_t pMs = static_cast<uint32_t>(phaseSec) * 1000UL;
    uint32_t fullMs = pMs * 4UL;
    uint16_t cycle = static_cast<uint16_t>(elapsedMs / fullMs);
    uint32_t inCycle = elapsedMs % fullMs;
    uint8_t phase = static_cast<uint8_t>(inCycle / pMs);
    float p = static_cast<float>(inCycle % pMs) / static_cast<float>(pMs);
    // Smooth cosine easing
    float ease = 0.5f - 0.5f * __builtin_cosf(p * 3.14159265f);
    float scale = 0.38f;
    const char* label = "INHALE";
    switch (phase) {
        case 0: scale = 0.38f + 0.62f * ease; label = "INHALE"; break;
        case 1: scale = 1.00f;                label = "HOLD";   break;
        case 2: scale = 1.00f - 0.62f * ease; label = "EXHALE"; break;
        default: scale = 0.38f;               label = "HOLD";   break;
    }
    return {phase, p, scale, cycle, label};
}

// Pure helper: Build RFC 6455 masked client text frame
// Returns bytes written to `outBuf`, or 0 if `outCap` is too small.
inline uint32_t encodeWsTextFrame(
    const uint8_t* payload,
    uint32_t payloadLen,
    const uint8_t maskKey[4],
    uint8_t* outBuf,
    uint32_t outCap
) {
    uint32_t headerLen = (payloadLen <= 125) ? 6 : (payloadLen <= 65535 ? 8 : 0);
    if (headerLen == 0 || outCap < headerLen + payloadLen) return 0;

    uint32_t pos = 0;
    outBuf[pos++] = 0x81;  // FIN + text opcode
    if (payloadLen <= 125) {
        outBuf[pos++] = static_cast<uint8_t>(0x80 | payloadLen);
    } else {
        outBuf[pos++] = 0x80 | 126;
        outBuf[pos++] = static_cast<uint8_t>((payloadLen >> 8) & 0xFF);
        outBuf[pos++] = static_cast<uint8_t>(payloadLen & 0xFF);
    }
    for (int i = 0; i < 4; i++) outBuf[pos++] = maskKey[i];
    for (uint32_t i = 0; i < payloadLen; i++) {
        outBuf[pos++] = static_cast<uint8_t>(payload[i] ^ maskKey[i & 3]);
    }
    return pos;
}

// Pure helper: Format Aura Studio update JSON payload matching The_Aura_Studio's WebServerManager.cpp
inline int formatAuraSceneJson(const AuraScene& s, char* buf, uint32_t bufSize) {
    if (!s.masterOn) {
        return __builtin_snprintf(
            buf, bufSize,
            "{\"type\":\"update\",\"payload\":{\"isMasterOn\":false}}"
        );
    }
    return __builtin_snprintf(
        buf, bufSize,
        "{\"type\":\"update\",\"payload\":{"
        "\"isMasterOn\":true,\"masterBrightness\":%u,\"contrastRatio\":%d,\"activePreset\":\"%s\","
        "\"desk\":{\"power\":true,\"brightness\":%u,\"color\":\"%s\",\"effect\":\"%s\",\"speed\":%u,\"intensity\":%u},"
        "\"wizLeft\":{\"power\":true,\"brightness\":%u,\"mode\":\"%s\",\"color\":\"%s\",\"kelvin\":%u},"
        "\"wizRight\":{\"power\":true,\"brightness\":%u,\"mode\":\"%s\",\"color\":\"%s\",\"kelvin\":%u}"
        "}}",
        s.masterBri, s.contrast, s.id,
        s.deskBri, s.deskHex, s.deskEffect, s.deskSpeed, s.deskIntensity,
        s.wizBri, s.wizMode, s.wizHex, s.wizKelvin,
        s.wizBri, s.wizMode, s.wizHex, s.wizKelvin
    );
}
