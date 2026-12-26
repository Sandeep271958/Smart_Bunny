#pragma once

#include <stdint.h>
#include <stddef.h>
#include <cmath>

// =============================================================================
// PURE C++ SHARED TYPES & MATH/PROTOCOL HELPERS
// Zero Arduino dependency -> 100% host-testable & ESP32-C3 FPU-friendly!
// =============================================================================

enum class AppMode : uint8_t {
    FACES = 0,
    CLOCK,
    FOCUS,      // Pomodoro 25/5 or 50/10
    AURA,       // Aura Studio room scene dial & live settings dashboard
    TIMER_SET,
    TIMER_RUN,
    TIMER_DONE,
    STOPWATCH,
    BREATHE,    // Box / 4-7-8 / Coherent breathing pacer
    THEME,
    MODE_COUNT
};

enum class BtnEvent : uint8_t {
    NONE = 0,
    SHORT,
    DOUBLE,
    LONG,
    VLONG
};

// Optional behind-the-case capacitive touch sensor gestures (e.g. TTP223 on GPIO 7)
enum class TouchEvent : uint8_t {
    NONE = 0,
    TAP,          // Single affectionate pat
    DOUBLE_TAP,   // Double pat -> love hearts
    TRIPLE_TAP,   // Triple pat -> giggle hop!
    HOLD_START,   // Hand resting behind case -> soothing cuddle begins
    HOLD_LONG,    // Long cuddle (2.8s+) -> cozy nap / shortcut
    HOLD_END,     // Released after cuddle
    STUCK_RESET   // Safety watchdog tripped (>15s continuous active)
};

// Safe uint32_t millis() wrap-around helpers (immune to 49.7-day rollover!)
inline bool timeReached(uint32_t nowMs, uint32_t targetMs) {
    return static_cast<int32_t>(nowMs - targetMs) >= 0;
}

inline uint32_t elapsedMs(uint32_t nowMs, uint32_t startMs) {
    return nowMs - startMs;
}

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

enum class AuraSubView : uint8_t {
    SCENES = 0,   // Mini room preview + 21-preset dial
    BRIGHTNESS,   // Master dimmer gauge (10..100%)
    CONTRAST,     // Corner-to-desk contrast balance (-50..+50)
    LIVE_ROOM,    // Full live telemetry (Desk + WiZ L + WiZ R + Hub FPS)
    VIEW_COUNT
};

enum class BreatheProtocol : uint8_t {
    BOX_4444 = 0,   // 4-4-4-4 focus reset
    RELAX_478,      // 4-7-8 wind-down
    COHERENT_55,    // 5-0-5-0 heart coherence
    PROTO_COUNT
};

enum class CircadianPeriod : uint8_t {
    MORNING = 0,    // 06:00 - 10:59
    DAY,            // 11:00 - 17:59
    EVENING,        // 18:00 - 22:59
    NIGHT           // 23:00 - 05:59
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
    // v2.0 Natural & Interactive Bunny Moods (appended to keep 0..18 intact)
    YAWN,
    BOOP,
    COZY,
    RAINY,
    MUSIC,
    EXPR_COUNT
};

enum class ThemeId : uint8_t {
    OBSIDIAN = 0,   // Matte dark + electric cyan / amber / coral (default)
    AMBER,          // Warm espresso study desk
    CYBER,          // Pitch black + neon magenta / cyan
    PINK,           // Classic soft pastel pink
    LILAC,          // Soft lavender pastel
    MINT,           // Fresh mint pastel
    SKY,            // Crisp sky blue pastel
    MONO,           // High-contrast studio monochrome
    // v2.0 Curated Studio Dark Palettes (appended to preserve NVS 0..7)
    AURORA,         // Deep pine + northern emerald / violet
    SAKURA,         // Velvet plum + Kyoto cherry blossom / rose
    OCEAN,          // Abyssal navy + bioluminescent teal / sky
    SUNSET,         // Dusk wine + horizon coral / apricot
    MATCHA,         // Dark forest sage + creamy matcha / warm oat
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
    // Layered jewel-iris & soft ambient glow tokens
    uint16_t irisLo;
    uint16_t irisHi;
    uint16_t glow;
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
    // Independent left & right WiZ bulbs (matches The_Aura_Studio v3.0!)
    uint8_t wlBri;
    const char* wlMode;    // "rgb" or "cct"
    const char* wlHex;
    uint16_t wlKelvin;
    uint8_t wrBri;
    const char* wrMode;    // "rgb" or "cct"
    const char* wrHex;
    uint16_t wrKelvin;
    uint16_t swatch565;    // Desk primary preview color
    uint16_t wlSwatch565;  // Left bulb preview color
    uint16_t wrSwatch565;  // Right bulb preview color
};

