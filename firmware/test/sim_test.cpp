#include <cassert>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <iostream>

#include "../src/types.h"
#include "../src/net/ws_protocol.h"
#include "../src/animation/eye_physics.h"
#include "../src/animation/particles.h"
#include "../src/animation/themes.h"
#include <vector>

static void testFastTrigLut() {
    float maxErr = 0.0f;
    for (int i = -720; i <= 720; i += 3) {
        float rad = static_cast<float>(i) * 0.0174532925f;
        float eSin = std::fabs(fastSin(rad) - std::sin(rad));
        float eCos = std::fabs(fastCos(rad) - std::cos(rad));
        if (eSin > maxErr) maxErr = eSin;
        if (eCos > maxErr) maxErr = eCos;
        assert(std::fabs(fastSinDeg(static_cast<float>(i)) - std::sin(rad)) < 0.03f);
        assert(std::fabs(fastCosDeg(static_cast<float>(i)) - std::cos(rad)) < 0.03f);
    }
    assert(maxErr < 0.03f);
    std::cout << "[PASS] Fast 256-entry LUT trig verified (maxErr=" << maxErr << ")\n";
}

static void testSpringDamperConvergence() {
    EyePhysics eyes;
    eyes.reset(0);
    eyes.setTargetGaze(12.0f, -7.0f);
    eyes.setTargetDilation(1.30f);

    uint32_t now = 0;
    for (int f = 0; f < 140; f++) {
        now += 16;
        eyes.update(now, 1.0f, false, false);
        assert(std::isfinite(eyes.gazeX()) && std::isfinite(eyes.gazeY()));
        assert(std::isfinite(eyes.dilation()));
        assert(eyes.eyelidOpen() >= 0.0f && eyes.eyelidOpen() <= 1.0f);
        assert(eyes.dilation() >= 0.65f && eyes.dilation() <= 1.45f);
    }
    assert(std::fabs(eyes.gazeX() - 12.0f) < 0.9f);
    assert(std::fabs(eyes.gazeY() + 7.0f) < 0.9f);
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
        float vol = eyes.scaleX() * eyes.scaleX() * eyes.scaleY();
        assert(std::isfinite(vol) && vol > 0.7f && vol < 1.3f);
    }
    std::cout << "[PASS] Large dt sub-stepping, Caffeine jitter & volume conservation bounded\n";
}

static void testAsymmetricBlinkAndSniffAndYawn() {
    assert(EyePhysics::evalBlinkOpenness(0.0f) == 1.0f);
    assert(EyePhysics::evalBlinkOpenness(1.0f) == 1.0f);
    assert(EyePhysics::evalBlinkOpenness(0.349f) < 0.04f);
    assert(EyePhysics::evalBlinkOpenness(0.351f) < 0.04f);
    assert(EyePhysics::evalBlinkOpenness(0.175f) > 0.68f);
    float reopenMid = EyePhysics::evalBlinkOpenness(0.675f);
    assert(reopenMid > 0.64f && reopenMid < 0.77f);

    // Triple-burst bunny nose sniff curve
    assert(EyePhysics::evalSniffEnvelope(0.0f, 3) == 0.0f);
    assert(EyePhysics::evalSniffEnvelope(1.0f, 3) == 0.0f);
    assert(EyePhysics::evalSniffEnvelope(0.5f, 3) < -0.5f); // peak downward wiggle

    // Yawn curve
    assert(EyePhysics::evalYawnEnvelope(0.0f) == 0.0f);
    assert(EyePhysics::evalYawnEnvelope(0.48f) == 1.0f);
    assert(EyePhysics::evalYawnEnvelope(1.0f) == 0.0f);
    std::cout << "[PASS] Asymmetric blink, triple-burst sniff & yawn envelopes verified\n";
}

