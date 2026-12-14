//2/12/2026 hardware will be  ESP32 DEV + wired in Waveshare 1.28" round LCD + ELM327 v2.1 BLE
// Install the ESP32 BLE Arduino library if it isn't already available through your ESP32 board package
// Board: ESP32 Dev Module, Partition Scheme: "Huge APP (3MB No OTA)"
//=====================================================
// ========= THIS IS A TEMPORARY SKETCH ===============
//=====================================================
// OLD VERSION OLD VERSION OLD VERSION 
//!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!


#include <Arduino_GFX_Library.h>
//#include "BluetoothSerial.h"
#include <BLEDevice.h>
#include <BLEUtils.h>
#include <BLEScan.h>
#include <BLEClient.h>
#include <BLERemoteService.h>
#include <BLERemoteCharacteristic.h>

// ==========================================
// HARDWARE
// ==========================================

#define PIN_DC   27
#define PIN_CS   5
#define PIN_SCK  18
#define PIN_MOSI 23
#define PIN_RST  33
#define PIN_BL   22

const char* OBD_NAME = "OBDBLE"; //replace if necessary

//you can figure these out by running the code on /connect
#define SERVICE_UUID  "FFF0"
#define NOTIFY_UUID   "FFF1"
#define WRITE_UUID    "FFF2"

Arduino_DataBus *bus =
  new Arduino_ESP32SPI(
    PIN_DC, PIN_CS, PIN_SCK, PIN_MOSI,
    GFX_NOT_DEFINED, VSPI
  );

Arduino_GFX *gfx =
  new Arduino_GC9A01(bus, PIN_RST, 0, true);

// ==========================================
// BLE
// ==========================================

BLEClient* client = nullptr;
BLERemoteCharacteristic* writeChar = nullptr;
BLERemoteCharacteristic* notifyChar = nullptr;

BLEAddress* obdAddress = nullptr;

bool deviceFound = false;
bool bleConnected = false;

String responseBuffer = "";
bool responseReady = false;

// ==========================================
// BLE SCAN 
// ==========================================

class ScanCallbacks : public BLEAdvertisedDeviceCallbacks {

  void onResult(BLEAdvertisedDevice device) {

    if (device.haveName() &&
        device.getName() == OBD_NAME) {

      Serial.println("OBDBLE FOUND!");

      obdAddress = new BLEAddress(device.getAddress());
      deviceFound = true;
    }
  }
};

// ==========================================
// NOTIFICATION CALLBACK
// ==========================================

void notifyCallback(
  BLERemoteCharacteristic* characteristic,
  uint8_t* data,
  size_t length,
  bool isNotify
) {

  for (size_t i = 0; i < length; i++) {

    char c = (char)data[i];

    if (c == '>') {
      responseReady = true;
    }
    else {
      responseBuffer += c;
    }
  }
}

// ==========================================
// BLE CONNECTION
// ==========================================

bool connectObd() {

  Serial.println("Searching for OBDBLE...");

  deviceFound = false;

  BLEScan* scan = BLEDevice::getScan();

  scan->setAdvertisedDeviceCallbacks(
    new ScanCallbacks()
  );

  scan->setActiveScan(true);

  scan->start(5, false);

  if (!deviceFound) {
    Serial.println("OBDBLE NOT FOUND!");
    return false;
  }

  Serial.println("Connecting...");

  client = BLEDevice::createClient();

  if (!client->connect(*obdAddress)) {
    Serial.println("CONNECTION FAILED!");
    return false;
  }

  Serial.println("CONNECTED!");

  BLERemoteService* service =
    client->getService(
      BLEUUID((uint16_t)0xFFF0)
    );

  if (service == nullptr) {
    Serial.println("FFF0 SERVICE NOT FOUND!");
    return false;
  }

  notifyChar = service->getCharacteristic(
    BLEUUID((uint16_t)0xFFF1)
  );

  writeChar = service->getCharacteristic(
    BLEUUID((uint16_t)0xFFF2)
  );

  if (notifyChar == nullptr || writeChar == nullptr) {
    Serial.println("CHARACTERISTIC ERROR!");
    return false;
  }

  if (!notifyChar->canNotify()) {
    Serial.println("NOTIFY NOT SUPPORTED!");
    return false;
  }

  notifyChar->registerForNotify(notifyCallback);

  Serial.println("NOTIFICATIONS ENABLED!");

  bleConnected = true;

  return true;
}

// ==========================================
// SEND OBD COMMAND
// ==========================================

