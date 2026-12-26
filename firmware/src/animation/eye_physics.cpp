#include "eye_physics.h"
#include <cmath>

static inline float clampf(float v, float lo, float hi) {
    return (v < lo) ? lo : ((v > hi) ? hi : v);
}

static constexpr MoodPhysicsProfile kMoodProfiles[static_cast<int>(ExprId::EXPR_COUNT)] = {
    //  gazeK  gazeC  dil   uDrp  lLft  bTilt  bY    blsh  wSpr  bpm   snfC  snfA  tilt  sacc   caff
    { 0.14f, 0.68f, 1.00f, 0.04f, 0.05f,  0.0f,  0.0f, 0.95f,  0.0f, 18.0f, 0.55f, 2.8f,  0.0f, true,  false }, // CHILL
    { 0.17f, 0.64f, 1.15f, 0.00f, 0.30f, -2.0f, -2.0f, 1.25f,  3.5f, 23.0f, 0.78f, 3.2f,  2.5f, true,  false }, // HAPPY
    { 0.18f, 0.60f, 1.18f, 0.05f, 0.45f, -3.0f, -3.0f, 1.28f,  5.0f, 28.0f, 0.65f, 3.4f,  0.0f, true,  false }, // LAUGH
    { 0.12f, 0.72f, 1.32f, 0.02f, 0.25f, -2.0f, -2.0f, 1.35f,  3.0f, 20.0f, 0.70f, 2.6f,  4.0f, true,  false }, // LOVE
    { 0.15f, 0.66f, 1.10f, 0.02f, 0.18f,  0.0f, -1.0f, 1.15f,  2.5f, 20.0f, 0.65f, 2.8f, -4.5f, true,  false }, // WINK
    { 0.20f, 0.58f, 1.26f, 0.00f, 0.06f, -3.0f, -4.0f, 0.92f,  2.0f, 21.0f, 0.95f, 3.8f, 11.5f, true,  false }, // CURIOUS
    { 0.24f, 0.52f, 1.36f, 0.00f, 0.00f, -4.0f, -8.0f, 0.85f, -5.0f, 28.0f, 0.40f, 2.2f,  0.0f, true,  false }, // SURPRISED
    { 0.18f, 0.62f, 1.30f, 0.00f, 0.20f,  0.0f, -4.0f, 1.22f,  4.5f, 25.0f, 0.70f, 3.0f,  2.0f, true,  false }, // STARSTRUCK
    { 0.06f, 0.82f, 1.18f, 0.58f, 0.05f, -2.0f,  2.0f, 0.78f, -2.0f, 12.0f, 0.25f, 1.6f, -5.0f, false, false }, // SLEEPY
    { 0.10f, 0.76f, 1.16f, 0.22f, 0.20f, -4.0f,  1.0f, 1.42f, -1.5f, 17.0f, 0.55f, 2.0f, -7.0f, false, false }, // SHY
    { 0.22f, 0.58f, 0.78f, 0.28f, 0.12f, 11.0f,  5.0f, 1.20f, -4.5f, 29.0f, 0.80f, 3.0f,  0.0f, true,  false }, // ANGRY
    { 0.10f, 0.78f, 1.10f, 0.10f, 0.05f,  0.0f,  0.0f, 0.90f,  1.0f, 22.0f, 0.30f, 1.8f,  0.0f, true,  false }, // DIZZY
    { 0.15f, 0.70f, 0.84f, 0.42f, 0.18f,  4.0f,  2.0f, 0.72f, -2.0f, 16.0f, 0.50f, 2.0f,  5.5f, true,  false }, // SUSPICIOUS
    { 0.08f, 0.80f, 1.22f, 0.34f, 0.04f, -8.0f,  2.0f, 0.70f, -5.0f, 14.0f, 0.35f, 1.6f, -4.0f, false, false }, // SAD
    { 0.18f, 0.78f, 0.88f, 0.18f, 0.08f,  4.5f,  2.0f, 0.55f, -1.0f, 15.0f, 0.28f, 1.5f,  0.0f, false, false }, // DEEP_FOCUS
    { 0.09f, 0.78f, 1.24f, 0.38f, 0.08f, -1.0f,  1.0f, 0.82f, -1.0f, 14.0f, 0.40f, 2.0f,  2.0f, true,  false }, // LATE_NIGHT
    { 0.28f, 0.48f, 1.38f, 0.00f, 0.00f,  2.0f, -3.0f, 1.08f,  4.0f, 34.0f, 0.92f, 3.6f,  0.0f, true,  true  }, // CAFFEINE
    { 0.20f, 0.58f, 1.22f, 0.00f, 0.35f, -2.0f, -4.0f, 1.30f,  6.0f, 27.0f, 0.80f, 3.3f,  0.0f, true,  false }, // VICTORY
    { 0.16f, 0.66f, 1.12f, 0.02f, 0.28f,  0.0f, -1.0f, 1.22f,  4.0f, 22.0f, 0.98f, 3.8f,  3.0f, true,  false }, // CARROT
    // v2.0 New Natural Moods
    { 0.08f, 0.80f, 1.20f, 0.48f, 0.15f, -3.0f,  1.0f, 0.92f, -2.0f, 11.0f, 0.22f, 1.5f,  3.5f, false, false }, // YAWN
    { 0.24f, 0.50f, 1.35f, 0.00f, 0.18f, -3.0f, -6.0f, 1.42f,  6.0f, 26.0f, 0.95f, 4.0f, -3.0f, false, false }, // BOOP
    { 0.09f, 0.78f, 1.26f, 0.26f, 0.28f, -2.0f,  0.0f, 1.24f,  1.5f, 14.0f, 0.50f, 2.2f,  4.5f, true,  false }, // COZY
    { 0.10f, 0.76f, 1.22f, 0.16f, 0.06f, -3.0f,  1.0f, 0.82f, -1.0f, 15.0f, 0.40f, 2.0f, -3.5f, true,  false }, // RAINY
    { 0.18f, 0.62f, 1.18f, 0.04f, 0.28f,  0.0f, -1.0f, 1.18f,  3.5f, 24.0f, 0.72f, 2.8f,  0.0f, true,  false }  // MUSIC
};

