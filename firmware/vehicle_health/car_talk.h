// What the reader asks the car's OBD adapter, and what it makes of the answers.
// Plain C++ that knows nothing about Bluetooth or the board, so that a computer can test it.
//
// READ ONLY. Every text that can go to the adapter stands in the table QUESTIONS below. The part
// that sends takes a place in this table and never a text, so nothing else can be sent. To the car
// go only questions of service 01, "show current data". Nothing here clears a fault code, tests a
// part or changes the car. Please keep it that way.
#pragma once
#include <stddef.h>
#include <stdint.h>
#include <string.h>

enum Question : uint8_t {
  kWhoAreYou, kNoEcho, kNoLineFeeds, kNoSpaces, kNoHeaders, kFindProtocol,  // to the adapter only
  kAdapterVoltage, kCloseProtocol,                                          // to the adapter only
  kWhatIsThere, kWhatIsThere2, kWarningLight, kCoolant, kEngineSpeed, kRoadSpeed, kFuelLevel,  // to the car
  kQuestionCount,
  kNothing = 255
};
static const char* const QUESTIONS[kQuestionCount] = {
    "ATI", "ATE0", "ATL0", "ATS0", "ATH0", "ATSP0", "ATRV", "ATPC",
    "0100", "0120", "0101", "0105", "010C", "010D", "012F"};

// How long to wait for an answer. The search for the car's protocol takes the longest.
inline uint32_t patienceMs(Question q) { return q == kWhatIsThere ? 15000 : 4000; }

// ---------- Reading answers ----------

inline int hexDigit(char c) {
  if (c >= '0' && c <= '9') return c - '0';
  if (c >= 'A' && c <= 'F') return c - 'A' + 10;
  if (c >= 'a' && c <= 'f') return c - 'a' + 10;
  return -1;
}

struct CarAnswer {
  uint8_t data[4];
};

// Finds the answers to a service 01 question in the adapter's text, one for each of the car's
// computers that answered. bytes is how many data bytes the answer has to have. Lines with anything
// else in them, such as "NO DATA" or "SEARCHING...", are passed over.
inline size_t readAnswers(const char* text, uint8_t pid, uint8_t bytes, CarAnswer* out, size_t most) {
  size_t found = 0;
  while (*text && found < most) {
    uint8_t line[12];
    size_t digits = 0;
    bool good = true;
    for (; *text && *text != '\r' && *text != '\n' && *text != '>'; text++) {
      if (*text == ' ') continue;
      const int d = hexDigit(*text);
      if (d < 0 || digits >= sizeof(line) * 2) {
        good = false;
        continue;
      }
      if (digits % 2 == 0) line[digits / 2] = static_cast<uint8_t>(d << 4);
      else line[digits / 2] |= static_cast<uint8_t>(d);
      digits++;
    }
    if (*text) text++;
    // Longer than expected is wrong too: it may be two answers run into one another
    if (!good || digits != static_cast<size_t>(2 + bytes) * 2 || line[0] != 0x41 || line[1] != pid) continue;
    for (uint8_t i = 0; i < bytes; i++) out[found].data[i] = line[2 + i];
    found++;
  }
  return found;
}

// "12.6V" as 12600. Returns 0 if it is no voltage that a 12 V car can have.
inline int32_t readMillivolts(const char* text) {
  while (*text && (*text < '0' || *text > '9')) text++;
  int32_t mv = 0;
  while (*text >= '0' && *text <= '9' && mv < 1000) mv = mv * 10 + (*text++ - '0');
  mv *= 1000;
  if (*text++ != '.') return 0;
  for (int32_t step = 100; *text >= '0' && *text <= '9'; text++, step /= 10) mv += (*text - '0') * step;
  while (*text == ' ') text++;
  if (*text != 'V' && *text != 'v') return 0;
  return mv >= 6000 && mv <= 16500 ? mv : 0;
}