enum class AuraCmdType : uint8_t {
    NONE = 0,
    SCENE,
    MASTER_POWER,
    MASTER_BRIGHTNESS,
    CONTRAST_RATIO,
    DESK_POWER
};

struct AuraCommand {
    AuraCmdType type = AuraCmdType::NONE;
    int16_t sceneIdx = -1;
    bool boolVal = false;
    int16_t intVal = 0;
};

// =============================================================================
// COLOR HELPERS (Zero-float fast integer RGB565 math for ESP32-C3)
// =============================================================================
constexpr uint16_t rgb565(uint8_t r, uint8_t g, uint8_t b) {
    return static_cast<uint16_t>(((r & 0xF8) << 8) | ((g & 0xFC) << 3) | (b >> 3));
}

// Extract 8-bit approximated RGB channels from RGB565
inline void rgb565ToRgb8(uint16_t c, uint8_t& r, uint8_t& g, uint8_t& b) {
    uint8_t r5 = static_cast<uint8_t>((c >> 11) & 0x1F);
    uint8_t g6 = static_cast<uint8_t>((c >> 5) & 0x3F);
    uint8_t b5 = static_cast<uint8_t>(c & 0x1F);
    r = static_cast<uint8_t>((r5 << 3) | (r5 >> 2));
    g = static_cast<uint8_t>((g6 << 2) | (g6 >> 4));
    b = static_cast<uint8_t>((b5 << 3) | (b5 >> 2));
}

// Fast integer linear interpolation (alpha in 0..255) — zero float instructions!
inline uint16_t lerp565Int(uint16_t a, uint16_t b, uint8_t alpha) {
    if (alpha == 0) return a;
    if (alpha == 255) return b;
    uint32_t ar = (a >> 11) & 0x1F;
    uint32_t ag = (a >> 5) & 0x3F;
    uint32_t ab = a & 0x1F;
    uint32_t br = (b >> 11) & 0x1F;
    uint32_t bg = (b >> 5) & 0x3F;
    uint32_t bb = b & 0x1F;
    uint32_t r = (ar * (255u - alpha) + br * alpha + 127u) / 255u;
    uint32_t g = (ag * (255u - alpha) + bg * alpha + 127u) / 255u;
    uint32_t bl = (ab * (255u - alpha) + bb * alpha + 127u) / 255u;
    return static_cast<uint16_t>((r << 11) | (g << 5) | bl);
}

// Convert CCT Kelvin (1800..6500K) to cozy RGB565 bulb preview color
inline uint16_t kelvinToRgb565(uint16_t kelvin) {
    if (kelvin <= 1900) return rgb565(255, 134, 42);
    if (kelvin <= 2200) return rgb565(255, 158, 72);
    if (kelvin <= 2500) return rgb565(255, 180, 102);
    if (kelvin <= 2900) return rgb565(255, 202, 138);
    if (kelvin <= 3600) return rgb565(255, 224, 178);
    if (kelvin <= 4600) return rgb565(245, 240, 226);
    if (kelvin <= 5600) return rgb565(232, 244, 255);
    return rgb565(204, 228, 255);
}

// Perceptual gamma-2.0 PWM curve for silky human-eye backlight dimming
inline uint8_t gammaPwm(uint8_t linear) {
    uint32_t v = linear;
    // Map cleanly with a gentle minimum floor when linear > 0 so display never blacks out unexpectedly
    if (v == 0) return 0;
    uint32_t curved = (v * v + 127u) / 255u;
    return static_cast<uint8_t>(curved < 12u ? 12u : curved);
}

// =============================================================================
// FAST 256-ENTRY SINE LOOKUP TABLE (Huge speedup on ESP32-C3 with no FPU!)
// =============================================================================
// Quarter-wave 65-entry Q15 table (130 bytes ROM) covers full 0..2*PI via symmetry.
inline int16_t q15SinIdx(uint8_t idx) {
    static const int16_t kSinQ15[65] = {
            0,   804,  1608,  2410,  3212,  4011,  4808,  5602,
         6393,  7179,  7962,  8739,  9512, 10278, 11039, 11793,
        12539, 13279, 14010, 14732, 15446, 16151, 16846, 17530,
        18204, 18868, 19519, 20159, 20787, 21403, 22005, 22594,
        23170, 23731, 24279, 24811, 25329, 25832, 26319, 26790,
        27245, 27683, 28105, 28510, 28898, 29268, 29621, 29956,
        30273, 30571, 30852, 31113, 31356, 31580, 31785, 31971,
        32137, 32285, 32412, 32521, 32609, 32678, 32728, 32757,
        32767
    };
    uint8_t q = idx >> 6;
    uint8_t i = idx & 0x3F;
    switch (q) {
        case 0: return kSinQ15[i];
        case 1: return kSinQ15[64 - i];
        case 2: return static_cast<int16_t>(-kSinQ15[i]);
        default: return static_cast<int16_t>(-kSinQ15[64 - i]);
    }
}

