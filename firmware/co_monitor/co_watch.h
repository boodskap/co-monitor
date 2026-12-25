// Turns the voltage of the carbon monoxide cell's amplifier into a level, an alarm and faults, and
// decides when to beep. Plain C++ without Arduino, so that it can be tested on a computer. Times are
// in milliseconds.
//
// The level is a cautious estimate and not a measurement: see CELL_NA_PER_PPM in config.h.
//
// Carbon monoxide harms by its level and by time, so the alarm waits longer at a lower level. The
// times follow the pattern of the European standard EN 50291, but nobody has tested them against it.
#pragma once
#include <math.h>
#include <stdint.h>

namespace co {

constexpr uint32_t kSecond = 1000, kMinute = 60000;
constexpr uint32_t kSettle = 5 * kMinute;      // the cell needs a while after power-up
constexpr uint32_t kClearAfter = 3 * kMinute;  // low for this long before the alarm ends
constexpr uint32_t kFaultAfter = 2 * kMinute;
constexpr uint32_t kHush = 5 * kMinute;        // how long the button silences an alarm
constexpr uint32_t kIgnore = 30 * kSecond;     // after a test pulse or a press, which disturb the cell
constexpr uint32_t kMostIgnore = 3 * kMinute;  // but never longer than this without a fresh look

// All voltages are shares of the 3.3 V supply, which is also the converter's reference.
constexpr float kSupplyMv = 3300;
constexpr float kZero = 0.1f;          // the amplifier's output without carbon monoxide, set by resistors
constexpr float kFull = 0.97f;         // end of the range: a great deal of gas, or a short
constexpr float kNegativePpm = -20;    // no gas gives this: a cell the wrong way round, or a bad joint
constexpr float kShownFrom = 10;       // less than this is within the error of the circuit, and shown as 0
constexpr float kMostPpm = 1000;       // what the cell is made for
constexpr float kPulseDrop = 0.05f;    // a cell that is there pulls the output down at least this far
constexpr float kLoudPpm = 200;        // from here on the button can't silence it

inline float toPpm(float share, float feedbackOhms, float nanoampsPerPpm) {
  const float nanoamps = (share - kZero) * kSupplyMv * 1e6f / feedbackOhms;
  return nanoamps / nanoampsPerPpm;
}

// While the test pulse is on, the cell pulls the output down. Without a cell it hardly moves.
inline bool cellAnswered(float before, float during) { return before - during >= kPulseDrop || during < 0.02f; }

enum class Fault : uint8_t { kNone, kNoCell, kNegative };

// True once a condition has lasted long enough.
class Lasting {
 public:
  bool operator()(bool condition, uint32_t now, uint32_t longEnough) {
    if (!condition) return running_ = false;
    if (!running_) since_ = now;
    running_ = true;
    return now - since_ >= longEnough;
  }
 private:
  bool running_ = false;
  uint32_t since_ = 0;
};

// Adds up the time above a level. Time below it counts back, so a short pause does not start it anew.
class Exposure {
 public:
  bool operator()(bool above, uint32_t elapsed, uint32_t longEnough) {
    if (above) sum_ = sum_ + elapsed > longEnough ? longEnough : sum_ + elapsed;
    else sum_ = sum_ > elapsed ? sum_ - elapsed : 0;
    return sum_ >= longEnough;
  }
  void forget() { sum_ = 0; }
 private:
  uint32_t sum_ = 0;
};

class Watch {
 public:
  void begin(uint32_t now) { startedAt_ = lookedAt_ = freshAt_ = now; }

  // The cell has been disturbed, so go on with the last level for a moment.
  void disturbed(uint32_t now) {
    disturbedAt_ = now;
    disturbed_ = true;
  }

