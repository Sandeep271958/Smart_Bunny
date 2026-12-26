#pragma once

#include <stdint.h>
#include "../types.h"

// =============================================================================
// ORGANIC LEPORINE (BUNNY) PHYSICS ENGINE
// Inspired by real rabbit biomechanics + Hopper Desk Robot ("Barki") spring laws.
// Pure C++ (zero Arduino dependency -> fully host-testable & zero heap!)
// =============================================================================

struct Vec2 {
    float x = 0.0f;
    float y = 0.0f;
    Vec2() = default;
    Vec2(float x_, float y_) : x(x_), y(y_) {}
    Vec2 operator+(const Vec2& o) const { return Vec2(x + o.x, y + o.y); }
    Vec2 operator-(const Vec2& o) const { return Vec2(x - o.x, y - o.y); }
    Vec2 operator*(float s) const { return Vec2(x * s, y * s); }
};

// Second-order damped spring scalar (semi-implicit Euler with velocity limit)
struct Spring1D {
    float val = 0.0f;
    float target = 0.0f;
    float vel = 0.0f;

    void reset(float v) { val = v; target = v; vel = 0.0f; }
    void step(float k, float c, float h) {
        float acc = (target - val) * k - vel * c;
        vel += acc * h;
        val += vel * h;
    }
};

// Biological physics profile per expression mood
struct MoodPhysicsProfile {
    float gazeK;
    float gazeC;
    float targetDilation;
    float upperLidDroop;    // 0=wide open, 0.55=sleepy half-lid
    float lowerLidLift;     // 0=neutral, 0.35=warm Duchenne cheek smile
    float browTiltDeg;      // +angry/focused, -sad/worried
    float browY;            // offset from default brow Y
    float blushTarget;      // 0.6..1.5 cheek warmth
    float whiskerSpread;    // -6 (tense) .. +8 (happy/excited)
    float breathBpm;        // 12..36 breaths per min
    float sniffChance;      // 0..1 relative sniff burst frequency
    float sniffAmp;         // 1.0..4.0 px sniff magnitude
    float tiltBiasDeg;      // resting head tilt preference
    bool allowSaccades;
    bool caffeineJitter;
};

const MoodPhysicsProfile& getMoodProfile(ExprId id);

class EyePhysics {
public:
    static constexpr float SPRING_K = 0.14f;
    static constexpr float DAMPING_C = 0.68f;
    static constexpr float MASS = 1.0f;
    static constexpr uint32_t BLINK_DURATION_MS = 180;
    static constexpr uint32_t SLOW_BLINK_DURATION_MS = 380;
    static constexpr uint32_t YAWN_DURATION_MS = 1900;

    void reset(uint32_t nowMs);
    void update(uint32_t nowMs, float dtFrames, bool allowSaccades, bool caffeineJitter);
    // Rich overload driving full emotional spring morphing from ExprId
    void updateForMood(uint32_t nowMs, float dtFrames, ExprId mood);

    void setTargetGaze(float x, float y);
    void setTargetDilation(float d);
    void setAmbientLight(float level01);      // 0=dark room (wide pupils), 1=bright room
    void setPressAnticipation(bool pressed);  // Instant tactile squish under finger!
    void setBreathOverride(float scale01);    // Sync breathing to Breathe mode (-1 = auto)

    // Expressive impulses & natural bunny triggers
    void triggerBlink(uint32_t nowMs, bool slowAffectionate = false, bool doubleBlink = false);
    void triggerSniffBurst(uint32_t nowMs, uint8_t pulses = 3, float strength = 1.0f);
    void triggerHop(float strength = 1.0f);
    void triggerSquash(float amount = 0.12f);
    void triggerTilt(float deg, float velImpulse = 0.0f);
    void triggerBoop(uint32_t nowMs);
    void triggerPet(uint32_t nowMs);
    void triggerYawn(uint32_t nowMs);
    void triggerStartle(uint32_t nowMs);
    void triggerCelebrate(uint32_t nowMs);

    // Smooth expression blink-morph (closes lid, flips displayMood at peak closure, pops open!)
    void requestMoodTransition(ExprId target, uint32_t nowMs);
    ExprId activeDisplayMood() const { return _displayMood; }
    bool isTransitioning() const { return _morphActive; }
    void forceDisplayMood(ExprId mood);

    // Classic getters (100% backwards-compatible)
    float gazeX() const { return _gaze.x; }
    float gazeY() const { return _gaze.y; }
    float blinkClosed() const { return 1.0f - _eyelidOpen; }
    float eyelidOpen() const { return _eyelidOpen; }
    float dilation() const { return _dilation; }
    float noseTwitch() const { return _twitch; }

