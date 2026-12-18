#include "Arduino.h"
#include "bb21.h"
#include "signals_internal.h"

static bool begin(unsigned long baud) __reentrant {
    uint8_t source, reload;
    if (beeOwner[PIN_SERIAL_TX] || beeOwner[PIN_SERIAL_RX]) return false;
    // Timer 1 mode 2. Baud = SYSCLK / (prescaler * 2 * counts).
    switch (baud) {
        case 1200: source = 2; reload = (uint8_t)(256U-213U); break;
        case 2400: source = 2; reload = (uint8_t)(256U-106U); break;
        case 4800: source = 0; reload = (uint8_t)(256U-213U); break;
        case 9600: source = 0; reload = (uint8_t)(256U-106U); break;
        case 19200: source = 1; reload = (uint8_t)(256U-160U); break;
        case 38400: source = 1; reload = (uint8_t)(256U-80U); break;
        case 57600: source = 8; reload = (uint8_t)(256U-213U); break;
        case 115200: source = 8; reload = (uint8_t)(256U-106U); break;
        case 230400: source = 8; reload = (uint8_t)(256U-53U); break;
        default: return false;
    }
    TR1 = 0;
    digitalWrite(PIN_SERIAL_TX, HIGH);
    pinMode(PIN_SERIAL_TX, OUTPUT);
    pinMode(PIN_SERIAL_RX, INPUT);
    XBR0 |= 1;
    P0SKIP &= ~0x30;
    TMOD = (TMOD & 0x0f) | 0x20;
    CKCON0 = (CKCON0 & 0xf4) | source;
    TH1 = reload;
    TL1 = reload;
    SCON0 = 0x50;
    TR1 = 1;
    return true;
}

static void end(void) {
    if (!(XBR0 & 1)) return;
    delay(10);
    if (XBR1 & 3) P0SKIP |= 0x30;
    XBR0 &= ~1;
    TR1 = 0;
    SCON0 = 0x40;
    pinMode(PIN_SERIAL_TX, INPUT);
}

static int available(void) { return RI0 ? 1 : 0; }
static int readByte(void) {
    uint8_t b;
    if (!RI0) return -1;
    b = SBUF0;
    RI0 = 0;
    return b;
}
static uint8_t writeByte(uint8_t b) __reentrant {
    if (!(XBR0 & 1)) return 0;
    TI0 = 0;
    SBUF0 = b;
    while (!TI0) {}
    return 1;
}
static void printStr(const char *s) __reentrant {
    while (*s) writeByte(*s++);
}
static void printlnStr(const char *s) __reentrant {
    printStr(s);
    printStr("\r\n");
}
static void printNumber(long value) __reentrant {
    char buf[10];
    uint8_t n = 0;
    unsigned long u = value;
    if (value < 0) {
        writeByte('-');
        u = 0UL - u;
    }
    do {
        buf[n++] = '0' + u % 10;
        u /= 10;
    } while (u);
    while (n) writeByte(buf[--n]);
}
const __code BeeSerial Serial = {
    begin, end, available, readByte, writeByte, printStr, printlnStr, printNumber
};
