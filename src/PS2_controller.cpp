#include <Arduino.h>
#include "PS2_controller.h"
#include "Logger.h"

PS2Controller::PS2Controller() : initialized(false), connectionLost(false), lastBoostState(false), lastConnState(false) {}

void PS2Controller::begin() { tryReconnect(); }

void PS2Controller::tryReconnect()
{
    Logger::log("ps2: conn...");
    int err = ps2x.config_gamepad(PS2_CLK, PS2_CMD, PS2_SEL, PS2_DAT, true, true);
    if (!err)
    {
        Logger::log("ps2: ok");
        initialized = true;
        connectionLost = false;
        lastConnState = false;
    }
    else
    {
        Logger::log("ps2: err %d", err);
        initialized = false;
    }
}

int PS2Controller::applyDeadzone(int v) const { return abs(v) < DEADZONE ? 0 : v; }

bool PS2Controller::update()
{
    if (!initialized)
        return false;
    ps2x.read_gamepad(0, 0);
    bool cLost = (ps2x.Analog(PSS_LX) == 255 && ps2x.Analog(PSS_LY) == 255 && ps2x.Analog(PSS_RX) == 255 && ps2x.Analog(PSS_RY) == 255);
    if (cLost != lastConnState)
    {
        lastConnState = cLost;
        connectionLost = cLost;
        Logger::log("ps2: %s", cLost ? "lost" : "ok");
        if (cLost)
            initialized = false;
    }
    return !cLost;
}

void PS2Controller::getInputs(int &d, int &s, int &t, bool &b)
{
    d = s = t = 0;
    b = ps2x.Button(PSB_R2);
    if (b != lastBoostState)
    {
        lastBoostState = b;
        Logger::log("ps2: bst %s", b ? "on" : "off");
    }
    if (ps2x.Button(PSB_PAD_UP))
        d = 127;
    else if (ps2x.Button(PSB_PAD_DOWN))
        d = -128;
    if (ps2x.Button(PSB_PAD_RIGHT))
        t = 127;
    else if (ps2x.Button(PSB_PAD_LEFT))
        t = -128;
    int jx = applyDeadzone(ps2x.Analog(PSS_LX) - JOY_CENTER_X), jy = applyDeadzone(JOY_CENTER_Y - ps2x.Analog(PSS_LY));
    if (jy)
        d = jy;
    if (jx)
        s = jx;
}

void PS2Controller::getPinToggles(bool &p25, bool &p32)
{
    if (!initialized)
    {
        p25 = p32 = false;
        return;
    }
    p25 = ps2x.ButtonPressed(PSB_TRIANGLE);
    p32 = ps2x.ButtonPressed(PSB_R1);
}

void PS2Controller::getServoInputs(bool &s67, bool &s5, bool &s4U, bool &s4D)
{
    if (!initialized)
    {
        s67 = s5 = s4U = s4D = false;
        return;
    }
    s67 = ps2x.ButtonPressed(PSB_CROSS);
    s5 = ps2x.ButtonPressed(PSB_SQUARE);
    s4U = ps2x.Button(PSB_L1);
    s4D = ps2x.Button(PSB_L2);
}
