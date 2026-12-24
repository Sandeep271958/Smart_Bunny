#include "particles.h"
#include <cmath>

uint32_t ParticleSystem::nextRand(uint32_t lo, uint32_t hi) {
    if (hi <= lo) return lo;
    uint32_t x = _rng;
    x ^= x << 13;
    x ^= x >> 17;
    x ^= x << 5;
    _rng = x ? x : 0x5A17B047u;
    return lo + (_rng % (hi - lo));
}

float ParticleSystem::randFloat(float lo, float hi) {
    float t = static_cast<float>(nextRand(0, 1000)) * 0.001f;
    return lo + (hi - lo) * t;
}

void ParticleSystem::clear() {
    for (int i = 0; i < MAX_PARTICLES; i++) {
        _pool[i].active = false;
    }
    _weatherAccum = 0.0f;
    _musicAccum = 0.0f;
}

bool ParticleSystem::spawn(
    ParticleType type, float x, float y, float vx, float vy,
    float size, float maxAge, uint8_t colorSlot, bool foreground
) {
    if (maxAge <= 0.0f) return false;
    // Reuse first free slot; if full, evict oldest background particle
    int slot = -1;
    int oldestBg = -1;
    float maxAgeFrac = -1.0f;
    for (int i = 0; i < MAX_PARTICLES; i++) {
        if (!_pool[i].active) { slot = i; break; }
        if (!_pool[i].foreground) {
            float f = _pool[i].age / _pool[i].maxAge;
            if (f > maxAgeFrac) { maxAgeFrac = f; oldestBg = i; }
        }
    }
    if (slot < 0) slot = oldestBg;
    if (slot < 0) return false;

    Particle& p = _pool[slot];
    p.active = true;
    p.foreground = foreground;
    p.type = type;
    p.x = x;
    p.y = y;
    p.vx = vx;
    p.vy = vy;
    p.size = size;
    p.age = 0.0f;
    p.maxAge = maxAge;
    p.phase = randFloat(0.0f, 6.28318f);
    p.colorSlot = colorSlot;
    return true;
}

void ParticleSystem::update(float dtSec) {
    if (dtSec <= 0.0f) return;
    if (dtSec > 0.1f) dtSec = 0.1f;

    for (int i = 0; i < MAX_PARTICLES; i++) {
        Particle& p = _pool[i];
        if (!p.active) continue;
        p.age += dtSec;
        if (p.age >= p.maxAge) {
            p.active = false;
            continue;
        }
        p.x += p.vx * dtSec;
        p.y += p.vy * dtSec;

        switch (p.type) {
            case ParticleType::HEART:
                p.x += fastSin(p.age * 4.5f + p.phase) * 10.0f * dtSec;
                p.vy *= (1.0f - 0.35f * dtSec);
                break;
            case ParticleType::CONFETTI:
                p.vy += 120.0f * dtSec; // light gravity
                p.x += fastSin(p.age * 6.0f + p.phase) * 20.0f * dtSec;
                break;
            case ParticleType::CRUMB:
                p.vy += 180.0f * dtSec;
                break;
            case ParticleType::SNOW_FLAKE:
                p.x += fastSin(p.age * 2.2f + p.phase) * 14.0f * dtSec;
                break;
            case ParticleType::FIREFLY:
                p.x += fastSin(p.age * 1.4f + p.phase) * 12.0f * dtSec;
                p.y += fastCos(p.age * 1.1f + p.phase) * 8.0f * dtSec;
                break;
            case ParticleType::MUSIC_NOTE:
                p.x += fastSin(p.age * 3.5f + p.phase) * 16.0f * dtSec;
                break;
            case ParticleType::SPARKLE:
            case ParticleType::STAR:
                p.vx *= (1.0f - 1.8f * dtSec);
                p.vy *= (1.0f - 1.8f * dtSec);
                break;
            default:
                break;
        }

        if (p.y > 132.0f || p.y < -132.0f || p.x > 132.0f || p.x < -132.0f) {
            p.active = false;
        }
    }
}

void ParticleSystem::burstHearts(float cx, float cy, int count) {
    for (int i = 0; i < count; i++) {
        float ang = randFloat(-2.5f, -0.65f);
        float spd = randFloat(22.0f, 52.0f);
        spawn(ParticleType::HEART,
              cx + randFloat(-22.0f, 22.0f), cy + randFloat(-10.0f, 10.0f),
              fastCos(ang) * spd, fastSin(ang) * spd - 26.0f,
              randFloat(10.0f, 16.0f), randFloat(1.3f, 2.2f), 2, true);
    }
}

