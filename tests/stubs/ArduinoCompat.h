#pragma once

#include <cstddef>
#include <cstring>
#include <string>

using byte = unsigned char;

#define PROGMEM
#define memcpy_P(destination, source, length) std::memcpy(destination, source, length)

const int HEX = 16;
const int INPUT = 0;

class SerialStub {
public:
    std::string log;
    void begin(unsigned long) {}
    void println() {}
    void println(const char* line) { log += line; log += '\n'; }

    template <typename T>
    void print(const T&) {}

    template <typename T>
    void print(const T&, int) {}

    template <typename T>
    void println(const T&) {}

    template <typename T>
    void println(const T&, int) {}
};

static SerialStub Serial;

inline void pinMode(int, int) {}
static bool framePending = false;
static unsigned long nowMs = 0;
inline int digitalRead(int) { return !framePending; }
inline unsigned long millis() { return nowMs++; }
inline void delay(unsigned long ms) { nowMs += ms; }