static void testLeporinePhysicsInteractions() {
    EyePhysics eyes;
    eyes.reset(0);
    // Test ambient light pupil reflex: darker room -> wider pupils!
    eyes.setAmbientLight(1.0f);
    uint32_t now = 0;
    for (int f = 0; f < 90; f++) { now += 16; eyes.updateForMood(now, 1.0f, ExprId::CHILL); }
    float brightDil = eyes.dilation();

    eyes.setAmbientLight(0.0f);
    for (int f = 0; f < 90; f++) { now += 16; eyes.updateForMood(now, 1.0f, ExprId::CHILL); }
    float darkDil = eyes.dilation();
    assert(darkDil > brightDil + 0.08f);

    // Test blink-morph expression swap
    eyes.forceDisplayMood(ExprId::CHILL);
    eyes.requestMoodTransition(ExprId::CURIOUS, now);
    assert(eyes.isTransitioning());
    for (int f = 0; f < 20; f++) { now += 16; eyes.updateForMood(now, 1.0f, ExprId::CURIOUS); }
    assert(eyes.activeDisplayMood() == ExprId::CURIOUS);
    assert(!eyes.isTransitioning());

    // Test petting combo & boop cross-eye impulse
    eyes.triggerPet(now);
    eyes.triggerPet(now + 400);
    eyes.triggerPet(now + 800);
    assert(eyes.petCombo() == 3);
    eyes.triggerBoop(now + 900);
    eyes.updateForMood(now + 920, 1.0f, ExprId::BOOP);
    assert(eyes.crossEyeBias() > 2.0f && eyes.boopFlash() > 0.5f);

    // Press anticipation squish
    eyes.setPressAnticipation(true);
    for (int f = 0; f < 10; f++) { now += 16; eyes.updateForMood(now, 1.0f, ExprId::CHILL); }
    assert(eyes.scaleY() < 0.99f && eyes.scaleX() > 1.0f);
    eyes.setPressAnticipation(false);

    std::cout << "[PASS] Leporine physics (pupil light reflex " << brightDil << "->" << darkDil
              << ", blink-morph, pet combo, boop cross-eye & squish) verified\n";
}

static void testParticleSystem() {
    ParticleSystem ps;
    ps.clear();
    assert(ps.activeCount() == 0);
    ps.burstHearts(0, 0, 6);
    assert(ps.activeCount() == 6);
    ps.burstConfetti(30); // stress beyond MAX_PARTICLES (24)
    assert(ps.activeCount() <= ParticleSystem::MAX_PARTICLES);

    // Weather rain emitter
    ps.clear();
    for (int i = 0; i < 60; i++) {
        ps.emitWeatherAmbient(61, true, false, 0.05f, true);
        ps.update(0.05f);
    }
    assert(ps.activeCount() > 0 && ps.activeCount() <= ParticleSystem::MAX_PARTICLES);

    // Advance long enough for all particles to expire
    for (int i = 0; i < 80; i++) ps.update(0.1f);
    assert(ps.activeCount() == 0);
    std::cout << "[PASS] Zero-heap fixed-pool ParticleSystem verified\n";
}

static void testButtonFsmGestures() {
    ButtonFsm b;
    b.reset();

    // Single tap: press (0..100ms), wait past DOUBLE_GAP_MS (230ms)
    assert(b.update(true, 100) == BtnEvent::NONE);
    assert(b.update(true, 150) == BtnEvent::NONE);
    assert(b.isPressed());
    assert(b.update(false, 220) == BtnEvent::NONE);
    assert(b.update(false, 350) == BtnEvent::NONE);
    assert(b.update(false, 520) == BtnEvent::SHORT);

    // Double tap: two quick taps within 230ms (with bounce rejection check)
    assert(b.update(true, 1000) == BtnEvent::NONE);
    assert(b.update(false, 1010) == BtnEvent::NONE); // mechanical bounce ignored
    assert(b.update(true, 1040) == BtnEvent::NONE);
    assert(b.update(false, 1100) == BtnEvent::NONE);
    assert(b.update(true, 1200) == BtnEvent::NONE);
    assert(b.update(false, 1300) == BtnEvent::DOUBLE); // crisp immediate release!

    // Long hold (0.65s..3s release)
    assert(b.update(true, 2000) == BtnEvent::NONE);
    assert(b.update(true, 2850) == BtnEvent::NONE);
    assert(b.update(false, 2860) == BtnEvent::LONG);

    // Very long hold (>=3s fires while held, release emits NONE)
    assert(b.update(true, 4000) == BtnEvent::NONE);
    assert(b.update(true, 7100) == BtnEvent::VLONG);
    assert(b.update(false, 7200) == BtnEvent::NONE);
    std::cout << "[PASS] ButtonFsm multi-gesture (SHORT, DOUBLE, LONG, VLONG) verified\n";
}

