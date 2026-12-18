#include "codec.h"

BEE_X BeeTelemetry beeData;
BEE_X uint8_t wireSamples[88];

static uint8_t check(uint16_t data) {
    return (data ^ (data >> 4) ^ (data >> 8)) & 15;
}

uint16_t beeEncode(uint16_t value, bool request, bool bidi) {
    uint16_t data = (value << 1) | (request ? 1 : 0);
    return (data << 4) | (check(data) ^ (bidi ? 15 : 0));
}

static uint8_t telemetry(uint16_t frame) {
    uint16_t data = frame >> 4;
    uint8_t type = data >> 8;
    uint8_t value = (uint8_t)data;
    uint16_t period;
    if ((check(data) ^ (frame & 15)) != 15) return DSHOT_BAD_CRC;
    if (!type || (type & 1)) {
        period = (uint16_t)((data & 0x1ffU) << (data >> 9));
        if (!period) return DSHOT_BAD_PERIOD;
        beeData.erpm = data == 0xfff ? 0 : (60000000UL + period/2) / period;
        type = DSHOT_RPM;
    } else {
        switch (type) {
            case DSHOT_TEMPERATURE: beeData.temperature = value; break;
            case DSHOT_VOLTAGE: beeData.millivolts = value * 250U; break;
            case DSHOT_CURRENT: beeData.milliamps = value * 1000UL; break;
            case DSHOT_STRESS: beeData.stress = value; break;
            case DSHOT_STATUS: beeData.status = value; break;
        }
    }
    beeData.raw = data;
    beeData.type = type;
    return DSHOT_OK;
}

// Convert durations to NRZI transitions. The start level is low. Every
// 5 transitions encode 4 bits. Rounding each run separately avoids drift.
static const BEE_ROM uint8_t gcr[32] = {
    255,255,255,255,255,255,255,255, 255,9,10,11,255,13,14,15,
    255,255,2,3,255,5,6,7, 255,0,8,1,255,4,12,255
};

uint8_t beeDecode(uint8_t mask) {
    uint8_t i = 0, last = 0, level = 0, bits = 0, code = 0, n, j, group = 0;
    uint16_t frame = 0;
    if (wireSamples[0] & mask) return DSHOT_BAD_GCR;
    while (bits < 20) {
        while (i < 88 && (wireSamples[i] & mask) == level) ++i;
        n = (i - last + 2) >> 2;
        if (!n) return DSHOT_BAD_GCR;
        // A final high run can merge with the idle line.
        if (n > 3 && bits + 3 <= 20) return DSHOT_BAD_GCR;
        last = i;
        level ^= mask;
        for (j = 1; j <= n && bits < 20; ++j) {
            code = (code << 1) | (j == n && i < 88);
            ++bits;
            if (++group == 5) {
                if (gcr[code] == 255) return DSHOT_BAD_GCR;
                frame = (frame << 4) | gcr[code];
                code = group = 0;
            }
        }
    }
    return telemetry(frame);
}

static uint16_t wordBE(uint8_t i) {
    return ((uint16_t)wireSamples[i] << 8) | wireSamples[i+1];
}

uint8_t beeKiss(void) {
    uint8_t crc = 0, i, j;
    for (i = 0; i < 9; ++i) {
        crc ^= wireSamples[i];
        for (j = 0; j < 8; ++j)
            crc = (crc << 1) ^ ((crc & 128) ? 7 : 0);
    }
    if (crc != wireSamples[9]) return DSHOT_BAD_CRC;
    beeData.temperature = wireSamples[0];
    beeData.millivolts = wordBE(1) * 10UL;
    beeData.milliamps = wordBE(3) * 10UL;
    beeData.mah = wordBE(5);
    beeData.erpm = wordBE(7) * 100UL;
    beeData.raw = 0;
    beeData.type = DSHOT_KISS_FRAME;
    return DSHOT_OK;
}
