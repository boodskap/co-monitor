// Stands in for the shared sensor_node.h: a setting, a battery and no radio.
#pragma once
#include "Arduino.h"
#include "config.h"
#include "sensor_link.h"

void prepareSensor();
void measure(sensorlink::Report& report, float chipC);
bool reportNow();
void reported(bool delivered);

extern uint16_t fakeBatteryMv;
inline uint16_t readBatteryMv() { return fakeBatteryMv; }
extern int32_t fakeLevel;  // the alarm level that somebody has set
inline int32_t setting(uint8_t code) { return code == sensorlink::kHighCoPpm ? fakeLevel : 0; }
inline void beginNode() { prepareSensor(); }
inline void runNode() {}
