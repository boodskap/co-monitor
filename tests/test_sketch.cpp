// Runs the sketch itself against a pretend cell with its amplifier, button and radio link: tests/run.sh
#include <cstdio>
#include <cstdlib>
#include <vector>

#include "co_monitor.ino"

uint32_t fakeMs = 0;
FakeConverter fakeConverter = {0};
FakeWatchdog fakeWatchdog = {};
FakeScheduler Scheduler;
uint16_t fakeBatteryMv = 4100;
int32_t fakeLevel = 50;

// ---------- The amplifier circuit of the wiring diagram, worked out from its parts ----------

static bool pressed = false, pinLow = false, pinOutput = false, buzzing = false;
static struct Circuit {
  bool cell = true;
  double farads = 0.02, cellOhms = 50;  // guesses: the maker does not state them
  double nanoamps = 0;                  // from carbon monoxide
  double toGround = 0;                  // the resistor of the harmless check, 0: none
  double offset = 0;                    // error of the two amplifiers together, V
  double across = 0;                    // voltage of the cell's inner capacitor
  double out = 0.33;
  // Between the amplifier and D0: 10 k, and the radio board's 10 k to the supply if D0 was not cut
  bool cut = true, wired = true;
  double pullUp = 10000, pullDown = 13000;  // the chip's own pull-down is 11 k to 16 k by its sheet
  bool pulledDown = false;
  double d0 = 0.33;

  void step(double seconds) {
    const double supply = 3.3, feedback = 100000, series = 220 + cellOhms;
    const bool low = pressed || (pinOutput && pinLow);
    const double pin = low ? 0 : supply;
    // 1 M to the supply, 100 k to GND, and 10 k + 10 M to the button's pin
    const double g1 = 1 / 1e6, g2 = 1 / 1e5, g3 = 1 / 10.01e6;
    const double common = (supply * g1 + pin * g3) / (g1 + g2 + g3);
    const double wanted = common + (pin - common) * 1e4 / 10.01e6 + offset;
    const double gCell = cell ? 1 / series : 0, gGround = toGround > 0 ? 1 / toGround : 0;
    const double behind = common + across;  // the other side of the cell's inner resistance
    const double co = nanoamps * 1e-9;
    double node = wanted;
    out = node + feedback * ((node - behind) * gCell + node * gGround);
    const double limited = fmin(fmax(out, 0.01), supply - 0.01);
    if (limited != out) {  // the amplifier is at its end, so the cell's wire floats
      out = limited;
      node = (out / feedback + behind * gCell) / (1 / feedback + gCell + gGround);
    }
    // 100 nF on D0 settles within milliseconds, so it is steady at the end of a step
    const double gOut = wired ? 1e-4 : 0, gUp = cut ? 0 : 1 / pullUp, gDown = pulledDown ? 1 / pullDown : 0;
    if (gOut + gUp + gDown > 0) d0 = (out * gOut + supply * gUp) / (gOut + gUp + gDown);
    if (cell) across += ((node - behind) * gCell - co) / farads * seconds;
  }
} circuit;

void digitalWrite(uint8_t pin, uint8_t level) {
  if (pin == PIN_BUZZER) buzzing = level == BUZZER_ON;
  if (pin == PIN_BUTTON) pinLow = level == LOW;
}
void pinMode(uint8_t pin, uint8_t mode) {
  if (pin == PIN_BUTTON) pinOutput = mode == OUTPUT;
  if (pin == PIN_CELL) circuit.pulledDown = mode == INPUT_PULLDOWN;
}
int digitalRead(uint8_t) { return pressed || (pinOutput && pinLow) ? LOW : HIGH; }
int analogRead(uint8_t) { return static_cast<int>(circuit.d0 / 3.3 * 4096); }

static int failures = 0;
#define CHECK(x) do { if (!(x)) { std::printf("FAILED line %d: %s\n", __LINE__, #x); failures++; } } while (0)

