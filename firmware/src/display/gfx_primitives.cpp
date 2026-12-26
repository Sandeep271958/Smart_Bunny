#include "gfx_primitives.h"
#include <cmath>
#include <cstring>

Arduino_Canvas* Gfx::_cv = nullptr;
FaceTransform Gfx::tf;

void Gfx::bind(Arduino_Canvas* canvas) {
    _cv = canvas;
}

void Gfx::thickLine(float x0, float y0, float x1, float y1, float th, uint16_t c) {
    float ax, ay, bx, by;
    tf.mapF(x0, y0, ax, ay);
    tf.mapF(x1, y1, bx, by);
    float r = th * 0.5f * (0.5f * (tf.scaleX + tf.scaleY) * tf.scale);
    if (r < 1.0f) r = 1.0f;
    float dx = bx - ax, dy = by - ay;
    float len = sqrtf(dx * dx + dy * dy);
    if (len > 0.5f) {
        float inv = r / len;
        float nx = -dy * inv, ny = dx * inv;
        _cv->fillTriangle(ax + nx, ay + ny, ax - nx, ay - ny, bx + nx, by + ny, c);
        _cv->fillTriangle(ax - nx, ay - ny, bx - nx, by - ny, bx + nx, by + ny, c);
    }
    _cv->fillCircle(static_cast<int>(lroundf(ax)), static_cast<int>(lroundf(ay)), static_cast<int>(lroundf(r)), c);
    _cv->fillCircle(static_cast<int>(lroundf(bx)), static_cast<int>(lroundf(by)), static_cast<int>(lroundf(r)), c);
}

void Gfx::bezierQuad(float x0, float y0, float cx, float cy, float x1, float y1, float th, uint16_t c, int segs) {
    if (segs < 2) segs = 2;
    float px = x0, py = y0;
    float inv = 1.0f / static_cast<float>(segs);
    for (int i = 1; i <= segs; i++) {
        float t = i * inv;
        float u = 1.0f - t;
        float nx = u * u * x0 + 2.0f * u * t * cx + t * t * x1;
        float ny = u * u * y0 + 2.0f * u * t * cy + t * t * y1;
        thickLine(px, py, nx, ny, th, c);
        px = nx;
        py = ny;
    }
}

void Gfx::fillRoundBox(float cx, float cy, float w, float h, float r, uint16_t c) {
    int ox, oy;
    tf.map(cx, cy, ox, oy);
    int lw = tf.LX(w);
    int lh = tf.LY(h);
    int lr = tf.L(r);
    if (lr > lw / 2) lr = lw / 2;
    if (lr > lh / 2) lr = lh / 2;
    _cv->fillRoundRect(ox - lw / 2, oy - lh / 2, lw, lh, lr, c);
}

void Gfx::arcR(float dx, float dy, float r, float th, float a0, float a1, uint16_t c) {
    if (a1 <= a0) return;
    // Rotate arc angles along with innocent head tilt!
    float tiltDeg = (tf.sinT != 0.0f) ? (atan2f(tf.sinT, tf.cosT) * 57.2957795f) : 0.0f;
    a0 += tiltDeg;
    a1 += tiltDeg;
    while (a0 < 0.0f) { a0 += 360.0f; a1 += 360.0f; }
    while (a0 >= 360.0f) { a0 -= 360.0f; a1 -= 360.0f; }
    if (a1 > 360.0f) {
        arcR(dx, dy, r, th, a0 - tiltDeg, 360.0f - tiltDeg, c);
        arcR(dx, dy, r, th, -tiltDeg, a1 - 360.0f - tiltDeg, c);
        return;
    }
    int ox, oy;
    tf.map(dx, dy, ox, oy);
    int ro = tf.L(r);
    int inner = static_cast<int>(lroundf((r - th) * 0.5f * (tf.scaleX + tf.scaleY) * tf.scale));
    if (inner < 0) inner = 0;
    if (ro <= inner) return;
    _cv->fillArc(ox, oy, ro, inner, a0, a1, c);
}