  // One look at the amplifier, every few seconds. level: the setting high_co_ppm.
  void look(float share, float feedbackOhms, float nanoampsPerPpm, float level, uint32_t now) {
    uint32_t elapsed = now - lookedAt_;
    if (elapsed > kMinute) elapsed = kMinute;
    lookedAt_ = now;
    if (!settled_) {
      settled_ = now - startedAt_ >= kSettle;
      if (!settled_) return;
    }
    if (disturbed_ && now - disturbedAt_ >= kIgnore) disturbed_ = false;
    if (!disturbed_ || now - freshAt_ >= kMostIgnore) {
      freshAt_ = now;
      ppm_ = share >= kFull ? kMostPpm : toPpm(share, feedbackOhms, nanoampsPerPpm);
      if (ppm_ > kMostPpm) ppm_ = kMostPpm;
    }

    // The setting moves the slow level. The two fast ones can be made stricter, but not laxer.
    const bool slow = slow_(ppm_ >= level, elapsed, 60 * kMinute);
    const bool medium = medium_(ppm_ >= fminf(2 * level, 100), elapsed, 10 * kMinute);
    const bool fast = fast_(ppm_ >= fminf(4 * level, 200), elapsed, kMinute);
    if (!alarm_) {
      alarm_ = slow || medium || fast;
    } else if (low_(ppm_ < 0.7f * fminf(level, 100), now, kClearAfter)) {
      alarm_ = hushed_ = false;
      slow_.forget();
      medium_.forget();
      fast_.forget();
      low_(false, now, 0);
    }
    if (hushed_ && (now - hushedAt_ >= kHush || ppm_ >= kLoudPpm || ppm_ >= 2 * hushedPpm_)) hushed_ = false;
    negativeFault_ = negative_(ppm_ <= kNegativePpm, now, kFaultAfter);
  }

  // What a test pulse has shown. One miss may be chance, so it takes two in a row.
  void tested(bool answered) { misses_ = answered ? 0 : misses_ < 2 ? misses_ + 1 : 2; }

  bool settled() const { return settled_; }
  bool alarm() const { return alarm_; }
  bool hushed() const { return hushed_; }
  float ppm() const { return ppm_; }
  Fault fault() const { return misses_ >= 2 ? Fault::kNoCell : negativeFault_ ? Fault::kNegative : Fault::kNone; }
  bool missedOne() const { return misses_ > 0; }
  // The level to report. Only if hasPpm().
  bool hasPpm() const { return settled_ && fault() == Fault::kNone; }
  int32_t shownPpm() const { return ppm_ < kShownFrom ? 0 : lroundf(ppm_); }

  void hush(uint32_t now) {
    if (!alarm_ || ppm_ >= kLoudPpm) return;
    hushed_ = true;
    hushedAt_ = now;
    hushedPpm_ = ppm_;
  }

 private:
  uint32_t startedAt_ = 0, lookedAt_ = 0, freshAt_ = 0, disturbedAt_ = 0, hushedAt_ = 0;
  float ppm_ = 0, hushedPpm_ = 0;
  bool settled_ = false, disturbed_ = false, alarm_ = false, hushed_ = false, negativeFault_ = false;
  uint8_t misses_ = 0;
  Exposure slow_, medium_, fast_;
  Lasting low_, negative_;
};

// ---------- Sounds ----------
// Asked every tenth of a second for whether the buzzer should be on.

constexpr uint32_t kTick = 100;

struct Condition {
  bool alarm, hushed, test;
  Fault fault;
  bool batteryLow;
};

inline bool soundNow(const Condition& c, uint32_t tick) {
  if (c.test || (c.alarm && !c.hushed)) {  // four beeps and a pause, unlike a doorbell or the gas monitor
    const uint32_t beat = tick % 20;
    return beat < 12 && beat % 3 < 2;
  }
  if (c.alarm) return tick % 100 == 0;  // silenced, but the level is still high
  const uint32_t inMinute = tick % 600;
  if (c.batteryLow && (inMinute == 0 || inMinute == 3)) return true;
  return c.fault != Fault::kNone && inMinute == 300;
}

}  // namespace co