static void testThemesAndContrastAndAuraMirror() {
    uint16_t c = 0;
    assert(parseHexColor565("#00f2fe", c));
    assert(c == rgb565(0x00, 0xf2, 0xfe));
    assert(!parseHexColor565("00f2fe", c));
    assert(!parseHexColor565("#123", c));
    assert(!parseHexColor565("#zzzzzz", c));

    uint16_t a = rgb565(0, 0, 0);
    uint16_t b = rgb565(255, 255, 255);
    assert(lerp565Int(a, b, 0) == a);
    assert(lerp565Int(a, b, 255) == b);
    assert(lerp565(a, b, 0.5f) > a && lerp565(a, b, 0.5f) < b);

    assert(std::strcmp(getTheme(0).name, "OBSIDIAN") == 0);
    assert(getTheme(0).darkBg == true);

    // Verify ALL 13 themes have valid names and strong ink/bg readability contrast (>= 5.0:1)!
    for (int i = 0; i < static_cast<int>(ThemeId::THEME_COUNT); i++) {
        const ColorTheme& th = getTheme(i);
        assert(th.name != nullptr && std::strlen(th.name) > 0);
        float cr = computeContrastRatio(th.ink, th.bg);
        assert(cr >= 5.0f);
    }

    // Verify smooth cross-fade & Aura Mirror tinting
    ColorTheme mid = lerpTheme(getTheme(0), getTheme(1), 0.5f);
    assert(mid.bg != getTheme(0).bg && mid.bg != getTheme(1).bg);

    ColorTheme mirrored = buildAuraMirrorTheme(getTheme(0), rgb565(236, 72, 153), rgb565(30, 64, 175), 85, true);
    assert(mirrored.accent != getTheme(0).accent);

    // Perceptual gamma curve monotonic
    assert(gammaPwm(0) == 0);
    assert(gammaPwm(50) < gammaPwm(150));
    assert(gammaPwm(150) < gammaPwm(245));
    assert(gammaPwm(255) == 255);
    std::cout << "[PASS] All 13 themes (contrast >= 5:1), cross-fade, Aura Mirror & gamma PWM verified\n";
}

static void testNightWindow() {
    assert(isHourInWindow(23, 23, 7) == true);
    assert(isHourInWindow(0, 23, 7) == true);
    assert(isHourInWindow(6, 23, 7) == true);
    assert(isHourInWindow(7, 23, 7) == false);
    assert(isHourInWindow(14, 23, 7) == false);
    assert(isHourInWindow(22, 23, 7) == false);
    assert(isHourInWindow(9, 9, 17) == true);
    assert(isHourInWindow(16, 9, 17) == true);
    assert(isHourInWindow(17, 9, 17) == false);
    assert(isHourInWindow(12, 5, 5) == false);
    assert(circadianFromHour(8) == CircadianPeriod::MORNING);
    assert(circadianFromHour(14) == CircadianPeriod::DAY);
    assert(circadianFromHour(20) == CircadianPeriod::EVENING);
    assert(circadianFromHour(2) == CircadianPeriod::NIGHT);
    std::cout << "[PASS] Night mode window & circadian period helpers verified\n";
}

static void testFocusStreakRollover() {
    uint32_t last = 0, total = 0;
    uint16_t today = 0, streak = 0;

    assert(applyCompletedFocusSession(20261231, last, today, streak, total) == true);
    assert(last == 20261231 && today == 1 && streak == 1 && total == 1);
    assert(applyCompletedFocusSession(20261231, last, today, streak, total) == false);
    assert(today == 2 && streak == 1 && total == 2);
    assert(applyCompletedFocusSession(20270101, last, today, streak, total) == true);
    assert(last == 20270101 && today == 1 && streak == 2 && total == 3);
    assert(applyCompletedFocusSession(20270103, last, today, streak, total) == true);
    assert(last == 20270103 && today == 1 && streak == 1 && total == 4);
    assert(applyCompletedFocusSession(0, last, today, streak, total) == false);
    assert(today == 2 && total == 5);
    last = 20280228; today = 1; streak = 4;
    applyCompletedFocusSession(20280229, last, today, streak, total);
    assert(streak == 5);
    applyCompletedFocusSession(20280301, last, today, streak, total);
    assert(streak == 6);
    std::cout << "[PASS] Daily focus streak rollover (year & leap-year boundaries) verified\n";
}

static void testBreathingProtocols() {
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

    // 4-7-8 Relax: total 19s
    auto r1 = computeBreathFrame(5000, BreatheProtocol::RELAX_478);
    assert(r1.phase == 1 && r1.phaseSec == 7);
    auto r2 = computeBreathFrame(12000, BreatheProtocol::RELAX_478);
    assert(r2.phase == 2 && r2.phaseSec == 8);
    auto rNext = computeBreathFrame(19500, BreatheProtocol::RELAX_478);
    assert(rNext.cycle == 1 && rNext.phase == 0);

    // Coherent 5-5: total 10s, skips hold phases
    auto c1 = computeBreathFrame(6000, BreatheProtocol::COHERENT_55);
    assert(c1.phase == 2 && c1.phaseSec == 5);
    std::cout << "[PASS] Multi-protocol breathing (BOX 4-4-4-4, 4-7-8, COHERENT 5-5) verified\n";
}

