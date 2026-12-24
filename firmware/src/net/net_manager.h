#pragma once

#include <stddef.h>
#include <stdint.h>

class NetManager {
public:
    void start();
    void stopWifiAndRestart();
    bool isConnected() const;
    bool isStarted() const { return _started; }

    void requestAuraScene(int sceneIdx);
    void requestWeatherRefresh();
    void reconnectNow();
    void applyTimezone();

    // Runs inside dedicated FreeRTOS background task
    void taskLoop();

private:
    bool _started = false;
    volatile bool _forceWeather = false;
    volatile bool _forceReconnect = false;
    bool _mdnsStarted = false;
    uint32_t _lastWeatherMs = 0;
    uint32_t _lastAuraPollMs = 0;
    uint32_t _auraFailCount = 0;
    uint32_t _auraNextTryMs = 0;
    uint32_t _auraResolvedMs = 0;
    bool _auraHasIp = false;
    uint32_t _auraIpRaw = 0;

    bool geocodeCity(const char* cityName, float& latOut, float& lonOut, char* resolvedName, size_t nameCap);
    bool fetchWeatherOpenMeteo();
    bool fetchWeatherOwm();
    bool resolveAuraHost(char* ipBuf, size_t ipCap);
    bool pollAuraState();
    bool pushAuraSceneWs(int sceneIdx);
};

extern NetManager Net;
