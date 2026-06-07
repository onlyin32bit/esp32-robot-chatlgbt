#pragma once

#include <Adafruit_PWMServoDriver.h>

#define MIN_PWM 0
#define MAX_PWM 4095
#define TOP_SPEED  3000
#define NORM_SPEED 2048

// M1: front-left, M2: front-right
// M3: rear-left, M4: rear-right

class DriveTrain {
public:
    DriveTrain();
    void begin();
    void drive(int drive, int strafe, int turn, int speed);
    void stop();
    void getSpeeds(int& m1, int& m2, int& m3, int& m4) const;
    void getRampedInputs(int& drive, int& strafe, int& turn) const;

    void setExpoExponent(float expo) { expoExponent = expo; }
    void setRampLimits(float driveStep, float strafeStep, float turnStep) {
        driveRampStep = driveStep;
        strafeRampStep = strafeStep;
        turnRampStep = turnStep;
    }
    void setMotorSlewLimit(int limit) { motorSlewLimit = limit; }
    void setServoMicroseconds(uint8_t channel, uint16_t microsec);

private:
    void setMotor(uint8_t chA, uint8_t chB, int speed);
    void setMotors(int m1, int m2, int m3, int m4);
    int applySlew(int target, int current, int maxStep);
    int applyExpo(int input, float expo);
    float rampValue(float current, float target, float maxStep);

    Adafruit_PWMServoDriver pwm;
    
    int curM1, curM2, curM3, curM4;

    float rampedDrive;
    float rampedStrafe;
    float rampedTurn;

    float expoExponent;
    float driveRampStep;
    float strafeRampStep;
    float turnRampStep;
    int motorSlewLimit;

    static const uint8_t M1_CH_A = 8;
    static const uint8_t M1_CH_B = 9;
    static const uint8_t M2_CH_A = 10;
    static const uint8_t M2_CH_B = 11;
    static const uint8_t M3_CH_A = 12;
    static const uint8_t M3_CH_B = 13;
    static const uint8_t M4_CH_A = 14;
    static const uint8_t M4_CH_B = 15;
};