static void testWsFrameBase64AndAuraJson() {
    // Base64 RFC 4648 known test vector: "Man" -> "TWFu"
    const uint8_t msg[] = {'M', 'a', 'n'};
    char b64[16];
    assert(encodeBase64(msg, 3, b64, sizeof(b64)) == 4);
    assert(std::strcmp(b64, "TWFu") == 0);

    // Asymmetric Left/Right WiZ bulbs (e.g. Tokyo Dusk)
    AuraScene tokyo = {
        "tokyo-dusk", "TOKYO DUSK", true, 85, 20,
        "#d946ef", 90, "spatial-flow", 50, 80,
        70, "rgb", "#00f2fe", 4000,
        70, "rgb", "#7c3aed", 4000,
        rgb565(217, 70, 239), rgb565(0, 242, 254), rgb565(124, 58, 237)
    };
    char json[520];
    int n = formatAuraSceneJson(tokyo, json, sizeof(json));
    assert(n > 50 && n < 520);
    assert(std::strstr(json, "\"activePreset\":\"tokyo-dusk\"") != nullptr);
    assert(std::strstr(json, "\"effect\":\"spatial-flow\"") != nullptr);
    assert(std::strstr(json, "\"wizLeft\":{\"power\":true,\"brightness\":70,\"mode\":\"rgb\",\"color\":\"#00f2fe\"") != nullptr);
    assert(std::strstr(json, "\"wizRight\":{\"power\":true,\"brightness\":70,\"mode\":\"rgb\",\"color\":\"#7c3aed\"") != nullptr);

    // Master power, brightness, contrast & desk power JSON helpers
    formatAuraMasterPowerJson(false, json, sizeof(json));
    assert(std::strcmp(json, "{\"type\":\"update\",\"payload\":{\"isMasterOn\":false}}") == 0);
    formatAuraBrightnessJson(65, json, sizeof(json));
    assert(std::strcmp(json, "{\"type\":\"update\",\"payload\":{\"isMasterOn\":true,\"masterBrightness\":65}}") == 0);
    formatAuraContrastJson(-25, json, sizeof(json));
    assert(std::strcmp(json, "{\"type\":\"update\",\"payload\":{\"contrastRatio\":-25}}") == 0);
    formatAuraDeskPowerJson(true, json, sizeof(json));
    assert(std::strcmp(json, "{\"type\":\"update\",\"payload\":{\"desk\":{\"power\":true}}}") == 0);

    // RFC 6455 extended masked WS frame round-trip
    n = formatAuraSceneJson(tokyo, json, sizeof(json));
    uint8_t mask[4] = {0x37, 0xFA, 0x21, 0x3D};
    uint8_t wire[600];
    uint32_t wLen = encodeWsTextFrame(reinterpret_cast<const uint8_t*>(json), static_cast<uint32_t>(n), mask, wire, sizeof(wire));
    assert(wLen == static_cast<uint32_t>(8 + n));
    assert(wire[0] == 0x81 && wire[1] == (0x80 | 126));
    for (int i = 0; i < n; i++) {
        assert(static_cast<char>(wire[8 + i] ^ mask[i & 3]) == json[i]);
    }
    std::cout << "[PASS] Base64, asymmetric Aura Studio JSON commands & RFC 6455 WS frame verified\n";
}

// Helper to build unmasked server->client WS frame for decoder stress tests
static std::vector<uint8_t> makeServerWsFrame(uint8_t firstByte, const std::string& payload) {
    std::vector<uint8_t> out;
    out.push_back(firstByte);
    if (payload.size() <= 125) {
        out.push_back(static_cast<uint8_t>(payload.size()));
    } else {
        out.push_back(126);
        out.push_back(static_cast<uint8_t>((payload.size() >> 8) & 0xFF));
        out.push_back(static_cast<uint8_t>(payload.size() & 0xFF));
    }
    out.insert(out.end(), payload.begin(), payload.end());
    return out;
}