void Gfx::heart(float dx, float dy, float sz, uint16_t c) {
    heartFlare(dx, dy, sz, 1.0f, c);
}

void Gfx::heartFlare(float dx, float dy, float sz, float flareX, uint16_t c) {
    float r = sz * 0.27f;
    float fx = r * flareX;
    int lx, ly, rx, ry;
    tf.map(dx - fx, dy - r * 0.4f, lx, ly);
    tf.map(dx + fx, dy - r * 0.4f, rx, ry);
    int lr = tf.L(r);
    _cv->fillCircle(lx, ly, lr, c);
    _cv->fillCircle(rx, ry, lr, c);
    int p0x, p0y, p1x, p1y, p2x, p2y;
    tf.map(dx - fx * 1.95f, dy - r * 0.1f, p0x, p0y);
    tf.map(dx + fx * 1.95f, dy - r * 0.1f, p1x, p1y);
    tf.map(dx, dy + sz * 0.6f, p2x, p2y);
    _cv->fillTriangle(p0x, p0y, p1x, p1y, p2x, p2y, c);
}

void Gfx::star(float dx, float dy, float R, float rot, uint16_t c) {
    float ri = R * 0.44f;
    int cx, cy;
    tf.map(dx, dy, cx, cy);
    for (int i = 0; i < 5; i++) {
        float a0 = rot + i * 1.256637f - 1.570796f;
        float a1 = a0 + 0.628318f;
        float a2 = a0 + 1.256637f;
        int x0, y0, x1, y1, x2, y2;
        tf.map(dx + fastCos(a0) * R,  dy + fastSin(a0) * R,  x0, y0);
        tf.map(dx + fastCos(a1) * ri, dy + fastSin(a1) * ri, x1, y1);
        tf.map(dx + fastCos(a2) * R,  dy + fastSin(a2) * R,  x2, y2);
        _cv->fillTriangle(cx, cy, x0, y0, x1, y1, c);
        _cv->fillTriangle(cx, cy, x1, y1, x2, y2, c);
    }
}

void Gfx::twinkle(float x, float y, float s, uint16_t c) {
    if (s < 1.2f) return;
    float w = s * 0.26f;
    int cx, cy, tx, ty, bx, by, lx, ly, rx, ry;
    int nx0, ny0, nx1, ny1, nx2, ny2, nx3, ny3;
    tf.map(x, y, cx, cy);
    tf.map(x, y - s, tx, ty);
    tf.map(x, y + s, bx, by);
    tf.map(x - s, y, lx, ly);
    tf.map(x + s, y, rx, ry);
    tf.map(x + w, y, nx0, ny0);
    tf.map(x - w, y, nx1, ny1);
    tf.map(x, y - w, nx2, ny2);
    tf.map(x, y + w, nx3, ny3);
    (void)cx; (void)cy;
    _cv->fillTriangle(tx, ty, nx0, ny0, nx1, ny1, c);
    _cv->fillTriangle(bx, by, nx0, ny0, nx1, ny1, c);
    _cv->fillTriangle(lx, ly, nx2, ny2, nx3, ny3, c);
    _cv->fillTriangle(rx, ry, nx2, ny2, nx3, ny3, c);
}

void Gfx::tear(float dx, float dy, float r, uint16_t c, uint16_t shine) {
    int cx, cy, p0x, p0y, p1x, p1y, p2x, p2y, sx, sy;
    tf.map(dx, dy, cx, cy);
    tf.map(dx - r * 0.92f, dy - r * 0.38f, p0x, p0y);
    tf.map(dx + r * 0.92f, dy - r * 0.38f, p1x, p1y);
    tf.map(dx, dy - r * 2.25f, p2x, p2y);
    tf.map(dx - r * 0.30f, dy - r * 0.12f, sx, sy);
    _cv->fillCircle(cx, cy, tf.L(r), c);
    _cv->fillTriangle(p0x, p0y, p1x, p1y, p2x, p2y, c);
    _cv->fillCircle(sx, sy, tf.L(r * 0.25f), shine);
}

