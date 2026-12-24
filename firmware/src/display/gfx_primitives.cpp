#include "gfx_primitives.h"
#include <cmath>
#include <cstring>

Arduino_Canvas* Gfx::_cv = nullptr;
FaceTransform Gfx::tf;

void Gfx::bind(Arduino_Canvas* canvas) {
    _cv = canvas;
}

void Gfx::thickLine(float x0, float y0, float x1, float y1, float th, uint16_t c) {
    float ax = tf.X(x0), ay = tf.Y(y0), bx = tf.X(x1), by = tf.Y(y1);
    float r = th * tf.scale * 0.5f;
    if (r < 1.0f) r = 1.0f;
    float dx = bx - ax, dy = by - ay;
    float len = sqrtf(dx * dx + dy * dy);
    if (len > 0.5f) {
        float nx = -dy / len * r, ny = dx / len * r;
        _cv->fillTriangle(ax + nx, ay + ny, ax - nx, ay - ny, bx + nx, by + ny, c);
        _cv->fillTriangle(ax - nx, ay - ny, bx - nx, by - ny, bx + nx, by + ny, c);
    }
    _cv->fillCircle(ax, ay, r, c);
    _cv->fillCircle(bx, by, r, c);
}

void Gfx::arcR(float dx, float dy, float r, float th, float a0, float a1, uint16_t c) {
    if (a1 <= a0) return;
    while (a0 >= 360.0f) { a0 -= 360.0f; a1 -= 360.0f; }
    if (a1 > 360.0f) {
        arcR(dx, dy, r, th, a0, 360.0f, c);
        arcR(dx, dy, r, th, 0.0f, a1 - 360.0f, c);
        return;
    }
    int inner = static_cast<int>(lroundf((r - th) * tf.scale));
    if (inner < 0) inner = 0;
    _cv->fillArc(tf.X(dx), tf.Y(dy), tf.L(r), inner, a0, a1, c);
}

void Gfx::heart(float dx, float dy, float sz, uint16_t c) {
    float r = sz * 0.27f;
    _cv->fillCircle(tf.X(dx - r), tf.Y(dy - r * 0.4f), tf.L(r), c);
    _cv->fillCircle(tf.X(dx + r), tf.Y(dy - r * 0.4f), tf.L(r), c);
    _cv->fillTriangle(
        tf.X(dx - r * 1.95f), tf.Y(dy - r * 0.1f),
        tf.X(dx + r * 1.95f), tf.Y(dy - r * 0.1f),
        tf.X(dx),             tf.Y(dy + sz * 0.6f),
        c
    );
}

void Gfx::star(float dx, float dy, float R, float rot, uint16_t c) {
    float ri = R * 0.44f;
    for (int i = 0; i < 5; i++) {
        float a0 = rot + i * 1.256637f - 1.570796f;
        float a1 = a0 + 0.628318f;
        float a2 = a0 + 1.256637f;
        _cv->fillTriangle(tf.X(dx), tf.Y(dy),
                          tf.X(dx + cosf(a0) * R),  tf.Y(dy + sinf(a0) * R),
                          tf.X(dx + cosf(a1) * ri), tf.Y(dy + sinf(a1) * ri), c);
        _cv->fillTriangle(tf.X(dx), tf.Y(dy),
                          tf.X(dx + cosf(a1) * ri), tf.Y(dy + sinf(a1) * ri),
                          tf.X(dx + cosf(a2) * R),  tf.Y(dy + sinf(a2) * R), c);
    }
}

void Gfx::twinkle(float x, float y, float s, uint16_t c) {
    if (s < 1.2f) return;
    float w = s * 0.28f;
    _cv->fillTriangle(tf.X(x), tf.Y(y - s), tf.X(x + w), tf.Y(y), tf.X(x - w), tf.Y(y), c);
    _cv->fillTriangle(tf.X(x), tf.Y(y + s), tf.X(x + w), tf.Y(y), tf.X(x - w), tf.Y(y), c);
    _cv->fillTriangle(tf.X(x - s), tf.Y(y), tf.X(x), tf.Y(y - w), tf.X(x), tf.Y(y + w), c);
    _cv->fillTriangle(tf.X(x + s), tf.Y(y), tf.X(x), tf.Y(y - w), tf.X(x), tf.Y(y + w), c);
}

