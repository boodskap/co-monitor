// Just enough of Arduino to run the sketch on a computer. Time passes only in delay().
#pragma once
#include <math.h>
#include <stddef.h>
#include <stdint.h>
#include <string.h>

enum { LOW, HIGH, INPUT, OUTPUT, INPUT_PULLUP, INPUT_PULLDOWN, D0 = 0, D6 = 6, D7 = 7, AR_VDD4, AR_INTERNAL_3_0 };
void pinMode(uint8_t pin, uint8_t mode);
inline void analogReference(int) {}
extern uint32_t fakeMs;
inline uint32_t millis() { return fakeMs; }
inline void delay(uint32_t ms) { fakeMs += ms; }
void digitalWrite(uint8_t pin, uint8_t level);
int digitalRead(uint8_t pin);
int analogRead(uint8_t pin);

#define taskENTER_CRITICAL() do {} while (0)
#define taskEXIT_CRITICAL() do {} while (0)
inline void vTaskSuspendAll() {}
inline void xTaskResumeAll() {}
enum { TASK_PRIO_NORMAL = 2 };
struct FakeScheduler { void startLoop(void (*)(), uint32_t, uint32_t, const char*) {} };
extern FakeScheduler Scheduler;

struct FakeConverter { uint32_t ENABLE; };
extern FakeConverter fakeConverter;
#define NRF_SAADC (&fakeConverter)
struct FakeWatchdog { uint32_t CONFIG, CRV, RREN, TASKS_START, RR[8]; };
extern FakeWatchdog fakeWatchdog;
#define NRF_WDT (&fakeWatchdog)
enum { WDT_CONFIG_SLEEP_Run = 1, WDT_CONFIG_SLEEP_Pos = 0, WDT_RREN_RR0_Msk = 1, WDT_RR_RR_Reload = 0x6E524635 };
