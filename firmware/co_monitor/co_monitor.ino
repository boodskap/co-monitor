// Carbon monoxide monitor: Seeed XIAO nRF52840 + Wio-SX1262 + an electrochemical cell with its
// amplifier, a buzzer and a button.
//
// UNCERTIFIED PROOF OF CONCEPT. It must not replace a certified carbon monoxide alarm.
//
// The cell, the buzzer and the button have a task of their own. So the alarm sounds without the
// receiver, and also while the radio is busy or somebody changes settings over USB. Radio, LoRaWAN
// and settings are in sensor_node.h, which every sensor product shares.
#include "converter.h"
#include "co_watch.h"
#include "sensor_node.h"

// Output of the cell's amplifier. The XIAO's D0 pin must be cut before the radio board is joined to
// it, because that board has a resistor and a button on D0. See the README.
constexpr uint8_t PIN_CELL = D0;
constexpr uint8_t PIN_BUZZER = D6;  // signal pin of the buzzer board
// The button connects it to GND. The program can do the same for the test pulse, because the pin
// also leads to the amplifier. Never drive it HIGH: a press would then be a short circuit.
constexpr uint8_t PIN_BUTTON = D7;

constexpr uint32_t LOOK_TICKS = 50;          // look at the cell every 5 s
constexpr uint32_t PULSE_TICKS = 5;          // half a second
constexpr uint32_t TEST_TICKS = 6 * 36000;   // test the cell every six hours
constexpr uint32_t RETEST_TICKS = 600;       // and every minute after it has not answered
constexpr uint32_t FIRST_WIRING_TICKS = 100;  // test the connection to D0 after 10 s, before the cell has settled

// What the alarm task has found, for the reports
struct News {
  bool settled, hasPpm, alarm;
  co::Fault fault;
  int32_t ppm;
};
News news = {};
volatile bool testAsked = false;   // by the button
volatile uint8_t shortBeeps = 0;   // to play when nothing else sounds

News latest() {
  taskENTER_CRITICAL();
  const News copy = news;
  taskEXIT_CRITICAL();
  return copy;
}

// ---------- The alarm's own task ----------

co::Watch watch;

// The amplifier's output as a share of the supply. The zero is a share of it too, so the supply
// voltage does not matter.
float readCell(int samples = 16) {
  return withConverter([samples] {
    analogReference(AR_VDD4);
    uint32_t sum = 0;
    for (int i = 0; i < samples; i++) sum += analogRead(PIN_CELL);
    analogReference(AR_INTERNAL_3_0);  // as sensor_node.h expects it
    return sum / 4096.0f / samples;
  });
}

void lookAtCell(uint32_t now) {
  int32_t level = setting(sensorlink::kHighCoPpm);
  if (!sensorlink::settingInRange(sensorlink::kHighCoPpm, level)) level = 50;
  watch.look(readCell(), FEEDBACK_OHMS, CELL_NA_PER_PPM, level, now);
  const News found = {watch.settled(), watch.hasPpm(), watch.alarm(), watch.fault(), watch.shownPpm()};
  taskENTER_CRITICAL();
  news = found;
  taskEXIT_CRITICAL();
}

uint32_t pulseLeft = 0;   // ticks
uint32_t nextTest = 0;    // tick
uint8_t wiringStep = 0;   // of the test of the connection to D0. 0: none is running
uint32_t nextWiringTest = FIRST_WIRING_TICKS;
uint32_t soundTestUntil = 0;

// A pulse of 3 mV on the cell. A cell that is there answers with a current.
void testCell(uint32_t tick, uint32_t now) {
  static float before = 0;
  if (pulseLeft > 0) {
    if (--pulseLeft > 0) return;
    const bool answered = co::cellAnswered(before, readCell());
    pinMode(PIN_BUTTON, INPUT_PULLUP);
    watch.disturbed(now);
    watch.tested(answered);
    nextTest = tick + (answered ? TEST_TICKS : RETEST_TICKS);
    return;
  }
  if (wiringStep > 0 || !watch.settled() || static_cast<int32_t>(tick - nextTest) < 0) return;
  // Not during an alarm, and not while somebody presses the button
  if (watch.alarm() || digitalRead(PIN_BUTTON) == LOW) {
    nextTest = tick + RETEST_TICKS;
    return;
  }
  before = readCell();
  digitalWrite(PIN_BUTTON, LOW);
  pinMode(PIN_BUTTON, OUTPUT);
  pulseLeft = PULSE_TICKS;
  watch.disturbed(now);
}

