#include "signals_internal.h"

__sfr __at (0xd8) PCA0CN0;
__sfr __at (0xd9) PCA0MD;
__sfr __at (0xda) PCA0CPM0;
__sfr __at (0xdb) PCA0CPM1;
__sfr __at (0xdc) PCA0CPM2;
__sfr __at (0xf9) PCA0L;
__sfr __at (0xfa) PCA0H;
__sfr __at (0xfb) PCA0CPL0;
__sfr __at (0xfc) PCA0CPH0;
__sfr __at (0xe9) PCA0CPL1;
__sfr __at (0xea) PCA0CPH1;
__sfr __at (0xeb) PCA0CPL2;
__sfr __at (0xec) PCA0CPH2;
__sfr __at (0xf7) PCA0PWM;
__sfr __at (0x96) PCA0POL;

static __xdata uint8_t channels, pins[3], values[NUM_DIGITAL_PINS];
static __xdata uint8_t inputPin = BEE_NONE;
static __xdata uint16_t lastHz;
static uint8_t capture;
static __xdata uint8_t resolution = 2, prescale = 1;

static void mode(uint8_t n, uint8_t config) {
    if (!n) PCA0CPM0 = config;
    else if (n == 1) PCA0CPM1 = config;
    else PCA0CPM2 = config;
}

static void compareValue(uint8_t n, uint16_t v) {
    if (!n) { PCA0CPL0 = lowByte(v); PCA0CPH0 = highByte(v); }
    else if (n == 1) { PCA0CPL1 = lowByte(v); PCA0CPH1 = highByte(v); }
    else { PCA0CPL2 = lowByte(v); PCA0CPH2 = highByte(v); }
}

static void outputDuty(uint8_t n, uint8_t duty, bool first) {
    uint16_t v = (duty == 255) ? 0 : ((256U - duty) << resolution);
    if (first) compareValue(n, v);
    PCA0PWM = 0x80 | resolution;
    compareValue(n, v);
    PCA0PWM = resolution;
    mode(n, duty ? 0x42 : 0x02);
}

// PCA channels follow the ascending order of unskipped crossbar pins.
// Re-route only on attach/detach, never on a duty-only update.
static void route(void) {
    uint8_t pin, n = 0, mask;
    XBR1 &= ~3;
    PCA0CN0 = 0;
    PCA0MD = prescale == 1 ? 8 : (prescale == 4 ? 2 : 0);
    PCA0POL = 0;
    PCA0PWM = resolution;
    PCA0CPM0 = PCA0CPM1 = PCA0CPM2 = 0;
    P0SKIP = (XBR0 & 1) ? 0xcf : 0xff;
    P1SKIP = 0xff;
    SFRPAGE = 0x20;
    P2SKIP = 0x0f;
    SFRPAGE = 0;
    for (pin = 0; pin < PIN_C2D; ++pin) {
        if (beeOwner[pin] != BEE_PWM_IN && beeOwner[pin] != BEE_PWM_OUT) continue;
        mask = 1U << (pin & 7);
        if (pin < 8) P0SKIP &= ~mask;
        else if (pin < 16) P1SKIP &= ~mask;
        else {
            SFRPAGE = 0x20;
            P2SKIP &= ~mask;
            SFRPAGE = 0;
        }
        pins[n] = pin;
        if (pin == inputPin) {
            capture = n;
            mode(n, 0x20);
        } else outputDuty(n, values[pin], true);
        ++n;
    }
    channels = n;
    XBR1 |= n;
    if (n) PCA0CN0 = 0x40;
}

uint16_t pwmSetFrequency(uint16_t hz) {
    static const __code uint16_t freqs[] = {997,1994,2991,3988,5981,11963,23926,47852};
    static const __code uint8_t divisors[] = {12,12,4,12,4,1,1,1};
    static const __code uint8_t widths[] = {3,2,3,1,2,3,2,1};
    uint8_t i, best = 0;
    uint16_t error = 65535U;
    for (i = 0; i < 8; ++i) {
        uint16_t d = freqs[i] > hz ? freqs[i] - hz : hz - freqs[i];
        if (d < error) { error = d; best = i; }
    }
    prescale = divisors[best];
    resolution = widths[best];
    if (channels) route();
    return freqs[best];
}

bool pwmWrite(uint8_t pin, uint8_t duty) {
    uint8_t n;
    if (pin >= PIN_C2D) return false;
    if (beeOwner[pin] == BEE_PWM_OUT) {
        values[pin] = duty;
        for (n = 0; n < channels; ++n)
            if (pins[n] == pin) outputDuty(n, duty, false);
        return true;
    }
    if (channels >= 3 || !BEE_AVAILABLE(pin)) return false;
    digitalWrite(pin, LOW);
    pinMode(pin, OUTPUT);
    beeOwner[pin] = BEE_PWM_OUT;
    values[pin] = duty;
    route();
    return true;
}

void analogWrite(uint8_t pin, int duty) {
    pwmWrite(pin, constrain(duty, 0, 255));
}

void pwmDetach(uint8_t pin) {
    if (pin >= PIN_C2D || beeOwner[pin] != BEE_PWM_OUT) return;
    beeOwner[pin] = 0;
    route();
    pinMode(pin, INPUT);
}

void pwmEnd(void) {
    if (inputPin == BEE_NONE) return;
    beeOwner[inputPin] = 0;
    inputPin = BEE_NONE;
    lastHz = 0;
    route();
}

bool pwmBegin(uint8_t pin) {
    if (inputPin != BEE_NONE && inputPin == pin) return true;
    if (!BEE_AVAILABLE(pin) || (inputPin == BEE_NONE && channels >= 3)) return false;
    if (inputPin != BEE_NONE) beeOwner[inputPin] = 0;
    pinMode(pin, INPUT);
    inputPin = pin;
    lastHz = 0;
    beeOwner[pin] = BEE_PWM_IN;
    route();
    return true;
}

static uint16_t stamp(void) {
    uint8_t l = PCA0L; // latch high byte
    return ((uint16_t)PCA0H << 8) | l;
}

static bool edge(uint8_t config, uint16_t *value) {
    uint8_t flag = 1U << capture;
    uint16_t start;
    mode(capture, config);
    PCA0CN0 &= ~flag;
    start = stamp();
    while (!(PCA0CN0 & flag)) {
        if ((uint16_t)(stamp() - start) > 4000U) return false;
    }
    if (!capture) *value = ((uint16_t)PCA0CPH0 << 8) | PCA0CPL0;
    else if (capture == 1) *value = ((uint16_t)PCA0CPH1 << 8) | PCA0CPL1;
    else *value = ((uint16_t)PCA0CPH2 << 8) | PCA0CPL2;
    return true;
}

uint16_t pwmReadPermille(void) {
    uint16_t rise, next, fall, period, width;
    lastHz = 0;
    if (inputPin == BEE_NONE) return 0;
    if (!edge(0x20, &rise) || !edge(0x20, &next) || !edge(0x10, &fall))
        return digitalRead(inputPin) ? 1000 : 0;
    period = next - rise;
    if (period < 400U / prescale || period > 4000U / prescale) return 0;
    // For narrow pulses the falling edge may be in the next period.
    width = (uint16_t)(fall - next) % period;
    lastHz = (24500000UL / prescale + period/2) / period;
    return ((uint32_t)width * 1000U + period/2) / period;
}

uint8_t pwmRead(void) { return (pwmReadPermille() + 5U) / 10U; }
uint16_t pwmReadHz(void) { return lastHz; }
