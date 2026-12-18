#include "signals_internal.h"

static __xdata uint8_t tachPin, pulses;
static __xdata uint16_t previousRPM;

void tachoStop(void) {
    if (!pulses) return;
    EIE1 &= ~0x80;
    TMR3CN0 = 0;
    digitalWrite(tachPin, HIGH);
    previousRPM = 0;
}

void tachoEnd(void) {
    if (!pulses) return;
    tachoStop();
    beeOwner[tachPin] = 0;
    pinMode(tachPin, INPUT);
    pulses = 0;
}

bool tachoBegin(uint8_t pin, uint8_t ppr) {
    if (!ppr || (!BEE_AVAILABLE(pin) && !(pulses && pin == tachPin))) return false;
    tachoEnd();
    tachPin = pin;
    pulses = ppr;
    beeOwner[pin] = BEE_TACHO;
    beeTachPort = pin >> 3;
    beeTachMask = 1U << (pin & 7);
    pinMode(pin, OUTPUT_OPEN_DRAIN);
    CKCON0 &= ~0xc0; // Timer 3, SYSCLK/12
    tachoStop();
    return true;
}

bool tachoWrite(uint16_t rpm) {
    uint32_t rate, count;
    uint16_t div = 1, reload;
    uint8_t saved;
    if (!pulses) return false;
    if (previousRPM == rpm) return true;
    if (!rpm) { tachoStop(); return true; }
    rate = (uint32_t)rpm * pulses;
    if (rate > 60000UL) return false;
    // Half a square-wave period in Timer 3 ticks. Subdivide long intervals.
    count = (61250000UL + rate/2) / rate;
    while (count > 65535UL) {
        div <<= 1;
        count = (count + 1) >> 1;
    }
    reload = 0U - (uint16_t)count;
    saved = EA;
    EA = 0;
    TMR3RLL = lowByte(reload);
    TMR3RLH = highByte(reload);
    if (!previousRPM || div != beeTachDivider) {
        TMR3CN0 = 0;
        TMR3L = lowByte(reload);
        TMR3H = highByte(reload);
        beeTachCount = beeTachDivider = div;
        EIE1 |= 0x80;
        TMR3CN0 = 4;
    }
    EA = saved;
    previousRPM = rpm;
    return true;
}