    // v2.0 Organic bunny physics getters
    float noseFlare() const { return _noseFlare; }
    float upperLidDroop() const { return _upperDroop.val; }
    float lowerLidLift() const { return _lowerLift.val; }
    float browTiltDeg() const { return _browTilt.val; }
    float browYOffset() const { return _browY.val; }
    float blushLevel() const { return _blush.val; }
    float whiskerSpread() const { return _whiskerSpread.val; }
    float whiskerLagY() const { return _whiskerLag.val; }
    float headTiltDeg() const { return _headTilt.val; }
    float headTiltRad() const { return _headTilt.val * 0.0174532925f; }
    float scaleX() const { return _scaleX; }
    float scaleY() const { return _scaleY; }
    float bobY() const { return _bobY; }
    float breathWave() const { return _breathWave; }  // -1..+1
    float yawnAmount() const { return _yawnAmt; }     // 0..1
    float boopFlash() const { return _boopAmt; }      // 0..1
    float crownLagX() const { return _crownLagX.val; }
    float crownLagY() const { return _crownLagY.val; }
    float crossEyeBias() const { return _crossEye; }  // >0 looks inward at nose during boop!
    uint8_t petCombo() const { return _petCombo; }

    // Pure curve helpers for host unit testing
    static float evalBlinkOpenness(float progress);
    static float evalSniffEnvelope(float progress, uint8_t pulses);
    static float evalYawnEnvelope(float progress);

private:
    uint32_t nextRand(uint32_t lo, uint32_t hi);
    void stepCore(uint32_t nowMs, float dtFrames, const MoodPhysicsProfile& prof);

    Vec2 _gaze;
    Vec2 _targetGaze;
    Vec2 _vel;

    float _dilation = 1.0f;
    float _targetDilation = 1.0f;
    float _dilationVel = 0.0f;
    float _ambientLight = 0.7f;
    bool  _hasExternalDilation = false;
    bool  _hasExternalGaze = false;

    float _eyelidOpen = 1.0f;
    bool _blinking = false;
    bool _slowBlink = false;
    bool _doubleBlinkPending = false;
    uint32_t _blinkStartMs = 0;
    uint32_t _blinkDurMs = BLINK_DURATION_MS;
    uint32_t _nextBlinkMs = 0;
    uint32_t _nextSaccadeMs = 0;

    // Multi-burst bunny nose sniff
    float _twitch = 0.0f;
    float _noseFlare = 0.0f;
    bool _sniffing = false;
    uint8_t _sniffPulses = 3;
    float _sniffStrength = 1.0f;
    uint32_t _sniffDurMs = 520;
    uint32_t _twitchStartMs = 0;
    uint32_t _nextTwitchMs = 0;

    // Expression-coupled morphing springs
    Spring1D _upperDroop;
    Spring1D _lowerLift;
    Spring1D _browTilt;
    Spring1D _browY;
    Spring1D _blush;
    Spring1D _whiskerSpread;
    Spring1D _whiskerLag;
    Spring1D _headTilt;
    Spring1D _squash;        // >0 squashes wide & short, <0 stretches tall & narrow
    Spring1D _hop;           // vertical jump offset in face px
    Spring1D _crownLagX;
    Spring1D _crownLagY;

    float _scaleX = 1.0f;
    float _scaleY = 1.0f;
    float _bobY = 0.0f;
    float _prevBobY = 0.0f;
    float _breathPhase = 0.0f;
    float _breathWave = 0.0f;
    float _breathOverride = -1.0f;
    float _sighAmt = 0.0f;
    uint32_t _nextTiltMs = 0;
    bool _pressAnticipation = false;

    // Yawn & Boop envelopes
    bool _yawning = false;
    uint32_t _yawnStartMs = 0;
    float _yawnAmt = 0.0f;

    bool _booping = false;
    uint32_t _boopUntilMs = 0;
    uint32_t _boopStartMs = 0;
    float _boopAmt = 0.0f;
    float _crossEye = 0.0f;

    // Petting combo
    uint32_t _lastPetMs = 0;
    uint8_t _petCombo = 0;

    // Blink-morph expression transitions
    bool _morphActive = false;
    bool _morphSwapped = false;
    ExprId _displayMood = ExprId::CHILL;
    ExprId _pendingMood = ExprId::CHILL;
    uint32_t _morphStartMs = 0;

    uint32_t _rng = 0xB011CAFEu;
};
