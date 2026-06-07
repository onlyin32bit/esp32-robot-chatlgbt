#pragma once

#include <U8g2lib.h>

class Display
{
public:
    Display();
    void begin();
    void update(int m1, int m2, int m3, int m4, int p25_val = 0, int p32_val = 0, int s67_val = 1500, int s5_val = 500, int s4_val = 1500);
    void showStatus(const char *line1, const char *line2 = "");

    static void addLog(const char *text);

private:
    U8G2_SH1106_128X64_NONAME_F_HW_I2C u8g2;
    static char logBuffer[3][32];
};