void Gfx::tear(float dx, float dy, float r, uint16_t c, uint16_t shine) {
    _cv->fillCircle(tf.X(dx), tf.Y(dy), tf.L(r), c);
    _cv->fillTriangle(
        tf.X(dx - r * 0.92f), tf.Y(dy - r * 0.38f),
        tf.X(dx + r * 0.92f), tf.Y(dy - r * 0.38f),
        tf.X(dx),             tf.Y(dy - r * 2.25f),
        c
    );
    _cv->fillCircle(tf.X(dx - r * 0.32f), tf.Y(dy - r * 0.1f), tf.L(r * 0.24f), shine);
}

void Gfx::spiral(float dx, float dy, float R, float rot, uint16_t c) {
    for (float a = 0.0f; a < 12.5f; a += 0.24f) {
        float r = R * a / 12.5f;
        _cv->fillCircle(tf.X(dx + cosf(a + rot) * r), tf.Y(dy + sinf(a + rot) * r), tf.L(2.4f), c);
    }
}

void Gfx::vein(float x, float y, float s, uint16_t c) {
    arcR(x - s, y - s, s, s * 0.42f, 0, 90, c);
    arcR(x + s, y - s, s, s * 0.42f, 90, 180, c);
    arcR(x + s, y + s, s, s * 0.42f, 180, 270, c);
    arcR(x - s, y + s, s, s * 0.42f, 270, 360, c);
}

void Gfx::coffeeCup(float dx, float dy, float sz, float t, const ColorTheme& th) {
    float w = sz * 1.1f;
    float h = sz * 0.95f;
    // Handle
    arcR(dx + w * 0.52f, dy + h * 0.04f, sz * 0.32f, sz * 0.12f, 270, 450, th.accent2);
    // Cup body
    _cv->fillRoundRect(tf.X(dx - w * 0.5f), tf.Y(dy - h * 0.45f), tf.L(w), tf.L(h), tf.L(sz * 0.22f), th.ink);
    _cv->fillRect(tf.X(dx - w * 0.5f), tf.Y(dy - h * 0.45f), tf.L(w), tf.L(h * 0.28f), th.ink);
    // Coffee surface rim
    _cv->fillRoundRect(tf.X(dx - w * 0.42f), tf.Y(dy - h * 0.38f), tf.L(w * 0.84f), tf.L(h * 0.2f), tf.L(sz * 0.08f), th.carrotDark);
    // Rising steam curls
    for (int i = -1; i <= 1; i++) {
        float phase = fmodf(t * 1.3f + (i + 1) * 0.33f, 1.0f);
        float sx = dx + i * sz * 0.30f + sinf(phase * 6.28f) * sz * 0.12f;
        float sy = dy - h * 0.58f - phase * sz * 0.55f;
        thickLine(sx, sy, sx + sinf(phase * 6.28f + 1.0f) * sz * 0.12f, sy - sz * 0.22f, sz * 0.11f, th.muted);
    }
}

void Gfx::ring(float a0, float a1, int ro, int ri, uint16_t c) {
    if (a1 <= a0) return;
    while (a0 >= 360.0f) { a0 -= 360.0f; a1 -= 360.0f; }
    ro -= 2;
    ri -= 2;
    if (ri < 0) ri = 0;
    if (ro <= ri) return;
    if (a1 > 360.0f) {
        _cv->fillArc(SCREEN_CX, SCREEN_CY, ro, ri, a0, 360.0f, c);
        _cv->fillArc(SCREEN_CX, SCREEN_CY, ro, ri, 0.0f, a1 - 360.0f, c);
    } else {
        _cv->fillArc(SCREEN_CX, SCREEN_CY, ro, ri, a0, a1, c);
    }
}

void Gfx::textC(const char* s, int cx, int cy, int size, uint16_t c) {
    if (!s || !s[0]) return;
    int len = static_cast<int>(strlen(s));
    int w = len * 6 * size - size;
    _cv->setTextSize(size);
    _cv->setTextColor(c);
    _cv->setCursor(cx - w / 2, cy - 4 * size);
    _cv->print(s);
}