inline float fastSin(float rad) {
    constexpr float kScale = 256.0f / 6.28318530718f;
    int32_t scaled = static_cast<int32_t>(rad * kScale + (rad >= 0.0f ? 0.5f : -0.5f));
    uint8_t idx = static_cast<uint8_t>(scaled & 0xFF);
    return static_cast<float>(q15SinIdx(idx)) * (1.0f / 32767.0f);
}

inline float fastCos(float rad) {
    constexpr float kScale = 256.0f / 6.28318530718f;
    int32_t scaled = static_cast<int32_t>(rad * kScale + (rad >= 0.0f ? 0.5f : -0.5f));
    uint8_t idx = static_cast<uint8_t>((scaled + 64) & 0xFF);
    return static_cast<float>(q15SinIdx(idx)) * (1.0f / 32767.0f);
}

inline float fastSinDeg(float deg) {
    constexpr float kScale = 256.0f / 360.0f;
    int32_t scaled = static_cast<int32_t>(deg * kScale + (deg >= 0.0f ? 0.5f : -0.5f));
    return static_cast<float>(q15SinIdx(static_cast<uint8_t>(scaled & 0xFF))) * (1.0f / 32767.0f);
}

inline float fastCosDeg(float deg) {
    constexpr float kScale = 256.0f / 360.0f;
    int32_t scaled = static_cast<int32_t>(deg * kScale + (deg >= 0.0f ? 0.5f : -0.5f));
    return static_cast<float>(q15SinIdx(static_cast<uint8_t>((scaled + 64) & 0xFF))) * (1.0f / 32767.0f);
}

// =============================================================================
// SINGLE-BUTTON MULTI-GESTURE FSM (Instant press anticipation + zero phantom taps!)
// =============================================================================
class ButtonFsm {
public:
    static constexpr uint32_t DEBOUNCE_MS   = 30;
    static constexpr uint32_t DOUBLE_GAP_MS = 230;
    static constexpr uint32_t LONG_MS       = 650;
    static constexpr uint32_t VLONG_MS      = 3000;

    void reset() {
        _stable = false;
        _last = false;
        _vlongFired = false;
        _waitingSecondTap = false;
        _changedAt = 0;
        _pressAt = 0;
        _firstReleaseAt = 0;
        _holdMs = 0;
    }

    BtnEvent update(bool rawPressed, uint32_t nowMs) {
        if (rawPressed != _stable && (nowMs - _changedAt) >= DEBOUNCE_MS) {
            _stable = rawPressed;
            _changedAt = nowMs;
        }

        BtnEvent ev = BtnEvent::NONE;
        if (_stable && !_last) {
            _pressAt = nowMs;
            _vlongFired = false;
        } else if (_stable && _last && !_vlongFired && (nowMs - _pressAt) >= VLONG_MS) {
            _vlongFired = true;
            _waitingSecondTap = false;
            ev = BtnEvent::VLONG;
        } else if (!_stable && _last) {
            if (!_vlongFired) {
                uint32_t held = nowMs - _pressAt;
                if (held >= LONG_MS) {
                    _waitingSecondTap = false;
                    ev = BtnEvent::LONG;
                } else {
                    if (_waitingSecondTap) {
                        _waitingSecondTap = false;
                        ev = BtnEvent::DOUBLE;
                    } else {
                        _waitingSecondTap = true;
                        _firstReleaseAt = nowMs;
                    }
                }
            }
        } else if (!_stable && _waitingSecondTap && (nowMs - _firstReleaseAt) >= DOUBLE_GAP_MS) {
            _waitingSecondTap = false;
            ev = BtnEvent::SHORT;
        }

        _last = _stable;
        _holdMs = (_stable && !_vlongFired) ? (nowMs - _pressAt) : 0;
        return ev;
    }

    bool isPressed() const { return _stable; }
    uint32_t holdMs() const { return _holdMs; }

private:
    bool _stable = false;
    bool _last = false;
    bool _vlongFired = false;
    bool _waitingSecondTap = false;
    uint32_t _changedAt = 0;
    uint32_t _pressAt = 0;
    uint32_t _firstReleaseAt = 0;
    uint32_t _holdMs = 0;
};

// Strictly validate capacitive touch GPIOs on ESP32-C3 SuperMini.
// Only GPIO 7 (free) and GPIO 20 (UART0 RX, unused with USB-CDC) are safe:
// 0=head btn, 1/3/4/5/6/10=TFT, 2/8/9=strapping/BOOT, 11..17=flash, 18..19=USB, 21=UART TX.
inline bool isSafeTouchPin(uint8_t pin) {
    return (pin == 7 || pin == 20);
}

