#pragma once

#include <Arduino.h>

class Logger
{
public:
    typedef void (*LogCallback)(const char *text);

    static void registerCallback(LogCallback callback);
    static void log(const char *format, ...);

private:
    static LogCallback wsCallback;
};
