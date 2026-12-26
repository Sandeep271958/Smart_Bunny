#pragma once

#include <stdint.h>
#include <stddef.h>
#include <cstring>
#include <cctype>

// =============================================================================
// PURE C++ RFC 6455 WEBSOCKET CLIENT CODEC & RECONNECT POLICY
// Zero Arduino dependency -> tested live over TCP against mock Aura Studio!
// =============================================================================

enum class WsRxEvent : uint8_t {
    NONE = 0,
    TEXT,       // Complete UTF-8 text message ready in decoder.payload()
    PING,       // Server sent Ping (client MUST reply with masked Pong!)
    PONG,       // Server sent Pong
    CLOSE,      // Server initiated close
    ERROR       // Protocol violation or frame too large -> reconnect cleanly
};

class WsFrameDecoder {
public:
    static constexpr size_t MAX_PAYLOAD = 2048;

    void reset() {
        _state = State::READ_HDR0;
        _hdrLen = 0;
        _hdrPos = 0;
        _fin = false;
        _masked = false;
        _opcode = 0;
        _payloadLen = 0;
        _payloadPos = 0;
        _fragActive = false;
        _fragOpcode = 0;
        _fragLen = 0;
        _ctrlPos = 0;
        _lastLen = 0;
    }

    // Feed 1 byte from TCP stream. Returns WsRxEvent when a complete control/text frame finishes.
    WsRxEvent feed(uint8_t b) {
        switch (_state) {
            case State::READ_HDR0:
                _fin = (b & 0x80) != 0;
                _opcode = b & 0x0F;
                if ((b & 0x70) != 0) { reset(); return WsRxEvent::ERROR; } // RSV bits must be 0
                _state = State::READ_HDR1;
                return WsRxEvent::NONE;

            case State::READ_HDR1: {
                _masked = (b & 0x80) != 0;
                if (_masked) { reset(); return WsRxEvent::ERROR; } // RFC 6455: server->client MUST be unmasked
                uint8_t len7 = b & 0x7F;
                if (len7 < 126) {
                    _payloadLen = len7;
                    return startPayload();
                } else if (len7 == 126) {
                    _hdrLen = 2; _hdrPos = 0;
                    _state = State::READ_EXTLEN;
                } else {
                    _hdrLen = 8; _hdrPos = 0;
                    _state = State::READ_EXTLEN;
                }
                return WsRxEvent::NONE;
            }

            case State::READ_EXTLEN:
                _hdrBuf[_hdrPos++] = b;
                if (_hdrPos < _hdrLen) return WsRxEvent::NONE;
                if (_hdrLen == 2) {
                    _payloadLen = (static_cast<uint32_t>(_hdrBuf[0]) << 8) | _hdrBuf[1];
                } else {
                    // Reject huge 64-bit lengths safely
                    if (_hdrBuf[0] || _hdrBuf[1] || _hdrBuf[2] || _hdrBuf[3] || (_hdrBuf[4] & 0x80)) {
                        reset();
                        return WsRxEvent::ERROR;
                    }
                    _payloadLen = (static_cast<uint32_t>(_hdrBuf[4]) << 24) |
                                  (static_cast<uint32_t>(_hdrBuf[5]) << 16) |
                                  (static_cast<uint32_t>(_hdrBuf[6]) << 8) |
                                  static_cast<uint32_t>(_hdrBuf[7]);
                }
                return startPayload();

            case State::READ_PAYLOAD:
                if (isControlFrame()) {
                    if (_ctrlPos < sizeof(_ctrlBuf)) _ctrlBuf[_ctrlPos] = b;
                    _ctrlPos++;
                    if (_ctrlPos >= _payloadLen) {
                        _lastLen = (_payloadLen <= sizeof(_ctrlBuf)) ? _payloadLen : sizeof(_ctrlBuf);
                        WsRxEvent ev = finishControl();
                        _state = State::READ_HDR0;
                        return ev;
                    }
                    return WsRxEvent::NONE;
                }
                if (_opcode == 0x2 || (_opcode == 0x0 && _fragOpcode == 0x2)) { // Binary (incl. fragmented): skip cleanly
                    _payloadPos++;
                    if (_payloadPos >= _payloadLen) {
                        _state = State::READ_HDR0;
                        if (_fin) {
                            _fragActive = false;
                            _fragOpcode = 0;
                        }
                    }
                    return WsRxEvent::NONE;
                }
                // Text / continuation reassembly
                if (_fragLen < MAX_PAYLOAD) {
                    _payload[_fragLen++] = static_cast<char>(b);
                } else {
                    // Oversized message: abort cleanly to avoid partial corrupt JSON
                    reset();
                    return WsRxEvent::ERROR;
                }
                _payloadPos++;
                if (_payloadPos >= _payloadLen) {
                    return finishData();
                }
                return WsRxEvent::NONE;
        }
        return WsRxEvent::NONE;
    }

    const char* textPayload() const { return _payload; }
    size_t textLength() const { return _lastLen; }
    const uint8_t* ctrlPayload() const { return _ctrlBuf; }
    size_t ctrlLength() const { return _lastLen; }

private:
    enum class State : uint8_t {
        READ_HDR0,
        READ_HDR1,
        READ_EXTLEN,
        READ_PAYLOAD
    };

    bool isControlFrame() const { return (_opcode & 0x08) != 0; }

