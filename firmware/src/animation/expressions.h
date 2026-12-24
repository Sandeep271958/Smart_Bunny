#pragma once

#include "../types.h"
#include "eye_physics.h"

const char* exprName(ExprId id);
bool exprUsesCaffeinePhysics(ExprId id);
bool exprAllowsSaccades(ExprId id);

// Renders a full Hybrid Bunny-Bot expression centered via Gfx::tf.
// `auraAccent565` optionally tints the ambient halo when synced with The Aura Studio.
void drawExpression(
    ExprId id,
    float timeSec,
    const EyePhysics& eyes,
    const ColorTheme& theme,
    bool hasAuraAccent,
    uint16_t auraAccent565
);

// Compact peeking bunny-bot eyes for Hybrid Clock view
void drawMiniEyes(
    int cx,
    int cy,
    float timeSec,
    const EyePhysics& eyes,
    const ColorTheme& theme
);
