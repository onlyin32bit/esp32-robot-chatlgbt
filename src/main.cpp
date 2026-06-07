#include <Arduino.h>
#include <WiFi.h>
#include "motors.h"
#include "PS2_controller.h"
#include "webserver.h"
#include "Logger.h"
#include "display.h"

DriveTrain robot;
PS2Controller controller;
WebServer web;
Display display;

static bool wasWebOn = false, wasPs2Over = false;
static unsigned long tCtrl = 0, tTele = 0, tPs2 = 0, tClean = 0;

static bool aux1On = false, aux2On = false;
static double aux2Val = 0;

static double sXPos = 2500, sXTgt = 2500;
static double sSqPos = 500, sSqTgt = 500;
static double sArmPos = 1500, sArmTgt = 1500;

void handleControl(unsigned long now)
{
    if (now - tCtrl < 30)
        return;
    tCtrl = now;

    bool webOn = web.isClientActive();
    if (webOn != wasWebOn)
    {
        wasWebOn = webOn;
        Logger::log("web: %s", webOn ? "on" : "off");
    }

    if (controller.isConnected())
        controller.update();
    else if (now - tPs2 >= 5000)
    {
        tPs2 = now;
        controller.tryReconnect();
    }

    int d = 0, s = 0, t = 0;
    bool b = false;
    int pd = 0, ps = 0, pt = 0;
    bool pb = false;

    if (controller.isConnected())
        controller.getInputs(pd, ps, pt, pb);
    bool ps2Act = (pd || ps || pt || pb);
    bool ps2Over = (ps2Act && webOn);

    if (ps2Over != wasPs2Over)
    {
        wasPs2Over = ps2Over;
        Logger::log("ctrl: %s", ps2Over ? "ps2" : "web");
    }

    if (ps2Act)
    {
        d = pd;
        s = ps;
        t = pt;
        b = pb;
    }
    else if (webOn)
        web.getInputs(d, s, t, b);

    if (ps2Act || webOn)
        robot.drive(d, s, t, b ? TOP_SPEED : NORM_SPEED);
    else
        robot.stop();

    bool t25 = false, t32 = false;
    if (controller.isConnected())
    {
        controller.getPinToggles(t25, t32);
        if (t25)
            Logger::log("ps2: aux1 %s", (aux1On = !aux1On) ? "on" : "off");
        if (t32)
            Logger::log("ps2: aux2 %s", (aux2On = !aux2On) ? "on" : "off");
    }

    if (webOn)
    {
        bool w25 = false, w32 = false;
        web.getPinStates(w25, w32);
        if (w25 != aux1On)
            Logger::log("web: aux1 %s", (aux1On = w25) ? "on" : "off");
        if (w32 != aux2On)
            Logger::log("web: aux2 %s", (aux2On = w32) ? "on" : "off");
    }

    if (aux2On)
    {
        if ((aux2Val += 3) > 255)
            aux2Val = 255;
    }
    else
        aux2Val = 0;

    analogWrite(25, aux1On ? 255 : 0);
    analogWrite(32, (int)aux2Val);

    bool tsX = false, tsSq = false, tArmU = false, tArmD = false;
    if (controller.isConnected())
        controller.getServoInputs(tsX, tsSq, tArmU, tArmD);

    bool wsX = false, wsSq = false;
    int wArm = 128;
    if (webOn)
        web.getServoStates(wsX, wsSq, wArm);

    static bool lwsX = false;
    if (controller.isConnected() && tsX)
    {
        sXTgt = (sXTgt == 2500) ? 1722 : 2500;
        Logger::log("ps2: sx %d", sXTgt == 2500 ? 180 : 110);
    }
    else if (webOn && wsX != lwsX)
    {
        lwsX = wsX;
        sXTgt = wsX ? 1722 : 2500;
        Logger::log("web: sx %d", wsX ? 110 : 180);
    }

    if (sXPos < sXTgt)
    {
        if ((sXPos += 30) > sXTgt)
            sXPos = sXTgt;
    }
    else if (sXPos > sXTgt)
    {
        if ((sXPos -= 30) < sXTgt)
            sXPos = sXTgt;
    }

    static bool lwsSq = false;
    if (controller.isConnected() && tsSq)
    {
        sSqTgt = (sSqTgt == 500) ? 2500 : 500;
        Logger::log("ps2: sq %d", sSqTgt == 500 ? 0 : 180);
    }
    else if (webOn && wsSq != lwsSq)
    {
        lwsSq = wsSq;
        sSqTgt = wsSq ? 2500 : 500;
        Logger::log("web: sq %d", wsSq ? 180 : 0);
    }

    if (sSqPos < sSqTgt)
    {
        if ((sSqPos += 10) > sSqTgt)
            sSqPos = sSqTgt;
    }
    else if (sSqPos > sSqTgt)
    {
        if ((sSqPos -= 10) < sSqTgt)
            sSqPos = sSqTgt;
    }

    static int lwArm = 128;
    if (tArmU)
    {
        if ((sArmTgt += 15) > 2500)
            sArmTgt = 2500;
    }
    else if (tArmD)
    {
        if ((sArmTgt -= 15) < 500)
            sArmTgt = 500;
    }
    else if (webOn && wArm != lwArm)
    {
        lwArm = wArm;
        sArmTgt = map(wArm, 0, 255, 500, 2500);
    }

    sArmPos = sArmPos * 0.8 + sArmTgt * 0.2;

    robot.setServoMicroseconds(7, sXPos);
    robot.setServoMicroseconds(6, sXPos);
    robot.setServoMicroseconds(5, sSqPos);
    robot.setServoMicroseconds(4, sArmPos);
}

void handleTelemetry(unsigned long now)
{
    if (now - tTele < 100)
        return;
    tTele = now;
    int m1, m2, m3, m4;
    robot.getSpeeds(m1, m2, m3, m4);
    web.sendTelemetry(m1, m2, m3, m4, aux1On ? 255 : 0, aux2Val, sXPos, sSqPos, sArmPos);
    display.update(m1, m2, m3, m4, aux1On ? 255 : 0, aux2Val, sXPos, sSqPos, sArmPos);
}

void handleCleanup(unsigned long now)
{
    if (now - tClean < 1000)
        return;
    tClean = now;
    web.update();
}

void setup()
{
    Serial.begin(115200);
    pinMode(25, OUTPUT);
    pinMode(32, OUTPUT);
    analogWrite(25, 0);
    analogWrite(32, 0);
    robot.begin();
    robot.setServoMicroseconds(7, 2500);
    robot.setServoMicroseconds(6, 2500);
    robot.setServoMicroseconds(5, 500);
    robot.setServoMicroseconds(4, 1500);
    display.begin();
    web.begin();
    controller.begin();
    Logger::log("booted!");
}

void loop()
{
    unsigned long now = millis();
    handleControl(now);
    handleTelemetry(now);
    handleCleanup(now);
}