void Gfx::pillBadge(const char* s, int cx, int cy, int size, uint16_t bg, uint16_t fg, uint16_t border) {
    if (!s || !s[0]) return;
    int len = static_cast<int>(strlen(s));
    int tw = len * 6 * size - size;
    int padX = 8 + size * 2;
    int h = 8 * size + 8;
    int w = tw + padX * 2;
    int x = cx - w / 2;
    int y = cy - h / 2;
    int r = h / 2;
    _cv->fillRoundRect(x, y, w, h, r, bg);
    if (border != bg) _cv->drawRoundRect(x, y, w, h, r, border);
    textC(s, cx, cy, size, fg);
}

static const uint8_t kSeg7[10] = {0x3F, 0x06, 0x5B, 0x4F, 0x66, 0x6D, 0x7D, 0x07, 0x7F, 0x6F};

void Gfx::seg7(int x, int y, int w, int h, int t, int d, uint16_t c) {
    uint8_t m = (d < 0) ? 0x40 : kSeg7[d % 10];
    int r = t / 2;
    int hh = h / 2;
    if (m & 0x01) _cv->fillRoundRect(x + r, y, w - 2 * r, t, r, c);
    if (m & 0x02) _cv->fillRoundRect(x + w - t, y + r, t, hh - r, r, c);
    if (m & 0x04) _cv->fillRoundRect(x + w - t, y + hh, t, hh - r, r, c);
    if (m & 0x08) _cv->fillRoundRect(x + r, y + h - t, w - 2 * r, t, r, c);
    if (m & 0x10) _cv->fillRoundRect(x, y + hh, t, hh - r, r, c);
    if (m & 0x20) _cv->fillRoundRect(x, y + r, t, hh - r, r, c);
    if (m & 0x40) _cv->fillRoundRect(x + r, y + hh - t / 2, w - 2 * r, t, r, c);
}

void Gfx::digits4(int a, int b, int cx, int y, int w, int h, int t, uint16_t c, bool colon, bool blankLead) {
    int gap = w / 4;
    int colW = t * 2;
    int total = 4 * w + 4 * gap + colW;
    int x = cx - total / 2;
    if (!(blankLead && a >= 0 && a < 10)) {
        seg7(x, y, w, h, t, (a < 0) ? -1 : a / 10, c);
    }
    seg7(x + w + gap, y, w, h, t, (a < 0) ? -1 : a % 10, c);
    int xc = x + 2 * w + 2 * gap;
    if (colon) {
        _cv->fillCircle(xc + colW / 2, static_cast<int>(y + h * 0.30f), static_cast<int>(t * 0.55f), c);
        _cv->fillCircle(xc + colW / 2, static_cast<int>(y + h * 0.70f), static_cast<int>(t * 0.55f), c);
    }
    seg7(xc + colW + gap, y, w, h, t, (b < 0) ? -1 : b / 10, c);
    seg7(xc + colW + 2 * gap + w, y, w, h, t, (b < 0) ? -1 : b % 10, c);
}

static void drawSun(float x, float y, float s, uint16_t c) {
    for (int i = 0; i < 8; i++) {
        float a = i * 0.785398f;
        Gfx::thickLine(
            x + cosf(a) * s * 0.56f, y + sinf(a) * s * 0.56f,
            x + cosf(a) * s * 0.84f, y + sinf(a) * s * 0.84f,
            s * 0.11f, c
        );
    }
    Gfx::canvas()->fillCircle(Gfx::tf.X(x), Gfx::tf.Y(y), Gfx::tf.L(s * 0.40f), c);
}

static void drawMoon(float x, float y, float s, uint16_t c, uint16_t bg) {
    Gfx::canvas()->fillCircle(Gfx::tf.X(x), Gfx::tf.Y(y), Gfx::tf.L(s * 0.46f), c);
    Gfx::canvas()->fillCircle(Gfx::tf.X(x + s * 0.24f), Gfx::tf.Y(y - s * 0.18f), Gfx::tf.L(s * 0.40f), bg);
}