// Whether the thing at the other end calls itself an OBD adapter
inline bool isObdAdapter(const char* text) { return strstr(text, "ELM") || strstr(text, "OBD") || strstr(text, "STN"); }

// ---------- The conversation ----------

// A value with the time it was measured
struct Measured {
  int32_t value = 0;
  uint32_t at = 0;
  bool known = false;
  void set(int32_t v, uint32_t now) { value = v, at = now, known = true; }
  void drop() { known = false; }
  bool fresh(uint32_t now, uint32_t ms) const { return known && now - at <= ms; }
};

enum News : uint8_t { kTripOver = 1, kAlarmNews = 2, kEngineLightNews = 4 };

class CarTalk {
 public:
  // Limits, from the settings
  int32_t lowMv = 11900, highC = 112;

  // ----- For the part that talks to the adapter -----

  // A fresh connection. The adapter may have forgotten everything. keyTurned: there is a reason to
  // think that somebody just got in. Otherwise only the battery's voltage is looked at.
  void connected(uint32_t now, bool keyTurned) {
    keyTurned_ = keyTurned;
    step_ = kWhoAreYou;
    pids_ = pids2_ = 0;
    connectedAt_ = lifeAt_ = now;
    tries_ = tries2_ = silent_ = 0;
    wrong_ = done_ = known_ = carAnswers_ = asked2_ = false;
    for (uint32_t& t : askedAt_) t = 0;
    speed_.drop();
  }

  // The next question, or kNothing to wait
  Question next(uint32_t now) {
    if (wrong_ || done_) return kNothing;
    if (step_ < kAdapterVoltage) return static_cast<Question>(step_);
    if (due(kAdapterVoltage, now, 30000)) return kAdapterVoltage;
    if (!carAnswers_) {
      // A silent car is left alone more and more. Once its key is off it is not asked at all
      if (quiet(now) || (!keyTurned_ && voltage.value < 13000)) return rest();
      if (awake(now) && due(kWhatIsThere, now, now - connectedAt_ < kKeyTurnedMs ? 20000 : 120000)) return kWhatIsThere;
      return kNothing;
    }
    if (quiet(now)) return rest();
    if ((pids_ & 1) && !asked2_ && due(kWhatIsThere2, now, 5000)) return kWhatIsThere2;
    if (has(0x0D) && due(kRoadSpeed, now, running_ ? 2000 : 10000)) return kRoadSpeed;
    if (has(0x0C) && due(kEngineSpeed, now, running_ ? 6000 : 5000)) return kEngineSpeed;
    if (has(0x05) && due(kCoolant, now, 15000)) return kCoolant;
    if (has(0x01) && due(kWarningLight, now, 30000)) return kWarningLight;
    if (has(0x2F) && due(kFuelLevel, now, 20000)) return kFuelLevel;
    return kNothing;
  }

