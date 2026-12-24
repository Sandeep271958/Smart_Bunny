#pragma once

#include <stdint.h>
#include "../types.h"

// =============================================================================
// ZERO-HEAP FIXED-POOL PARTICLE & AMBIENT WEATHER VFX SYSTEM
// Pure C++ (zero Arduino dependency -> fully host-testable!)
// =============================================================================

enum class ParticleType : uint8_t {
    NONE = 0,
    HEART,
    SPARKLE,
    STAR,
    Z_LETTER,
    CONFETTI,
    CRUMB,
    TEAR,
    RAIN_DROP,
    SNOW_FLAKE,
    FIREFLY,
    SUN_MOTE,
    MUSIC_NOTE
};

struct Particle {
    bool active = false;
    bool foreground = true;
    ParticleType type = ParticleType::NONE;
    float x = 0.0f;
    float y = 0.0f;
    float vx = 0.0f;
    float vy = 0.0f;
    float size = 4.0f;
    float age = 0.0f;
    float maxAge = 1.0f;
    float phase = 0.0f;
    uint16_t color = 0xFFFF;
    uint8_t colorSlot = 0; // Optional theme-dynamic palette hint (0=accent, 1=accent2, 2=heart, 3=gold, 4=green, 5=tear, 6=carrot)
};

class ParticleSystem {
public:
    static constexpr int MAX_PARTICLES = 24;

    void clear();
    void update(float dtSec);

    bool spawn(
        ParticleType type, float x, float y, float vx, float vy,
        float size, float maxAge, uint8_t colorSlot, bool foreground = true
    );

    // Expressive reaction bursts
    void burstHearts(float cx, float cy, int count = 6);
    void burstSparkles(float cx, float cy, int count = 8);
    void burstConfetti(int count = 12);
    void burstBoop(float cx, float cy);
    void burstCrumbs(float cx, float cy, int count = 4);

    // Ambient weather & mood emitters (called with frame dtSec)
    void emitWeatherAmbient(int wmoCode, bool isDay, bool isNight, float dtSec, bool enabled);
    void emitMusicNotes(float dtSec);

    int activeCount() const;
    const Particle& at(int idx) const { return _pool[idx]; }

private:
    uint32_t nextRand(uint32_t lo, uint32_t hi);
    float randFloat(float lo, float hi);

    Particle _pool[MAX_PARTICLES];
    float _weatherAccum = 0.0f;
    float _musicAccum = 0.0f;
    uint32_t _rng = 0x5A17B047u;
};
