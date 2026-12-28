#ifndef __MBBRIDGE_H
#define __MBBRIDGE_H

// The exchange buffer that a debug probe (DAPLink) reads and writes while the program runs.
#if (defined(MICROBIT_CODAL) && MICROBIT_CODAL) || defined(STM32WB55xx)
#define JD_EXCHANGE_BUFFER 1
#endif

#ifdef JD_EXCHANGE_BUFFER
namespace pxt {
extern void (*logJDFrame)(const uint8_t *data);
extern void (*sendJDFrame)(const uint8_t *data);
} // namespace pxt
namespace jacdac {
void mbbridge_init();
void jdble_init();
} // namespace jacdac
#endif

namespace jacdac {
#define LINKED_FRAME_HEADER_SIZE (sizeof(uint32_t) + sizeof(void *))

struct LinkedFrame {
    LinkedFrame *next;
    uint32_t timestamp_ms;
    jd_frame_t frame;
};

int copyAndAppend(LinkedFrame *volatile *q, jd_frame_t *frame, int max, uint8_t *data = NULL);

} // namespace jacdac

#endif