const MoodPhysicsProfile& getMoodProfile(ExprId id) {
    int i = static_cast<int>(id);
    if (i < 0 || i >= static_cast<int>(ExprId::EXPR_COUNT)) i = 0;
    return kMoodProfiles[i];
}

uint32_t EyePhysics::nextRand(uint32_t lo, uint32_t hi) {
    if (hi <= lo) return lo;
    uint32_t x = _rng;
    x ^= x << 13;
    x ^= x >> 17;
    x ^= x << 5;
    _rng = x ? x : 0xB011CAFEu;
    return lo + (_rng % (hi - lo));
}

float EyePhysics::evalBlinkOpenness(float progress) {
    if (progress <= 0.0f || progress >= 1.0f) return 1.0f;
    // Asymmetric biological profile: 35% rapid accelerating close, 65% elastic reopen
    if (progress < 0.35f) {
        float t = progress / 0.35f;
        return clampf(1.0f - (t * t), 0.0f, 1.0f);
    }
    float t = (progress - 0.35f) / 0.65f;
    return clampf(fastSin(t * 1.5707963f), 0.0f, 1.0f);
}

float EyePhysics::evalSniffEnvelope(float progress, uint8_t pulses) {
    if (progress <= 0.0f || progress >= 1.0f || pulses == 0) return 0.0f;
    // Organic rabbit nose sniff: quick soft attack, damped burst of N oscillations, gentle release
    float env = (progress < 0.14f)
        ? (progress / 0.14f)
        : (progress > 0.72f ? (1.0f - progress) / 0.28f : 1.0f);
    float osc = fabsf(fastSin(progress * static_cast<float>(pulses) * 3.14159265f));
    return -env * osc;
}

