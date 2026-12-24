#include <cassert>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <iostream>
#include <string>

#include "../src/types.h"
#include "../src/animation/eye_physics.h"
#include "../src/animation/themes.h"

static void testSpringDamperConvergence() {
    EyePhysics eyes;
    eyes.reset(0);
    eyes.setTargetGaze(12.0f, -7.0f);
    eyes.setTargetDilation(1.30f);

    uint32_t now = 0;
    for (int f = 0; f < 120; f++) {
        now += 16;
        eyes.update(now, 1.0f, false, false);
        assert(!std::isnan(eyes.gazeX()) && !std::isnan(eyes.gazeY()));
        assert(!std::isnan(eyes.dilation()));
        assert(eyes.eyelidOpen() >= 0.0f && eyes.eyelidOpen() <= 1.0f);
        assert(eyes.dilation() >= 0.65f && eyes.dilation() <= 1.45f);
    }
    assert(std::fabs(eyes.gazeX() - 12.0f) < 0.8f);
    assert(std::fabs(eyes.gazeY() + 7.0f) < 0.8f);
    assert(std::fabs(eyes.dilation() - 1.30f) < 0.05f);
    std::cout << "[PASS] Spring-damper gaze & dilation converged ("
              << eyes.gazeX() << ", " << eyes.gazeY()
              << "), dilation=" << eyes.dilation() << "\n";
}

static void testLargeDtStability() {
    EyePhysics eyes;
    eyes.reset(0);
    eyes.setTargetGaze(-14.0f, 8.0f);
    uint32_t now = 0;
    for (int f = 0; f < 80; f++) {
        now += 40;
        eyes.update(now, 2.4f, false, true);
        assert(std::isfinite(eyes.gazeX()) && std::isfinite(eyes.gazeY()));
        assert(std::fabs(eyes.gazeX()) <= 18.0f && std::fabs(eyes.gazeY()) <= 12.0f);
    }
    std::cout << "[PASS] Large dt sub-stepping & Caffeine jitter stay bounded\n";
}

static void testAsymmetricBlinkCurve() {
    assert(EyePhysics::evalBlinkOpenness(0.0f) == 1.0f);
    assert(EyePhysics::evalBlinkOpenness(1.0f) == 1.0f);
    // At 0.35 (bottom of close), openness should be near 0
    assert(EyePhysics::evalBlinkOpenness(0.349f) < 0.02f);
    assert(EyePhysics::evalBlinkOpenness(0.351f) < 0.02f);
    // Asymmetric: halfway through close (0.175) should still be fairly open (accelerating drop)
    assert(EyePhysics::evalBlinkOpenness(0.175f) > 0.70f);
    // Halfway through reopen (0.675) should be around sin(pi/4) ~ 0.707
    float reopenMid = EyePhysics::evalBlinkOpenness(0.675f);
    assert(reopenMid > 0.65f && reopenMid < 0.76f);
    std::cout << "[PASS] Asymmetric biological blink profile verified\n";
}

static void testThemesAndColorHelpers() {
    uint16_t c = 0;
    assert(parseHexColor565("#00f2fe", c));
    assert(c == rgb565(0x00, 0xf2, 0xfe));
    assert(!parseHexColor565("00f2fe", c));
    assert(!parseHexColor565("#123", c));
    assert(!parseHexColor565("#zzzzzz", c));

    uint16_t a = rgb565(0, 0, 0);
    uint16_t b = rgb565(255, 255, 255);
    assert(lerp565(a, b, 0.0f) == a);
    assert(lerp565(a, b, 1.0f) == b);
    uint16_t mid = lerp565(a, b, 0.5f);
    assert(mid > a && mid < b);

    // Ensure Obsidian is default theme (index 0) and all 8 themes have names
    assert(std::strcmp(getTheme(0).name, "OBSIDIAN") == 0);
    assert(getTheme(0).darkBg == true);
    for (int i = 0; i < static_cast<int>(ThemeId::THEME_COUNT); i++) {
        assert(getTheme(i).name != nullptr && std::strlen(getTheme(i).name) > 0);
    }
    std::cout << "[PASS] Themes, RGB565 lerp & hex color parser verified\n";
}

static void testNightWindow() {
    // Wrap-around window 23:00 -> 07:00
    assert(isHourInWindow(23, 23, 7) == true);
    assert(isHourInWindow(0, 23, 7) == true);
    assert(isHourInWindow(6, 23, 7) == true);
    assert(isHourInWindow(7, 23, 7) == false);
    assert(isHourInWindow(14, 23, 7) == false);
    assert(isHourInWindow(22, 23, 7) == false);
    // Daytime window 9:00 -> 17:00
    assert(isHourInWindow(9, 9, 17) == true);
    assert(isHourInWindow(16, 9, 17) == true);
    assert(isHourInWindow(17, 9, 17) == false);
    assert(isHourInWindow(8, 9, 17) == false);
    // Disabled equal bounds
    assert(isHourInWindow(12, 5, 5) == false);
    std::cout << "[PASS] Night mode midnight wrap-around window logic verified\n";
}

