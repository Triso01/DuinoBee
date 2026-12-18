#include "Arduino.h"
#include "bb21.h"
#include "signals_internal.h"
__xdata uint8_t beeOwner[NUM_DIGITAL_PINS];
volatile __data uint8_t beeTachPort, beeTachMask;
volatile __data uint16_t beeTachDivider, beeTachCount;

void beeTachoISR(void) __interrupt (14) {
    uint8_t page = SFRPAGE;
    SFRPAGE = 0;
    TMR3CN0 &= ~0x80;
    if (--beeTachCount == 0) {
        beeTachCount = beeTachDivider;
        if (beeTachPort == 0) P0 ^= beeTachMask;
        else if (beeTachPort == 1) P1 ^= beeTachMask;
        else P2 ^= beeTachMask;
    }
    SFRPAGE = page;
}

#if F_CPU != 24500000L
#error DuinoBee requires HFOSC0 at 24.5 MHz
#endif
#define RELOAD ((uint16_t)(65536UL - F_CPU/1000UL))
static volatile uint32_t ticks;
// SDCC's crt uses __XPAGE for paged MOVX. On BB2 this is EMI0CN, not P2.
__sfr __at (0xe7) _XPAGE;

// Before SDCC clears RAM, including XRAM.
unsigned char _sdcc_external_startup(void) {
    EA = 0;
    WDTCN = 0xde;
    WDTCN = 0xad;
    SFRPAGE = 0;
    CLKSEL = 0;
    while (!(CLKSEL & 0x80)) {}
    return 0;
}

void timer2_isr(void) __interrupt (5) {
    uint8_t page = SFRPAGE;
    SFRPAGE = 0;
    TF2H = 0;
    ++ticks;
    SFRPAGE = page;
}

void noInterrupts(void) { EA = 0; }
void interrupts(void) { EA = 1; }

unsigned long millis(void) {
    uint8_t saved = EA;
    uint32_t t;
    EA = 0;
    t = ticks;
    if (TF2H) ++t;
    EA = saved;
    return t;
}

static uint16_t phase(void) {
    uint8_t h, l;
    do {
        h = TMR2H;
        l = TMR2L;
    } while (h != TMR2H);
    return (((uint16_t)h << 8) | l) - RELOAD;
}

unsigned long micros(void) {
    uint8_t saved = EA;
    uint32_t t;
    uint16_t cycles;
    EA = 0;
    t = ticks;
    cycles = phase();
    if (TF2H) {
        ++t;
        cycles = phase();
    }
    EA = saved;
    return t * 1000UL + (uint16_t)(cycles * 2U) / 49U;
}

void delayMicroseconds(unsigned int us) {
    uint16_t prev, now, remaining, elapsed, chunk;
    while (us) {
        chunk = min(us, 1000U);
        us -= chunk;
        remaining = (chunk * 49U + 1U) / 2U;
        prev = phase();
        for (;;) {
            now = phase();
            elapsed = now - prev;
            if (now < prev) elapsed += 24500U;
            if (elapsed >= remaining) break;
            remaining -= elapsed;
            prev = now;
        }
    }
}

void delay(unsigned long ms) {
    uint32_t start;
    if (!EA) {
        while (ms--) delayMicroseconds(1000);
        return;
    }
    start = micros();
    while (ms) {
        if (micros() - start >= 1000UL) {
            start += 1000UL;
            --ms;
        }
    }
}

void main(void) {
    _XPAGE = 0;
    XBR0 = 0;
    XBR1 = 0;
    XBR2 = 0x40; // crossbar on, weak pull-ups on
    TMR2CN0 = 0;
    CKCON0 = 0x10; // Timer 2 runs from SYSCLK
    TMR2RLL = lowByte(RELOAD);
    TMR2RLH = highByte(RELOAD);
    TMR2L = lowByte(RELOAD);
    TMR2H = highByte(RELOAD);
    ET2 = 1;
    TMR2CN0 = 0x04;
    EA = 1;
    setup();
    for (;;) loop();
}