void Gfx::spiral(float dx, float dy, float R, float rot, uint16_t c) {
    // Optimized: 32 crisp LUT steps connected by thick segments instead of 52 sinf/cosf dots!
    constexpr int kSteps = 32;
    float px = dx, py = dy;
    for (int i = 1; i <= kSteps; i++) {
        float frac = static_cast<float>(i) / static_cast<float>(kSteps);
        float a = frac * 12.2f + rot;
        float r = R * frac;
        float nx = dx + fastCos(a) * r;
        float ny = dy + fastSin(a) * r;
        thickLine(px, py, nx, ny, 3.2f, c);
        px = nx; py = ny;
    }
}

void Gfx::vein(float x, float y, float s, uint16_t c) {
    arcR(x - s, y - s, s, s * 0.42f, 0, 90, c);
    arcR(x + s, y - s, s, s * 0.42f, 90, 180, c);
    arcR(x + s, y + s, s, s * 0.42f, 180, 270, c);
    arcR(x - s, y + s, s, s * 0.42f, 270, 360, c);
}

void Gfx::musicNote(float dx, float dy, float sz, uint16_t c) {
    int hx, hy;
    tf.map(dx, dy + sz * 0.35f, hx, hy);
    _cv->fillEllipse(hx, hy, tf.L(sz * 0.40f), tf.L(sz * 0.28f), c);
    thickLine(dx + sz * 0.32f, dy + sz * 0.32f, dx + sz * 0.32f, dy - sz * 0.72f, sz * 0.16f, c);
    thickLine(dx + sz * 0.32f, dy - sz * 0.70f, dx + sz * 0.85f, dy - sz * 0.42f, sz * 0.19f, c);
}

void Gfx::coffeeCup(float dx, float dy, float sz, float t, const ColorTheme& th) {
    float w = sz * 1.1f;
    float h = sz * 0.95f;
    arcR(dx + w * 0.52f, dy + h * 0.04f, sz * 0.32f, sz * 0.12f, 270, 450, th.accent2);
    fillRoundBox(dx, dy, w, h, sz * 0.22f, th.ink);
    fillRoundBox(dx, dy - h * 0.28f, w, h * 0.34f, sz * 0.08f, th.ink);
    fillRoundBox(dx, dy - h * 0.28f, w * 0.82f, h * 0.19f, sz * 0.07f, th.carrotDark);
    for (int i = -1; i <= 1; i++) {
        float phase = fmodf(t * 1.25f + (i + 1) * 0.33f, 1.0f);
        float sx = dx + i * sz * 0.28f + fastSin(phase * 6.283f) * sz * 0.12f;
        float sy = dy - h * 0.58f - phase * sz * 0.55f;
        thickLine(sx, sy, sx + fastSin(phase * 6.283f + 1.0f) * sz * 0.12f,
                  sy - sz * 0.22f, sz * 0.11f, lerp565Int(th.muted, th.bg, static_cast<uint8_t>(phase * 180.0f)));
    }
}