static void testWsFrameDecoderEdgeCases() {
    WsFrameDecoder dec;
    dec.reset();

    // 1. Short 7-bit text frame
    auto f1 = makeServerWsFrame(0x81, "{\"type\":\"state\",\"ok\":true}");
    WsRxEvent ev = WsRxEvent::NONE;
    for (uint8_t b : f1) ev = dec.feed(b);
    assert(ev == WsRxEvent::TEXT);
    assert(std::strcmp(dec.textPayload(), "{\"type\":\"state\",\"ok\":true}") == 0);

    // 2. Large 16-bit extended Aura Studio state JSON (>1000 bytes!)
    std::string bigState = "{\"type\":\"state\",\"payload\":{\"isMasterOn\":true,\"masterBrightness\":85,"
                           "\"contrastRatio\":15,\"activePreset\":\"tokyo-dusk\",\"devices\":{\"desk\":{"
                           "\"power\":true,\"brightness\":90,\"color\":\"#d946ef\",\"effect\":\"spatial-flow\","
                           "\"hasGradient\":true,\"gradientStops\":[\"#a5f3fc\",\"#f472b6\",\"#c084fc\",\"#fef08a\"]}},"
                           "\"pad\":\"";
    bigState.append(900, 'X');
    bigState += "\"}}";
    auto f2 = makeServerWsFrame(0x81, bigState);
    ev = WsRxEvent::NONE;
    for (uint8_t b : f2) ev = dec.feed(b);
    assert(ev == WsRxEvent::TEXT);
    assert(dec.textLength() == bigState.size());
    assert(std::strstr(dec.textPayload(), "tokyo-dusk") != nullptr);

    // 3. Fragmented text frame WITH interleaved Ping control frame! (RFC 6455 legal)
    auto frag1 = makeServerWsFrame(0x01, "{\"type\":\"sta");
    auto ping  = makeServerWsFrame(0x89, "HB");
    auto frag2 = makeServerWsFrame(0x80, "te\",\"x\":1}");
    int pings = 0, texts = 0;
    for (uint8_t b : frag1) assert(dec.feed(b) == WsRxEvent::NONE);
    for (uint8_t b : ping)  { if (dec.feed(b) == WsRxEvent::PING) { pings++; assert(dec.ctrlLength() == 2); } }
    for (uint8_t b : frag2) { if (dec.feed(b) == WsRxEvent::TEXT) texts++; }
    assert(pings == 1 && texts == 1);
    assert(std::strcmp(dec.textPayload(), "{\"type\":\"state\",\"x\":1}") == 0);

    // 4. Reject masked server->client frame (RFC 6455 violation)
    uint8_t badMasked[] = {0x81, 0x82, 1, 2, 3, 4, 'a', 'b'};
    assert(dec.feed(badMasked[0]) == WsRxEvent::NONE);
    assert(dec.feed(badMasked[1]) == WsRxEvent::ERROR);

    // 5. Reject oversized frame (> MAX_PAYLOAD = 2048) safely
    uint8_t huge[4] = {0x81, 126, 0x20, 0x00}; // 8192 bytes
    assert(dec.feed(huge[0]) == WsRxEvent::NONE);
    assert(dec.feed(huge[1]) == WsRxEvent::NONE);
    assert(dec.feed(huge[2]) == WsRxEvent::NONE);
    assert(dec.feed(huge[3]) == WsRxEvent::ERROR);

    // 6. Close frame & HTTP 101 validator
    auto cls = makeServerWsFrame(0x88, "\x03\xe8");
    ev = WsRxEvent::NONE;
    for (uint8_t b : cls) ev = dec.feed(b);
    assert(ev == WsRxEvent::CLOSE);
    assert(isHttp101Upgrade("HTTP/1.1 101 Switching Protocols") == true);
    assert(isHttp101Upgrade("HTTP/1.1 101") == true);
    assert(isHttp101Upgrade("HTTP/1.1 404 Not Found") == false);
    assert(isHttp101Upgrade("HTTP/1.1 404 Not Found 101") == false);
    assert(isHttp101Upgrade("HTTP/2.0 101 Switching Protocols") == false);

    // 7. Reconnect exponential backoff + mDNS re-resolve cadence
    AuraReconnectPolicy rp;
    rp.onSuccess(0);
    assert(rp.shouldReResolveMdns() == true);
    assert(rp.onFailure(0) == 1500u);
    assert(!rp.ready(1000) && rp.ready(1500));
    assert(rp.onFailure(1500) == 3000u);
    assert(rp.shouldReResolveMdns() == true); // re-resolve on even failures!
    assert(rp.onFailure(4500) == 6000u);
    assert(rp.onFailure(10500) == 12000u);
    assert(rp.onFailure(22500) == 20000u);
    assert(rp.onFailure(42500) == 30000u);
    assert(rp.onFailure(72500) == 30000u); // capped at 30s!
    rp.onSuccess(100000);
    assert(rp.failCount == 0 && rp.ready(100000));
    std::cout << "[PASS] WsFrameDecoder (7/16-bit, fragmented+ping, errors) & reconnect backoff verified\n";
}

