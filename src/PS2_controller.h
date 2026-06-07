#pragma once
#include <PS2X_lib.h>

class PS2Controller
{
public:
    PS2Controller();
    void begin();
    bool update();
    void getInputs(int &drive, int &strafe, int &turn, bool &boost);
    bool isConnected() const { return initialized && !connectionLost; }
    void tryReconnect();
    void getPinToggles(bool &pin25Toggle, bool &pin32Toggle);
    void getServoInputs(bool &s67Toggle, bool &s5Toggle, bool &s4Up, bool &s4Down);

private:
    int applyDeadzone(int value) const;

    PS2X ps2x;
    bool initialized;
    bool connectionLost;

    mutable bool lastBoostState;
    mutable bool lastConnState;

    static const int JOY_CENTER_X = 127;
    static const int JOY_CENTER_Y = 128;
    static const int DEADZONE = 10;

    static const int PS2_DAT = 12;
    static const int PS2_CMD = 13;
    static const int PS2_SEL = 15;
    static const int PS2_CLK = 14;
};