struct Told { int alarm, fault, co; };
static std::vector<Told> heard;
static bool listening = true;
static uint32_t roundAt = 0;
static long sounded = 0, ticks = 0, starts = 0;

static void round() {
  sensorlink::Report r;
  measure(r, 25);
  CHECK(r.values.list[0].code == sensorlink::kCoAlarm);
  if (listening) heard.push_back({r.values.get(sensorlink::kCoAlarm, 9), r.values.get(sensorlink::kSensorFault, 9), r.values.get(sensorlink::kCo, -1)});
  reported(listening);
  roundAt = millis();
}
static void run(uint32_t ms) {
  const uint32_t start = millis();
  while (millis() - start < ms) {
    const bool before = buzzing;
    alarmTick();
    CHECK(!pinOutput || pinLow);  // never drives the button's pin HIGH
    ticks++;
    sounded += buzzing;
    starts += buzzing && !before;
    // As sensor_node.h does: asks every second, waits 5 s between reports, and reports every half hour
    if (ticks % 10 == 0 && ((reportNow() && millis() - roundAt >= 5000) || millis() - roundAt >= 1800000)) round();
    for (int i = 0; i < 20; i++) circuit.step(co::kTick / 20000.0);
    delay(co::kTick);
  }
}
static void forget() { heard.clear(); sounded = ticks = starts = 0; }
static void press(uint32_t ms) { pressed = true; run(ms); pressed = false; run(100); }
static void setPpm(double ppm, double nanoampsPerPpm = 15) { circuit.nanoamps = ppm * nanoampsPerPpm; }
static void restart() {
  watch = co::Watch();
  watch.begin(millis());
  news = told = measured = {};
  everTold = testAsked = tellTest = false;
  pulseLeft = soundTestUntil = nextTest = 0;
  pinOutput = circuit.pulledDown = false;
  nextWiringTest = wiringStep = 0;
  forget();
}
// Minutes until the alarm at a level, or -1 if it stays quiet for so long
static double minutesToAlarm(double ppm, double nanoampsPerPpm, int most) {
  setPpm(0);
  restart();
  run(10 * co::kMinute);
  setPpm(ppm, nanoampsPerPpm);
  for (int i = 0; i < most * 12; i++) {
    run(5000);
    if (watch.alarm()) return (i + 1) / 12.0;
  }
  return -1;
}

