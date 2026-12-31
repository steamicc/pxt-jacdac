// The queue of received frames of app.cpp, with a message bus that loses events as the one of
// CODAL does: it keeps 10 of them, and drops the next ones without a word.
//
// Run: make -C tools/native-tests

#include "pxt.h"

#include "jdlow.h"

#include <deque>
#include <stdio.h>

#define EVT_DATA_READY 1
#define EVT_QUEUE_ANNOUNCE 100
#define EVT_OTHER 1000
#define BUS_DEPTH 10 // MESSAGE_BUS_LISTENER_MAX_QUEUE_DEPTH

namespace jacdac {
Buffer __physGetPacket();
}

// ---- What app.cpp calls

static std::deque<int> bus;
static BufferData packet;

Event::Event(int, int value) {
    if (value != EVT_DATA_READY && value != EVT_QUEUE_ANNOUNCE && value != EVT_OTHER)
        return; // nobody listens to it: it takes no room
    if (bus.size() < BUS_DEPTH)
        bus.push_back(value);
}

Buffer mkBuffer(const void *data, int length) {
    packet.length = length;
    memcpy(packet.data, data, length);
    return &packet;
}

int current_time_ms() { return 0; }

namespace pxt {
void (*logJDFrame)(const uint8_t *data);
void (*sendJDFrame)(const uint8_t *data);
} // namespace pxt

static jd_diagnostics_t diagnostics;

extern "C" {
void target_disable_irq(void) {}
void target_enable_irq(void) {}
void jd_panic(void) { abort(); }
void jd_init(void) {}
void jd_packet_ready(void) {}
void jd_compute_crc(jd_frame_t *) {}
int jd_is_running(void) { return 1; }
int jd_shift_frame(jd_frame_t *) { return 0; } // one packet in each frame
jd_diagnostics_t *jd_get_diagnostics(void) { return &diagnostics; }
}

// ---- The board

// A module sends a frame.
static int receive() {
    jd_frame_t frame;
    memset(&frame, 0, sizeof(frame));
    frame.size = 4;
    return app_handle_frame(&frame);
}

// The fibers of the program give their turn: the bus empties its queue. Same loop as
// consumePackets() in routing.ts. Gives the number of packets read.
static int idle() {
    int packets = 0;
    while (!bus.empty()) {
        int value = bus.front();
        bus.pop_front();
        if (value == EVT_DATA_READY)
            while (jacdac::__physGetPacket())
                packets++;
    }
    return packets;
}

// ---- The tests

static int failures;

static void equal(int expected, int actual, const char *what) {
    printf("%s: %s", expected == actual ? "ok" : "FAILED", what);
    if (expected != actual) {
        printf(" (expected %d, got %d)", expected, actual);
        failures++;
    }
    printf("\n");
}

static void fillBus() {
    while (bus.size() < BUS_DEPTH)
        Event(DEVICE_ID_JACDAC, EVT_OTHER);
}

int main() {
    receive();
    receive();
    equal(1, (int)bus.size(), "two frames in a row raise one event");
    equal(2, idle(), "it gives both of them");

    app_queue_annouce();
    equal(1, (int)bus.size(), "without a frame, an announce raises no other event");
    idle();

    fillBus();
    receive();
    equal(0, idle(), "the event of a frame is lost when the bus is full");
    app_queue_annouce();
    equal(1, idle(), "the frame is read after the next announce");
    receive();
    equal(1, idle(), "the next frames are read as before");

    fillBus();
    for (int i = 0; i < 30; i++)
        receive();
    idle();
    equal(-1, receive(), "the queue of frames is full when nobody reads it");
    fillBus();
    app_queue_annouce();
    idle();
    app_queue_annouce();
    equal(1, idle() > 0, "it is read even when the first announce is lost too");
    receive();
    equal(1, idle(), "and the next frames are read as before");

    return failures ? 1 : 0;
}