static void testFocusStreakRollover() {
    uint32_t last = 0, total = 0;
    uint16_t today = 0, streak = 0;

    // First session on Dec 31, 2026
    assert(applyCompletedFocusSession(20261231, last, today, streak, total) == true);
    assert(last == 20261231 && today == 1 && streak == 1 && total == 1);

    // Second session same day
    assert(applyCompletedFocusSession(20261231, last, today, streak, total) == false);
    assert(today == 2 && streak == 1 && total == 2);

    // Next consecutive day across year boundary (Jan 1, 2027!)
    assert(applyCompletedFocusSession(20270101, last, today, streak, total) == true);
    assert(last == 20270101 && today == 1 && streak == 2 && total == 3);

    // Missed a day -> streak resets to 1
    assert(applyCompletedFocusSession(20270103, last, today, streak, total) == true);
    assert(last == 20270103 && today == 1 && streak == 1 && total == 4);

    // Offline (no NTP yet, todayKey == 0)
    assert(applyCompletedFocusSession(0, last, today, streak, total) == false);
    assert(today == 2 && total == 5);

    // Leap year check: Feb 28 2028 -> Feb 29 2028 -> Mar 1 2028
    last = 20280228; today = 1; streak = 4;
    applyCompletedFocusSession(20280229, last, today, streak, total);
    assert(streak == 5);
    applyCompletedFocusSession(20280301, last, today, streak, total);
    assert(streak == 6);
    std::cout << "[PASS] Daily focus streak rollover (year & leap-year boundaries) verified\n";
}

static void testBoxBreathing() {
    auto b0 = computeBoxBreath(0, 4);
    assert(b0.phase == 0 && std::strcmp(b0.label, "INHALE") == 0 && b0.radiusScale < 0.40f);
    auto b1 = computeBoxBreath(4000, 4);
    assert(b1.phase == 1 && std::strcmp(b1.label, "HOLD") == 0 && b1.radiusScale > 0.99f);
    auto b2 = computeBoxBreath(8000, 4);
    assert(b2.phase == 2 && std::strcmp(b2.label, "EXHALE") == 0 && b2.radiusScale > 0.99f);
    auto b3 = computeBoxBreath(12000, 4);
    assert(b3.phase == 3 && std::strcmp(b3.label, "HOLD") == 0 && b3.radiusScale < 0.40f);
    auto b4 = computeBoxBreath(16500, 4);
    assert(b4.cycle == 1 && b4.phase == 0);
    std::cout << "[PASS] Box breathing 4-4-4-4 state cycle verified\n";
}

static void testWsFrameAndAuraJson() {
    AuraScene focus = {
        "deep-focus", "DEEP FOCUS", true, 80, 35,
        "#00f2fe", 95, "solid", 50, 50,
        25, "cct", "#ffffff", 4500, rgb565(0, 242, 254)
    };
    char json[512];
    int n = formatAuraSceneJson(focus, json, sizeof(json));
    assert(n > 50 && n < 512);
    assert(std::strstr(json, "\"type\":\"update\"") != nullptr);
    assert(std::strstr(json, "\"activePreset\":\"deep-focus\"") != nullptr);
    assert(std::strstr(json, "\"contrastRatio\":35") != nullptr);
    assert(std::strstr(json, "\"kelvin\":4500") != nullptr);

    // Encode extended (>125 bytes) masked RFC 6455 text frame and unmask to verify exact round-trip
    uint8_t mask[4] = {0x37, 0xFA, 0x21, 0x3D};
    uint8_t wire[600];
    uint32_t wLen = encodeWsTextFrame(reinterpret_cast<const uint8_t*>(json), static_cast<uint32_t>(n), mask, wire, sizeof(wire));
    assert(wLen == static_cast<uint32_t>(8 + n));
    assert(wire[0] == 0x81);
    assert(wire[1] == (0x80 | 126));
    uint32_t decodedLen = (static_cast<uint32_t>(wire[2]) << 8) | wire[3];
    assert(decodedLen == static_cast<uint32_t>(n));
    for (int i = 0; i < n; i++) {
        assert(static_cast<char>(wire[8 + i] ^ mask[i & 3]) == json[i]);
    }

    // Room OFF compact payload (<= 125 bytes -> 6-byte header)
    AuraScene off = {"off", "ROOM OFF", false, 0, 0, "#000000", 0, "solid", 0, 0, 0, "cct", "#000000", 2700, 0};
    int offLen = formatAuraSceneJson(off, json, sizeof(json));
    assert(std::strcmp(json, "{\"type\":\"update\",\"payload\":{\"isMasterOn\":false}}") == 0);
    uint32_t wOff = encodeWsTextFrame(reinterpret_cast<const uint8_t*>(json), static_cast<uint32_t>(offLen), mask, wire, sizeof(wire));
    assert(wOff == static_cast<uint32_t>(6 + offLen));
    assert(wire[1] == (0x80 | offLen));
    std::cout << "[PASS] Aura Studio JSON & RFC 6455 masked WS frame encoding verified\n";
}

int main() {
    std::cout << "=== Smart Bunny Host Simulation Test Suite ===\n";
    testSpringDamperConvergence();
    testLargeDtStability();
    testAsymmetricBlinkCurve();
    testThemesAndColorHelpers();
    testNightWindow();
    testFocusStreakRollover();
    testBoxBreathing();
    testWsFrameAndAuraJson();
    std::cout << "ALL 8 TEST SUITES PASSED!\n";
    return 0;
}
