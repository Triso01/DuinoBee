/* Compile together with codec.c on a host. No physical I/O. */
#undef NDEBUG
#include <assert.h>
#include <stdio.h>
#include <string.h>
#include "codec.h"

static const uint8_t codes[] = {
    25,27,18,19,29,21,22,23,26,9,10,11,30,13,14,15
};

static unsigned packet(unsigned payload, int bad) {
    unsigned crc = 15 ^ (payload & 15) ^ ((payload >> 4) & 15) ^ (payload >> 8);
    return (payload << 4) | (crc ^ bad);
}

static void sample(unsigned frame, double interval, double offset, uint8_t mask) {
    unsigned gcr = 0, i, level = 0;
    uint8_t levels[21];
    levels[0] = 0;
    for (i = 0; i < 4; ++i)
        gcr = (gcr << 5) | codes[(frame >> (12-4*i)) & 15];
    for (i = 1; i <= 20; ++i) {
        level ^= (gcr >> (20-i)) & 1;
        levels[i] = level;
    }
    for (i = 0; i < 88; ++i) {
        unsigned bit = (unsigned)((i + offset) / interval);
        uint8_t noise = (uint8_t)(i * 43) & ~mask;
        wireSamples[i] = noise | ((bit >= 21 || levels[bit]) ? mask : 0);
    }
}

int main(void) {
    unsigned data, i, mask;
    uint8_t kiss[10] = {35, 0x04, 0xb0, 0x01, 0x2c, 0, 89, 0x02, 0xbc, 0};
    assert(beeEncode(0,0,0) == 0);
    assert(beeEncode(0,0,1) == 15);
    assert(beeEncode(48,0,0) == 0x606);
    assert(beeEncode(2047,1,1) == 0xfff0);
    for (data = 0; data < 4096; ++data) {
        assert(beeEncode(data >> 1, data & 1, 1) == packet(data,0));
        assert(beeEncode(data >> 1, data & 1, 0) == (packet(data,0)^15));
        for (i = 0; i < 9; ++i) {
            unsigned type = data >> 8;
            mask = 1 << (data & 7);
            sample(packet(data,0), 3.88 + 0.12*(i%3), 0.5*(i/3), mask);
            if (!data) { assert(beeDecode(mask) == DSHOT_BAD_PERIOD); continue; }
            assert(beeDecode(mask) == DSHOT_OK);
            assert(beeData.raw == data);
            if (!type || (type & 1)) {
                unsigned period = (data & 511) << (data >> 9);
                assert(beeData.type == DSHOT_RPM);
                assert(beeData.erpm == (data == 4095 ? 0 : (60000000u + period/2)/period));
            } else {
                assert(beeData.type == type);
                if (type == 2) assert(beeData.temperature == (data & 255));
                if (type == 4) assert(beeData.millivolts == (data & 255)*250);
                if (type == 6) assert(beeData.milliamps == (data & 255)*1000);
            }
        }
        sample(packet(data,1), 4, 0, 1);
        assert(beeDecode(1) == DSHOT_BAD_CRC);
    }
    memset(wireSamples, 0, 88);
    assert(beeDecode(1) == DSHOT_BAD_GCR);
    memcpy(wireSamples,kiss,sizeof(kiss));
    wireSamples[9] = 224;
    assert(beeKiss() == DSHOT_OK);
    assert(beeData.temperature == 35 && beeData.millivolts == 12000);
    assert(beeData.milliamps == 3000 && beeData.mah == 89 && beeData.erpm == 70000);
    wireSamples[2] ^= 32;
    assert(beeKiss() == DSHOT_BAD_CRC);
    puts("4096 payloads, GCR, CRC, eRPM, EDT and KISS OK");
    return 0;
}
