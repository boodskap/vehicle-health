// Tests car_talk.h on a computer, with a pretend car: tests/run.sh
#include "../firmware/vehicle_health/car_talk.h"

#include <cstdio>
#include <cstdlib>
#include <map>
#include <string>

static int failures = 0;
#define CHECK(x) do { if (!(x)) { std::printf("FAILED line %d: %s\n", __LINE__, #x); failures++; } } while (0)

struct Car {
  CarTalk talk;
  uint32_t now = 1000;
  bool key = true, engine = false;
  int speed = 0, coolant = 80, fuel = 128;
  std::string volts = "14.2V", lamp = "4101000765E5\r";
  std::string pids = "4100BE3FA813\r", pids2 = "412080018001\r";  // no fuel level: a second set below has it
  std::map<Question, int> asked;

  std::string reply(Question q) {
    char t[40];
    switch (q) {
      case kWhoAreYou: return "ELM327 v1.5\r\r";
      case kAdapterVoltage: return volts + "\r\r";
      default: break;
    }
    if (q < kAdapterVoltage || q == kCloseProtocol) return "OK\r\r";
    if (!key) return q == kWhatIsThere ? "SEARCHING...\rUNABLE TO CONNECT\r\r" : "NO DATA\r\r";
    switch (q) {
      case kWhatIsThere: return "SEARCHING...\r" + pids;
      case kWhatIsThere2: return pids2;
      case kWarningLight: return lamp;
      case kCoolant: std::snprintf(t, sizeof t, "4105%02X\r", coolant + 40); return t;
      case kEngineSpeed: std::snprintf(t, sizeof t, "410C%04X\r", engine ? 900 * 4 : 0); return t;
      case kRoadSpeed: std::snprintf(t, sizeof t, "410D%02X\r", speed); return t;
      case kFuelLevel: std::snprintf(t, sizeof t, "412F%02X\r", fuel); return t;
      default: return "?\r";
    }
  }
  // Lets time pass, with the adapter's usual delay for every question
  void run(uint32_t ms) {
    const uint32_t end = now + ms;
    while (now < end) {
      const Question q = talk.next(now);
      if (q == kNothing) { now += 100; talk.look(now); continue; }
      asked[q]++;
      now += 120;
      talk.answered(q, reply(q).c_str(), now);
    }
  }
};