float EyePhysics::evalYawnEnvelope(float progress) {
    if (progress <= 0.0f || progress >= 1.0f) return 0.0f;
    // Smooth inhale rise -> brief peak stretch -> soft exhale relax
    if (progress < 0.32f) {
        float t = progress / 0.32f;
        return 0.5f - 0.5f * fastCos(t * 3.14159265f);
    }
    if (progress < 0.62f) {
        return 1.0f;
    }
    float t = (progress - 0.62f) / 0.38f;
    return 0.5f + 0.5f * fastCos(t * 3.14159265f);
}

void EyePhysics::reset(uint32_t nowMs) {
    _gaze = Vec2(0.0f, 0.0f);
    _targetGaze = Vec2(0.0f, 0.0f);
    _vel = Vec2(0.0f, 0.0f);
    _dilation = 1.0f;
    _targetDilation = 1.0f;
    _dilationVel = 0.0f;
    _ambientLight = 0.7f;
    _hasExternalDilation = false;
    _hasExternalGaze = false;

    _eyelidOpen = 1.0f;
    _blinking = false;
    _slowBlink = false;
    _doubleBlinkPending = false;
    _blinkDurMs = BLINK_DURATION_MS;
    _nextBlinkMs = nowMs + nextRand(2000, 4800);
    _nextSaccadeMs = nowMs + nextRand(900, 2600);

    _sniffing = false;
    _twitch = 0.0f;
    _noseFlare = 0.0f;
    _nextTwitchMs = nowMs + nextRand(1800, 4400);

    _upperDroop.reset(0.04f);
    _lowerLift.reset(0.05f);
    _browTilt.reset(0.0f);
    _browY.reset(0.0f);
    _blush.reset(0.95f);
    _whiskerSpread.reset(0.0f);
    _whiskerLag.reset(0.0f);
    _headTilt.reset(0.0f);
    _squash.reset(0.0f);
    _hop.reset(0.0f);
    _crownLagX.reset(0.0f);
    _crownLagY.reset(0.0f);

    _scaleX = 1.0f;
    _scaleY = 1.0f;
    _bobY = 0.0f;
    _prevBobY = 0.0f;
    _breathPhase = 0.0f;
    _breathWave = 0.0f;
    _breathOverride = -1.0f;
    _sighAmt = 0.0f;
    _nextTiltMs = nowMs + nextRand(3200, 7200);
    _pressAnticipation = false;

    _yawning = false;
    _yawnAmt = 0.0f;
    _booping = false;
    _boopUntilMs = 0;
    _boopAmt = 0.0f;
    _crossEye = 0.0f;
    _lastPetMs = 0;
    _petCombo = 0;

    _morphActive = false;
    _morphSwapped = false;
    _displayMood = ExprId::CHILL;
    _pendingMood = ExprId::CHILL;
}

void EyePhysics::setTargetGaze(float x, float y) {
    _targetGaze = Vec2(clampf(x, -16.0f, 16.0f), clampf(y, -10.0f, 10.0f));
    _hasExternalGaze = true;
}

void EyePhysics::setTargetDilation(float d) {
    _targetDilation = clampf(d, 0.65f, 1.45f);
    _hasExternalDilation = true;
}

void EyePhysics::setAmbientLight(float level01) {
    _ambientLight = clampf(level01, 0.0f, 1.0f);
}

void EyePhysics::setPressAnticipation(bool pressed) {
    if (pressed && !_pressAnticipation) {
        _squash.vel += 0.045f; // crisp tactile squish impulse
    } else if (!pressed && _pressAnticipation) {
        _squash.vel -= 0.065f; // elastic rebound pop
        _hop.vel -= 1.2f;
    }
    _pressAnticipation = pressed;
}

void EyePhysics::setBreathOverride(float scale01) {
    _breathOverride = (scale01 < 0.0f) ? -1.0f : clampf(scale01, 0.0f, 1.0f);
}

void EyePhysics::triggerBlink(uint32_t nowMs, bool slowAffectionate, bool doubleBlink) {
    _blinking = true;
    _slowBlink = slowAffectionate;
    _doubleBlinkPending = doubleBlink;
    _blinkStartMs = nowMs;
    _blinkDurMs = slowAffectionate ? SLOW_BLINK_DURATION_MS : BLINK_DURATION_MS;
}

