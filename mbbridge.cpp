#include "pxt.h"
#include "jdlow.h"
#include "mbbridge.h"

#ifdef JD_EXCHANGE_BUFFER

// The editor of the STeaMi already has these.
#ifndef STM32WB55xx
namespace pxt {
void (*logJDFrame)(const uint8_t *data);
void (*sendJDFrame)(const uint8_t *data);
uint64_t current_time_us() {
    return system_timer_current_time_us();
}
} // namespace pxt
#endif

#if CONFIG_ENABLED(DEVICE_BLE) && CONFIG_ENABLED(JACDAC_BLE_TRANSPORT)
#else
namespace jacdac {

#define MAX_LOGQ 10
static LinkedFrame *volatile logQ;

struct ExchangeBuffer {
    uint8_t magic[8];
    uint8_t irqn;
    uint8_t padding[3];

    // only single buffer in each direction to ensure ordering
    volatile uint8_t recvBuf[256]; // the PC reads from here
    volatile uint8_t sendBuf[256]; // the PC writes here
};

static ExchangeBuffer *buff;

static void logq_poke();

static volatile uint32_t *recvPtr() {
    auto bp = buff->recvBuf;
    if (bp[2])
        bp = NULL;
    return (volatile uint32_t *)bp;
}

static void pushOutData(const jd_frame_t *frame) {
    auto bp = recvPtr();
    if (!bp)
        target_panic(111);
    auto src = (uint32_t *)frame;
    int len = (JD_FRAME_SIZE(frame) + 3) >> 2;
    for (int i = 1; i < len; ++i)
        bp[i] = src[i];
    bp[0] = src[0]; // first word copied last to ensure atomicity
}

// a nice unused interrupt, which the computer raises
#ifdef STM32WB55xx
// the STeaMi has no segment LCD
#define EXCHANGE_IRQn LCD_IRQn
#define EXCHANGE_IRQHandler LCD_IRQHandler
#define STACK_TOP _estack
#else
#define EXCHANGE_IRQn TEMP_IRQn
#define EXCHANGE_IRQHandler TEMP_IRQHandler
#define STACK_TOP __StackTop
#endif

extern "C" void EXCHANGE_IRQHandler() {
    logq_poke();
}

static void logFrame(const uint8_t *data) {
    auto frame = (jd_frame_t *)(void *)data;
    target_disable_irq();
    if (buff->recvBuf[2] != 0xff) {
        if (logQ || !recvPtr()) {
            copyAndAppend(&logQ, frame, MAX_LOGQ);
        } else {
            pushOutData(frame);
        }
    }
    target_enable_irq();
    logq_poke();
}

static void logq_poke() {
    target_disable_irq();
    if (logQ && recvPtr()) {
        auto tmp = logQ;
        logQ = tmp->next;
        pushOutData(&tmp->frame);
        free(tmp);
    }
    if (buff->sendBuf[2]) {
        pxt::sendJDFrame((const uint8_t *)(void *)buff->sendBuf);
        buff->sendBuf[2] = 0;
    }
    target_enable_irq();
}

extern "C" uint32_t STACK_TOP;

#ifdef STM32WB55xx
// Where every firmware of the STeaMi leaves the address of its buffer: the last word of the SRAM2A
// open to the program. The tables of the radio lie before it.
#define COMMON_ADDRESS_WORD 0x200327FC
extern "C" uint8_t _eMB_MEM2 __attribute__((weak)); // end of these tables
#endif

void mbbridge_init() {
    // microbit_panic_timeout(0);

    buff = (ExchangeBuffer *)app_alloc(sizeof(*buff));
    memset(buff, 0, sizeof(*buff));
    buff->irqn = EXCHANGE_IRQn;
    memcpy(buff->magic, "JDmx\xe9\xc0\xa6\xb0", 8);
    buff->recvBuf[2] = 0xff; // we'll wait until this is cleared by the computer

#ifdef STM32WB55xx
    // after the timer and the DMA of the Jacdac line, which must not wait
    NVIC_SetPriority((IRQn_Type)buff->irqn, (1 << __NVIC_PRIO_BITS) - 1);
    // the probe reads the RAM while the core sleeps too
    DBGMCU->CR |= DBGMCU_CR_DBG_SLEEP;
#endif
    NVIC_ClearPendingIRQ((IRQn_Type)buff->irqn);
    NVIC_EnableIRQ((IRQn_Type)buff->irqn);

    pxt::logJDFrame = logFrame;

    // store the address to the top of the exchange buffer at the very bottom of the stack (which is otherwise unused)
    (&STACK_TOP)[-1] = (uint32_t)buff;
#ifdef STM32WB55xx
    if ((uint32_t)&_eMB_MEM2 <= COMMON_ADDRESS_WORD)
        *(volatile uint32_t *)COMMON_ADDRESS_WORD = (uint32_t)buff;
#endif
}

} // namespace jacdac
#endif
#endif