static void testTouchFsmAllGesturesAndStuckGuard() {
    TouchFsm t;
    t.reset();

    // Active-HIGH (TTP223 default): single pat
    assert(t.update(true, true, 100) == TouchEvent::NONE);
    assert(t.update(true, true, 130) == TouchEvent::NONE);
    assert(t.isTouched());
    assert(t.update(false, true, 200) == TouchEvent::NONE);
    assert(t.update(false, true, 560) == TouchEvent::TAP);

    // Double pat
    t.update(true, true, 1000); t.update(false, true, 1060);
    t.update(true, true, 1150); t.update(false, true, 1210);
    assert(t.update(false, true, 1570) == TouchEvent::DOUBLE_TAP);

    // Triple pat fires immediately on 3rd release!
    t.update(true, true, 2000); t.update(false, true, 2050);
    t.update(true, true, 2130); t.update(false, true, 2180);
    t.update(true, true, 2260);
    assert(t.update(false, true, 2310) == TouchEvent::TRIPLE_TAP);

    // Cuddle hold -> HOLD_START -> HOLD_LONG -> HOLD_END
    t.update(true, true, 3000);
    assert(t.update(true, true, 3660) == TouchEvent::HOLD_START);
    assert(t.isHolding());
    assert(t.update(true, true, 5810) == TouchEvent::HOLD_LONG);
    assert(t.update(false, true, 6000) == TouchEvent::HOLD_END);

    // Active-LOW polarity test
    t.reset();
    assert(t.update(false, false, 7000) == TouchEvent::NONE);
    assert(t.update(false, false, 7040) == TouchEvent::NONE);
    assert(t.isTouched());
    t.update(true, false, 7100);
    assert(t.update(true, false, 7460) == TouchEvent::TAP);

    // Stuck sensor safety watchdog (>15s continuous active)
    t.reset();
    t.update(true, true, 10000);
    assert(t.update(true, true, 10700) == TouchEvent::HOLD_START);
    assert(t.update(true, true, 13000) == TouchEvent::HOLD_LONG);
    assert(t.update(true, true, 25050) == TouchEvent::STUCK_RESET);
    assert(t.isStuck());
    assert(t.update(true, true, 26000) == TouchEvent::NONE); // stays muted while stuck
    t.update(false, true, 27000); // physically cleared!
    assert(!t.isStuck());
    std::cout << "[PASS] TouchFsm (TAP/DOUBLE/TRIPLE/CUDDLE/HOLD_LONG/active-LOW/stuck guard) verified\n";
}

static void testMillisWrapAroundSafety() {
    // Near uint32_t max rollover (49.7 days!)
    uint32_t tBefore = 0xFFFFFF00u;
    uint32_t tAfter  = 0x00000100u; // 512ms later across wrap!
    assert(elapsedMs(tAfter, tBefore) == 512u);
    assert(timeReached(tAfter, tBefore + 300u) == true);
    assert(timeReached(tBefore, tAfter) == false);

    // Physics update cleanly survives rollover!
    EyePhysics eyes;
    eyes.reset(tBefore);
    eyes.triggerBlink(tBefore, false, false);
    eyes.updateForMood(tBefore + 80u, 1.0f, ExprId::CHILL);
    eyes.updateForMood(tAfter, 1.0f, ExprId::CHILL);
    assert(std::isfinite(eyes.gazeX()) && std::isfinite(eyes.eyelidOpen()));
    std::cout << "[PASS] 49.7-day uint32_t millis() wrap-around safety verified\n";
}

static void testPageTransitionsAndModeGuidance() {
    PageTransition pt;
    pt.trigger(1000, 290, 1);
    assert(pt.slideOffsetY(1000) > 23.0f);
    assert(pt.ringSweep(1000) < 0.05f);
    assert(pt.slideOffsetY(1145) > 0.0f && pt.slideOffsetY(1145) < 10.0f);
    assert(pt.slideOffsetY(1300) == 0.0f);
    assert(!pt.active);

    // Ensure full mode cycle loops back to FACES in 8 steps!
    AppMode cur = AppMode::FACES;
    for (int i = 0; i < 8; i++) {
        assert(modeHoldPreviewHint(cur) != nullptr);
        assert(modeVlongActionHint(cur, AuraSubView::SCENES, true) != nullptr);
        cur = nextModeAfter(cur);
    }
    assert(cur == AppMode::FACES);
    std::cout << "[PASS] PageTransition spring/iris & 8-mode cycle guidance verified\n";
}

