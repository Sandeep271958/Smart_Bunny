#pragma once

#include "../types.h"

const ColorTheme& getTheme(uint8_t index);
uint16_t lerp565(uint16_t a, uint16_t b, float k);
bool parseHexColor565(const char* hex, uint16_t& out);

// Smooth theme cross-fade (k in 0..1)
ColorTheme lerpTheme(const ColorTheme& a, const ColorTheme& b, float k);

// Dynamically tint a dark base theme with live colors from The Aura Studio!
ColorTheme buildAuraMirrorTheme(
    const ColorTheme& base,
    uint16_t deskColor565,
    uint16_t bulbColor565,
    uint8_t masterBri,
    bool masterOn
);

// Approximate WCAG relative luminance contrast ratio (for theme quality verification)
float computeContrastRatio(uint16_t fg, uint16_t bg);