// =============================================================================
// CAPACITIVE TOUCH SENSOR FSM (TTP223 / behind-case petting pad!)
// Supports active-HIGH/LOW polarity, multi-pat combos, cuddle hold, & stuck guard.
// =============================================================================
class TouchFsm {
public:
    static constexpr uint32_t DEBOUNCE_MS    = 25;
    static constexpr uint32_t TAP_WINDOW_MS  = 340;
    static constexpr uint32_t HOLD_START_MS  = 650;
    static constexpr uint32_t HOLD_LONG_MS   = 2800;
    static constexpr uint32_t STUCK_GUARD_MS = 15000;

    void reset() {
        _stable = false;
        _last = false;
        _changedAt = 0;
        _pressAt = 0;
        _lastReleaseAt = 0;
        _tapCount = 0;
        _holding = false;
        _holdLongFired = false;
        _stuckLocked = false;
        _suppressReleaseTap = false;
    }

    TouchEvent update(bool rawPinHigh, bool activeHigh, uint32_t nowMs) {
        bool active = activeHigh ? rawPinHigh : !rawPinHigh;
        if (active != _stable && elapsedMs(nowMs, _changedAt) >= DEBOUNCE_MS) {
            _stable = active;
            _changedAt = nowMs;
        }

        // Clear stuck-sensor lock only once pad physically returns inactive
        if (_stuckLocked) {
            if (!_stable) _stuckLocked = false;
            _last = _stable;
            return TouchEvent::NONE;
        }

        TouchEvent ev = TouchEvent::NONE;
        if (_stable && !_last) {
            _pressAt = nowMs;
            _holding = false;
            _holdLongFired = false;
            _suppressReleaseTap = false;
        } else if (_stable && _last) {
            uint32_t held = elapsedMs(nowMs, _pressAt);
            if (held >= STUCK_GUARD_MS) {
                _stuckLocked = true;
                _holding = false;
                _tapCount = 0;
                ev = TouchEvent::STUCK_RESET;
            } else if (!_holding && held >= HOLD_START_MS) {
                _holding = true;
                _tapCount = 0;
                ev = TouchEvent::HOLD_START;
            } else if (_holding && !_holdLongFired && held >= HOLD_LONG_MS) {
                _holdLongFired = true;
                ev = TouchEvent::HOLD_LONG;
            }
        } else if (!_stable && _last) {
            if (_holding) {
                _holding = false;
                _holdLongFired = false;
                ev = TouchEvent::HOLD_END;
            } else if (_suppressReleaseTap) {
                _suppressReleaseTap = false;
                _tapCount = 0;
            } else {
                _tapCount++;
                _lastReleaseAt = nowMs;
                if (_tapCount >= 3) {
                    _tapCount = 0;
                    ev = TouchEvent::TRIPLE_TAP;
                }
            }
        } else if (!_stable && _tapCount > 0 && elapsedMs(nowMs, _lastReleaseAt) >= TAP_WINDOW_MS) {
            ev = (_tapCount == 2) ? TouchEvent::DOUBLE_TAP : TouchEvent::TAP;
            _tapCount = 0;
        }

        _last = _stable;
        return ev;
    }

    void clearPendingTaps() {
        _tapCount = 0;
        _lastReleaseAt = 0;
        if (_stable && !_holding) _suppressReleaseTap = true;
    }

    bool isTouched() const { return _stable && !_stuckLocked; }
    bool isHolding() const { return _holding && !_stuckLocked; }
    bool isStuck() const { return _stuckLocked; }

private:
    bool _stable = false;
    bool _last = false;
    bool _holding = false;
    bool _holdLongFired = false;
    bool _stuckLocked = false;
    bool _suppressReleaseTap = false;
    uint32_t _changedAt = 0;
    uint32_t _pressAt = 0;
    uint32_t _lastReleaseAt = 0;
    uint8_t _tapCount = 0;
};

// =============================================================================
// STEREO DUAL-TOUCH COORDINATOR (Optional 2x TTP223: Left GPIO 7 + Right GPIO 20)
// Detects directional petting swipes (L->R / R->L), simultaneous both-tap,
// two-handed cheek-squish cuddle hug, and 2.8s goodnight hold while cleanly
// suppressing conflicting single-pad events.
// =============================================================================
enum class StereoTouchEvent : uint8_t {
    NONE = 0,
    STROKE_LR,       // Glide Left -> Right (head-pat / next scene / next theme)
    STROKE_RL,       // Glide Right -> Left (head-pat / prev scene / prev theme)
    BOTH_TAP,        // Tap both pads together (room power / toggle)
    BOTH_HOLD_START, // Cup both cheeks (two-handed cuddle hug!)
    BOTH_HOLD_LONG,  // Hold both >= 2.8s (goodnight tuck-in / power)
    BOTH_HOLD_END    // Released cheek hug
};

