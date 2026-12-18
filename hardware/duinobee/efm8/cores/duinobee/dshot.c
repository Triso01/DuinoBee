#include "signals_internal.h"
#include "codec.h"
#include <string.h>

static volatile __data uint8_t wireMask;
static __data uint8_t wireIndex;
static __xdata uint8_t escPin = BEE_NONE;
static __xdata uint8_t escMode, lastError = DSHOT_NOT_READY;
static __xdata uint32_t lastRPM;
static __bit hasRPM;

#include "bee_wire.h"

void dshotEnd(void) {
    if (escPin == BEE_NONE) return;
    if (escMode == DSHOT_KISS) Serial.end();
    beeOwner[escPin] = 0;
    pinMode(escPin, INPUT);
    escPin = BEE_NONE;
    lastError = DSHOT_NOT_READY;
    beeData.type = 0;
    hasRPM = false;
}

bool dshotBegin(uint8_t pin, uint16_t speed, uint8_t mode) {
    uint8_t index;
    if (mode > DSHOT_KISS || pin >= PIN_C2D) return false;
    if (pin != escPin && !BEE_AVAILABLE(pin)) return false;
    if (speed == DSHOT150) index = 0;
    else if (speed == DSHOT300) index = 2;
    else if (speed == DSHOT600) index = 4;
    else return false;
    if (mode == DSHOT_KISS && (pin == PIN_SERIAL_TX || pin == PIN_SERIAL_RX ||
        ((XBR0 & 1) && (escPin == BEE_NONE || escMode != DSHOT_KISS)) ||
        beeOwner[PIN_SERIAL_TX] || beeOwner[PIN_SERIAL_RX])) return false;
    dshotEnd();
    if (mode == DSHOT_KISS && !Serial.begin(115200UL)) return false;
    escPin = pin;
    escMode = mode;
    wireIndex = (pin >> 3) * 6 + index + (mode == DSHOT_BIDIR);
    wireMask = 1U << (pin & 7);
    beeOwner[pin] = BEE_DSHOT;
    digitalWrite(pin, mode == DSHOT_BIDIR ? HIGH : LOW);
    pinMode(pin, mode == DSHOT_BIDIR ? OUTPUT_OPEN_DRAIN : OUTPUT);
    memset(&beeData, 0, sizeof(beeData));
    lastError = DSHOT_OK;
    return true;
}

static uint8_t receiveKiss(void) {
    uint8_t n = 0;
    uint32_t start = millis();
    if (!EA) return DSHOT_NOT_READY;
    while (n < 10) {
        if (RI0) {
            wireSamples[n++] = SBUF0;
            RI0 = 0;
        }
        if (millis() - start >= 5) return DSHOT_TIMEOUT;
    }
    return beeKiss();
}

bool dshotSend(uint16_t value, bool request) {
    uint8_t saved, ok;
    uint16_t frame;
    beeData.type = 0;
    if (escPin == BEE_NONE) { lastError = DSHOT_NOT_READY; return false; }
    if (value > 2047U) { lastError = DSHOT_RANGE; return false; }
    frame = beeEncode(value, request, escMode == DSHOT_BIDIR);
    // In bidirectional mode the mid-bit mask sets pins for logical zero.
    if (escMode == DSHOT_BIDIR) frame = ~frame;
    if (escMode == DSHOT_KISS) RI0 = 0;
    saved = EA;
    EA = 0;
    ok = transfer(frame);
    EA = saved;
    lastError = DSHOT_OK;
    if (!ok) lastError = DSHOT_TIMEOUT;
    else if (escMode == DSHOT_BIDIR) lastError = beeDecode(wireMask);
    else if (escMode == DSHOT_KISS && request) lastError = receiveKiss();
    if (beeData.type == DSHOT_RPM || beeData.type == DSHOT_KISS_FRAME) {
        lastRPM = millis();
        hasRPM = true;
    }
    return lastError == DSHOT_OK;
}

bool dshotWrite(uint16_t value) {
    if (value && value < 48) {
        beeData.type = 0;
        lastError = DSHOT_RANGE;
        return false;
    }
    return dshotSend(value, escMode == DSHOT_KISS);
}

bool dshotStop(void) { return dshotWrite(0); }
bool dshotCommand(uint8_t command) {
    if (command > 47) {
        beeData.type = 0;
        lastError = DSHOT_RANGE;
        return false;
    }
    return dshotSend(command, true);
}

uint8_t dshotError(void) { return lastError; }
uint8_t dshotTelemetryType(void) { return beeData.type; }
uint16_t dshotRaw(void) { return beeData.raw; }
uint32_t dshotERPM(void) { return beeData.erpm; }
uint32_t dshotRPM(uint8_t poles) {
    if (poles < 2 || (poles & 1)) return 0;
    return beeData.erpm / (poles >> 1);
}
uint32_t dshotRpmAge(void) { return hasRPM ? millis() - lastRPM : 0xffffffffUL; }
uint32_t dshotVoltageMv(void) { return beeData.millivolts; }
uint32_t dshotCurrentMa(void) { return beeData.milliamps; }
uint16_t dshotConsumptionMah(void) { return beeData.mah; }
uint8_t dshotTemperatureC(void) { return beeData.temperature; }
uint8_t dshotStatus(void) { return beeData.status; }
uint8_t dshotStress(void) { return beeData.stress; }
