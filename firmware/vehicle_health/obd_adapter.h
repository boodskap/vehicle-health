// Finds the bought Bluetooth OBD adapter, keeps the connection and carries CarTalk's questions to it.
// It runs as a task of its own, so that a slow answer never holds up a report, and the other way round.
#pragma once
#include <bluefruit.h>

#include "car_talk.h"

// The adapters have no common standard. These are the "serial port" services that public projects
// found in them. The first name of each is the service, then the one that tells and the one that listens.
struct SerialService {
  BLEClientService service;
  BLEClientCharacteristic tells, listens;
  SerialService(BLEUuid s, BLEUuid t, BLEUuid l) : service(s), tells(t), listens(l) {}
};

namespace adapter {

SerialService services[] = {
    {BLEUuid(0xFFF0), BLEUuid(0xFFF1), BLEUuid(0xFFF2)},  // OBDLink CX and many simple ones
    {BLEUuid(0x18F0), BLEUuid(0x2AF0), BLEUuid(0x2AF1)},  // Vgate vLinker
};
const char* const NAMES[] = {"OBD", "VLINK", "V-LINK", "ELM327"};
constexpr int8_t FIRST_RSSI = -75;  // the first time, only an adapter in this very car
constexpr const char* ADAPTER_FILE = "/adapter";
constexpr uint32_t LOOK_AGAIN_MS = 1800000;  // for an adapter that never sleeps
constexpr uint32_t ASLEEP_MS = 60000;        // not heard for this long: it slept

struct Bound {
  ble_gap_addr_t address;
  uint8_t check;
};

CarTalk talk;                      // only while holding the lock
SemaphoreHandle_t lock;
volatile uint32_t aliveAt = 0;     // the task's sign of life
volatile bool wanted = true;       // false when the car's 5 V are gone
Bound bound;
bool isBound = false;

// What the scanner heard. Written by the Bluetooth task, read after the scan has stopped.
ble_gap_addr_t best, refused;
volatile int8_t bestRssi = -127;
bool anyRefused = false;
volatile uint16_t link = BLE_CONN_HANDLE_INVALID;

// The answer that is coming in
char answer[160];
volatile size_t answerLength = 0;
volatile bool answerDone = false;

struct Locked {
  Locked() { xSemaphoreTake(lock, portMAX_DELAY); }
  ~Locked() { xSemaphoreGive(lock); }
};

bool sameAddress(const ble_gap_addr_t& a, const ble_gap_addr_t& b) { return !memcmp(a.addr, b.addr, BLE_GAP_ADDR_LEN); }

uint8_t checkOfAddress(const ble_gap_addr_t& a) {
  uint8_t sum = 0x5A;
  for (const uint8_t b : a.addr) sum = static_cast<uint8_t>(sum * 31 + b);
  return sum;
}

bool nameFits(ble_gap_evt_adv_report_t* report) {
  char name[32] = {};
  if (!Bluefruit.Scanner.parseReportByType(report, BLE_GAP_AD_TYPE_COMPLETE_LOCAL_NAME, reinterpret_cast<uint8_t*>(name), sizeof(name) - 1) &&
      !Bluefruit.Scanner.parseReportByType(report, BLE_GAP_AD_TYPE_SHORT_LOCAL_NAME, reinterpret_cast<uint8_t*>(name), sizeof(name) - 1)) return false;
  for (char* c = name; *c; c++) *c = toupper(*c);
  for (const char* n : NAMES) if (strstr(name, n)) return true;
  return false;
}

void onReport(ble_gap_evt_adv_report_t* report) {
  if (isBound) {
    if (sameAddress(report->peer_addr, bound.address)) {
      best = report->peer_addr;
      bestRssi = report->rssi;
    }
  } else if (report->rssi >= FIRST_RSSI && report->rssi > bestRssi && !(anyRefused && sameAddress(report->peer_addr, refused))) {
    bool fits = nameFits(report);
    for (SerialService& s : services) fits = fits || Bluefruit.Scanner.checkReportForUuid(report, s.service.uuid);
    if (fits) {
      best = report->peer_addr;
      bestRssi = report->rssi;
    }
  }
  Bluefruit.Scanner.resume();
}

void onConnect(uint16_t handle) { link = handle; }
void onDisconnect(uint16_t, uint8_t) { link = BLE_CONN_HANDLE_INVALID; }

void onAnswer(BLEClientCharacteristic*, uint8_t* data, uint16_t length) {
  for (uint16_t i = 0; i < length && !answerDone; i++) {
    if (data[i] == '>') answerDone = true;  // the adapter waits for the next question
    else if (data[i] && answerLength < sizeof(answer) - 1) answer[answerLength++] = static_cast<char>(data[i]);
  }
}

bool connected() { return link != BLE_CONN_HANDLE_INVALID; }

// Waits, but shows that the task is alive
void rest(uint32_t ms) {
  aliveAt = millis();
  delay(ms);
}

bool waitFor(uint32_t ms, bool (*what)()) {
  const uint32_t start = millis();
  while (!what()) {
    if (millis() - start >= ms || !wanted) return false;
    rest(20);
  }
  return true;
}

// Listens for a while. True if an adapter was heard that we may use.
bool scan(uint32_t ms) {
  bestRssi = -127;
  Bluefruit.Scanner.start(0);
  const uint32_t start = millis();
  while (wanted && millis() - start < ms && !(isBound && bestRssi > -127)) rest(50);
  Bluefruit.Scanner.stop();
  rest(50);
  return wanted && bestRssi > -127;
}

SerialService* findService() {
  for (SerialService& s : services) {
    if (!s.service.discover(link)) continue;
    if (Bluefruit.Discovery.discoverCharacteristic(link, s.tells, s.listens) == 2) return &s;
  }
  return nullptr;
}

// Only a place in the table of questions can be sent, never a text from anywhere else.
bool ask(SerialService& s, Question q, uint32_t waitMs) {
  char line[12];
  const int length = snprintf(line, sizeof(line), "%s\r", QUESTIONS[q]);
  answerDone = false;
  answerLength = 0;
  const bool quick = s.listens.properties() & CHR_PROPS_WRITE_WO_RESP;
  const uint16_t sent = quick ? s.listens.write(line, length) : s.listens.write_resp(line, length);
  if (sent != length) return false;
  const uint32_t start = millis();
  while (!answerDone && connected() && wanted && millis() - start < waitMs) rest(10);
  answer[answerLength] = 0;
  return answerDone;
}

void hangUp() {
  if (connected()) Bluefruit.disconnect(link);
  waitFor(3000, [] { return !connected(); });
}

// One whole conversation. Returns when the adapter is gone or everything is said.
// True if the adapter is one that we can use.
bool converse(bool keyTurned) {
  if (!Bluefruit.Central.connect(&best) || !waitFor(10000, connected)) {
    sd_ble_gap_connect_cancel();
    return true;  // no fault of the adapter's
  }
  SerialService* s = findService();
  if (!s) {
    const bool lost = !connected();
    hangUp();
    return lost;
  }
  s->tells.enableNotify();
  rest(300);
  // An adapter that wants to be paired stays silent until it is
  if (!ask(*s, kWhoAreYou, 3000) && connected()) {
    BLEConnection* c = Bluefruit.Connection(link);
    if (c && c->requestPairing()) {
      waitFor(10000, [] { BLEConnection* k = Bluefruit.Connection(link); return !k || k->secured(); });
      s->tells.enableNotify();
      rest(300);
    }
  }
  {
    Locked l;
    talk.connected(millis(), keyTurned);
  }
  bool usable = true;
  while (connected() && wanted) {
    Question q;
    bool wrong, done, known;
    {
      Locked l;
      q = talk.next(millis());
      wrong = talk.wrong();
      done = talk.done();
      known = talk.known();
    }
    if (wrong || (done && !known)) usable = false;
    if (wrong || done) break;
    if (known && !isBound) {
      // From now on this reader belongs to this adapter, and not to the one in the next car
      bound.address = best;
      bound.check = checkOfAddress(best);
      isBound = writeFile(ADAPTER_FILE, &bound, sizeof(bound));
    }
    if (q == kNothing) {
      rest(100);
      continue;
    }
    const bool good = ask(*s, q, patienceMs(q));
    if (!connected() || !wanted) break;
    if (!good) {
      // A late answer must not be taken for the next question's. Any character stops the adapter
      rest(1000);
    }
    Locked l;
    talk.answered(q, good ? answer : "", millis());
  }
  hangUp();
  return usable;
}

void task(void*) {
  uint32_t hungUpAt = 0;
  bool resting = false;
  while (true) {
    rest(200);
    if (!wanted) continue;
    bool keyTurned = true;
    const bool heard = scan(isBound ? 5000 : 8000);
    if (!wanted) continue;
    if (resting) {
      // After everything was said, wait until the adapter has slept and woken up again, or half an
      // hour. Otherwise our own calls would keep it, and perhaps the car, awake.
      const uint32_t now = millis();
      static uint32_t lastHeard = 0;
      const bool slept = heard && lastHeard && now - lastHeard >= ASLEEP_MS;
      if (heard) lastHeard = now;
      if (!lastHeard) lastHeard = hungUpAt;
      if (!slept && !(heard && now - hungUpAt >= LOOK_AGAIN_MS)) {
        for (int i = 0; i < 20 && wanted; i++) rest(500);
        continue;
      }
      keyTurned = slept;
      resting = false;
      lastHeard = 0;
    }
    if (!heard) {
      rest(2000);
      continue;
    }
    if (!converse(keyTurned) && !isBound) {
      refused = best;  // something else that only looked like an adapter
      anyRefused = true;
    }
    Locked l;
    if (talk.done() && talk.known()) {
      resting = true;
      hungUpAt = millis();
    }
  }
}

void begin() {
  isBound = readFile(ADAPTER_FILE, &bound, sizeof(bound)) && bound.check == checkOfAddress(bound.address);
  lock = xSemaphoreCreateMutex();
  Bluefruit.begin(0, 1);
  Bluefruit.autoConnLed(false);
  Bluefruit.setTxPower(0);
  Bluefruit.setName("Vehicle health");
  for (SerialService& s : services) {
    s.service.begin();
    s.tells.setNotifyCallback(onAnswer);
    s.tells.begin();
    s.listens.begin();
  }
  Bluefruit.Central.setConnectCallback(onConnect);
  Bluefruit.Central.setDisconnectCallback(onDisconnect);
  Bluefruit.Scanner.setRxCallback(onReport);
  Bluefruit.Scanner.restartOnDisconnect(false);
  Bluefruit.Scanner.setInterval(160, 80);
  Bluefruit.Scanner.useActiveScan(true);  // some tell their name only when asked
  aliveAt = millis();
  xTaskCreate(task, "adapter", 1024, nullptr, TASK_PRIO_LOW, nullptr);
}

// Forgets the adapter and its pairing, for another car or a new adapter
void forget() {
  InternalFS.remove(ADAPTER_FILE);
  Bluefruit.Central.clearBonds();
}

}  // namespace adapter