    WsRxEvent startPayload() {
        _payloadPos = 0;
        if (isControlFrame()) {
            // Control frames may interleave fragmented data frames per RFC 6455!
            if (!_fin || _payloadLen > 125) { reset(); return WsRxEvent::ERROR; }
            _ctrlPos = 0;
            if (_payloadLen == 0) {
                _lastLen = 0;
                WsRxEvent ev = finishControl();
                _state = State::READ_HDR0;
                return ev;
            }
            _state = State::READ_PAYLOAD;
            return WsRxEvent::NONE;
        }
        if (_opcode == 0x0) {
            if (!_fragActive) { reset(); return WsRxEvent::ERROR; }
        } else if (_opcode == 0x1 || _opcode == 0x2) {
            if (_fragActive) { reset(); return WsRxEvent::ERROR; }
            if (_opcode == 0x1) _fragLen = 0;
            _fragOpcode = _opcode;
            _fragActive = !_fin;
        } else {
            reset();
            return WsRxEvent::ERROR;
        }

        if (_opcode == 0x1 && _payloadLen > MAX_PAYLOAD) {
            reset();
            return WsRxEvent::ERROR;
        }
        if (_opcode == 0x0 && _fragOpcode == 0x1 && (_fragLen + _payloadLen) > MAX_PAYLOAD) {
            reset();
            return WsRxEvent::ERROR;
        }

        if (_payloadLen == 0) {
            return finishData();
        }
        _state = State::READ_PAYLOAD;
        return WsRxEvent::NONE;
    }

    WsRxEvent finishControl() {
        switch (_opcode) {
            case 0x8: return WsRxEvent::CLOSE;
            case 0x9: return WsRxEvent::PING;
            case 0xA: return WsRxEvent::PONG;
            default:  return WsRxEvent::ERROR;
        }
    }

    WsRxEvent finishData() {
        _state = State::READ_HDR0;
        if (_opcode == 0x2 || (_opcode == 0x0 && _fragOpcode == 0x2)) {
            if (_fin) {
                _fragActive = false;
                _fragOpcode = 0;
            }
            return WsRxEvent::NONE;
        }
        if (_fin) {
            _fragActive = false;
            _fragOpcode = 0;
            _payload[_fragLen] = '\0';
            _lastLen = _fragLen;
            _fragLen = 0;
            return WsRxEvent::TEXT;
        }
        return WsRxEvent::NONE;
    }

    State _state = State::READ_HDR0;
    uint8_t _hdrBuf[8] = {};
    uint8_t _hdrLen = 0;
    uint8_t _hdrPos = 0;
    bool _fin = false;
    bool _masked = false;
    uint8_t _opcode = 0;
    uint32_t _payloadLen = 0;
    uint32_t _payloadPos = 0;
    bool _fragActive = false;
    uint8_t _fragOpcode = 0;
    size_t _fragLen = 0;
    size_t _ctrlPos = 0;
    size_t _lastLen = 0;
    uint8_t _ctrlBuf[125] = {};
    char _payload[MAX_PAYLOAD + 1] = {};
};

// Generic RFC 6455 masked client frame encoder (0x81=Text, 0x88=Close, 0x89=Ping, 0x8A=Pong)
inline uint32_t encodeWsMaskedFrame(
    uint8_t firstByte,
    const uint8_t* payload,
    uint32_t payloadLen,
    const uint8_t maskKey[4],
    uint8_t* outBuf,
    uint32_t outCap
) {
    uint32_t headerLen = (payloadLen <= 125) ? 6 : (payloadLen <= 65535 ? 8 : 0);
    if (headerLen == 0 || outCap < headerLen + payloadLen) return 0;

    uint32_t pos = 0;
    outBuf[pos++] = firstByte;
    if (payloadLen <= 125) {
        outBuf[pos++] = static_cast<uint8_t>(0x80 | payloadLen);
    } else {
        outBuf[pos++] = 0x80 | 126;
        outBuf[pos++] = static_cast<uint8_t>((payloadLen >> 8) & 0xFF);
        outBuf[pos++] = static_cast<uint8_t>(payloadLen & 0xFF);
    }
    for (int i = 0; i < 4; i++) outBuf[pos++] = maskKey[i];
    for (uint32_t i = 0; i < payloadLen; i++) {
        outBuf[pos++] = static_cast<uint8_t>(payload[i] ^ maskKey[i & 3]);
    }
    return pos;
}

inline bool isHttp101Upgrade(const char* statusLine) {
    if (!statusLine) return false;
    if (strncmp(statusLine, "HTTP/1.", 7) != 0) return false;
    if (statusLine[7] != '0' && statusLine[7] != '1') return false;
    if (strncmp(statusLine + 8, " 101", 4) != 0) return false;
    return statusLine[12] == '\0' || statusLine[12] == ' ';
}

// Smart exponential reconnect backoff for Aura Hub (fast when rebooting, quiet when away)
struct AuraReconnectPolicy {
    uint32_t failCount = 0;
    uint32_t nextTryMs = 0;

    void onSuccess(uint32_t nowMs) {
        failCount = 0;
        nextTryMs = nowMs;
    }

    uint32_t onFailure(uint32_t nowMs) {
        if (failCount < 10) failCount++;
        uint32_t delayMs = 1500u;
        if (failCount == 2) delayMs = 3000u;
        else if (failCount == 3) delayMs = 6000u;
        else if (failCount == 4) delayMs = 12000u;
        else if (failCount == 5) delayMs = 20000u;
        else if (failCount >= 6) delayMs = 30000u;
        nextTryMs = nowMs + delayMs;
        return delayMs;
    }

    bool shouldReResolveMdns() const {
        // Re-query mDNS on first failure and every 2nd failure afterward (handles DHCP IP changes!)
        return failCount == 0 || (failCount % 2) == 0;
    }

    bool ready(uint32_t nowMs) const {
        return static_cast<int32_t>(nowMs - nextTryMs) >= 0;
    }
};