class DualTouchCoordinator {
public:
    static constexpr uint32_t STROKE_WINDOW_MS = 650;
    static constexpr uint32_t BOTH_HOLD_MS     = 450;
    static constexpr uint32_t BOTH_LONG_MS     = 2800;
    static constexpr uint32_t SUPPRESS_MS      = 500;

    void reset() {
        _prevL = false; _prevR = false;
        _lastLRelMs = 0; _lastRRelMs = 0;
        _hasLRel = false; _hasRRel = false;
        _bothActive = false; _bothStartMs = 0;
        _bothHoldFired = false; _bothLongFired = false;
        _suppressUntilMs = 0;
    }

    StereoTouchEvent update(bool leftActive, bool rightActive, uint32_t nowMs) {
        StereoTouchEvent ev = StereoTouchEvent::NONE;
        bool lRise = leftActive && !_prevL;
        bool rRise = rightActive && !_prevR;
        bool lFall = !leftActive && _prevL;
        bool rFall = !rightActive && _prevR;

        // 1. Both pads pressed together -> cheek-squish hug or both-tap!
        if (leftActive && rightActive) {
            _hasLRel = false;
            _hasRRel = false;
            if (!_bothActive) {
                _bothActive = true;
                _bothStartMs = nowMs;
                _bothHoldFired = false;
                _bothLongFired = false;
            } else {
                uint32_t held = elapsedMs(nowMs, _bothStartMs);
                if (!_bothHoldFired && held >= BOTH_HOLD_MS) {
                    _bothHoldFired = true;
                    ev = StereoTouchEvent::BOTH_HOLD_START;
                } else if (_bothHoldFired && !_bothLongFired && held >= BOTH_LONG_MS) {
                    _bothLongFired = true;
                    ev = StereoTouchEvent::BOTH_HOLD_LONG;
                }
            }
            _suppressUntilMs = nowMs + SUPPRESS_MS;
        } else if (_bothActive) {
            // Leaving simultaneous touch
            _bothActive = false;
            if (_bothHoldFired) {
                ev = StereoTouchEvent::BOTH_HOLD_END;
            } else {
                ev = StereoTouchEvent::BOTH_TAP;
            }
            _bothHoldFired = false;
            _bothLongFired = false;
            _hasLRel = false;
            _hasRRel = false;
            _suppressUntilMs = nowMs + SUPPRESS_MS;
        } else {
            // 2. Directional swipe (release of one pad followed quickly by rise of the other)
            if (lRise && _hasRRel && elapsedMs(nowMs, _lastRRelMs) <= STROKE_WINDOW_MS) {
                _hasRRel = false;
                _suppressUntilMs = nowMs + SUPPRESS_MS;
                ev = StereoTouchEvent::STROKE_RL;
            } else if (rRise && _hasLRel && elapsedMs(nowMs, _lastLRelMs) <= STROKE_WINDOW_MS) {
                _hasLRel = false;
                _suppressUntilMs = nowMs + SUPPRESS_MS;
                ev = StereoTouchEvent::STROKE_LR;
            }

            if (lFall) { _hasLRel = true; _lastLRelMs = nowMs; }
            if (rFall) { _hasRRel = true; _lastRRelMs = nowMs; }
            if (_hasLRel && elapsedMs(nowMs, _lastLRelMs) > STROKE_WINDOW_MS) _hasLRel = false;
            if (_hasRRel && elapsedMs(nowMs, _lastRRelMs) > STROKE_WINDOW_MS) _hasRRel = false;
        }

        _prevL = leftActive;
        _prevR = rightActive;
        return ev;
    }

    bool shouldSuppressSingleTap(uint32_t nowMs) const {
        return _bothActive || static_cast<int32_t>(_suppressUntilMs - nowMs) > 0;
    }

    bool isBothHolding() const { return _bothActive && _bothHoldFired; }

private:
    bool _prevL = false;
    bool _prevR = false;
    bool _hasLRel = false;
    bool _hasRRel = false;
    uint32_t _lastLRelMs = 0;
    uint32_t _lastRRelMs = 0;
    bool _bothActive = false;
    uint32_t _bothStartMs = 0;
    bool _bothHoldFired = false;
    bool _bothLongFired = false;
    uint32_t _suppressUntilMs = 0;
};