void Gfx::particle(const Particle& p, const ColorTheme& th, float timeSec) {
    if (!p.active || p.maxAge <= 0.0f) return;
    float life = p.age / p.maxAge;
    float fade = (life < 0.15f) ? (life / 0.15f) : (life > 0.72f ? (1.0f - life) / 0.28f : 1.0f);
    if (fade <= 0.05f) return;

    uint16_t baseC = th.accent;
    switch (p.colorSlot) {
        case 0: baseC = th.accent; break;
        case 1: baseC = th.accent2; break;
        case 2: baseC = th.heart; break;
        case 3: baseC = th.gold; break;
        case 4: baseC = th.green; break;
        case 5: baseC = th.tear; break;
        case 6: baseC = th.carrot; break;
        default: baseC = th.highlight; break;
    }
    uint8_t alpha = static_cast<uint8_t>(fade * (p.foreground ? 255.0f : 175.0f));
    uint16_t c = lerp565Int(th.bg, baseC, alpha);

    int sx, sy;
    tf.map(p.x, p.y, sx, sy);
    switch (p.type) {
        case ParticleType::HEART:
            heart(p.x, p.y, p.size * (0.7f + 0.3f * fade), c);
            break;
        case ParticleType::SPARKLE:
        case ParticleType::STAR:
            twinkle(p.x, p.y, p.size * fade, c);
            break;
        case ParticleType::CONFETTI:
            _cv->fillRoundRect(sx - 2, sy - 2, static_cast<int>(p.size), static_cast<int>(p.size * 0.7f) + 2, 1, c);
            break;
        case ParticleType::CRUMB:
        case ParticleType::SNOW_FLAKE:
            _cv->fillCircle(sx, sy, tf.L(p.size * fade), c);
            break;
        case ParticleType::RAIN_DROP: {
            int tx, ty;
            tf.map(p.x - 1.5f, p.y + p.size, tx, ty);
            _cv->drawLine(sx, sy, tx, ty, c);
            break;
        }
        case ParticleType::FIREFLY:
        case ParticleType::SUN_MOTE: {
            float glow = 0.5f + 0.5f * fastSin(timeSec * 4.5f + p.phase);
            uint16_t fc = lerp565Int(th.bg, baseC, static_cast<uint8_t>(fade * glow * 210.0f));
            _cv->fillCircle(sx, sy, tf.L(p.size * 0.8f + glow), fc);
            break;
        }
        case ParticleType::MUSIC_NOTE:
            musicNote(p.x, p.y, p.size, c);
            break;
        default:
            break;
    }
}