int main() {
  // Read only: only these can ever be sent
  for (int i = 0; i < kQuestionCount; i++) {
    const std::string q = QUESTIONS[i];
    if (i >= kWhatIsThere) CHECK(q.size() == 4 && q.substr(0, 2) == "01");
    else CHECK(q == "ATI" || q == "ATE0" || q == "ATL0" || q == "ATS0" || q == "ATH0" || q == "ATSP0" || q == "ATRV" || q == "ATPC");
  }

  CarAnswer a[8];
  CHECK(readAnswers("41057B\r\r", 0x05, 1, a, 8) == 1 && a[0].data[0] == 0x7B);
  CHECK(readAnswers("41 05 7B \r\r", 0x05, 1, a, 8) == 1);
  CHECK(readAnswers("0105\r41057B\r", 0x05, 1, a, 8) == 1);  // echo still on
  CHECK(readAnswers("410582000000\r410101000000\r", 0x01, 4, a, 8) == 1);
  CHECK(readAnswers("410182076500\r410101000000\r", 0x01, 4, a, 8) == 2);
  const char* bad[] = {"", "NO DATA\r", "7F0112\r", "4105\r", "41057B7B\r", "41057\r", "410C7B\r", "BUFFER FULL", "CAN ERROR\r", "STOPPED\r",
                       "41057BFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFF\r", "<41057B\r"};
  for (const char* t : bad) CHECK(readAnswers(t, 0x05, 1, a, 8) == 0);

  CHECK(readMillivolts("12.6V\r") == 12600);
  CHECK(readMillivolts("9.8V") == 9800);
  CHECK(readMillivolts("13.25 V") == 13250);
  for (const char* t : {"", "?", "0.0V", "28.1V", "12V", "OK", "ELM327 v1.5"}) CHECK(readMillivolts(t) == 0);

  {  // A normal trip: 10 minutes at 60 km/h are 10 km
    Car c;
    c.pids2 = "4120" "80020001" "\r";
    c.talk.connected(c.now, true);
    c.engine = true;
    c.run(30000);
    CHECK(c.talk.carAnswers() && c.talk.engineRuns() && c.talk.hadTrip());
    CHECK(c.talk.tripMetres() == 0);
    c.speed = 60;
    c.run(600000);
    c.speed = 0;
    c.run(20000);
    CHECK(std::abs(static_cast<int>(c.talk.tripMetres()) - 10000) < 60);
    CHECK(c.talk.fuel.known && std::abs(c.talk.fuel.value - 501) <= 2);
    CHECK(c.talk.coolant.value == 80 && c.talk.voltage.value == 14200);
    CHECK(c.talk.faultCodes().known && c.talk.faultCodes().value == 0 && c.talk.engineLight().value == 0);
    CHECK(c.talk.news() == 0 && !c.talk.alarm());
    c.engine = false;  // start and stop at a traffic light
    c.run(40000);
    CHECK(c.talk.news() == 0);
    c.engine = true;
    c.run(20000);
    CHECK(c.talk.engineRuns() && c.talk.tripMetres() > 9900);
    c.talk.powerLost();
    CHECK(c.talk.news() == kTripOver && !c.talk.engineRuns());
    c.talk.told(kTripOver);
    c.talk.powerLost();
    CHECK(c.talk.news() == 0);
  }
  {  // Fuel is not asked for when the car has no such value
    Car c;
    c.pids2 = "412080000001\r";
    c.talk.connected(c.now, true);
    c.engine = true;
    c.run(120000);
    CHECK(c.asked[kFuelLevel] == 0 && !c.talk.fuel.known);
  }
  {  // Two computers with faults, and the light. A lamp test of one reading is no warning
    Car c;
    c.talk.connected(c.now, true);
    c.engine = true;
    c.lamp = "410182000000\r410101000000\r";
    c.run(10000);
    CHECK(c.talk.faultCodes().value == 3);
    CHECK(c.talk.news() == 0);
    c.run(60000);
    CHECK(c.talk.engineLight().value == 1 && c.talk.news() == kEngineLightNews);
    c.talk.told(kEngineLightNews);
    c.run(120000);
    CHECK(c.talk.news() == 0);
    c.lamp = "410101000000\r";
    c.run(60000);
    CHECK(c.talk.engineLight().value == 0);
  }
  {  // Too hot: said once, and again only after it cooled down
    Car c;
    c.talk.connected(c.now, true);
    c.engine = true;
    c.run(30000);
    c.coolant = 118;
    c.run(60000);
    CHECK(c.talk.alarm() && c.talk.news() == kAlarmNews);
    c.talk.told(kAlarmNews);
    c.coolant = 110;
    c.run(60000);
    CHECK(c.talk.alarm() && c.talk.news() == 0);
    c.coolant = 100;
    c.run(30000);
    CHECK(!c.talk.alarm());
  }
  {  // The starter pulls the voltage down for one reading, a flat battery for more
    Car c;
    c.talk.connected(c.now, true);
    c.volts = "9.9V";
    c.run(3000);
    c.volts = "14.1V";
    c.run(60000);
    CHECK(!c.talk.alarm());
    c.volts = "11.6V";
    c.run(70000);
    CHECK(c.talk.alarm() && c.talk.news() == kAlarmNews);
  }
  {  // Key off while the socket stays on: the trip ends, the car is asked less, and then we hang up
    Car c;
    c.talk.connected(c.now, true);
    c.engine = true;
    c.speed = 36;
    c.run(100000);
    c.key = c.engine = false;
    c.volts = "12.5V";
    c.run(90000);
    CHECK(c.talk.news() == kTripOver && !c.talk.carAnswers());
    c.asked.clear();
    c.run(900000);
    CHECK(c.talk.done() && c.asked[kCloseProtocol] == 1);
    CHECK(c.asked[kWhatIsThere] < 20);
    c.asked.clear();
    c.run(3600000);
    CHECK(c.asked.empty());
    // Called again without any reason: only the voltage is looked at, the car is left in peace
    c.talk.connected(c.now, false);
    c.run(60000);
    CHECK(c.talk.done() && c.asked[kWhatIsThere] == 0 && c.asked[kAdapterVoltage] == 1);
    // The next morning: a new trip starts at 0
    c.key = c.engine = true;
    c.volts = "14.2V";
    c.speed = 0;
    c.talk.connected(c.now, false);
    c.run(60000);
    CHECK(c.talk.carAnswers() && c.talk.engineRuns() && c.talk.tripMetres() == 0);
  }
  {  // The key on for an hour without the engine: hang up after a quarter of an hour
    Car c;
    c.volts = "12.4V";
    c.talk.connected(c.now, true);
    c.run(840000);
    CHECK(!c.talk.done());
    c.run(120000);
    CHECK(c.talk.done());
  }
  {  // The Bluetooth link breaks for a minute on the road: no distance is made up, the trip goes on
    Car c;
    c.talk.connected(c.now, true);
    c.engine = true;
    c.speed = 60;
    c.run(300000);
    const uint32_t before = c.talk.tripMetres();
    c.now += 50000;
    c.talk.look(c.now);
    c.talk.connected(c.now, true);
    c.run(5000);
    CHECK(c.talk.tripMetres() - before < 200 && c.talk.news() == 0);
  }
  {  // Other things that answer, or don't
    CarTalk t;
    t.connected(1000, true);
    for (int i = 0; i < 3; i++) t.answered(t.next(1000), "HELLO\r", 1000);
    CHECK(t.wrong() && !t.known() && t.next(2000) == kNothing);
    t.connected(1000, true);
    for (int i = 0; i < 4; i++) t.answered(t.next(1000), "", 1000);
    CHECK(t.done() && !t.known() && !t.wrong());
  }
  {  // The clock starts again after seven weeks
    Car c;
    c.now = 0xFFFFFFFFUL - 100000;
    c.talk.connected(c.now, true);
    c.engine = true;
    c.speed = 60;
    c.run(30000);  // set-up
    const uint32_t startedAt = c.now, before = c.talk.tripMetres();
    for (int i = 0; i < 4000; i++) {
      const Question q = c.talk.next(c.now);
      c.now += 120;
      if (q != kNothing) c.talk.answered(q, c.reply(q).c_str(), c.now);
      else c.talk.look(c.now);
    }
    CHECK(c.talk.engineRuns() && c.talk.news() == 0);
    const int expected = static_cast<int>((c.now - startedAt) / 60), driven = static_cast<int>(c.talk.tripMetres() - before);
    CHECK(c.now < startedAt && std::abs(driven - expected) < 60);
  }
  std::printf(failures ? "%d checks FAILED\n" : "All checks passed\n", failures);
  return failures != 0;
}
