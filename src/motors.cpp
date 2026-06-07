#include <Arduino.h>
#include <stdio.h>
#include <Wire.h>
#include "motors.h"

DriveTrain::DriveTrain() : pwm(Adafruit_PWMServoDriver()), curM1(0), curM2(0), curM3(0), curM4(0), rampedDrive(0.0f), rampedStrafe(0.0f), rampedTurn(0.0f), expoExponent(1.8f), driveRampStep(25.0f), strafeRampStep(20.0f), turnRampStep(45.0f), motorSlewLimit(600) {}

void DriveTrain::begin()
{
    Wire.begin();
    pwm.begin();
    pwm.setOscillatorFrequency(27000000);
    pwm.setPWMFreq(50);
    Wire.setClock(400000);
    curM1 = curM2 = curM3 = curM4 = 0;
    rampedDrive = rampedStrafe = rampedTurn = 0.0f;
    stop();
}

int DriveTrain::applySlew(int t, int c, int ms)
{
    int d = t - c;
    return d > ms ? c + ms : (d < -ms ? c - ms : t);
}

int DriveTrain::applyExpo(int i, float e)
{
    if (!i)
        return 0;
    float n = (float)i / (i < 0 ? 128.0f : 127.0f), m = pow(abs(n), e);
    return (int)((n < 0 ? -m : m) * (i < 0 ? 128.0f : 127.0f));
}

float DriveTrain::rampValue(float c, float t, float ms)
{
    float d = t - c;
    return d > ms ? c + ms : (d < -ms ? c - ms : t);
}

void DriveTrain::setMotor(uint8_t ca, uint8_t cb, int s)
{
    s = constrain(s, -MAX_PWM, MAX_PWM);
    if (s > 0)
    {
        pwm.setPin(ca, s);
        pwm.setPin(cb, 0);
    }
    else if (s < 0)
    {
        pwm.setPin(ca, 0);
        pwm.setPin(cb, -s);
    }
    else
    {
        pwm.setPin(ca, 0);
        pwm.setPin(cb, 0);
    }
}

void DriveTrain::setMotors(int m1, int m2, int m3, int m4)
{
    setMotor(M1_CH_A, M1_CH_B, curM1 = m1);
    setMotor(M2_CH_A, M2_CH_B, curM2 = m2);
    setMotor(M3_CH_A, M3_CH_B, curM3 = m3);
    setMotor(M4_CH_A, M4_CH_B, curM4 = m4);
}

void DriveTrain::stop()
{
    rampedDrive = rampedStrafe = rampedTurn = 0.0f;
    setMotors(applySlew(0, curM1, motorSlewLimit), applySlew(0, curM2, motorSlewLimit), applySlew(0, curM3, motorSlewLimit), applySlew(0, curM4, motorSlewLimit));
}

void DriveTrain::getSpeeds(int &m1, int &m2, int &m3, int &m4) const
{
    m1 = curM1;
    m2 = curM2;
    m3 = curM3;
    m4 = curM4;
}
void DriveTrain::getRampedInputs(int &d, int &s, int &t) const
{
    d = (int)rampedDrive;
    s = (int)rampedStrafe;
    t = (int)rampedTurn;
}

void DriveTrain::drive(int d, int s, int t, int sp)
{
    s = -s;
    t = -t;
    rampedDrive = rampValue(rampedDrive, applyExpo(d, expoExponent), driveRampStep);
    rampedStrafe = rampValue(rampedStrafe, applyExpo(s, expoExponent), strafeRampStep);
    rampedTurn = rampValue(rampedTurn, applyExpo(t, expoExponent), turnRampStep);

    int fl = (int)rampedDrive + (int)rampedStrafe + (int)rampedTurn, fr = (int)rampedDrive - (int)rampedStrafe - (int)rampedTurn;
    int rl = (int)rampedDrive - (int)rampedStrafe + (int)rampedTurn, rr = (int)rampedDrive + (int)rampedStrafe - (int)rampedTurn;
    int mx = max(max(abs(fl), abs(fr)), max(abs(rl), abs(rr))), tm1 = 0, tm2 = 0, tm3 = 0, tm4 = 0;

    if (mx > 0)
    {
        tm1 = (long)fl * sp / mx;
        tm2 = (long)fr * sp / mx;
        tm3 = (long)rl * sp / mx;
        tm4 = (long)rr * sp / mx;
    }
    setMotors(applySlew(tm1, curM1, motorSlewLimit), applySlew(tm2, curM2, motorSlewLimit), applySlew(tm3, curM3, motorSlewLimit), applySlew(tm4, curM4, motorSlewLimit));
}

void DriveTrain::setServoMicroseconds(uint8_t c, uint16_t m) { pwm.writeMicroseconds(c, m); }