static void drawCloud(float x, float y, float s, uint16_t c) {
    Gfx::canvas()->fillCircle(Gfx::tf.X(x - s * 0.40f), Gfx::tf.Y(y + s * 0.08f), Gfx::tf.L(s * 0.32f), c);
    Gfx::canvas()->fillCircle(Gfx::tf.X(x + s * 0.04f), Gfx::tf.Y(y - s * 0.12f), Gfx::tf.L(s * 0.44f), c);
    Gfx::canvas()->fillCircle(Gfx::tf.X(x + s * 0.45f), Gfx::tf.Y(y + s * 0.10f), Gfx::tf.L(s * 0.30f), c);
    Gfx::canvas()->fillRoundRect(
        Gfx::tf.X(x - s * 0.72f), Gfx::tf.Y(y + s * 0.05f),
        Gfx::tf.L(s * 1.44f), Gfx::tf.L(s * 0.35f), Gfx::tf.L(s * 0.17f), c
    );
}

void Gfx::weatherIcon(float x, float y, float s, int wmoCode, bool isDay, const ColorTheme& th) {
    uint16_t cloudBright = th.darkBg ? rgb565(203, 213, 225) : rgb565(255, 255, 255);
    uint16_t cloudDim    = th.darkBg ? rgb565(100, 116, 139) : rgb565(140, 148, 162);

    if (wmoCode == 0) {
        if (isDay) drawSun(x, y, s, th.gold);
        else drawMoon(x, y, s, th.gold, th.bg);
    } else if (wmoCode == 1 || wmoCode == 2) {
        if (isDay) drawSun(x + s * 0.28f, y - s * 0.28f, s * 0.70f, th.gold);
        else drawMoon(x + s * 0.28f, y - s * 0.28f, s * 0.70f, th.gold, th.bg);
        drawCloud(x - s * 0.08f, y + s * 0.12f, s * 0.82f, cloudBright);
    } else if (wmoCode == 3) {
        drawCloud(x, y, s, cloudBright);
    } else if (wmoCode == 45 || wmoCode == 48) {
        for (int i = 0; i < 3; i++) {
            thickLine(x - s * 0.65f, y - s * 0.28f + i * s * 0.28f,
                      x + s * 0.65f, y - s * 0.28f + i * s * 0.28f,
                      s * 0.12f, cloudDim);
        }
    } else if ((wmoCode >= 51 && wmoCode <= 67) || (wmoCode >= 80 && wmoCode <= 82)) {
        drawCloud(x, y - s * 0.14f, s, cloudDim);
        for (int i = -1; i <= 1; i++) {
            thickLine(x + i * s * 0.34f, y + s * 0.36f,
                      x + i * s * 0.34f - s * 0.12f, y + s * 0.70f,
                      s * 0.10f, th.tear);
        }
    } else if ((wmoCode >= 71 && wmoCode <= 77) || wmoCode == 85 || wmoCode == 86) {
        drawCloud(x, y - s * 0.14f, s, cloudBright);
        for (int i = -1; i <= 1; i++) {
            _cv->fillCircle(tf.X(x + i * s * 0.34f), tf.Y(y + s * 0.54f + (i & 1) * s * 0.12f),
                            tf.L(s * 0.10f), th.highlight);
        }
    } else if (wmoCode >= 95) {
        drawCloud(x, y - s * 0.16f, s, cloudDim);
        _cv->fillTriangle(tf.X(x + s * 0.12f), tf.Y(y + s * 0.18f),
                          tf.X(x - s * 0.18f), tf.Y(y + s * 0.50f),
                          tf.X(x + s * 0.04f), tf.Y(y + s * 0.48f), th.gold);
        _cv->fillTriangle(tf.X(x + s * 0.04f), tf.Y(y + s * 0.42f),
                          tf.X(x + s * 0.20f), tf.Y(y + s * 0.45f),
                          tf.X(x - s * 0.08f), tf.Y(y + s * 0.84f), th.gold);
    } else {
        drawCloud(x, y, s, cloudBright);
    }
}

void Gfx::statusDots(int cx, int cy, int count, int activeIdx, int spacing, uint16_t activeC, uint16_t idleC) {
    if (count <= 0) return;
    int x0 = cx - ((count - 1) * spacing) / 2;
    for (int i = 0; i < count; i++) {
        _cv->fillCircle(x0 + i * spacing, cy, (i == activeIdx) ? 4 : 2, (i == activeIdx) ? activeC : idleC);
    }
}
