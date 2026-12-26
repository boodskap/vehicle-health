// Vehicle health reader: asks a bought Bluetooth OBD adapter in a car for fuel, engine temperature,
// battery voltage and the number of fault codes, and reports them by LoRa.
// It only reads. car_talk.h holds the whole list of questions that it can ask.
//
// Power comes from a phone charger in the car's socket. When that goes off with the key, a capacitor
// on the XIAO's battery pads lasts for one more report, the one with the whole trip.
#include "sensor_node.h"

#include "car_talk.h"
#include "obd_adapter.h"

constexpr uint8_t PIN_FORGET = D0;            // button to GND: held for 3 seconds, it forgets the adapter
constexpr uint32_t FRESH_MS = 180000;         // an older value is not reported as if it were new
constexpr uint32_t POWER_GONE_MS = 3000;      // starting the engine cuts the socket for a moment
constexpr uint8_t LAST_REPORT_TRIES = 3;
constexpr uint32_t TASK_STUCK_MS = 600000;

static uint8_t telling = 0;   // the news in the report that is on its way
static uint8_t newsTries = 0;
static bool powerIsGone = false;
static uint32_t powerSeenAt = 0;

bool usbPower() {
  uint32_t status = 0;
  sd_power_usbregstatus_get(&status);
  return status & POWER_USBREGSTATUS_VBUSDETECT_Msk;
}

void prepareSensor() { pinMode(PIN_FORGET, INPUT_PULLUP); }

void measure(sensorlink::Report& report, float chipC) {
  (void)chipC;
  const uint32_t now = millis();
  adapter::Locked l;
  CarTalk& car = adapter::talk;
  car.lowMv = setting(sensorlink::kLowMv);
  car.highC = setting(sensorlink::kHighC);
  car.look(now);
  telling = car.news();
  // The end of a trip also tells what was last seen of the car
  const uint32_t age = telling & kTripOver ? 2 * FRESH_MS : FRESH_MS;
  const Measured& codes = car.faultCodes();
  const Measured& light = car.engineLight();
  if (car.fuel.fresh(now, age)) report.values.add(sensorlink::kFuel, car.fuel.value);
  if (car.coolant.fresh(now, age)) report.values.add(sensorlink::kEngineTemperature, car.coolant.value * 10);
  if (car.voltage.fresh(now, age)) report.values.add(sensorlink::kVoltage, car.voltage.value);
  if (codes.fresh(now, age)) report.values.add(sensorlink::kFaultCodes, codes.value);
  if (light.fresh(now, age)) report.values.add(sensorlink::kEngineWarning, light.value);
  if (car.hadTrip()) report.values.add(sensorlink::kTrip, (car.tripMetres() + 50) / 100);
  if (car.voltage.fresh(now, age) || car.coolant.fresh(now, age)) report.values.add(sensorlink::kAlarm, car.alarm());
}

void reported(bool delivered) {
  if (!telling) return;
  if (!delivered && ++newsTries < LAST_REPORT_TRIES) return;
  newsTries = 0;
  adapter::Locked l;
  adapter::talk.told(telling);
  telling = 0;
}

void lookAtButton() {
  static uint32_t since = 0;
  if (digitalRead(PIN_FORGET) == HIGH) {
    since = 0;
    return;
  }
  if (!since) since = millis() | 1;
  if (millis() - since < 3000) return;
  adapter::forget();
  for (int i = 0; i < 6; i++) {
    digitalWrite(LED_BLUE, i % 2 ? HIGH : LOW);
    delay(200);
  }
  while (digitalRead(PIN_FORGET) == LOW && millis() - since < 60000) delay(50);
  restart();
}

// Asked every second while the program waits for the next report.
bool reportNow() {
  const uint32_t now = millis();
  lookAtButton();
  if (now - adapter::aliveAt > TASK_STUCK_MS && now > TASK_STUCK_MS) restart();

  if (usbPower()) {
    powerSeenAt = now;
    powerIsGone = false;
    adapter::wanted = true;
  } else if (!powerIsGone && now - powerSeenAt >= POWER_GONE_MS) {
    powerIsGone = true;
    adapter::wanted = false;  // no more Bluetooth: what is left in the capacitor is for the report
    adapter::Locked l;
    adapter::talk.powerLost();
  }

  uint8_t news;
  bool answers;
  {
    adapter::Locked l;
    adapter::talk.look(now);
    news = adapter::talk.news();
    answers = adapter::talk.carAnswers() && adapter::connected();
  }
  // Once in four seconds a blink: green when the car answers, blue while looking for it
  static uint8_t beat = 0;
  if (!powerIsGone && ++beat % 4 == 0) {
    const uint8_t led = answers ? LED_GREEN : LED_BLUE;
    digitalWrite(led, LOW);
    delay(15);
    digitalWrite(led, HIGH);
  }
  // Out of reach on the road, sensor_node.h tries less and less often. The capacitor can't wait that
  // long, and the end of a trip is often back at home.
  if (powerIsGone && news && failuresInARow > 2) failuresInARow = 2;
  return news != 0;
}

void setup() {
  beginNode();
  powerSeenAt = millis();
  adapter::begin();
}
void loop() { runNode(); }
