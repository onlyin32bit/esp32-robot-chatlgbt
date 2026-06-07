#include <Arduino.h>
#include <WiFi.h>
#include <esp_wifi.h>
#include "webserver.h"
#include "Logger.h"

extern const uint8_t webpage_html_start[] asm("_binary_src_webpage_html_start");
extern const uint8_t webpage_html_end[] asm("_binary_src_webpage_html_end");

WebServer *WebServer::instance = nullptr;
const char *WebServer::AP_SSID = "KLY HOTEL";
const char *WebServer::AP_PASSWORD = "xincamon";

WebServer::WebServer() : server(80), ws("/ws"), webDrive(0), webStrafe(0), webTurn(0), webBoost(false), webPin25(false), webPin32(false), webServo67State(false), webServo5State(false), webServo4Val(128), lastWebCmdMs(0), lastWebBoost(false) { instance = this; }

void WebServer::begin()
{
    Logger::registerCallback(WebServer::broadcastLog);
    esp_wifi_set_ps(WIFI_PS_NONE);
    WiFi.softAP(AP_SSID, AP_PASSWORD, AP_CHANNEL, 0, AP_MAX_CONN);
    delay(100);
    WiFi.setTxPower(WIFI_POWER_19_5dBm);
    Serial.printf("ap: %s\npass: %s\nui: http://%s\n", AP_SSID, AP_PASSWORD, WiFi.softAPIP().toString().c_str());
    ws.onEvent(onWsEvent);
    server.addHandler(&ws);
    server.on("/", HTTP_GET, [](AsyncWebServerRequest *r){ r->send_P(200, "text/html", webpage_html_start, webpage_html_end - webpage_html_start); });
    server.begin();
}

void WebServer::update() { ws.cleanupClients(); }
bool WebServer::isClientActive() const { return (millis() - lastWebCmdMs) < 500; }

void WebServer::getInputs(int &d, int &s, int &t, bool &b)
{
    d = webDrive;
    s = webStrafe;
    t = webTurn;
    b = webBoost;
    if (webBoost != lastWebBoost)
    {
        lastWebBoost = webBoost;
        Logger::log("web: bst %s", webBoost ? "on" : "off");
    }
}

void WebServer::getPinStates(bool &p25, bool &p32)
{
    p25 = webPin25;
    p32 = webPin32;
}
void WebServer::getServoStates(bool &s67, bool &s5, int &s4)
{
    s67 = webServo67State;
    s5 = webServo5State;
    s4 = webServo4Val;
}

void WebServer::sendTelemetry(int m1, int m2, int m3, int m4, int p25, int p32, int s67, int s5, int s4)
{
    if (ws.count() > 0)
    {
        int16_t d[9] = {(int16_t)m1, (int16_t)m2, (int16_t)m3, (int16_t)m4, (int16_t)p25, (int16_t)p32, (int16_t)s67, (int16_t)s5, (int16_t)s4};
        ws.binaryAll((uint8_t *)d, sizeof(d));
    }
}

void WebServer::broadcastLog(const char *txt)
{
    if (instance && instance->ws.count() > 0)
    {
        char b[300];
        snprintf(b, 300, "log:%s", txt);
        instance->ws.textAll(b);
    }
}

void WebServer::onWsEvent(AsyncWebSocket *s, AsyncWebSocketClient *c, AwsEventType t, void *a, uint8_t *d, size_t l)
{
    if (instance)
        instance->handleWsEvent(c, t, d, l);
}

void WebServer::handleWsEvent(AsyncWebSocketClient *c, AwsEventType t, uint8_t *d, size_t l)
{
    if (t == WS_EVT_CONNECT)
    {
        Logger::log("web: conn #%u", c->id());
        if (c->client())
            c->client()->setNoDelay(true);
    }
    else if (t == WS_EVT_DISCONNECT)
    {
        Logger::log("web: disconn #%u", c->id());
    }
    else if (t == WS_EVT_DATA)
    {
        if (l >= 4)
        {
            webDrive = (int8_t)d[0];
            webStrafe = (int8_t)d[1];
            webTurn = (int8_t)d[2];
            webBoost = (d[3] != 0);
            lastWebCmdMs = millis();
        }
        if (l >= 6)
        {
            webPin25 = (d[4] != 0);
            webPin32 = (d[5] != 0);
        }
        if (l >= 9)
        {
            webServo67State = (d[6] != 0);
            webServo5State = (d[7] != 0);
            webServo4Val = (uint8_t)d[8];
        }
    }
}