void EyePhysics::triggerSniffBurst(uint32_t nowMs, uint8_t pulses, float strength) {
    _sniffing = true;
    _sniffPulses = (pulses == 0) ? 1 : ((pulses > 5) ? 5 : pulses);
    _sniffStrength = clampf(strength, 0.4f, 1.8f);
    _sniffDurMs = 150u * _sniffPulses + 80u;
    _twitchStartMs = nowMs;
}

void EyePhysics::triggerHop(float strength) {
    float s = clampf(strength, 0.2f, 2.0f);
    _hop.vel -= 2.8f * s;
    _squash.vel -= 0.055f * s; // stretch upward on takeoff
}

void EyePhysics::triggerSquash(float amount) {
    _squash.vel += clampf(amount, -0.2f, 0.2f);
}

void EyePhysics::triggerTilt(float deg, float velImpulse) {
    _headTilt.target = clampf(deg, -18.0f, 18.0f);
    _headTilt.vel += velImpulse;
}

void EyePhysics::triggerBoop(uint32_t nowMs) {
    _booping = true;
    _boopStartMs = nowMs;
    _boopUntilMs = nowMs + 1350;
    _targetGaze = Vec2(0.0f, 4.0f);
    _targetDilation = 1.40f;
    triggerSquash(0.11f);
    triggerHop(0.75f);
    triggerBlink(nowMs, false, false);
    triggerSniffBurst(nowMs + 120, 4, 1.35f);
    triggerTilt((nextRand(0, 2) ? 1.0f : -1.0f) * 8.0f, 0.0f);
}

void EyePhysics::triggerPet(uint32_t nowMs) {
    if ((nowMs - _lastPetMs) < 3500) {
        if (_petCombo < 10) _petCombo++;
    } else {
        _petCombo = 1;
    }
    _lastPetMs = nowMs;
    triggerSquash(0.08f);
    triggerHop(0.55f);
    triggerBlink(nowMs, true, _petCombo >= 3);
    triggerSniffBurst(nowMs, 3, 1.25f);
    _blush.vel += 0.14f;
    if (_petCombo >= 3) {
        triggerTilt(((_petCombo & 1) ? 7.0f : -7.0f), 0.5f);
    }
}

void EyePhysics::triggerYawn(uint32_t nowMs) {
    _yawning = true;
    _yawnStartMs = nowMs;
    triggerSniffBurst(nowMs + YAWN_DURATION_MS, 2, 0.7f);
}

void EyePhysics::triggerStartle(uint32_t nowMs) {
    triggerHop(1.1f);
    triggerSquash(-0.08f);
    triggerBlink(nowMs, false, true);
    _targetDilation = 1.42f;
    _whiskerSpread.vel -= 2.2f;
}

void EyePhysics::triggerCelebrate(uint32_t nowMs) {
    triggerHop(1.3f);
    triggerSniffBurst(nowMs, 4, 1.3f);
    _blush.vel += 0.10f;
    _targetDilation = 1.30f;
}

void EyePhysics::requestMoodTransition(ExprId target, uint32_t nowMs) {
    if (target == _displayMood && !_morphActive) return;
    _pendingMood = target;
    _morphActive = true;
    _morphSwapped = false;
    _morphStartMs = nowMs;
    triggerBlink(nowMs, false, false);
    triggerSquash(0.06f);
}

void EyePhysics::forceDisplayMood(ExprId mood) {
    _displayMood = mood;
    _pendingMood = mood;
    _morphActive = false;
    _morphSwapped = false;
}

void EyePhysics::update(uint32_t nowMs, float dtFrames, bool allowSaccades, bool caffeineJitter) {
    MoodPhysicsProfile prof = getMoodProfile(_displayMood);
    prof.allowSaccades = allowSaccades;
    prof.caffeineJitter = caffeineJitter;
    stepCore(nowMs, dtFrames, prof);
}

