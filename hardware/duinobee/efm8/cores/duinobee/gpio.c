#include "Arduino.h"
#include "bb21.h"
#include "signals_internal.h"

// The last pin in both packages is C2D on a separate port.
// Single-bit stores avoid sampling other externally driven port pins.
#define WRITE_PIN(n, addr) case n: { __sbit __at (addr) outPin; outPin = (value != 0); break; }
void digitalWrite(uint8_t pin, uint8_t value) {
    switch (pin) {
        WRITE_PIN(0, 0x80)
        WRITE_PIN(1, 0x81)
        WRITE_PIN(2, 0x82)
        WRITE_PIN(3, 0x83)
        WRITE_PIN(4, 0x84)
        WRITE_PIN(5, 0x85)
        WRITE_PIN(6, 0x86)
        WRITE_PIN(7, 0x87)
        WRITE_PIN(8, 0x90)
        WRITE_PIN(9, 0x91)
        WRITE_PIN(10, 0x92)
        WRITE_PIN(11, 0x93)
        WRITE_PIN(12, 0x94)
        WRITE_PIN(13, 0x95)
        WRITE_PIN(14, 0x96)
#ifdef DUINOBEE_QSOP24
        WRITE_PIN(15, 0x97)
        WRITE_PIN(16, 0xa0)
        WRITE_PIN(17, 0xa1)
        WRITE_PIN(18, 0xa2)
        WRITE_PIN(19, 0xa3)
        WRITE_PIN(PIN_C2D, 0xb0)
#else
        WRITE_PIN(PIN_C2D, 0xa0)
#endif
    }
}

int digitalRead(uint8_t pin) {
    uint8_t pins;
    if (pin >= NUM_DIGITAL_PINS) return LOW;
    if (pin < 8) pins = P0;
    else if (pin < NUM_ANALOG_INPUTS && pin < 16) pins = P1;
    else {
#ifdef DUINOBEE_QSOP24
        if (pin == PIN_C2D) return P3 & 1;
#else
        if (pin == PIN_C2D) return P2 & 1;
#endif
        pins = P2;
    }
    return (pins >> (pin & 7)) & 1;
}

#define ANALOG_IN 4
#define CONFIGURE(mdout,mdin) do { \
    if (mode == OUTPUT) mdout |= mask; else mdout &= ~mask; \
    if (mode == ANALOG_IN) mdin &= ~mask; else mdin |= mask; \
} while (0)

static void configure(uint8_t pin, uint8_t mode) {
    uint8_t mask = (pin == PIN_C2D) ? 1 : (1U << (pin & 7));
    SFRPAGE = 0x20;
    if (pin < 8) {
        CONFIGURE(P0MDOUT, P0MDIN);
        if (mode == ANALOG_IN || (XBR1 & 3)) P0SKIP |= mask; else P0SKIP &= ~mask;
        if ((XBR0 & 1) && (mask & 0x30)) P0SKIP &= ~mask;
#ifdef DUINOBEE_QSOP24
    } else if (pin == PIN_C2D) {
        CONFIGURE(P3MDOUT, P3MDIN);
#endif
    } else if (pin < 16 && pin != PIN_C2D) {
        CONFIGURE(P1MDOUT, P1MDIN);
        if (mode == ANALOG_IN || (XBR1 & 3)) P1SKIP |= mask; else P1SKIP &= ~mask;
    } else {
        CONFIGURE(P2MDOUT, P2MDIN);
        if (mode == ANALOG_IN || (XBR1 & 3)) P2SKIP |= mask; else P2SKIP &= ~mask;
    }
    SFRPAGE = 0;
    if (mode != OUTPUT) digitalWrite(pin, HIGH);
}

void pinMode(uint8_t pin, uint8_t mode) {
    if (pin < NUM_DIGITAL_PINS && mode <= OUTPUT_OPEN_DRAIN) configure(pin, mode);
}

__sfr __at (0xdf) ADC0PWR;
int analogRead(uint8_t pin) {
    if (pin >= NUM_ANALOG_INPUTS) return -1;
    if (beeOwner[pin]) return -1;
    if ((XBR0 & 1) && (pin == PIN_SERIAL_TX || pin == PIN_SERIAL_RX)) return -1;
    configure(pin, ANALOG_IN);
    ADC0CN0 = 0;
    REF0CN = 0x08; // VDD, GND
    ADC0PWR = 0x4f;
    ADC0CF = 0x09; // SYSCLK/2, gain 1
    ADC0AC = 0; // 10-bit, right justified
    ADC0MX = pin < 16 ? pin : pin + 4; // P2.0..3 = ADC0.20..23
    ADC0CN0 = 0x80;
    delayMicroseconds(5);
    ADBUSY = 1;
    while (!ADINT) {}
    ADC0CN0 = 0;
    return ((uint16_t)ADC0H << 8) | ADC0L;
}