// =============================================================================
// ROUND-DISPLAY MODE GUIDANCE & ZERO-EXTRA-RAM PAGE TRANSITION ENGINE
// =============================================================================
inline int modePageIndex(AppMode m) {
    switch (m) {
        case AppMode::FACES:      return 0;
        case AppMode::CLOCK:      return 1;
        case AppMode::FOCUS:      return 2;
        case AppMode::AURA:       return 3;
        case AppMode::TIMER_SET:
        case AppMode::TIMER_RUN:
        case AppMode::TIMER_DONE: return 4;
        case AppMode::STOPWATCH:  return 5;
        case AppMode::BREATHE:    return 6;
        case AppMode::THEME:      return 7;
        default:                  return 0;
    }
}

inline const char* modeShortName(AppMode m) {
    switch (m) {
        case AppMode::FACES:      return "FACES";
        case AppMode::CLOCK:      return "CLOCK";
        case AppMode::FOCUS:      return "FOCUS";
        case AppMode::AURA:       return "AURA";
        case AppMode::TIMER_SET:
        case AppMode::TIMER_RUN:
        case AppMode::TIMER_DONE: return "TIMER";
        case AppMode::STOPWATCH:  return "STOPWATCH";
        case AppMode::BREATHE:    return "BREATHE";
        case AppMode::THEME:      return "THEME";
        default:                  return "FACES";
    }
}

inline AppMode nextModeAfter(AppMode m) {
    switch (m) {
        case AppMode::FACES:      return AppMode::CLOCK;
        case AppMode::CLOCK:      return AppMode::FOCUS;
        case AppMode::FOCUS:      return AppMode::AURA;
        case AppMode::AURA:       return AppMode::TIMER_SET;
        case AppMode::TIMER_SET:  return AppMode::STOPWATCH;
        case AppMode::TIMER_RUN:  return AppMode::TIMER_SET;
        case AppMode::TIMER_DONE: return AppMode::FACES;
        case AppMode::STOPWATCH:  return AppMode::BREATHE;
        case AppMode::BREATHE:    return AppMode::THEME;
        case AppMode::THEME:      return AppMode::FACES;
        default:                  return AppMode::FACES;
    }
}

inline const char* modeHoldPreviewHint(AppMode m) {
    switch (m) {
        case AppMode::FACES:      return "NEXT: CLOCK";
        case AppMode::CLOCK:      return "NEXT: FOCUS";
        case AppMode::FOCUS:      return "NEXT: AURA";
        case AppMode::AURA:       return "NEXT: TIMER";
        case AppMode::TIMER_SET:  return "NEXT: STOPWATCH";
        case AppMode::TIMER_RUN:  return "CANCEL TIMER";
        case AppMode::TIMER_DONE: return "NEXT: FACES";
        case AppMode::STOPWATCH:  return "NEXT: BREATHE";
        case AppMode::BREATHE:    return "NEXT: THEME";
        case AppMode::THEME:      return "NEXT: FACES";
        default:                  return "NEXT: FACES";
    }
}

inline const char* modeVlongActionHint(AppMode m, AuraSubView auraSub, bool pomoIdle) {
    switch (m) {
        case AppMode::FACES:      return "3s: AUTO CYCLE";
        case AppMode::CLOCK:      return "3s: 12H / 24H";
        case AppMode::FOCUS:      return pomoIdle ? "3s: 25/5 <-> 50/10" : "3s: RESET FOCUS";
        case AppMode::AURA:       return (auraSub == AuraSubView::LIVE_ROOM) ? "3s: SYNC ON/OFF" : "3s: ROOM POWER";
        case AppMode::STOPWATCH:  return "3s: RESET LAP";
        case AppMode::BREATHE:    return "3s: RESET BREATH";
        case AppMode::THEME:      return "3s: NIGHT AUTO";
        case AppMode::TIMER_SET:
        case AppMode::TIMER_RUN:
        case AppMode::TIMER_DONE:
        default:                  return "";
    }
}

struct PageTransition {
    bool active = false;
    uint32_t startMs = 0;
    uint32_t durMs = 290;
    int8_t dir = 1; // +1 forward, -1 back

    void trigger(uint32_t nowMs, uint32_t durationMs = 290, int8_t direction = 1) {
        active = true;
        startMs = nowMs;
        durMs = durationMs ? durationMs : 290;
        dir = direction;
    }

    float progress(uint32_t nowMs) {
        if (!active) return 1.0f;
        uint32_t el = elapsedMs(nowMs, startMs);
        if (el >= durMs) { active = false; return 1.0f; }
        return static_cast<float>(el) / static_cast<float>(durMs);
    }

    // Smooth cubic ease-out slide offset in px (+26 -> 0)
    float slideOffsetY(uint32_t nowMs) {
        float p = progress(nowMs);
        if (p >= 1.0f) return 0.0f;
        float u = 1.0f - p;
        return static_cast<float>(dir) * 24.0f * u * u * u;
    }