void EyePhysics::updateForMood(uint32_t nowMs, float dtFrames, ExprId mood) {
    if (!_morphActive && mood != _displayMood) {
        _displayMood = mood;
    }
    const MoodPhysicsProfile& prof = getMoodProfile(_displayMood);
    stepCore(nowMs, dtFrames, prof);
}

void EyePhysics::stepCore(uint32_t nowMs, float dtFrames, const MoodPhysicsProfile& prof) {
    dtFrames = clampf(dtFrames, 0.1f, 2.5f);

    // 0. Blink-morph expression swap (happens invisibly at peak lid closure!)
    if (_morphActive) {
        uint32_t me = nowMs - _morphStartMs;
        if (!_morphSwapped && me >= 64) {
            _displayMood = _pendingMood;
            _morphSwapped = true;
            _hop.vel -= 0.85f;
            _squash.vel -= 0.04f;
        }
        if (me >= BLINK_DURATION_MS + 20) {
            _morphActive = false;
        }
    }

    // 1. Saccades (with natural blink-on-large-shift, wrap-safe!)
    if (prof.allowSaccades && timeReached(nowMs, _nextSaccadeMs)) {
        _hasExternalGaze = false;
        Vec2 prev = _targetGaze;
        uint32_t roll = nextRand(0, 100);
        if (roll < 34) {
            // Look straight at the user (warm eye contact!)
            _targetGaze = Vec2(0.0f, 0.0f);
        } else {
            float tx = static_cast<int32_t>(nextRand(0, 23)) - 11.0f;
            float ty = static_cast<int32_t>(nextRand(0, 13)) - 6.0f;
            _targetGaze = Vec2(tx, ty);
        }
        float dx = _targetGaze.x - prev.x;
        float dy = _targetGaze.y - prev.y;
        if (!_blinking && (dx * dx + dy * dy) > 100.0f && nextRand(0, 100) < 48) {
            triggerBlink(nowMs, false, false);
        }
        _nextSaccadeMs = nowMs + (prof.caffeineJitter ? nextRand(320, 920) : nextRand(1100, 4200));
    }

    // 2. Blinking (supports rapid blink, slow affectionate bunny purr-blink, and double-blink!)
    if (!_blinking && timeReached(nowMs, _nextBlinkMs)) {
        uint32_t bRoll = nextRand(0, 100);
        bool dbl = (!prof.caffeineJitter && bRoll < 16);
        bool slow = (!prof.caffeineJitter && !dbl && bRoll < 30);
        triggerBlink(nowMs, slow, dbl);
    }
    if (_blinking) {
        int32_t signedEl = static_cast<int32_t>(nowMs - _blinkStartMs);
        if (signedEl < 0) {
            _eyelidOpen = 1.0f;
        } else {
            uint32_t elapsed = static_cast<uint32_t>(signedEl);
            if (elapsed >= _blinkDurMs) {
                if (_doubleBlinkPending) {
                    _doubleBlinkPending = false;
                    _blinkStartMs = nowMs + 10;
                    _blinkDurMs = 145;
                    _slowBlink = false;
                    _eyelidOpen = 1.0f;
                } else {
                    _blinking = false;
                    _eyelidOpen = 1.0f;
                    _nextBlinkMs = nowMs + (prof.caffeineJitter ? nextRand(1400, 2800) : nextRand(2400, 5600));
                }
            } else {
                _eyelidOpen = evalBlinkOpenness(static_cast<float>(elapsed) / static_cast<float>(_blinkDurMs));
            }
        }
    }

    // 3. Yawn envelope
    if (_yawning) {
        float yp = static_cast<float>(nowMs - _yawnStartMs) / static_cast<float>(YAWN_DURATION_MS);
        if (yp >= 1.0f) {
            _yawning = false;
            _yawnAmt = 0.0f;
        } else {
            _yawnAmt = evalYawnEnvelope(yp);
        }
    } else {
        _yawnAmt = 0.0f;
    }

    // 4. Boop reaction envelope (explicit flag avoids 24.8-day zero-sentinel rollover!)
    if (_booping && static_cast<int32_t>(_boopUntilMs - nowMs) > 0) {
        uint32_t span = elapsedMs(_boopUntilMs, _boopStartMs);
        float bp = span ? static_cast<float>(elapsedMs(nowMs, _boopStartMs)) / static_cast<float>(span) : 1.0f;
        _boopAmt = 1.0f - bp;
        _crossEye = _boopAmt * 7.5f;
    } else {
        _booping = false;
        _boopAmt = 0.0f;
        _crossEye *= 0.85f;
    }

    // 5. Head tilt autonomous curiosity
    if (timeReached(nowMs, _nextTiltMs)) {
        if (prof.allowSaccades && nextRand(0, 100) < 55) {
            float delta = static_cast<float>(static_cast<int32_t>(nextRand(0, 15)) - 7);
            _headTilt.target = clampf(prof.tiltBiasDeg + delta, -15.0f, 15.0f);
        } else {
            _headTilt.target = prof.tiltBiasDeg;
        }
        _nextTiltMs = nowMs + nextRand(2600, 6200);
    }

    // 6. Spring-damper integration (sub-step when dt > 1.2 for unconditional stability)
    int steps = (dtFrames > 1.2f) ? 2 : 1;
    float h = dtFrames / static_cast<float>(steps);

    float lightReflex = (1.0f - _ambientLight) * 0.16f; // darker room -> wider innocent pupils
    float moodDilation = _hasExternalDilation ? _targetDilation : clampf(prof.targetDilation + lightReflex, 0.65f, 1.45f);
    if (_hasExternalDilation && _morphActive) {
        _hasExternalDilation = false;
    }

    _upperDroop.target = clampf(prof.upperLidDroop + _yawnAmt * 0.65f, 0.0f, 0.90f);
    _lowerLift.target  = clampf(prof.lowerLidLift + _yawnAmt * 0.25f + _boopAmt * 0.18f, 0.0f, 0.65f);
    _browTilt.target   = prof.browTiltDeg;
    _browY.target      = prof.browY - _yawnAmt * 3.0f;
    _blush.target      = clampf(prof.blushTarget + _boopAmt * 0.30f + (_petCombo > 0 ? 0.12f : 0.0f), 0.3f, 1.55f);
    _whiskerSpread.target = prof.whiskerSpread + _yawnAmt * 3.0f;
    _squash.target     = _pressAnticipation ? 0.10f : (-_yawnAmt * 0.07f);
    _hop.target        = _pressAnticipation ? 5.0f : (-_yawnAmt * 3.5f);

    float gazeK = prof.gazeK;
    float gazeC = prof.gazeC;
    if (!_hasExternalGaze && !_morphActive && !prof.allowSaccades) {
        _targetGaze = Vec2(0.0f, 0.0f);
    }

    for (int i = 0; i < steps; i++) {
        // Gaze
        Vec2 disp = _targetGaze - _gaze;
        Vec2 force = disp * gazeK + _vel * (-gazeC);
        _vel = _vel + force * (h / MASS);
        _gaze = _gaze + _vel * h;

        // Emotional & body springs
        _upperDroop.step(0.14f, 0.68f, h);
        _lowerLift.step(0.14f, 0.68f, h);
        _browTilt.step(0.14f, 0.70f, h);
        _browY.step(0.14f, 0.70f, h);
        _blush.step(0.08f, 0.78f, h);
        _whiskerSpread.step(0.16f, 0.62f, h);
        _headTilt.step(0.07f, 0.76f, h);
        _squash.step(0.20f, 0.56f, h);
        _hop.step(0.16f, 0.58f, h);

        // Pupil dilation spring
        float dilForce = (moodDilation - _dilation) * 0.14f;
        _dilationVel = (_dilationVel + dilForce * h) * (1.0f - (0.28f * h));
        _dilation = clampf(_dilation + _dilationVel * h, 0.65f, 1.45f);
    }

    // Clamp organic springs
    _upperDroop.val = clampf(_upperDroop.val, 0.0f, 0.92f);
    _lowerLift.val  = clampf(_lowerLift.val, 0.0f, 0.68f);
    _blush.val      = clampf(_blush.val, 0.2f, 1.6f);
    _headTilt.val   = clampf(_headTilt.val, -20.0f, 20.0f);
    _squash.val     = clampf(_squash.val, -0.18f, 0.20f);
    _hop.val        = clampf(_hop.val, -18.0f, 10.0f);

    // Subtle biological micro-tremor (amplified in Caffeine mood)
    float jitterMag = prof.caffeineJitter ? 0.95f : 0.12f;
    float jx = (static_cast<int32_t>(nextRand(0, 21)) - 10) * 0.1f * jitterMag;
    float jy = (static_cast<int32_t>(nextRand(0, 21)) - 10) * 0.1f * jitterMag;
    _gaze.x = clampf(_gaze.x + jx, -18.0f, 18.0f);
    _gaze.y = clampf(_gaze.y + jy, -12.0f, 12.0f);

    // 7. Natural asymmetric breathing wave (inhale faster/softer, exhale lingering)
    if (_breathOverride >= 0.0f) {
        _breathWave = (_breathOverride * 2.0f) - 1.0f;
    } else {
        float dtSec = dtFrames * (1.0f / 60.0f);
        _breathPhase += dtSec * (prof.breathBpm / 60.0f) * 6.2831853f;
        if (_breathPhase >= 6.2831853f) _breathPhase -= 6.2831853f;
        _breathWave = fastSin(_breathPhase) + 0.18f * fastSin(_breathPhase * 2.0f);
    }

    // Combine vertical bob + hop + gentle breathing volume
    _prevBobY = _bobY;
    _bobY = _hop.val - _breathWave * 2.1f;
    float bobVel = _bobY - _prevBobY;

    // Volume-preserving squash-and-stretch (sx * sy ≈ 1.0)
    float sy = clampf(1.0f - _squash.val + _breathWave * 0.018f, 0.80f, 1.22f);
    float sx = clampf(1.0f / sqrtf(sy), 0.82f, 1.25f);
    _scaleY = sy;
    _scaleX = sx;

    // Secondary motion springs (whiskers & forehead tuft lag behind bob/gaze/tilt!)
    _whiskerLag.target = clampf(-bobVel * 1.9f, -6.5f, 6.5f);
    _whiskerLag.step(0.24f, 0.56f, dtFrames);
    _crownLagX.target = clampf(-_headTilt.vel * 1.8f - _vel.x * 0.4f, -6.0f, 6.0f);
    _crownLagY.target = clampf(-bobVel * 1.5f, -5.0f, 5.0f);
    _crownLagX.step(0.18f, 0.58f, dtFrames);
    _crownLagY.step(0.18f, 0.58f, dtFrames);

    // 8. Authentic multi-burst bunny nose sniff (wrap-safe)
    if (!_sniffing && timeReached(nowMs, _nextTwitchMs)) {
        if (nextRand(0, 100) < static_cast<uint32_t>(prof.sniffChance * 100.0f)) {
            uint8_t pulses = static_cast<uint8_t>(nextRand(2, 5));
            triggerSniffBurst(nowMs, pulses, prof.sniffAmp / 2.8f);
        }
        _nextTwitchMs = nowMs + nextRand(2000, 5200);
    }
    if (_sniffing) {
        int32_t sEl = static_cast<int32_t>(nowMs - _twitchStartMs);
        if (sEl >= 0) {
            float tp = static_cast<float>(sEl) / static_cast<float>(_sniffDurMs);
            if (tp >= 1.0f) {
                _sniffing = false;
                _twitch = 0.0f;
                _noseFlare = 0.0f;
            } else {
                float env = evalSniffEnvelope(tp, _sniffPulses);
                _twitch = env * 2.8f * _sniffStrength;
                _noseFlare = -env * 0.22f * _sniffStrength;
            }
        }
    } else {
        _twitch *= 0.8f;
        _noseFlare *= 0.8f;
    }

    // Decay pet combo gently after inactivity
    if (_petCombo > 0 && (nowMs - _lastPetMs) > 6000) {
        _petCombo = 0;
    }
}
