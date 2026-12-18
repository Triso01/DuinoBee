#pragma once
#include <stdint.h>
#include <stdbool.h>
#include "Signals.h"
#ifdef __SDCC
#define BEE_X __xdata
#define BEE_ROM __code
#else
#define BEE_X
#define BEE_ROM
#endif

typedef struct {
    uint32_t erpm;
    uint32_t milliamps;
    uint32_t millivolts;
    uint16_t mah;
    uint16_t raw;
    uint8_t temperature;
    uint8_t status;
    uint8_t stress;
    uint8_t type;
} BeeTelemetry;

extern BEE_X BeeTelemetry beeData;
extern BEE_X uint8_t wireSamples[88];
uint16_t beeEncode(uint16_t value, bool request, bool bidi);
uint8_t beeDecode(uint8_t mask);
uint8_t beeKiss(void);
