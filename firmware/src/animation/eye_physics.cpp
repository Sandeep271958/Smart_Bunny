#include "eye_physics.h"
#include <cmath>

static inline float clampf(float v, float lo, float hi) {
    return (v < lo) ? lo : ((v > hi) ? hi : v);
}

uint32_t EyePhysics::nextRand(uint32_t lo, uint32_t hi) {
    if (hi <= lo) return lo;
    // xorshift32 (deterministic, fast, zero libc dependency)
    uint32_t x = _rng;
    x ^= x << 13;
    x ^= x >> 17;
    x ^= x << 5;
    _rng = x ? x : 0xB011CAFEu;
    return lo + (_rng % (hi - lo));
}

float EyePhysics::evalBlinkOpenness(float progress) {
    if (progress <= 0.0f || progress >= 1.0f) return 1.0f;
    // Asymmetric biological profile (from Barki):
    // First 35% rapid close, remaining 65% elastic reopen
    if (progress < 0.35f) {
        float t = progress / 0.35f;
        return clampf(1.0f - (t * t), 0.0f, 1.0f);
    }
    float t = (progress - 0.35f) / 0.65f;
    return clampf(sinf(t * 1.5707963f), 0.0f, 1.0f);
}

void EyePhysics::reset(uint32_t nowMs) {
    _gaze = Vec2(0.0f, 0.0f);
    _targetGaze = Vec2(0.0f, 0.0f);
    _vel = Vec2(0.0f, 0.0f);
    _dilation = 1.0f;
    _targetDilation = 1.0f;
    _dilationVel = 0.0f;
    _eyelidOpen = 1.0f;
    _blinking = false;
    _nextBlinkMs = nowMs + nextRand(2000, 5000);
    _nextSaccadeMs = nowMs + nextRand(900, 2600);
    _nextTwitchMs = nowMs + nextRand(2400, 5500);
    _twitch = 0.0f;
}

void EyePhysics::setTargetGaze(float x, float y) {
    _targetGaze = Vec2(clampf(x, -16.0f, 16.0f), clampf(y, -10.0f, 10.0f));
}

void EyePhysics::setTargetDilation(float d) {
    _targetDilation = clampf(d, 0.65f, 1.45f);
}

void EyePhysics::triggerBlink(uint32_t nowMs) {
    _blinking = true;
    _blinkStartMs = nowMs;
}

void EyePhysics::update(uint32_t nowMs, float dtFrames, bool allowSaccades, bool caffeineJitter) {
    dtFrames = clampf(dtFrames, 0.1f, 2.5f);

    // 1. Saccades
    if (allowSaccades && nowMs >= _nextSaccadeMs) {
        if (nextRand(0, 100) < 30) {
            _targetGaze = Vec2(0.0f, 0.0f);
        } else {
            float tx = static_cast<int32_t>(nextRand(0, 21)) - 10.0f;
            float ty = static_cast<int32_t>(nextRand(0, 13)) - 6.0f;
            _targetGaze = Vec2(tx, ty);
        }
        _nextSaccadeMs = nowMs + (caffeineJitter ? nextRand(300, 900) : nextRand(1000, 3800));
    }

    // 2. Blinking
    if (!_blinking && nowMs >= _nextBlinkMs) {
        _blinking = true;
        _blinkStartMs = nowMs;
    }
    if (_blinking) {
        uint32_t elapsed = nowMs - _blinkStartMs;
        if (elapsed >= BLINK_DURATION_MS) {
            _blinking = false;
            _eyelidOpen = 1.0f;
            _nextBlinkMs = nowMs + (caffeineJitter ? nextRand(1400, 3000) : nextRand(2200, 5800));
        } else {
            _eyelidOpen = evalBlinkOpenness(static_cast<float>(elapsed) / static_cast<float>(BLINK_DURATION_MS));
        }
    }

    // 3. Spring-damper gaze integration (Hooke's law: F = -k*x - c*v)
    // Sub-step if dtFrames > 1.2 so integration stays unconditionally stable
    int steps = (dtFrames > 1.2f) ? 2 : 1;
    float h = dtFrames / static_cast<float>(steps);
    for (int i = 0; i < steps; i++) {
        Vec2 disp = _targetGaze - _gaze;
        Vec2 force = disp * SPRING_K + _vel * (-DAMPING_C);
        Vec2 acc = force * (1.0f / MASS);
        _vel = _vel + acc * h;
        _gaze = _gaze + _vel * h;
    }

    // Subtle biological micro-tremor (amplified slightly in Caffeine mood)
    float jitterMag = caffeineJitter ? 0.9f : 0.14f;
    float jx = (static_cast<int32_t>(nextRand(0, 21)) - 10) * 0.1f * jitterMag;
    float jy = (static_cast<int32_t>(nextRand(0, 21)) - 10) * 0.1f * jitterMag;
    _gaze.x = clampf(_gaze.x + jx, -18.0f, 18.0f);
    _gaze.y = clampf(_gaze.y + jy, -12.0f, 12.0f);

    // 4. Smooth spring pupil dilation
    float dilForce = (_targetDilation - _dilation) * 0.14f;
    _dilationVel = (_dilationVel + dilForce) * 0.72f;
    _dilation = clampf(_dilation + _dilationVel * dtFrames, 0.65f, 1.45f);

    // 5. Bunny nose twitch
    if (nowMs >= _nextTwitchMs) {
        _twitchStartMs = nowMs;
        _nextTwitchMs = nowMs + nextRand(2500, 6200);
    }
    float tp = static_cast<float>(nowMs - _twitchStartMs) / 420.0f;
    _twitch = (tp >= 0.0f && tp < 1.0f) ? -fabsf(sinf(tp * 3.0f * 3.14159265f)) * 2.8f : 0.0f;
}