void ParticleSystem::burstSparkles(float cx, float cy, int count) {
    for (int i = 0; i < count; i++) {
        float ang = static_cast<float>(i) * (6.28318f / static_cast<float>(count)) + randFloat(-0.2f, 0.2f);
        float spd = randFloat(42.0f, 78.0f);
        spawn(ParticleType::SPARKLE, cx, cy,
              fastCos(ang) * spd, fastSin(ang) * spd,
              randFloat(6.0f, 11.0f), randFloat(0.6f, 1.0f),
              static_cast<uint8_t>((i & 1) ? 0 : 3), true);
    }
}

void ParticleSystem::burstConfetti(int count) {
    for (int i = 0; i < count; i++) {
        spawn(ParticleType::CONFETTI,
              randFloat(-85.0f, 85.0f), randFloat(-110.0f, -65.0f),
              randFloat(-18.0f, 18.0f), randFloat(25.0f, 62.0f),
              randFloat(3.0f, 5.2f), randFloat(1.8f, 3.0f),
              static_cast<uint8_t>(i & 3), true);
    }
}

void ParticleSystem::burstBoop(float cx, float cy) {
    burstSparkles(cx, cy - 6.0f, 6);
    spawn(ParticleType::HEART, cx - 24.0f, cy - 28.0f, -14.0f, -38.0f, 12.0f, 1.3f, 2, true);
    spawn(ParticleType::HEART, cx + 24.0f, cy - 28.0f,  14.0f, -38.0f, 12.0f, 1.3f, 2, true);
}

void ParticleSystem::burstCrumbs(float cx, float cy, int count) {
    for (int i = 0; i < count; i++) {
        spawn(ParticleType::CRUMB, cx + randFloat(-6.0f, 6.0f), cy,
              randFloat(-24.0f, 28.0f), randFloat(-32.0f, -8.0f),
              randFloat(2.0f, 3.2f), randFloat(0.55f, 0.9f), 6, true);
    }
}

void ParticleSystem::emitWeatherAmbient(int wmoCode, bool isDay, bool isNight, float dtSec, bool enabled) {
    if (!enabled) return;
    _weatherAccum += dtSec;

    if (isRainWmo(wmoCode)) {
        if (_weatherAccum >= 0.22f) {
            _weatherAccum = 0.0f;
            float x = randFloat(-104.0f, 104.0f);
            spawn(ParticleType::RAIN_DROP, x, -116.0f, -22.0f, randFloat(135.0f, 175.0f),
                  randFloat(7.0f, 12.0f), 1.8f, 5, false);
        }
    } else if (isSnowWmo(wmoCode)) {
        if (_weatherAccum >= 0.38f) {
            _weatherAccum = 0.0f;
            spawn(ParticleType::SNOW_FLAKE, randFloat(-102.0f, 102.0f), -114.0f,
                  randFloat(-8.0f, 8.0f), randFloat(24.0f, 40.0f),
                  randFloat(2.0f, 3.8f), 6.0f, 7, false);
        }
    } else if (isNight || !isDay) {
        if (_weatherAccum >= 0.95f) {
            _weatherAccum = 0.0f;
            spawn(ParticleType::FIREFLY, randFloat(-96.0f, 96.0f), randFloat(-78.0f, 68.0f),
                  randFloat(-6.0f, 6.0f), randFloat(-8.0f, -2.0f),
                  randFloat(2.0f, 3.2f), randFloat(3.4f, 5.2f), 3, false);
        }
    } else if (wmoCode <= 1) {
        if (_weatherAccum >= 1.15f) {
            _weatherAccum = 0.0f;
            spawn(ParticleType::SUN_MOTE, randFloat(-92.0f, 92.0f), randFloat(-82.0f, 64.0f),
                  randFloat(-4.0f, 4.0f), randFloat(-9.0f, -3.0f),
                  randFloat(1.8f, 3.0f), randFloat(3.5f, 5.0f), 3, false);
        }
    } else if (_weatherAccum > 2.0f) {
        _weatherAccum = 0.0f;
    }
}

void ParticleSystem::emitMusicNotes(float dtSec) {
    _musicAccum += dtSec;
    if (_musicAccum >= 0.65f) {
        _musicAccum = 0.0f;
        float side = nextRand(0, 2) ? 1.0f : -1.0f;
        spawn(ParticleType::MUSIC_NOTE, side * randFloat(68.0f, 86.0f), randFloat(18.0f, 42.0f),
              side * randFloat(6.0f, 14.0f), randFloat(-38.0f, -26.0f),
              randFloat(8.0f, 11.0f), 2.3f, static_cast<uint8_t>(nextRand(0, 2)), true);
    }
}

int ParticleSystem::activeCount() const {
    int n = 0;
    for (int i = 0; i < MAX_PARTICLES; i++) if (_pool[i].active) n++;
    return n;
}
