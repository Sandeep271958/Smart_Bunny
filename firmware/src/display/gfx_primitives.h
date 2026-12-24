#pragma once

#include <Arduino_GFX_Library.h>
#include "../types.h"
#include "../config.h"

// Shared drawing context for face-coordinate helpers (supports springy pop/bounce/shake)
struct FaceTransform {
    float scale = 1.0f;
    float cx = SCREEN_CX;
    float cy = SCREEN_CY;

    int X(float d) const { return static_cast<int>(lroundf(cx + d * scale)); }
    int Y(float d) const { return static_cast<int>(lroundf(cy + d * scale)); }
    int L(float d) const { int v = static_cast<int>(lroundf(d * scale)); return v < 1 ? 1 : v; }
};

class Gfx {
public:
    static void bind(Arduino_Canvas* canvas);
    static Arduino_Canvas* canvas() { return _cv; }
    static FaceTransform tf;

    // Face-space primitives
    static void thickLine(float x0, float y0, float x1, float y1, float th, uint16_t c);
    static void arcR(float dx, float dy, float r, float th, float a0, float a1, uint16_t c);
    static void heart(float dx, float dy, float sz, uint16_t c);
    static void star(float dx, float dy, float R, float rot, uint16_t c);
    static void twinkle(float x, float y, float s, uint16_t c);
    static void tear(float dx, float dy, float r, uint16_t c, uint16_t shine);
    static void spiral(float dx, float dy, float R, float rot, uint16_t c);
    static void vein(float x, float y, float s, uint16_t c);
    static void coffeeCup(float dx, float dy, float sz, float t, const ColorTheme& th);

    // Screen-space primitives (absolute canvas coords)
    static void ring(float a0, float a1, int ro, int ri, uint16_t c);
    static void textC(const char* s, int cx, int cy, int size, uint16_t c);
    static void pillBadge(const char* s, int cx, int cy, int size, uint16_t bg, uint16_t fg, uint16_t border);
    static void seg7(int x, int y, int w, int h, int t, int d, uint16_t c);
    static void digits4(int a, int b, int cx, int y, int w, int h, int t, uint16_t c, bool colon, bool blankLead);
    static void weatherIcon(float x, float y, float s, int wmoCode, bool isDay, const ColorTheme& th);
    static void statusDots(int cx, int cy, int count, int activeIdx, int spacing, uint16_t activeC, uint16_t idleC);

private:
    static Arduino_Canvas* _cv;
};