  // The adapter's answer to q, or an empty text if none came in time
  void answered(Question q, const char* text, uint32_t now) {
    askedAt_[q] = now;
    CarAnswer a[8];
    size_t n = 0;
    if (q < kAdapterVoltage) {
      if (!*text) {  // the adapter says nothing
        if (++tries_ >= 4) done_ = true;
        return;
      }
      if (q == kWhoAreYou) {
        if (!isObdAdapter(text)) {
          if (++tries_ >= 3) wrong_ = true;
          return;
        }
        known_ = true;
      }
      tries_ = 0;
      step_ = static_cast<Question>(q + 1);
      return;
    }
    switch (q) {
      case kAdapterVoltage:
        noteVoltage(readMillivolts(text), now);
        if (!*text && ++tries_ >= 3) done_ = true;
        if (*text) tries_ = 0;
        return;
      case kCloseProtocol:
        done_ = true;
        return;
      case kWhatIsThere:
      case kWhatIsThere2:
        n = readAnswers(text, q == kWhatIsThere ? 0x00 : 0x20, 4, a, 8);
        for (size_t i = 0; i < n; i++) {
          const uint32_t bits = static_cast<uint32_t>(a[i].data[0]) << 24 | static_cast<uint32_t>(a[i].data[1]) << 16 |
                                static_cast<uint32_t>(a[i].data[2]) << 8 | a[i].data[3];
          (q == kWhatIsThere ? pids_ : pids2_) |= bits;
        }
        if (q == kWhatIsThere) {
          asked2_ = false;
          if (n) carAnswers_ = true;
        } else if (n || ++tries2_ >= 3) {
          asked2_ = true;
          tries2_ = 0;
        }
        break;
      case kWarningLight:
        n = readAnswers(text, 0x01, 4, a, 8);
        if (n) {
          int32_t codes = 0;
          bool light = false;
          for (size_t i = 0; i < n; i++) {
            codes += a[i].data[0] & 0x7F;
            light |= (a[i].data[0] & 0x80) != 0;
          }
          faultCodes_.set(codes, now);
          // The light is also on for a few seconds as a lamp test. Believe it the second time
          if (light && lightBefore_ && !(light_.known && light_.value)) news_ |= kEngineLightNews;
          if (light == lightBefore_ || !light) light_.set(light, now);
          lightBefore_ = light;
        }
        break;
      case kCoolant:
        n = readAnswers(text, 0x05, 1, a, 8);
        if (n) noteCoolant(a[0].data[0] - 40, now);
        break;
      case kEngineSpeed:
        n = readAnswers(text, 0x0C, 2, a, 8);
        if (n) noteEngine((a[0].data[0] * 256 + a[0].data[1]) / 4 >= 300, now);
        break;
      case kRoadSpeed:
        n = readAnswers(text, 0x0D, 1, a, 8);
        if (n) noteSpeed(a[0].data[0], now);
        break;
      case kFuelLevel:
        n = readAnswers(text, 0x2F, 1, a, 8);
        if (n) noteFuel(a[0].data[0] * 1000 / 255, now);
        break;
      default:
        break;
    }
    if (n) {
      silent_ = 0;
    } else if (carAnswers_ && ++silent_ >= 6) {
      // The key was turned off, or the car's computers sleep
      silent_ = 0;
      carAnswers_ = false;
      askedAt_[kWhatIsThere] = now;
      speed_.drop();
    }
    look(now);
  }

  // The thing at the other end is no OBD adapter
  bool wrong() const { return wrong_; }
  // It has said what it is
  bool known() const { return known_; }
  // Everything is said. Hang up, so that the adapter can sleep and the car's battery lasts
  bool done() const { return done_; }
  bool carAnswers() const { return carAnswers_; }

  // To be called now and then, also without any answer
  void look(uint32_t now) {
    if (running_ && now - runningAt_ > 60000) engineOff();
  }

  // The car's 5 V are gone: the key was turned
  void powerLost() { engineOff(); }

  // ----- For the reports -----

  Measured fuel, coolant, voltage;  // 1/10 %, °C, mV
  const Measured& faultCodes() const { return faultCodes_; }
  const Measured& engineLight() const { return light_; }
  bool hadTrip() const { return hadTrip_; }
  uint32_t tripMetres() const { return static_cast<uint32_t>(tripMm_ / 1000); }
  bool alarm() const { return hot_ || low_; }
  bool engineRuns() const { return running_; }
  uint8_t news() const { return news_; }
  void told(uint8_t which) { news_ &= static_cast<uint8_t>(~which); }

 private:
  static constexpr uint32_t kGiveUpMs = 900000;    // an engine that does not run for this long is off
  static constexpr uint32_t kKeyTurnedMs = 300000;
  static constexpr uint32_t kSameTripMs = 300000;  // a shorter stop of the engine belongs to the trip

