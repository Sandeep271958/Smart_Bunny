#pragma once

#include "../types.h"
#include "../app_state.h"
#include "../animation/eye_physics.h"
#include "../animation/particles.h"

void drawClockScreen(
    uint32_t nowMs,
    const struct tm& t,
    bool timeValid,
    bool wifiConnected,
    const WeatherState& wx,
    const AuraState& auraSnap,
    const EyePhysics& eyes,
    const ParticleSystem* particles,
    const ColorTheme& th
);
