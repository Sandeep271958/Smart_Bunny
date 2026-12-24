#pragma once

#include <stdint.h>

// =============================================================================
// SPRING-DAMPER EYE PHYSICS ENGINE (Inspired by Hopper Desk Robot "Barki")
// Pure C++ (zero Arduino dependency -> fully host-testable!)
// =============================================================================

struct Vec2 {
    float x = 0.0f;
    float y = 0.0f;
    Vec2() = default;
    Vec2(float x_, float y_) : x(x_), y(y_) {}
    Vec2 operator+(const Vec2& o) const { return Vec2(x + o.x, y + o.y); }
    Vec2 operator-(const Vec2& o) const { return Vec2(x - o.x, y - o.y); }
    Vec2 operator*(float s) const { return Vec2(x * s, y * s); }
};

class EyePhysics {
public:
    static constexpr float SPRING_K = 0.14f;
    static constexpr float DAMPING_C = 0.68f;
    static constexpr float MASS = 1.0f;
    static constexpr uint32_t BLINK_DURATION_MS = 180;

    void reset(uint32_t nowMs);
    void update(uint32_t nowMs, float dtFrames, bool allowSaccades, bool caffeineJitter);

    void setTargetGaze(float x, float y);
    void setTargetDilation(float d);
    void triggerBlink(uint32_t nowMs);

    // State getters
    float gazeX() const { return _gaze.x; }
    float gazeY() const { return _gaze.y; }
    float blinkClosed() const { return 1.0f - _eyelidOpen; }  // 0=open, 1=closed
    float eyelidOpen() const { return _eyelidOpen; }          // 0=closed, 1=open
    float dilation() const { return _dilation; }
    float noseTwitch() const { return _twitch; }

    // Pure helper for testing asymmetric biological blink profile
    // progress in [0..1] -> eyelid openness in [0..1]
    static float evalBlinkOpenness(float progress);

private:
    uint32_t nextRand(uint32_t lo, uint32_t hi);

    Vec2 _gaze;
    Vec2 _targetGaze;
    Vec2 _vel;

    float _dilation = 1.0f;
    float _targetDilation = 1.0f;
    float _dilationVel = 0.0f;

    float _eyelidOpen = 1.0f;
    bool _blinking = false;
    uint32_t _blinkStartMs = 0;
    uint32_t _nextBlinkMs = 0;
    uint32_t _nextSaccadeMs = 0;

    float _twitch = 0.0f;
    uint32_t _twitchStartMs = 0;
    uint32_t _nextTwitchMs = 0;

    uint32_t _rng = 0xB011CAFEu;
};
