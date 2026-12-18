#ifndef DUINOBEE_ARDUINO_H
#define DUINOBEE_ARDUINO_H
#include <stdint.h>
#include <stdbool.h>
#include <stddef.h>
#include <pins_arduino.h>

typedef uint8_t byte;
typedef bool boolean;
typedef uint16_t word;
#define HIGH 1
#define LOW 0
#define INPUT 0
#define OUTPUT 1
#define INPUT_PULLUP 2
#define OUTPUT_OPEN_DRAIN 3
#define LOW_BYTE(x) ((uint8_t)(x))
#define lowByte(x) LOW_BYTE(x)
#define highByte(x) ((uint8_t)((x) >> 8))
#define bit(n) (1UL << (n))
#define bitRead(x,n) (((x) >> (n)) & 1U)
#define bitSet(x,n) ((x) |= bit(n))
#define bitClear(x,n) ((x) &= ~bit(n))
#define bitWrite(x,n,v) ((v) ? bitSet(x,n) : bitClear(x,n))
#define constrain(x,a,b) ((x)<(a)?(a):((x)>(b)?(b):(x)))
#define min(x,y) ((x)<(y)?(x):(y))
#define max(x,y) ((x)>(y)?(x):(y))
#define F(s) (s)
#define P0_0 0
#define A0 0
#define P0_1 1
#define A1 1
#define P0_2 2
#define A2 2
#define P0_3 3
#define A3 3
#define P0_4 4
#define A4 4
#define P0_5 5
#define A5 5
#define P0_6 6
#define A6 6
#define P0_7 7
#define A7 7
#define P1_0 8
#define A8 8
#define P1_1 9
#define A9 9
#define P1_2 10
#define A10 10
#define P1_3 11
#define A11 11
#define P1_4 12
#define A12 12
#define P1_5 13
#define A13 13
#define P1_6 14
#define A14 14
#define LED_BUILTIN P1_4
#define PIN_SERIAL_TX P0_4
#define PIN_SERIAL_RX P0_5

void setup(void);
void loop(void);
void pinMode(uint8_t pin, uint8_t mode);
void digitalWrite(uint8_t pin, uint8_t value);
int digitalRead(uint8_t pin);
int analogRead(uint8_t pin);
void interrupts(void);
void noInterrupts(void);
unsigned long millis(void);
unsigned long micros(void);
void delay(unsigned long ms);
void delayMicroseconds(unsigned int us);

typedef struct {
    bool (*begin)(unsigned long baud) __reentrant;
    void (*end)(void);
    int (*available)(void);
    int (*read)(void);
    uint8_t (*write)(uint8_t dataByte) __reentrant;
    void (*print)(const char *str) __reentrant;
    void (*println)(const char *str) __reentrant;
    void (*printNumber)(long value) __reentrant;
} BeeSerial;
extern const __code BeeSerial Serial;
#include "Signals.h"
#endif