void Gfx::ring(float a0, float a1, int ro, int ri, uint16_t c) {
    if (a1 <= a0) return;
    while (a0 < 0.0f) { a0 += 360.0f; a1 += 360.0f; }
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

void Gfx::glowHalo(int ro, int ri, uint16_t bg, uint16_t glowColor, uint8_t maxAlpha) {
    if (ro <= ri || maxAlpha == 0) return;
    int span = ro - ri;
    if (span >= 6) {
        int mid1 = ro - span / 3;
        int mid2 = ro - (span * 2) / 3;
        ring(0, 360, ro, mid1, lerp565Int(bg, glowColor, maxAlpha));
        ring(0, 360, mid1, mid2, lerp565Int(bg, glowColor, static_cast<uint8_t>(maxAlpha / 2)));
        ring(0, 360, mid2, ri, lerp565Int(bg, glowColor, static_cast<uint8_t>(maxAlpha / 5)));
    } else {
        ring(0, 360, ro, ri, lerp565Int(bg, glowColor, maxAlpha));
    }
}

void Gfx::bezelProgress(float frac01, int ro, int ri, uint16_t fg, uint16_t track) {
    ring(0, 360, ro, ri, track);
    if (frac01 > 0.005f) {
        if (frac01 > 1.0f) frac01 = 1.0f;
        ring(270, 270 + 360.0f * frac01, ro, ri, fg);
    }
}

void Gfx::modeBreadcrumbArc(int activeIdx, int totalModes, uint16_t activeC, uint16_t idleC) {
    if (totalModes <= 0) return;
    // Sleek segmented arc spanning 224° -> 316° across the top bezel of the round display
    constexpr float kSpan = 92.0f;
    constexpr float kStart = 270.0f - kSpan * 0.5f;
    float slot = kSpan / static_cast<float>(totalModes);
    float seg = slot - 2.6f;
    if (seg < 2.0f) seg = 2.0f;
    for (int i = 0; i < totalModes; i++) {
        float a0 = kStart + i * slot + 1.3f;
        if (i == activeIdx) ring(a0, a0 + seg, 118, 113, activeC);
        else ring(a0, a0 + seg, 117, 114, idleC);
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
    int padX = 7 + size * 2;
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

void Gfx::digits4(int a, int b, int cx, int y, int w, int h, int t, uint16_t c,
                  bool colon, bool blankLead, uint16_t colonColor, bool useColonColor) {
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
        uint16_t cc = useColonColor ? colonColor : c;
        _cv->fillCircle(xc + colW / 2, static_cast<int>(y + h * 0.30f), static_cast<int>(t * 0.55f), cc);
        _cv->fillCircle(xc + colW / 2, static_cast<int>(y + h * 0.70f), static_cast<int>(t * 0.55f), cc);
    }
    seg7(xc + colW + gap, y, w, h, t, (b < 0) ? -1 : b / 10, c);
    seg7(xc + colW + 2 * gap + w, y, w, h, t, (b < 0) ? -1 : b % 10, c);
}

static void drawSun(float x, float y, float s, uint16_t c) {
    for (int i = 0; i < 8; i++) {
        float deg = i * 45.0f;
        float ca = fastCosDeg(deg), sa = fastSinDeg(deg);
        Gfx::thickLine(x + ca * s * 0.56f, y + sa * s * 0.56f,
                       x + ca * s * 0.84f, y + sa * s * 0.84f, s * 0.11f, c);
    }
    int ox, oy;
    Gfx::tf.map(x, y, ox, oy);
    Gfx::canvas()->fillCircle(ox, oy, Gfx::tf.L(s * 0.40f), c);
}

static void drawMoon(float x, float y, float s, uint16_t c, uint16_t bg) {
    int ox, oy, cx, cy;
    Gfx::tf.map(x, y, ox, oy);
    Gfx::tf.map(x + s * 0.24f, y - s * 0.18f, cx, cy);
    Gfx::canvas()->fillCircle(ox, oy, Gfx::tf.L(s * 0.46f), c);
    Gfx::canvas()->fillCircle(cx, cy, Gfx::tf.L(s * 0.40f), bg);
}

static void drawCloud(float x, float y, float s, uint16_t c) {
    int x0, y0, x1, y1, x2, y2;
    Gfx::tf.map(x - s * 0.40f, y + s * 0.08f, x0, y0);
    Gfx::tf.map(x + s * 0.04f, y - s * 0.12f, x1, y1);
    Gfx::tf.map(x + s * 0.45f, y + s * 0.10f, x2, y2);
    Gfx::canvas()->fillCircle(x0, y0, Gfx::tf.L(s * 0.32f), c);
    Gfx::canvas()->fillCircle(x1, y1, Gfx::tf.L(s * 0.44f), c);
    Gfx::canvas()->fillCircle(x2, y2, Gfx::tf.L(s * 0.30f), c);
    Gfx::fillRoundBox(x, y + s * 0.22f, s * 1.44f, s * 0.35f, s * 0.17f, c);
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
                      x + s * 0.65f, y - s * 0.28f + i * s * 0.28f, s * 0.12f, cloudDim);
        }
    } else if (isRainWmo(wmoCode) && wmoCode < 95) {
        drawCloud(x, y - s * 0.14f, s, cloudDim);
        for (int i = -1; i <= 1; i++) {
            thickLine(x + i * s * 0.34f, y + s * 0.36f,
                      x + i * s * 0.34f - s * 0.12f, y + s * 0.70f, s * 0.10f, th.tear);
        }
    } else if (isSnowWmo(wmoCode)) {
        drawCloud(x, y - s * 0.14f, s, cloudBright);
        for (int i = -1; i <= 1; i++) {
            int ox, oy;
            tf.map(x + i * s * 0.34f, y + s * 0.54f + (i & 1) * s * 0.12f, ox, oy);
            _cv->fillCircle(ox, oy, tf.L(s * 0.10f), th.highlight);
        }
    } else if (wmoCode >= 95) {
        drawCloud(x, y - s * 0.16f, s, cloudDim);
        int x0, y0, x1, y1, x2, y2, x3, y3, x4, y4, x5, y5;
        tf.map(x + s * 0.12f, y + s * 0.18f, x0, y0);
        tf.map(x - s * 0.18f, y + s * 0.50f, x1, y1);
        tf.map(x + s * 0.04f, y + s * 0.48f, x2, y2);
        tf.map(x + s * 0.04f, y + s * 0.42f, x3, y3);
        tf.map(x + s * 0.20f, y + s * 0.45f, x4, y4);
        tf.map(x - s * 0.08f, y + s * 0.84f, x5, y5);
        _cv->fillTriangle(x0, y0, x1, y1, x2, y2, th.gold);
        _cv->fillTriangle(x3, y3, x4, y4, x5, y5, th.gold);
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

void Gfx::miniBulbOrb(int cx, int cy, int r, bool power, uint16_t bulbColor, uint16_t bg, uint16_t muted) {
    if (power) {
        _cv->fillCircle(cx, cy, r + 5, lerp565Int(bg, bulbColor, 62));
        _cv->fillCircle(cx, cy, r + 2, lerp565Int(bg, bulbColor, 128));
        _cv->fillCircle(cx, cy, r, bulbColor);
        _cv->fillCircle(cx - r / 3, cy - r / 3, (r / 3) > 1 ? (r / 3) : 1,
                        lerp565Int(bulbColor, rgb565(255, 255, 255), 175));
    } else {
        _cv->fillCircle(cx, cy, r, lerp565Int(bg, muted, 45));
        _cv->drawCircle(cx, cy, r, muted);
    }
}

void Gfx::gradientBar(int x, int y, int w, int h, int r, const uint16_t* stops, int stopCount, uint16_t fallback) {
    if (w <= 1 || h <= 0) return;
    if (r > h / 2) r = h / 2;
    if (r > w / 2) r = w / 2;
    if (!stops || stopCount <= 0) {
        _cv->fillRoundRect(x, y, w, h, r, fallback);
        return;
    }
    if (stopCount == 1) {
        _cv->fillRoundRect(x, y, w, h, r, stops[0]);
        return;
    }
    // Render crisp horizontal multi-stop strip gradient rounded via end-caps
    int innerW = w - 2 * r;
    if (innerW < 1) innerW = 1;
    for (int dx = 0; dx < w; dx++) {
        float t = static_cast<float>(dx) / static_cast<float>(w - 1);
        float segF = t * static_cast<float>(stopCount - 1);
        int seg = static_cast<int>(segF);
        if (seg >= stopCount - 1) seg = stopCount - 2;
        uint8_t a = static_cast<uint8_t>((segF - static_cast<float>(seg)) * 255.0f);
        uint16_t col = lerp565Int(stops[seg], stops[seg + 1], a);
        int inset = 0;
        if (dx < r) {
            int dd = r - dx;
            int dy = r - static_cast<int>(sqrtf(static_cast<float>(r * r - dd * dd)));
            inset = dy;
        } else if (dx >= w - r) {
            int dd = dx - (w - r - 1);
            int dy = r - static_cast<int>(sqrtf(static_cast<float>(r * r - dd * dd)));
            inset = dy;
        }
        int colH = h - 2 * inset;
        if (colH > 0) _cv->drawFastVLine(x + dx, y + inset, colH, col);
    }
}

void Gfx::bipolarBar(int cx, int cy, int w, int h, int val, int minVal, int maxVal,
                     uint16_t leftC, uint16_t rightC, uint16_t trackC, uint16_t knobC) {
    int x0 = cx - w / 2;
    int y0 = cy - h / 2;
    _cv->fillRoundRect(x0, y0, w, h, h / 2, trackC);
    if (maxVal <= minVal) return;
    if (val < minVal) val = minVal;
    if (val > maxVal) val = maxVal;
    int mid = (minVal + maxVal) / 2;
    if (val < mid && mid > minVal) {
        int span = ((mid - val) * (w / 2)) / (mid - minVal);
        if (span > 1) _cv->fillRoundRect(cx - span, y0, span, h, h / 2, leftC);
    } else if (val > mid && maxVal > mid) {
        int span = ((val - mid) * (w / 2)) / (maxVal - mid);
        if (span > 1) _cv->fillRoundRect(cx, y0, span, h, h / 2, rightC);
    }
    _cv->drawFastVLine(cx, y0 - 4, h + 8, knobC);
    int kx = x0 + ((val - minVal) * w) / (maxVal - minVal);
    _cv->fillCircle(kx, cy, h / 2 + 4, knobC);
}