    // Soft radial iris ring sweep radius progress (0..1)
    float ringSweep(uint32_t nowMs) {
        float p = progress(nowMs);
        return (p >= 1.0f) ? 1.0f : (1.0f - (1.0f - p) * (1.0f - p));
    }
};

// =============================================================================
// TIME, CIRCADIAN, STREAK & WEATHER HELPERS
// =============================================================================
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

inline CircadianPeriod circadianFromHour(int hour) {
    hour = ((hour % 24) + 24) % 24;
    if (hour >= 6 && hour < 11) return CircadianPeriod::MORNING;
    if (hour >= 11 && hour < 18) return CircadianPeriod::DAY;
    if (hour >= 18 && hour < 23) return CircadianPeriod::EVENING;
    return CircadianPeriod::NIGHT;
}

inline const char* wmoToShortLabel(int wmoCode, bool isDay) {
    if (wmoCode == 0) return isDay ? "CLEAR" : "CLEAR NIGHT";
    if (wmoCode == 1) return isDay ? "SUNNY" : "MOSTLY CLR";
    if (wmoCode == 2) return "PART CLOUD";
    if (wmoCode == 3) return "OVERCAST";
    if (wmoCode == 45 || wmoCode == 48) return "FOGGY";
    if (wmoCode >= 51 && wmoCode <= 57) return "DRIZZLE";
    if ((wmoCode >= 61 && wmoCode <= 67) || (wmoCode >= 80 && wmoCode <= 82)) return "RAIN";
    if ((wmoCode >= 71 && wmoCode <= 77) || wmoCode == 85 || wmoCode == 86) return "SNOW";
    if (wmoCode >= 95) return "STORM";
    return "CLOUDY";
}

inline bool isRainWmo(int wmoCode) {
    return (wmoCode >= 51 && wmoCode <= 67) || (wmoCode >= 80 && wmoCode <= 82) || wmoCode >= 95;
}

inline bool isSnowWmo(int wmoCode) {
    return (wmoCode >= 71 && wmoCode <= 77) || wmoCode == 85 || wmoCode == 86;
}

// Update daily focus streak on a completed Pomodoro session (YYYYMMDD)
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

// =============================================================================
// MULTI-PROTOCOL BREATHING PACER (BOX 4-4-4-4, 4-7-8 RELAX, COHERENT 5-5)
// =============================================================================
struct BreatheFrame {
    uint8_t phase;      // 0=INHALE, 1=HOLD, 2=EXHALE, 3=HOLD
    float progress;     // 0..1 within current phase
    float radiusScale;  // 0.36 (contracted) .. 1.0 (expanded)
    uint16_t cycle;     // completed full cycles
    uint8_t phaseSec;   // duration of active phase in seconds
    const char* label;
    const char* protoName;
};

inline BreatheFrame computeBreathFrame(uint32_t elapsedMs, BreatheProtocol proto) {
    uint8_t d0 = 4, d1 = 4, d2 = 4, d3 = 4;
    const char* pName = "BOX 4-4-4-4";
    switch (proto) {
        case BreatheProtocol::RELAX_478:
            d0 = 4; d1 = 7; d2 = 8; d3 = 0; pName = "RELAX 4-7-8";
            break;
        case BreatheProtocol::COHERENT_55:
            d0 = 5; d1 = 0; d2 = 5; d3 = 0; pName = "COHERENT 5-5";
            break;
        case BreatheProtocol::BOX_4444:
        default:
            d0 = 4; d1 = 4; d2 = 4; d3 = 4; pName = "BOX 4-4-4-4";
            break;
    }
    const uint32_t dMs[4] = {
        static_cast<uint32_t>(d0) * 1000u,
        static_cast<uint32_t>(d1) * 1000u,
        static_cast<uint32_t>(d2) * 1000u,
        static_cast<uint32_t>(d3) * 1000u
    };
    uint32_t fullMs = dMs[0] + dMs[1] + dMs[2] + dMs[3];
    if (fullMs == 0) fullMs = 16000UL;
    uint16_t cycle = static_cast<uint16_t>(elapsedMs / fullMs);
    uint32_t inCycle = elapsedMs % fullMs;

    uint8_t phase = 0;
    uint32_t acc = 0;
    for (uint8_t i = 0; i < 4; i++) {
        if (dMs[i] == 0) continue;
        if (inCycle < acc + dMs[i]) { phase = i; break; }
        acc += dMs[i];
    }
    uint32_t pDur = dMs[phase] ? dMs[phase] : 1000UL;
    float p = static_cast<float>(inCycle - acc) / static_cast<float>(pDur);
    float ease = 0.5f - 0.5f * fastCos(p * 3.14159265f);
    float scale = 0.38f;
    const char* label = "INHALE";
    switch (phase) {
        case 0: scale = 0.38f + 0.62f * ease; label = "INHALE"; break;
        case 1: scale = 1.00f;                label = "HOLD";   break;
        case 2: scale = 1.00f - 0.62f * ease; label = "EXHALE"; break;
        default: scale = 0.38f;               label = "HOLD";   break;
    }
    return {phase, p, scale, cycle, static_cast<uint8_t>(pDur / 1000UL), label, pName};
}

