#pragma once

#include <Arduino_GFX_Library.h>
#include "../types.h"
#include "../config.h"
#include "../animation/particles.h"

// Shared drawing context supporting squash-and-stretch, hop, shake & innocent head tilt!
struct FaceTransform {
    float scaleX = 1.0f;
    float scaleY = 1.0f;
    float scale  = 1.0f;   // Uniform scale convenience (multiplies scaleX/scaleY)
    float cx = SCREEN_CX;
    float cy = SCREEN_CY;
    float sinT = 0.0f;     // cached sin(tiltRad)
    float cosT = 1.0f;     // cached cos(tiltRad)

    void setTiltRad(float rad) {
        sinT = fastSin(rad);
        cosT = fastCos(rad);
    }

    void reset() {
        scaleX = 1.0f; scaleY = 1.0f; scale = 1.0f;
        cx = SCREEN_CX; cy = SCREEN_CY;
        sinT = 0.0f; cosT = 1.0f;
    }

    int X(float dx, float dy = 0.0f) const {
        float sx = dx * scaleX * scale;
        float sy = dy * scaleY * scale;
        return static_cast<int>(lroundf(cx + sx * cosT - sy * sinT));
    }

    int Y(float dy, float dx = 0.0f) const {
        float sx = dx * scaleX * scale;
        float sy = dy * scaleY * scale;
        return static_cast<int>(lroundf(cy + sx * sinT + sy * cosT));
    }

    // Transform both X & Y together with tilt + non-uniform squash-and-stretch
    void map(float dx, float dy, int& ox, int& oy) const {
        float sx = dx * scaleX * scale;
        float sy = dy * scaleY * scale;
        ox = static_cast<int>(lroundf(cx + sx * cosT - sy * sinT));
        oy = static_cast<int>(lroundf(cy + sx * sinT + sy * cosT));
    }

    void mapF(float dx, float dy, float& ox, float& oy) const {
        float sx = dx * scaleX * scale;
        float sy = dy * scaleY * scale;
        ox = cx + sx * cosT - sy * sinT;
        oy = cy + sx * sinT + sy * cosT;
    }

    int LX(float d) const { int v = static_cast<int>(lroundf(d * scaleX * scale)); return v < 1 ? 1 : v; }
    int LY(float d) const { int v = static_cast<int>(lroundf(d * scaleY * scale)); return v < 1 ? 1 : v; }
    int L(float d)  const {
        float avg = 0.5f * (scaleX + scaleY) * scale;
        int v = static_cast<int>(lroundf(d * avg));
        return v < 1 ? 1 : v;
    }
};

class Gfx {
public:
    static void bind(Arduino_Canvas* canvas);
    static Arduino_Canvas* canvas() { return _cv; }
    static FaceTransform tf;

    // Face-space vector primitives (respect tilt + squash-and-stretch!)
    static void thickLine(float x0, float y0, float x1, float y1, float th, uint16_t c);
    static void bezierQuad(float x0, float y0, float cx, float cy, float x1, float y1, float th, uint16_t c, int segs = 5);
    static void fillRoundBox(float cx, float cy, float w, float h, float r, uint16_t c);
    static void arcR(float dx, float dy, float r, float th, float a0, float a1, uint16_t c);
    static void heart(float dx, float dy, float sz, uint16_t c);
    static void heartFlare(float dx, float dy, float sz, float flareX, uint16_t c);
    static void star(float dx, float dy, float R, float rot, uint16_t c);
    static void twinkle(float x, float y, float s, uint16_t c);
    static void tear(float dx, float dy, float r, uint16_t c, uint16_t shine);
    static void spiral(float dx, float dy, float R, float rot, uint16_t c);
    static void vein(float x, float y, float s, uint16_t c);
    static void musicNote(float dx, float dy, float sz, uint16_t c);
    static void coffeeCup(float dx, float dy, float sz, float t, const ColorTheme& th);
    static void particle(const Particle& p, const ColorTheme& th, float timeSec);

    // Screen-space studio UI primitives
    static void ring(float a0, float a1, int ro, int ri, uint16_t c);
    static void glowHalo(int ro, int ri, uint16_t bg, uint16_t glowColor, uint8_t maxAlpha = 95);
    static void bezelProgress(float frac01, int ro, int ri, uint16_t fg, uint16_t track);
    static void modeBreadcrumbArc(int activeIdx, int totalModes, uint16_t activeC, uint16_t idleC);
    static void textC(const char* s, int cx, int cy, int size, uint16_t c);
    static void pillBadge(const char* s, int cx, int cy, int size, uint16_t bg, uint16_t fg, uint16_t border);
    static void seg7(int x, int y, int w, int h, int t, int d, uint16_t c);
    static void digits4(int a, int b, int cx, int y, int w, int h, int t, uint16_t c,
                        bool colon, bool blankLead, uint16_t colonColor = 0, bool useColonColor = false);
    static void weatherIcon(float x, float y, float s, int wmoCode, bool isDay, const ColorTheme& th);
    static void statusDots(int cx, int cy, int count, int activeIdx, int spacing, uint16_t activeC, uint16_t idleC);
    static void miniBulbOrb(int cx, int cy, int r, bool power, uint16_t bulbColor, uint16_t bg, uint16_t muted);
    static void gradientBar(int x, int y, int w, int h, int r, const uint16_t* stops, int stopCount, uint16_t fallback);
    static void bipolarBar(int cx, int cy, int w, int h, int val, int minVal, int maxVal,
                           uint16_t leftC, uint16_t rightC, uint16_t trackC, uint16_t knobC);

private:
    static Arduino_Canvas* _cv;
};
