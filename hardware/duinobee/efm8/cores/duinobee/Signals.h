#pragma once
// One input and up to three PCA channels in total.
bool pwmBegin(uint8_t pin);
uint8_t pwmRead(void);
uint16_t pwmReadPermille(void);
uint16_t pwmReadHz(void);
void pwmEnd(void);
bool pwmWrite(uint8_t pin, uint8_t duty);
uint16_t pwmSetFrequency(uint16_t hz);
void analogWrite(uint8_t pin, int duty);
void pwmDetach(uint8_t pin);

bool tachoBegin(uint8_t pin, uint8_t pulsesPerRevolution);
bool tachoWrite(uint16_t rpm);
void tachoStop(void);
void tachoEnd(void);

#define DSHOT150 150
#define DSHOT300 300
#define DSHOT600 600
#define DSHOT_NORMAL 0
#define DSHOT_BIDIR 1
#define DSHOT_KISS 2
#define DSHOT_OK 0
#define DSHOT_NOT_READY 1
#define DSHOT_RANGE 2
#define DSHOT_TIMEOUT 3
#define DSHOT_BAD_GCR 4
#define DSHOT_BAD_CRC 5
#define DSHOT_BAD_PERIOD 6
#define DSHOT_RPM 1
#define DSHOT_TEMPERATURE 2
#define DSHOT_VOLTAGE 4
#define DSHOT_CURRENT 6
#define DSHOT_DEBUG1 8
#define DSHOT_DEBUG2 10
#define DSHOT_STRESS 12
#define DSHOT_STATUS 14
#define DSHOT_KISS_FRAME 16
#define DSHOT_EDT_ENABLE 13
#define DSHOT_EDT_DISABLE 14

bool dshotBegin(uint8_t pin, uint16_t speed, uint8_t mode);
bool dshotWrite(uint16_t value);
bool dshotCommand(uint8_t command);
bool dshotSend(uint16_t value, bool telemetryBit);
bool dshotStop(void);
void dshotEnd(void);
uint8_t dshotError(void);
uint8_t dshotTelemetryType(void);
uint16_t dshotRaw(void);
uint32_t dshotERPM(void);
uint32_t dshotRPM(uint8_t motorPoles);
uint32_t dshotRpmAge(void);
uint32_t dshotVoltageMv(void);
uint32_t dshotCurrentMa(void);
uint16_t dshotConsumptionMah(void);
uint8_t dshotTemperatureC(void);
uint8_t dshotStatus(void);
uint8_t dshotStress(void);
