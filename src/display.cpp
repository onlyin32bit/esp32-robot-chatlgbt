#include "display.h"
#include <Arduino.h>

char Display::logBuffer[3][32] = {"", "", ""};

Display::Display()
    : u8g2(U8G2_R0, /* reset=*/U8X8_PIN_NONE) {}

void Display::begin()
{
    u8g2.begin();
    u8g2.setFont(u8g2_font_6x10_tf);
    showStatus("Booting...", "CHATLGBT active");
}

void Display::showStatus(const char *line1, const char *line2)
{
    u8g2.clearBuffer();
    u8g2.drawStr(0, 15, "CHATLGBT");
    u8g2.drawHLine(0, 18, 128);
    u8g2.drawStr(0, 38, line1);
    if (line2 && strlen(line2) > 0)
    {
        u8g2.drawStr(0, 53, line2);
    }
    u8g2.sendBuffer();
}

void Display::addLog(const char *text)
{
    strncpy(logBuffer[0], logBuffer[1], sizeof(logBuffer[0]));
    logBuffer[0][sizeof(logBuffer[0]) - 1] = '\0';

    strncpy(logBuffer[1], logBuffer[2], sizeof(logBuffer[1]));
    logBuffer[1][sizeof(logBuffer[1]) - 1] = '\0';

    strncpy(logBuffer[2], text, sizeof(logBuffer[2]));
    logBuffer[2][sizeof(logBuffer[2]) - 1] = '\0';
}

void Display::update(int m1, int m2, int m3, int m4, int p25_val, int p32_val, int s67_val, int s5_val, int s4_val)
{
    u8g2.clearBuffer();

    // header text
    u8g2.setFont(u8g2_font_6x10_tf);
    u8g2.drawStr(0, 10, "CHATLGBT");
    u8g2.drawHLine(0, 12, 128);

    // compact telemetry layout
    u8g2.setFont(u8g2_font_5x7_tf);

    int fl = (m1 * 100) / 4095;
    int fr = (m2 * 100) / 4095;
    int rl = (m3 * 100) / 4095;
    int rr = (m4 * 100) / 4095;
    int p25_pct = (p25_val * 100) / 255;
    int p32_pct = (p32_val * 100) / 255;

    // convert microsecond values to degrees
    int s4_deg = (s4_val - 500) * 180 / 2000;
    int s5_deg = (s5_val - 500) * 180 / 2000;
    int s6_deg = (s67_val - 500) * 180 / 2000;
    int s7_deg = (s67_val - 500) * 180 / 2000;

    s4_deg = constrain(s4_deg, 0, 180);
    s5_deg = constrain(s5_deg, 0, 180);
    s6_deg = constrain(s6_deg, 0, 180);
    s7_deg = constrain(s7_deg, 0, 180);

    char buf[64];

    snprintf(buf, sizeof(buf), "FL%+4d FR%+4d M5:%3d", fl, fr, p25_pct);
    u8g2.drawStr(0, 20, buf);

    snprintf(buf, sizeof(buf), "RL%+4d RR%+4d M6:%3d", rl, rr, p32_pct);
    u8g2.drawStr(0, 28, buf);

    snprintf(buf, sizeof(buf), "S:%3d %3d %3d %3d", s4_deg, s5_deg, s6_deg, s7_deg);
    u8g2.drawStr(0, 36, buf);

    u8g2.drawHLine(0, 38, 128);

    // compact log console
    u8g2.drawStr(0, 48, logBuffer[1]);
    u8g2.drawStr(0, 58, logBuffer[2]);

    u8g2.sendBuffer();
}
