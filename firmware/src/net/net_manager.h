#pragma once

#include <stddef.h>
#include <stdint.h>
#include <WiFiClient.h>
#include "ws_protocol.h"

class NetManager {
public:
    void start();
    void stopWifiAndRestart();
    bool isConnected() const;
    bool isStarted() const { return _started; }

    void requestAuraScene(int sceneIdx);
    void requestAuraMasterPower(bool on);
    void requestAuraBrightness(uint8_t bri);
    void requestAuraContrast(int8_t contrast);
    void requestAuraDeskPower(bool on);
    void requestWeatherRefresh();
    void reconnectNow();
    void applyTimezone();
    void resetAuraEndpoint();
    void setOtaActive(bool active);
    bool isOtaActive() const { return _otaActive; }
    bool waitUntilIdle(uint32_t timeoutMs = 400);

    // Runs inside dedicated FreeRTOS background task
    void taskLoop();

private:
    bool _started = false;
    volatile bool _forceWeather = false;
    volatile bool _forceReconnect = false;
    volatile bool _otaActive = false;
    volatile bool _inNetOp = false;
    bool _mdnsStarted = false;
    uint8_t _weatherFailCount = 0;
    uint32_t _lastWeatherMs = 0;
    uint32_t _lastAuraPollMs = 0;
    uint32_t _auraResolvedMs = 0;
    bool _auraHasIp = false;
    uint32_t _auraIpRaw = 0;

    // Persistent two-way RFC 6455 WebSocket connection to The Aura Studio
    WiFiClient _wsClient;
    WsFrameDecoder _wsDecoder;
    AuraReconnectPolicy _wsReconnect;
    bool _wsOpen = false;
    uint32_t _wsLastRxMs = 0;
    uint32_t _wsLastPingMs = 0;
    bool _wsAwaitingPong = false;

    bool geocodeCity(const char* cityName, float& latOut, float& lonOut, char* resolvedName, size_t nameCap);
    bool fetchWeatherOpenMeteo();
    bool fetchWeatherOwm();
    bool resolveAuraHost(char* ipBuf, size_t ipCap, bool forceMdns);
    bool connectAuraWs();
    void closeAuraWs(bool markOffline);
    void serviceAuraWsIncoming(uint32_t nowMs);
    bool sendWsFrame(uint8_t firstByte, const uint8_t* payload, uint32_t len);
    bool sendAuraWsText(const char* jsonBuf, int jsonLen, const char* logTag);
    bool pollAuraStateHttp(bool allowMdns);
    void flushPendingAuraCommands();
    bool pushAuraSceneOptimisticAndSend(int sceneIdx);
};

extern NetManager Net;