// Was the XIAO's D0 pin cut, and does the amplifier reach D0? See wiringFits(). Reads the pin before,
// during and after the pull-down, a tick apart, away from the ticks on which lookAtCell() reads it.
void testWiring(uint32_t tick) {
  static float before = 0, pulled = 0;
  static bool fittedLast = false, disturbed = false;
  const bool pressed = digitalRead(PIN_BUTTON) == LOW;  // moves the voltage
  if (wiringStep == 0) {
    if (tick % LOOK_TICKS != 10 || static_cast<int32_t>(tick - nextWiringTest) < 0) return;
    // A running alarm goes on, whatever this test would say
    if (pulseLeft > 0 || pressed || watch.alarm()) return;
    before = readCell();
    disturbed = false;
    pinMode(PIN_CELL, INPUT_PULLDOWN);
    wiringStep = 1;
    return;
  }
  disturbed = disturbed || pressed;
  if (wiringStep == 1) {
    // One sample, taken at once: right even if the converter should switch the pull-down off,
    // because the capacitor on D0 holds the voltage for a moment.
    pulled = readCell(1);
    pinMode(PIN_CELL, INPUT);
    wiringStep = 2;
    return;
  }
  wiringStep = 0;
  nextWiringTest = tick + RETEST_TICKS;
  if (disturbed) return;
  // The mean of before and after, because the voltage may be drifting while the cell settles
  const bool fits = co::wiringFits((before + readCell()) / 2, pulled);
  watch.wiringTested(fits);
  if (fits && fittedLast && watch.settled()) nextWiringTest = tick + TEST_TICKS;
  fittedLast = fits;
}

void lookAtButton(uint32_t tick, uint32_t now) {
  static uint32_t held = 0;  // ticks
  if (pulseLeft > 0) return;  // the program holds the pin itself
  if (digitalRead(PIN_BUTTON) == LOW) {
    if (++held == 1) watch.disturbed(now);
    return;
  }
  if (held > 0) watch.disturbed(now);
  if (held > 0 && held < 20) {
    if (watch.alarm()) {
      watch.hush(now);
    } else {
      soundTestUntil = tick + 41;
      testAsked = true;         // also sends a report, which tests the radio
      nextTest = tick + 600;    // and tests the cell and its connection, once it is calm again
      nextWiringTest = tick + 300;
    }
  }
  held = 0;
}

bool shortBeep() {
  static uint8_t gap = 0;
  if (gap > 0) return --gap, false;
  if (shortBeeps == 0) return false;
  shortBeeps = shortBeeps - 1;
  gap = 3;
  return true;
}

// Runs every tenth of a second.
void alarmTick() {
  static uint32_t tick = 0;
  static bool batteryLow = false;
  const uint32_t now = millis();
  testCell(tick, now);
  testWiring(tick);
  lookAtButton(tick, now);
  if (tick % LOOK_TICKS == 0) lookAtCell(now);
  if (tick % 600 == 7) batteryLow = withConverter(readBatteryMv) < BATTERY_SAVE_MV;
  const co::Condition condition = {watch.alarm(), watch.hushed(), static_cast<int32_t>(soundTestUntil - tick) > 0, watch.fault(), batteryLow};
  const bool sound = co::soundNow(condition, tick) || (!watch.alarm() && shortBeep());
  digitalWrite(PIN_BUZZER, sound ? BUZZER_ON : !BUZZER_ON);
  tick++;
}

// If this task ever stops, the chip starts again after two minutes. Uploading a new program has to
// fit into that time too, because the watchdog goes on through a restart by software.
void startWatchdog() {
  NRF_WDT->CONFIG = WDT_CONFIG_SLEEP_Run << WDT_CONFIG_SLEEP_Pos;
  NRF_WDT->CRV = 120 * 32768 - 1;
  NRF_WDT->RREN = WDT_RREN_RR0_Msk;
  NRF_WDT->TASKS_START = 1;
}

void alarmTask() {
  alarmTick();
  NRF_WDT->RR[0] = WDT_RR_RR_Reload;
  delay(co::kTick);
}

// ---------- What sensor_node.h asks for ----------

News measured = {}, told = {};
bool everTold = false, tellTest = false;
uint32_t toldAt = 0;

void prepareSensor() {
  digitalWrite(PIN_BUZZER, !BUZZER_ON);
  pinMode(PIN_BUZZER, OUTPUT);
  pinMode(PIN_BUTTON, INPUT_PULLUP);
  shortBeeps = 1;  // the buzzer works
}

// Asked every second while the sensor sleeps.
bool reportNow() {
  if (testAsked) {
    testAsked = false;
    tellTest = true;
  }
  const News now = latest();
  if (tellTest || !everTold) return true;
  if (now.alarm != told.alarm || now.settled != told.settled) return true;
  if ((now.fault == co::Fault::kNone) != (told.fault == co::Fault::kNone)) return true;
  return now.alarm && millis() - toldAt >= ALARM_REPEAT_MS;
}

void measure(sensorlink::Report& report, float) {
  measured = latest();
  // The alarm comes first, because a slow LoRaWAN link may leave out the last ones.
  report.values.add(sensorlink::kCoAlarm, measured.alarm);
  report.values.add(sensorlink::kSensorFault, measured.fault != co::Fault::kNone);
  if (measured.hasPpm) report.values.add(sensorlink::kCo, measured.ppm);
}

void reported(bool delivered) {
  tellTest = false;
  if (!delivered) return;
  told = measured;
  toldAt = millis();
  everTold = true;
}

void setup() {
  beginNode();
  watch.begin(millis());
  startWatchdog();
  Scheduler.startLoop(alarmTask, 1024, TASK_PRIO_NORMAL, "alarm");
}

void loop() { runNode(); }
