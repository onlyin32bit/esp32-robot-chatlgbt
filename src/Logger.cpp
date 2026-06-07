#include "Logger.h"
#include "display.h"
#include <stdio.h>

Logger::LogCallback Logger::wsCallback = nullptr;

void Logger::registerCallback(LogCallback callback) {
    wsCallback = callback;
}

void Logger::log(const char* format, ...) {
    char buffer[256];
    va_list args;
    va_start(args, format);
    int len = vsnprintf(buffer, sizeof(buffer), format, args);
    va_end(args);

    if (len < 0) return;

    Serial.println(buffer);

    if (wsCallback) {
        wsCallback(buffer);
    }

    Display::addLog(buffer);
}