// Backwards-compatible wrapper for existing callers/tests
inline BreatheFrame computeBoxBreath(uint32_t elapsedMs, uint8_t phaseSec = 4) {
    if (phaseSec == 0 || phaseSec == 4) return computeBreathFrame(elapsedMs, BreatheProtocol::BOX_4444);
    uint32_t pMs = static_cast<uint32_t>(phaseSec) * 1000UL;
    uint32_t fullMs = pMs * 4UL;
    uint16_t cycle = static_cast<uint16_t>(elapsedMs / fullMs);
    uint32_t inCycle = elapsedMs % fullMs;
    uint8_t phase = static_cast<uint8_t>(inCycle / pMs);
    float p = static_cast<float>(inCycle % pMs) / static_cast<float>(pMs);
    float ease = 0.5f - 0.5f * fastCos(p * 3.14159265f);
    float scale = 0.38f;
    const char* label = "INHALE";
    switch (phase) {
        case 0: scale = 0.38f + 0.62f * ease; label = "INHALE"; break;
        case 1: scale = 1.00f;                label = "HOLD";   break;
        case 2: scale = 1.00f - 0.62f * ease; label = "EXHALE"; break;
        default: scale = 0.38f;               label = "HOLD";   break;
    }
    return {phase, p, scale, cycle, phaseSec, label, "BOX"};
}

// =============================================================================
// RFC 6455 WEBSOCKET, BASE64 & AURA STUDIO JSON PROTOCOL HELPERS
// =============================================================================
inline size_t encodeBase64(const uint8_t* in, size_t len, char* out, size_t outCap) {
    static const char kTbl[] = "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789+/";
    size_t req = ((len + 2) / 3) * 4;
    if (outCap < req + 1) return 0;
    size_t j = 0;
    for (size_t i = 0; i < len; i += 3) {
        uint32_t v = static_cast<uint32_t>(in[i]) << 16;
        if (i + 1 < len) v |= static_cast<uint32_t>(in[i + 1]) << 8;
        if (i + 2 < len) v |= static_cast<uint32_t>(in[i + 2]);
        out[j++] = kTbl[(v >> 18) & 0x3F];
        out[j++] = kTbl[(v >> 12) & 0x3F];
        out[j++] = (i + 1 < len) ? kTbl[(v >> 6) & 0x3F] : '=';
        out[j++] = (i + 2 < len) ? kTbl[v & 0x3F] : '=';
    }
    out[j] = '\0';
    return j;
}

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

// Format full Aura Studio preset update JSON (with independent Left & Right WiZ bulbs!)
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
        s.wlBri, s.wlMode, s.wlHex, s.wlKelvin,
        s.wrBri, s.wrMode, s.wrHex, s.wrKelvin
    );
}

inline int formatAuraMasterPowerJson(bool on, char* buf, uint32_t bufSize) {
    return __builtin_snprintf(
        buf, bufSize,
        "{\"type\":\"update\",\"payload\":{\"isMasterOn\":%s}}",
        on ? "true" : "false"
    );
}

inline int formatAuraBrightnessJson(uint8_t bri, char* buf, uint32_t bufSize) {
    if (bri > 100) bri = 100;
    return __builtin_snprintf(
        buf, bufSize,
        "{\"type\":\"update\",\"payload\":{\"isMasterOn\":%s,\"masterBrightness\":%u}}",
        bri > 0 ? "true" : "false", bri
    );
}

inline int formatAuraContrastJson(int8_t contrast, char* buf, uint32_t bufSize) {
    if (contrast < -50) contrast = -50;
    if (contrast > 50) contrast = 50;
    return __builtin_snprintf(
        buf, bufSize,
        "{\"type\":\"update\",\"payload\":{\"contrastRatio\":%d}}",
        contrast
    );
}

inline int formatAuraGetStateJson(char* buf, uint32_t bufSize) {
    return __builtin_snprintf(buf, bufSize, "{\"type\":\"getState\"}");
}

inline int formatAuraDeskPowerJson(bool on, char* buf, uint32_t bufSize) {
    return __builtin_snprintf(
        buf, bufSize,
        "{\"type\":\"update\",\"payload\":{\"desk\":{\"power\":%s}}}",
        on ? "true" : "false"
    );
}