static void testRoundDisplaySafeZoneGeometry() {
    // Verify pill labels at given Y coordinates fit inside a 240px circular glass (r=118 safe)
    auto pillFits = [](const char* s, int cy, int size) -> bool {
        int len = static_cast<int>(std::strlen(s));
        int w = (len * 6 * size - size) + (7 + size * 2) * 2;
        int h = 8 * size + 8;
        float halfW = w * 0.5f;
        float dy = std::max(std::fabs(cy - h * 0.5f - 120.0f), std::fabs(cy + h * 0.5f - 120.0f));
        return (halfW * halfW + dy * dy) <= (118.0f * 118.0f);
    };

    assert(pillFits("STRETCH!", 28, 1));
    assert(pillFits("SIP WATER!", 28, 1));
    assert(pillFits("28C CLEAR | ON 80%", 46, 1));
    assert(pillFits("HYDERABAD | OFFLINE", 46, 1));
    assert(pillFits("NEXT: STOPWATCH", 198, 1));
    assert(pillFits("CANCEL TIMER", 198, 1));
    assert(pillFits("3s: 25/5 <-> 50/10", 198, 1));
    assert(pillFits("3s: ROOM POWER", 198, 1));
    assert(pillFits("DEEP FOCUS", 200, 1));
    assert(pillFits("LATE NIGHT", 200, 1));
    std::cout << "[PASS] Round 240x240 display circular safe-zone geometry verified\n";
}

static void testHyderabadDefaultAndZeroCoords() {
    // Verify Hyderabad Aparna Zenon weather label formatting & bounds
    assert(std::strcmp(wmoToShortLabel(0, true), "CLEAR") == 0);
    assert(std::strcmp(wmoToShortLabel(61, true), "RAIN") == 0);
    assert(std::strcmp(wmoToShortLabel(95, false), "STORM") == 0);
    assert(isRainWmo(63) && isRainWmo(95) && !isRainWmo(0));
    assert(isSnowWmo(71) && !isSnowWmo(61));
    assert(kelvinToRgb565(2000) != kelvinToRgb565(5000));
    std::cout << "[PASS] Weather labels, WMO helpers & CCT Kelvin->RGB565 verified\n";
}

static void testDualTouchCoordinator() {
    DualTouchCoordinator dt;
    dt.reset();

    // 1. Left -> Right petting swipe (STROKE_LR)
    assert(dt.update(true, false, 100) == StereoTouchEvent::NONE);
    assert(dt.update(false, false, 220) == StereoTouchEvent::NONE);
    assert(dt.update(false, true, 420) == StereoTouchEvent::STROKE_LR);
    assert(dt.shouldSuppressSingleTap(500) == true);
    dt.update(false, false, 520);

    // 2. Right -> Left petting swipe (STROKE_RL)
    assert(dt.update(false, true, 1200) == StereoTouchEvent::NONE);
    assert(dt.update(false, false, 1300) == StereoTouchEvent::NONE);
    assert(dt.update(true, false, 1500) == StereoTouchEvent::STROKE_RL);
    dt.update(false, false, 1600);

    // 3. Simultaneous quick tap on both cheeks -> BOTH_TAP
    assert(dt.update(true, true, 2400) == StereoTouchEvent::NONE);
    assert(dt.update(false, false, 2550) == StereoTouchEvent::BOTH_TAP);

    // 4. Two-handed cheek-squish hug -> BOTH_HOLD_START -> BOTH_HOLD_LONG -> BOTH_HOLD_END
    assert(dt.update(true, true, 3500) == StereoTouchEvent::NONE);
    assert(dt.update(true, true, 3960) == StereoTouchEvent::BOTH_HOLD_START);
    assert(dt.isBothHolding() == true);
    assert(dt.update(true, true, 6320) == StereoTouchEvent::BOTH_HOLD_LONG);
    assert(dt.update(false, true, 6400) == StereoTouchEvent::BOTH_HOLD_END);
    assert(dt.isBothHolding() == false);

    // 5. Slow gap beyond 650ms does NOT falsely trigger swipe
    dt.update(false, false, 7000);
    dt.update(true, false, 7100);
    dt.update(false, false, 7200);
    assert(dt.update(false, true, 8100) == StereoTouchEvent::NONE);
    std::cout << "[PASS] DualTouchCoordinator (STROKE_LR/RL, BOTH_TAP, cheek-squish hug & suppression) verified\n";
}

