#pragma once

#include <WiFi.h>
#include <ESPAsyncWebServer.h>

class WebServer
{
public:
    WebServer();
    void begin();
    void update();
    bool isClientActive() const;
    void getInputs(int &drive, int &strafe, int &turn, bool &boost);
    void getPinStates(bool &p25, bool &p32);
    void getServoStates(bool &s67State, bool &s5State, int &s4Val);
    void sendTelemetry(int m1, int m2, int m3, int m4, int p25 = 0, int p32 = 0, int s67 = 1500, int s5 = 500, int s4 = 1500);

    static void broadcastLog(const char *text);

private:
    static void onWsEvent(AsyncWebSocket *server, AsyncWebSocketClient *client,
                          AwsEventType type, void *arg, uint8_t *data, size_t len);
    void handleWsEvent(AsyncWebSocketClient *client, AwsEventType type, uint8_t *data, size_t len);

    static WebServer *instance;

    AsyncWebServer server;
    AsyncWebSocket ws;

    volatile int webDrive;
    volatile int webStrafe;
    volatile int webTurn;
    volatile bool webBoost;
    volatile bool webPin25;
    volatile bool webPin32;
    // six sevenn
    volatile bool webServo67State;
    volatile bool webServo5State;
    volatile int webServo4Val;
    volatile unsigned long lastWebCmdMs;
    bool lastWebBoost;

    static const char *AP_SSID;
    static const char *AP_PASSWORD;
    static const int AP_CHANNEL = 1;
    static const int AP_MAX_CONN = 2;
};