  bool has(uint8_t pid) const {
    return pid <= 0x20 ? pids_ >> (0x20 - pid) & 1 : pids2_ >> (0x40 - pid) & 1;
  }
  // No sign of a running engine for a long time
  bool quiet(uint32_t now) const { return now - lifeAt_ >= kGiveUpMs; }
  // Right after connecting the key may just have been turned. Later only a charging battery says so.
  bool awake(uint32_t now) const { return (keyTurned_ && now - connectedAt_ < kKeyTurnedMs) || voltage.value >= 13000; }
  bool due(Question q, uint32_t now, uint32_t every) const { return askedAt_[q] == 0 || now - askedAt_[q] >= every; }
  // Nothing more to ask: end the talk with the car first, if there was one
  Question rest() {
    if (askedAt_[kWhatIsThere]) return kCloseProtocol;
    done_ = true;
    return kNothing;
  }

  void noteVoltage(int32_t mv, uint32_t now) {
    if (!mv) return;
    voltage.set(mv, now);
    // Twice in a row, half a minute apart, so that starting the engine does not count
    if (mv < lowMv) {
      if (++lowTimes_ >= 2 && !low_) low_ = true, news_ |= kAlarmNews;
      if (lowTimes_ > 2) lowTimes_ = 2;
    } else {
      lowTimes_ = 0;
      if (mv >= lowMv + 300) low_ = false;
    }
  }
  void noteCoolant(int32_t c, uint32_t now) {
    coolant.set(c, now);
    if (c > highC) {
      if (++hotTimes_ >= 2 && !hot_) hot_ = true, news_ |= kAlarmNews;
      if (hotTimes_ > 2) hotTimes_ = 2;
    } else {
      hotTimes_ = 0;
      if (c <= highC - 5) hot_ = false;
    }
  }
  void noteFuel(int32_t tenths, uint32_t now) {
    // Fuel sloshes, so it is evened out over a few minutes
    if (!fuel.fresh(now, 600000)) fuelMean_ = tenths * 16;
    else fuelMean_ += tenths - fuelMean_ / 16;
    fuel.set(fuelMean_ / 16, now);
  }
  void noteEngine(bool runs, uint32_t now) {
    if (!runs) {
      if (running_ && now - runningAt_ > 60000) engineOff();  // stop and start at a traffic light is no end
      return;
    }
    if (!hadTrip_ || (!running_ && now - runningAt_ >= kSameTripMs)) {
      tripMm_ = 0;
      hadTrip_ = true;
    }
    if (!running_) news_ &= static_cast<uint8_t>(~kTripOver);
    running_ = true;
    runningAt_ = lifeAt_ = now;
  }
  void engineOff() {
    if (!running_) return;
    running_ = false;
    hot_ = false;
    hotTimes_ = 0;
    speed_.drop();
    news_ |= kTripOver;
  }
  void noteSpeed(int32_t kmh, uint32_t now) {
    // Half the sum of two speeds times the time between them. A gap is left out and not guessed.
    // Speeds of 1 km/h over 1 ms make 0.2778 mm.
    if (hadTrip_ && speed_.fresh(now, 10000)) {
      tripMm_ += static_cast<uint64_t>(speed_.value + kmh) * (now - speed_.at) * 5 / 36;
    }
    speed_.set(kmh, now);
  }

  uint8_t step_ = kWhoAreYou, tries_ = 0, tries2_ = 0, silent_ = 0, news_ = 0, lowTimes_ = 0, hotTimes_ = 0;
  bool keyTurned_ = true, wrong_ = false, done_ = false, carAnswers_ = false, known_ = false, asked2_ = false;
  bool running_ = false, hadTrip_ = false, hot_ = false, low_ = false, lightBefore_ = false;
  uint32_t pids_ = 0, pids2_ = 0, connectedAt_ = 0, lifeAt_ = 0, runningAt_ = 0;
  uint32_t askedAt_[kQuestionCount] = {};
  int32_t fuelMean_ = 0;
  uint64_t tripMm_ = 0;
  Measured speed_, faultCodes_, light_;
};
