#pragma once

#include "../types.h"
#include "eye_physics.h"
#include "particles.h"

const char* exprName(ExprId id);
bool exprUsesCaffeinePhysics(ExprId id);
bool exprAllowsSaccades(ExprId id);

// Renders a full Hybrid Bunny-Bot expression centered via Gfx::tf with organic
// tilt, squash-and-stretch, layered jewel irises, curved whiskers, nose sniff,
// optional particle layers, and live Aura Studio ambient halo!
void drawExpression(
    ExprId id,
    float timeSec,
    const EyePhysics& eyes,
    const ColorTheme& theme,
    bool hasAuraAccent,
    uint16_t auraAccent565,
    const ParticleSystem* particles = nullptr,
    bool hasWifi = false,
    bool auraOnline = false
);

// Compact peeking bunny-bot eyes for Hybrid Clock view
void drawMiniEyes(
    int cx,
    int cy,
    float timeSec,
    const EyePhysics& eyes,
    const ColorTheme& theme
);