int main() {
  using co::kMinute;
  CHECK(fabsf(co::toPpm(0.1f, 100000, 15)) < 0.01f);
  CHECK(fabsf(co::toPpm(0.1f + 0.15f / 3.3f, 100000, 15) - 100) < 0.1f);

  // First time on: one beep, quiet while the cell settles, then 0 ppm and no fault
  setup();
  run(4 * kMinute);
  CHECK(starts == 1 && heard.size() == 1 && heard[0].co == -1 && heard[0].alarm == 0);
  run(5 * kMinute);
  CHECK(heard.back().co == 0 && heard.back().fault == 0);
  forget();
  run(24 * 60 * kMinute);  // a day of clean air, with its test pulses
  CHECK(starts == 0 && heard.size() >= 45 && heard.size() <= 50);
  for (const Told& t : heard) CHECK(t.co == 0 && t.fault == 0 && t.alarm == 0);

  // Low levels for a short time are told and make no noise
  setPpm(40); run(60 * kMinute);
  CHECK(starts == 0 && !watch.alarm() && heard.back().co >= 38 && heard.back().co <= 41);
  setPpm(0); run(60 * kMinute);

  // The time to the alarm for the weakest cell that the sheet allows. EN 50291 asks for: none within
  // 120 min at 30 ppm, 60 to 90 min at 50, 10 to 40 min at 100, and 3 min at most at 300.
  CHECK(minutesToAlarm(30, 15, 180) < 0);
  const double at55 = minutesToAlarm(55, 15, 100), at110 = minutesToAlarm(110, 15, 60), at300 = minutesToAlarm(300, 15, 10);
  std::printf("Weakest cell: 55 ppm %.1f min, 110 ppm %.1f min, 300 ppm %.1f min\n", at55, at110, at300);
  CHECK(at55 >= 60 && at55 <= 90);
  CHECK(at110 >= 10 && at110 <= 40);
  CHECK(at300 > 0 && at300 <= 3);
  // A usual cell shows too much, and warns earlier
  const double usual35 = minutesToAlarm(35, 23, 100), usual70 = minutesToAlarm(70, 23, 60), usual150 = minutesToAlarm(150, 23, 10);
  std::printf("Usual cell: 35 ppm %.1f min, 70 ppm %.1f min, 150 ppm %.1f min\n", usual35, usual70, usual150);
  CHECK(usual35 > 0 && usual70 > 0 && usual70 <= 12 && usual150 > 0 && usual150 <= 3);

  // The alarm: sounds, is told within seconds and every two minutes, also when nobody listens
  minutesToAlarm(150, 15, 20);
  forget(); run(10 * kMinute);
  CHECK(sounded > 0.35 * ticks && heard.size() >= 5 && heard.size() <= 7 && heard.back().alarm == 1 && heard.back().co >= 145 && heard.back().co <= 152);
  listening = false; forget(); run(kMinute);
  CHECK(sounded > 200 && heard.empty());
  listening = true;
  // Silenced for five minutes with a chirp every ten seconds, then sounds again
  press(300); forget(); run(4 * kMinute);
  CHECK(starts >= 23 && starts <= 25 && sounded == starts && heard.back().alarm == 1);
  run(kMinute + 5000); forget(); run(10000);
  CHECK(sounded > 35);
  // Silenced, but the level rises: sounds again, and can't be silenced from 200 ppm on
  press(300); setPpm(320); run(45000); forget(); run(10000);
  CHECK(sounded > 35);
  press(300); forget(); run(10000);
  CHECK(sounded > 35);
  // Pressing again and again does not blind it for more than three minutes
  setPpm(0);
  for (int i = 0; i < 24; i++) { press(300); run(9600); }
  CHECK(watch.ppm() < 20);
  run(4 * kMinute);
  CHECK(!watch.alarm() && heard.back().alarm == 0);
  forget(); run(30 * kMinute);
  CHECK(starts == 0);

  // On and off: the time adds up
  for (int i = 0; i < 6; i++) { setPpm(120); run(4 * kMinute); setPpm(0); run(kMinute); }
  CHECK(watch.alarm());
  run(5 * kMinute);
  CHECK(!watch.alarm());

  // The setting: 10 is stricter, and 400 can't loosen the two fast levels
  fakeLevel = 10; const double strict = minutesToAlarm(45, 15, 10); CHECK(strict > 0 && strict <= 2);
  fakeLevel = 400; const double lax = minutesToAlarm(220, 15, 10); CHECK(lax > 0 && lax <= 3);
  const double lax2 = minutesToAlarm(120, 15, 20); CHECK(lax2 > 0 && lax2 <= 15);
  fakeLevel = 0; const double nonsense = minutesToAlarm(55, 15, 100); CHECK(nonsense >= 60 && nonsense <= 70);
  fakeLevel = 50;

  // No cell: a fault within minutes, a chirp each minute, no level. Then it is plugged in.
  setPpm(0); circuit.cell = false; restart(); run(8 * kMinute);
  CHECK(watch.fault() == co::Fault::kNoCell && heard.back().fault == 1 && heard.back().co == -1);
  forget(); run(10 * kMinute);
  CHECK(starts == 10);
  circuit.cell = true; run(3 * kMinute);
  CHECK(watch.fault() == co::Fault::kNone && heard.back().fault == 0);
  run(30 * kMinute);  // the first level may still show a little of the cell's settling
  CHECK(heard.back().co == 0);
  // Pulled out while it runs: found within six hours, or a few minutes after the button is pressed
  circuit.cell = false; run(6 * 60 * kMinute + 5 * kMinute);
  CHECK(heard.back().fault == 1);
  circuit.cell = true; run(3 * kMinute);
  circuit.cell = false; press(300); run(4 * kMinute);
  CHECK(heard.back().fault == 1);
  circuit.cell = true; run(3 * kMinute);

  // The test finds cells of very different kinds, and nothing else
  for (const double farads : {0.001, 0.005, 0.05, 0.5}) for (const double ohms : {5.0, 100.0, 800.0}) {
    circuit.farads = farads; circuit.cellOhms = ohms; circuit.across = 0;
    restart(); run(12 * kMinute); forget(); run(30 * kMinute);
    if (watch.fault() != co::Fault::kNone || watch.alarm() || starts || watch.shownPpm()) std::printf("FAILED: cell of %g F, %g ohms: fault %d, %g ppm\n", farads, ohms, int(watch.fault()), watch.ppm()), failures++;
  }
  circuit.farads = 0.02; circuit.cellOhms = 50; circuit.across = 0;
  // The amplifiers' own errors, 3 mV each at most by their sheet
  for (const double offset : {-0.006, 0.006}) {
    circuit.offset = offset; circuit.across = offset; restart(); run(60 * kMinute);
    CHECK(!watch.alarm() && watch.fault() == co::Fault::kNone && watch.shownPpm() == 0);
  }
  circuit.offset = 0; circuit.across = 0;

  // A cell the wrong way round: gas pushes the output down, which is a fault
  restart(); run(6 * kMinute); setPpm(-60); run(4 * kMinute);
  CHECK(watch.fault() == co::Fault::kNegative && heard.back().fault == 1 && heard.back().co == -1);
  setPpm(0); run(3 * kMinute);

  // Battery low: two chirps a minute and never silence, and the alarm still works
  forget(); fakeBatteryMv = 3500; run(kMinute); forget(); run(10 * kMinute);
  CHECK(starts == 20);
  fakeBatteryMv = 3200; setPpm(300); run(3 * kMinute); forget(); run(kMinute);
  CHECK(sounded > 200);
  setPpm(0); fakeBatteryMv = 4100; run(6 * kMinute);

  // The button: a short press sounds the alarm for four seconds and sends a report
  run(kMinute); forget(); press(300); run(9000);
  CHECK(sounded >= 14 && sounded <= 18 && heard.size() == 1 && heard[0].alarm == 0);
  // Stuck, it does not blind the monitor
  run(3 * kMinute); setPpm(300); pressed = true; run(5 * kMinute);
  CHECK(watch.alarm());
  pressed = false; setPpm(0); run(8 * kMinute);
  CHECK(!watch.alarm());

  // The chip's clock starts again at 0 after 49.7 days
  restart(); run(6 * kMinute);
  fakeMs = 0xFFFFFFFFu - 20000; roundAt = fakeMs;
  setPpm(300); run(3 * kMinute);
  CHECK(watch.alarm());
  setPpm(0); run(5 * kMinute);
  CHECK(!watch.alarm());

  // D0 not cut before the boards were joined: a fault and a chirp within two minutes, never a level
  // and no false alarm. The same for a broken wire. All with every pull-down that the sheet allows.
  for (const double pull : {11000.0, 13000.0, 16000.0}) {
    circuit.pullDown = pull;
    for (const double up : {9500.0, 10500.0}) {
      circuit.pullUp = up; circuit.cut = false; setPpm(0); restart(); run(2 * kMinute);
      CHECK(watch.fault() == co::Fault::kWiring && heard.back().fault == 1);
      run(60 * kMinute);
      CHECK(starts >= 60 && starts <= 62 && sounded == starts);
      for (const Told& t : heard) CHECK(t.alarm == 0 && t.co == -1);
      // Some gas can't be told from none, so the fault has to stay. A lot of it still sounds the alarm.
      setPpm(150); run(20 * kMinute);
      CHECK(!watch.alarm() && heard.back().fault == 1 && heard.back().co == -1);
      setPpm(400); run(3 * kMinute);
      CHECK(watch.alarm() && heard.back().alarm == 1 && heard.back().fault == 1 && heard.back().co == -1);
      setPpm(0); run(5 * kMinute);
      CHECK(!watch.alarm() && watch.fault() == co::Fault::kWiring);
      // Started in gas, it is a fault too
      setPpm(300); restart(); run(2 * kMinute);
      CHECK(heard.back().fault == 1);
      circuit.cell = false; setPpm(0); restart(); run(10 * kMinute);
      CHECK(watch.fault() == co::Fault::kWiring && !watch.alarm());
      circuit.cell = true;
    }
    circuit.cut = true;
    circuit.wired = false; restart(); run(2 * kMinute);
    CHECK(heard.back().fault == 1 && heard.back().co == -1);
    circuit.wired = true;
    // With the cut, no level of gas looks like a fault, and the alarm is as fast as before
    for (const double ppm : {0.0, 30.0, 300.0, 3000.0}) {
      setPpm(ppm); restart(); run(4 * kMinute);
      CHECK(watch.fault() == co::Fault::kNone);
      run(4 * kMinute);
      CHECK(watch.alarm() == (ppm >= 200) && watch.fault() == co::Fault::kNone);
    }
    setPpm(0); run(8 * kMinute);
  }
  circuit.pullDown = 13000; circuit.pullUp = 10000;
  // The wire comes loose later: found within six hours, or two minutes after a press of the button
  for (const bool byPress : {false, true}) {
    restart(); run(10 * kMinute);
    circuit.wired = false;  // the capacitor on D0 keeps the last voltage
    if (byPress) press(300);
    run(byPress ? 2 * kMinute : 363 * kMinute);
    CHECK(watch.fault() == co::Fault::kWiring);
    circuit.wired = true; run(3 * kMinute);
    CHECK(watch.fault() == co::Fault::kNone);
  }
  // A resistance to the supply that appears while it runs, such as a bridge of solder, reads like a
  // lot of gas. The alarm sounds and goes on, because the program does not silence it by itself.
  circuit.cut = false; run(3 * kMinute);
  CHECK(watch.alarm());
  circuit.cut = true; run(8 * kMinute);
  CHECK(!watch.alarm() && watch.fault() == co::Fault::kNone);
  // Presses at any moment do not make it look miswired
  for (int i = 0; i < 300; i++) { press(100 + 100 * (i % 7)); run(1000 + 1700 * (i % 23)); CHECK(!watch.miswired()); }
  run(5 * kMinute);
  CHECK(watch.fault() == co::Fault::kNone && !watch.alarm());

  // The harmless check in the README: 1000 uF stands for the cell, and 100 k to GND for the gas
  circuit.farads = 0.001; circuit.cellOhms = 0; circuit.across = 0;
  restart(); run(10 * kMinute);
  CHECK(watch.fault() == co::Fault::kNone && watch.shownPpm() == 0);
  circuit.toGround = 100000; run(90000);
  std::printf("Check with 100 k: %d ppm\n", static_cast<int>(watch.shownPpm()));
  CHECK(watch.alarm() && watch.shownPpm() > 200 && watch.shownPpm() < 240);
  circuit.toGround = 0; run(5 * kMinute);
  CHECK(!watch.alarm());
  circuit.cell = false; press(300); run(4 * kMinute);
  CHECK(watch.fault() == co::Fault::kNoCell);

  std::printf(failures ? "%d checks failed\n" : "Sketch: all checks passed\n", failures);
  return failures ? EXIT_FAILURE : EXIT_SUCCESS;
}