static void testAuditRegressions() {
    // 1. Strict ESP32-C3 SuperMini safe touch GPIO whitelist (only GPIO 7 and 20)
    for (int p = 0; p <= 25; p++) {
        bool expected = (p == 7 || p == 20);
        assert(isSafeTouchPin(static_cast<uint8_t>(p)) == expected);
    }

    // 2. Fragmented binary frame (0x02 + 0x00) skipped without leaking into text buffer
    WsFrameDecoder dec;
    dec.reset();
    auto bin1 = makeServerWsFrame(0x02, std::string(16, '\x55'));
    auto bin2 = makeServerWsFrame(0x80, std::string(16, '\xAA'));
    for (uint8_t b : bin1) assert(dec.feed(b) == WsRxEvent::NONE);
    for (uint8_t b : bin2) assert(dec.feed(b) == WsRxEvent::NONE);
    auto txt = makeServerWsFrame(0x81, "{\"ok\":1}");
    WsRxEvent ev = WsRxEvent::NONE;
    for (uint8_t b : txt) ev = dec.feed(b);
    assert(ev == WsRxEvent::TEXT && std::strcmp(dec.textPayload(), "{\"ok\":1}") == 0);

    // 3. computeBoxBreath with phaseSec=0 never divides by zero
    auto b0 = computeBoxBreath(1000, 0);
    assert(b0.phaseSec == 4);

    // 4. 24.8-day rollover without boop never triggers ghost boop
    EyePhysics eyes;
    eyes.reset(0);
    eyes.updateForMood(0x90000000u, 1.0f, ExprId::CHILL);
    assert(eyes.boopFlash() == 0.0f && eyes.crossEyeBias() == 0.0f);

    // 5. Dual swipe clears pending single-pad taps so no trailing ghost tap fires
    TouchFsm tL, tR;
    DualTouchCoordinator dt;
    tL.reset(); tR.reset(); dt.reset();
    tL.update(true, true, 100);  tL.update(true, true, 140);
    tL.update(false, true, 200); tL.update(false, true, 240);
    dt.update(true, false, 140);
    dt.update(false, false, 240);
    tR.update(true, true, 320);  tR.update(true, true, 360);
    assert(dt.update(false, true, 360) == StereoTouchEvent::STROKE_LR);
    tL.clearPendingTaps();
    tR.clearPendingTaps();
    tR.update(false, true, 420); tR.update(false, true, 460);
    assert(tL.update(false, true, 850) == TouchEvent::NONE);
    assert(tR.update(false, true, 850) == TouchEvent::NONE);

    // 6. TIMER_* modes emit empty VLONG hint (no misleading "3s: ACTION")
    assert(std::strlen(modeVlongActionHint(AppMode::TIMER_SET, AuraSubView::SCENES, true)) == 0);
    assert(std::strlen(modeVlongActionHint(AppMode::TIMER_RUN, AuraSubView::SCENES, true)) == 0);
    assert(std::strlen(modeVlongActionHint(AppMode::TIMER_DONE, AuraSubView::SCENES, true)) == 0);

    // 7. Worst-case Aura Studio scene JSON (longest ID/effect strings) fits inside jsonBuf[520] & frameBuf[548]
    AuraScene longest = {
        "emerald-rainforest", "MALDIVES", true, 100, -50,
        "#14b8a6", 100, "bioluminescent-tide", 100, 100,
        100, "rgb", "#1e3a8a", 6500,
        100, "rgb", "#0f172a", 6500,
        0, 0, 0
    };
    char jbuf[520];
    int jlen = formatAuraSceneJson(longest, jbuf, sizeof(jbuf));
    assert(jlen > 100 && jlen < 520);
    uint8_t mask[4] = {1, 2, 3, 4}, wire[548];
    uint32_t wlen = encodeWsTextFrame(reinterpret_cast<const uint8_t*>(jbuf), static_cast<uint32_t>(jlen), mask, wire, sizeof(wire));
    assert(wlen > 0 && wlen <= sizeof(wire));

    std::cout << "[PASS] Audit regressions (pin whitelist, frag-bin, 24.8d boop, swipe-tap, VLONG, max JSON=" << jlen << "B) verified\n";
}

int main() {
    std::cout << "=== Smart Bunny v2.3.1 Host Simulation Test Suite ===\n";
    testFastTrigLut();
    testSpringDamperConvergence();
    testLargeDtStability();
    testAsymmetricBlinkAndSniffAndYawn();
    testLeporinePhysicsInteractions();
    testParticleSystem();
    testButtonFsmGestures();
    testThemesAndContrastAndAuraMirror();
    testNightWindow();
    testFocusStreakRollover();
    testBreathingProtocols();
    testWsFrameBase64AndAuraJson();
    testWsFrameDecoderEdgeCases();
    testTouchFsmAllGesturesAndStuckGuard();
    testMillisWrapAroundSafety();
    testPageTransitionsAndModeGuidance();
    testRoundDisplaySafeZoneGeometry();
    testHyderabadDefaultAndZeroCoords();
    testDualTouchCoordinator();
    testAuditRegressions();
    std::cout << "ALL 20 TEST SUITES PASSED!\n";
    return 0;
}