String sendCmd(const char* cmd, uint32_t timeoutMs = 3000) {

  responseBuffer = "";
  responseReady = false;

  String command = String(cmd) + "\r";

  writeChar->writeValue(
    (uint8_t*)command.c_str(),
    command.length(),
    false
  );

  uint32_t start = millis();

  while (!responseReady &&
         millis() - start < timeoutMs) {

    delay(1);
  }

  String result = responseBuffer;

  result.replace(" ", "");
  result.replace("\r", "");
  result.replace("\n", "");

  Serial.print(cmd);
  Serial.print(" -> ");
  Serial.println(result);

  return result;
}

// ==========================================
// INITIALIZE ELM327
// ==========================================

bool initializeOBD() {

  sendCmd("ATZ", 5000);
  sendCmd("ATE0");
  sendCmd("ATL0");
  sendCmd("ATS0");
  sendCmd("ATSP5");

  // Initialize KWP communication with ECU.
  String init = sendCmd("0100", 15000);

  return init.length() > 0;
}

// ==========================================
// PID READING
// ==========================================

bool queryPID(
  const char* command,
  const char* prefix,
  int& a,
  int& b
) {

  String r = sendCmd(command);

  int i = r.indexOf(prefix);

  if (i < 0 || r.length() < (unsigned)i + 6) {
    return false;
  }

  String hexA = r.substring(i + 4, i + 6);

  if (!isHexadecimalDigit(hexA[0]) ||
      !isHexadecimalDigit(hexA[1])) {
    return false;
  }

  a = strtol(hexA.c_str(), nullptr, 16);
  b = 0;

  if (r.length() >= (unsigned)i + 8) {

    String hexB = r.substring(i + 6, i + 8);

    if (isHexadecimalDigit(hexB[0]) &&
        isHexadecimalDigit(hexB[1])) {

      b = strtol(hexB.c_str(), nullptr, 16);
    }
  }

  return true;
}

// ==========================================
// DISPLAY
// ==========================================

void label(const char* txt, int x, int y, uint16_t color) {

  gfx->setTextColor(color, BLACK);
  gfx->setTextSize(2);
  gfx->setCursor(x, y);
  gfx->print(txt);
}

void value(
  const char* txt,
  int x,
  int y,
  int size,
  uint16_t color
) {

  gfx->setTextColor(color, BLACK);
  gfx->setTextSize(size);
  gfx->setCursor(x, y);
  gfx->print(txt);
}

void drawStatic() {

  gfx->fillScreen(BLACK);

  label("RPM", 92, 22, DARKGREY);
  label("km/h", 88, 125, DARKGREY);
  label("LOAD", 34, 178, DARKGREY);
  label("COOL", 145, 178, DARKGREY);
}

void showRPM(int rpm) {

  char buffer[10];

  snprintf(buffer, sizeof(buffer), "%4d", rpm);

  value(buffer, 72, 48, 4,
        rpm > 5500 ? RED : WHITE);
}

void showSpeed(int speed) {

  char buffer[10];

  snprintf(buffer, sizeof(buffer), "%3d", speed);

  value(buffer, 55, 75, 7, GREEN);
}

void showLoad(int load) {

  char buffer[10];

  snprintf(buffer, sizeof(buffer), "%3d%%", load);

  value(buffer, 32, 200, 3, CYAN);
}

void showCoolant(int temp) {

  char buffer[10];

  snprintf(buffer, sizeof(buffer), "%3dC", temp);

  value(buffer, 143, 200, 3,
        temp > 105 ? RED : ORANGE);
}

// ==========================================
// SETUP
// ==========================================

void setup() {

  Serial.begin(115200);

  pinMode(PIN_BL, OUTPUT);
  digitalWrite(PIN_BL, HIGH);

  gfx->begin();

  gfx->fillScreen(BLACK);

  gfx->setTextColor(WHITE);
  gfx->setTextSize(2);
  gfx->setCursor(55, 110);
  gfx->print("OBD START");

  BLEDevice::init("");

  while (!connectObd()) {
    delay(2000);
  }

  initializeOBD();

  drawStatic();
}

// ==========================================
// MAIN LOOP
// ==========================================

void loop() {

  if (!client->isConnected()) {

    bleConnected = false;

    gfx->fillScreen(BLACK);
    value("RECONNECT", 45, 110, 2, RED);

    while (!connectObd()) {
      delay(2000);
    }

    initializeOBD();
    drawStatic();
  }

  int a, b;

  // RPM: (256*A + B) / 4
  if (queryPID("010C", "410C", a, b)) {
    showRPM(((a * 256) + b) / 4);
  }

  // SPEED: A
  if (queryPID("010D", "410D", a, b)) {
    showSpeed(a);
  }

  // ENGINE LOAD: A * 100 / 255
  if (queryPID("0104", "4104", a, b)) {
    showLoad(a * 100 / 255);
  }

  // COOLANT: A - 40
  if (queryPID("0105", "4105", a, b)) {
    showCoolant(a - 40);
  }

  delay(100);
}
