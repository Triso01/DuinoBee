#pragma once
#include "Arduino.h"
#include "bb21.h"

#define BEE_PWM_IN 1
#define BEE_PWM_OUT 2
#define BEE_TACHO 3
#define BEE_DSHOT 4
#define BEE_NONE 255
extern __xdata uint8_t beeOwner[NUM_DIGITAL_PINS];
#define BEE_AVAILABLE(pin) ((pin) < PIN_C2D && !beeOwner[pin] && \
    (!((XBR0 & 1) && ((pin)==PIN_SERIAL_RX || (pin)==PIN_SERIAL_TX))))

__sfr __at (0x91) TMR3CN0;
__sfr __at (0x92) TMR3RLL;
__sfr __at (0x93) TMR3RLH;
__sfr __at (0x94) TMR3L;
__sfr __at (0x95) TMR3H;
__sfr __at (0xe6) EIE1;
extern volatile __data uint8_t beeTachPort, beeTachMask;
extern volatile __data uint16_t beeTachDivider, beeTachCount;
