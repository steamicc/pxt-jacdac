// What app.cpp needs from MakeCode and CODAL, for the tests on the computer.
#pragma once

#include <stdint.h>
#include <stdlib.h>
#include <string.h>

#define REAL_TIME_FUNC
#define DMESG(...) ((void)0)
#define DEVICE_ID_JACDAC 29
#define CONFIG_ENABLED(x) (x == 1)

struct BufferData {
    int length;
    uint8_t data[256];
};
typedef BufferData *Buffer;
typedef const char *String;

Buffer mkBuffer(const void *data, int length);
int current_time_ms();

// Sends the event, as with CODAL.
struct Event {
    Event(int source, int value);
};

namespace pxt {
extern void (*logJDFrame)(const uint8_t *data);
extern void (*sendJDFrame)(const uint8_t *data);
} // namespace pxt
using namespace pxt;
