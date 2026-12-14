#include <Arduino_GFX_Library.h>

#include <BLEDevice.h>
#include <BLEUtils.h>
#include <BLEScan.h>
#include <BLEClient.h>

// EXPERIMENT 04 - LIVE OBD DASHBOARD
// ESP32 + OBDBLE + GC9A01


//  LCD CONFIG
// =====================================================

#define PIN_DC    26
#define PIN_CS    27
#define PIN_SCK   14
#define PIN_MOSI  13
#define PIN_RST   33
#define PIN_BL    25

Arduino_DataBus *bus =
  new Arduino_ESP32SPI(
    PIN_DC,
    PIN_CS,
    PIN_SCK,
    PIN_MOSI,
    GFX_NOT_DEFINED
  );

Arduino_GFX *gfx =
  new Arduino_GC9A01(bus, PIN_RST, 0, true);


// BLE CONFIG
// =====================================================

static BLEUUID serviceUUID("FFF0");
static BLEUUID rxUUID("FFF1");
static BLEUUID txUUID("FFF2");

BLEClient* client = nullptr;

BLERemoteCharacteristic* rxCharacteristic = nullptr;
BLERemoteCharacteristic* txCharacteristic = nullptr;

String responseBuffer = "";
volatile bool responseReady = false;

bool bleReady = false;

// DASHBOARD INTS
// =====================================================

int rpm = 0;
int speedKmh = 0;
int coolantTemp = 0;

float engineLoad = 0;
float batteryVolt = 0;

bool rpmValid = false;
bool speedValid = false;
bool coolantValid = false;
bool loadValid = false;
bool batteryValid = false;


// BLE NOTIF CALLBACK
// =====================================================

void notifyCallback(
  BLERemoteCharacteristic* characteristic,
  uint8_t* data,
  size_t length,
  bool isNotify
) {

  for (int i = 0; i < length; i++) {

    char c = (char)data[i];

    if (c == '>') {
      responseReady = true;
    }
    else {
      responseBuffer += c;
    }
  }
}


// SEND OBD COMMAND
// =====================================================

String sendCommand(String command, unsigned long timeout = 2500) {

  responseBuffer = "";
  responseReady = false;

  Serial.println();
  Serial.println("-----------------------------");
  Serial.print("COMMAND: ");
  Serial.println(command);

  command += "\r";

  txCharacteristic->writeValue(
    (uint8_t*)command.c_str(),
    command.length(),
    false
  );

  unsigned long startTime = millis();

  while (!responseReady && millis() - startTime < timeout) {
    delay(10);
  }

  String result = responseBuffer;

  if (responseReady) {

    Serial.println("ELM327 RESPONSE:");
    Serial.println(result);

  }
  else {

    Serial.println("TIMEOUT!");
  }

  return result;
}

// CONNECT TO OBDBLE
// =====================================================

bool connectOBD() {

  BLEDevice::init("");

  BLEScan* scan = BLEDevice::getScan();

  scan->setActiveScan(true);

  Serial.println("Searching for OBDBLE...");

  BLEScanResults* results = scan->start(10, false);

  BLEAdvertisedDevice* target = nullptr;

  for (int i = 0; i < results->getCount(); i++) {

    BLEAdvertisedDevice device = results->getDevice(i);

    if (device.getName() == "OBDBLE") {

      target = new BLEAdvertisedDevice(device);
      break;
    }
  }

  if (target == nullptr) {

    Serial.println("OBDBLE NOT FOUND!");
    return false;
  }

  Serial.println("OBDBLE FOUND!");

  client = BLEDevice::createClient();

  Serial.println("Connecting...");

  if (!client->connect(target)) {

    Serial.println("CONNECTION FAILED!");
    return false;
  }

  Serial.println("CONNECTED!");

  BLERemoteService* service =
    client->getService(serviceUUID);

  if (service == nullptr) {

    Serial.println("SERVICE NOT FOUND!");
    return false;
  }

  rxCharacteristic = service->getCharacteristic(rxUUID);

  txCharacteristic = service->getCharacteristic(txUUID);

  if (rxCharacteristic == nullptr ||
      txCharacteristic == nullptr) {

    Serial.println("CHARACTERISTICS NOT FOUND!");
    return false;
  }

  rxCharacteristic->registerForNotify(notifyCallback);

  Serial.println("NOTIFICATIONS ENABLED!");

  delay(500);

  return true;
}

// INT ELM327 COMMAND CALLBACK
// =====================================================

void initializeELM() {

  Serial.println();
  Serial.println("INITIALIZING ELM327...");

  sendCommand("ATZ", 5000);
  delay(500);

  sendCommand("ATE0");
  delay(200);

  sendCommand("ATL0");
  delay(200);

  sendCommand("ATS0");
  delay(200);

  sendCommand("ATSP0", 4000);
  delay(500);

  Serial.println();
  Serial.println("INITIALIZATION COMPLETE!");
}


// PARSE OBD HEX RESPONSES
// =====================================================

bool parsePID(
  String response,
  String header,
  int hexLength,
  unsigned long &value
) {

  response.toUpperCase();

  response.replace(" ", "");
  response.replace("\r", "");
  response.replace("\n", "");
  response.replace("\t", "");

  int position = response.indexOf(header);

  if (position < 0) {
    return false;
  }

  int start = position + header.length();

  if (start + hexLength > response.length()) {
    return false;
  }

  String hexValue =
    response.substring(start, start + hexLength);

  for (int i = 0; i < hexValue.length(); i++) {

    if (!isxdigit(hexValue[i])) {
      return false;
    }
  }

  value = strtoul(hexValue.c_str(), nullptr, 16);

  return true;
}


// READ RPM PID 010C
//((A * 256) + B) / 4
// =====================================================

void readRPM() {

  String response = sendCommand("010C");

  unsigned long value;

  if (parsePID(response, "410C", 4, value)) {

    rpm = value / 4;
    rpmValid = true;

    Serial.print("RPM: ");
    Serial.println(rpm);
  }
  else {

    rpmValid = false;
    Serial.println("RPM DATA INVALID");
  }
}

// READ SPEED PID 010D
// A km/h
// =====================================================

void readSpeed() {

  String response = sendCommand("010D");

  unsigned long value;

  if (parsePID(response, "410D", 2, value)) {

    speedKmh = value;
    speedValid = true;

    Serial.print("SPEED: ");
    Serial.println(speedKmh);
  }
  else {

    speedValid = false;
    Serial.println("SPEED DATA INVALID");
  }
}
// READ COOLANT PID 0105
// A - 40
// =====================================================

void readCoolant() {

  String response = sendCommand("0105");

  unsigned long value;

  if (parsePID(response, "4105", 2, value)) {

    coolantTemp = (int)value - 40;
    coolantValid = true;

    Serial.print("COOLANT: ");
    Serial.println(coolantTemp);
  }
  else {

    coolantValid = false;
    Serial.println("COOLANT DATA INVALID");
  }
}

// READ ENGINE LOAD PID 0104
// (A * 100) / 255
// =====================================================

void readEngineLoad() {

  String response = sendCommand("0104");

  unsigned long value;

  if (parsePID(response, "4104", 2, value)) {

    engineLoad = (value * 100.0) / 255.0;
    loadValid = true;

    Serial.print("ENGINE LOAD: ");
    Serial.print(engineLoad, 1);
    Serial.println("%");
  }
  else {

    loadValid = false;
    Serial.println("ENGINE LOAD DATA INVALID");
  }
}


//READ BATTERY VOLT - ELM327 ATRV
// =====================================================

void readBattery() {

  String response = sendCommand("ATRV");

  response.toUpperCase();

  int vPosition = response.indexOf('V');

  if (vPosition >= 0) {

    int start = vPosition - 1;

    while (start >= 0 &&
          (isDigit(response[start]) ||
           response[start] == '.')) {

      start--;
    }

    String voltageString =
      response.substring(start + 1, vPosition);

    float value = voltageString.toFloat();

    if (value > 0) {

      batteryVolt = value;
      batteryValid = true;

      Serial.print("BATTERY: ");
      Serial.print(batteryVolt, 1);
      Serial.println(" V");

      return;
    }
  }

  batteryValid = false;
  Serial.println("BATTERY DATA INVALID");
}


//DASHBOARD GRAPHICS
// =====================================================

void drawStaticGaugeFace() {

  gfx->fillScreen(RGB565_BLACK);

  gfx->drawCircle(120, 120, 118, RGB565_DARKGREY);
  gfx->drawCircle(120, 120, 115, RGB565_CYAN);

  // Header
  gfx->setTextSize(1);
  gfx->setTextColor(RGB565_GREEN);
  gfx->setCursor(30, 20);
  gfx->print("OBD2 LINK");

  // Divs
  gfx->drawFastHLine(35, 98, 170, RGB565_DARKGREY);
  gfx->drawFastHLine(35, 162, 170, RGB565_DARKGREY);

  // titles
  gfx->setTextColor(RGB565_LIGHTGREY);

  gfx->setCursor(108, 84);
  gfx->print("RPM");

  gfx->setCursor(103, 148);
  gfx->print("KM/H");

  gfx->setCursor(45, 172);
  gfx->print("COOLANT");

  gfx->setCursor(145, 172);
  gfx->print("LOAD");
}

// DYNAMIC VAL
// =====================================================

void drawCenteredText(String value, int y, int textSize) {

  gfx->setTextSize(textSize);

  int textWidth = value.length() * 6 * textSize;

  int x = (240 - textWidth) / 2;

  gfx->setCursor(x, y);
  gfx->print(value);
}


void updateDashboard() {

  // RPM
  gfx->fillRect(30, 43, 180, 37, RGB565_BLACK);

  if (rpmValid) {

    if (rpm > 5500) {
      gfx->setTextColor(RGB565_RED);
    }
    else if (rpm > 4000) {
      gfx->setTextColor(RGB565_YELLOW);
    }
    else {
      gfx->setTextColor(RGB565_WHITE);
    }

    drawCenteredText(String(rpm), 46, 4);
  }
  else {

    gfx->setTextColor(RGB565_WHITE);
    drawCenteredText("--", 46, 4);
  }


  // KMH
  gfx->fillRect(30, 106, 180, 37, RGB565_BLACK);

  gfx->setTextColor(RGB565_CYAN);

  if (speedValid) {
    drawCenteredText(String(speedKmh), 109, 4);
  }
  else {
    drawCenteredText("--", 109, 4);
  }


  // COOLANT
  gfx->fillRect(35, 185, 85, 25, RGB565_BLACK);

  gfx->setTextSize(2);

  if (coolantValid) {

    gfx->setTextColor(
      coolantTemp > 105 ? RGB565_RED : RGB565_ORANGE
    );

    gfx->setCursor(45, 188);
    gfx->print(coolantTemp);
    gfx->print("C");
  }
  else {

    gfx->setTextColor(RGB565_WHITE);
    gfx->setCursor(52, 188);
    gfx->print("--");
  }


  // ENGINE LOAD
  gfx->fillRect(130, 185, 75, 25, RGB565_BLACK);

  gfx->setTextColor(RGB565_GREEN);

  if (loadValid) {

    gfx->setCursor(140, 188);
    gfx->print((int)(engineLoad + 0.5));
    gfx->print("%");
  }
  else {

    gfx->setCursor(145, 188);
    gfx->print("--");
  }


  // BATTERY V HEADER
  gfx->fillRect(145, 13, 75, 18, RGB565_BLACK);

  gfx->setTextSize(1);
  gfx->setTextColor(RGB565_GREEN);
  gfx->setCursor(155, 20);

  if (batteryValid) {
    gfx->print(batteryVolt, 1);
    gfx->print("V");
  }
  else {
    gfx->print("--.-V");
  }
}
// SETUP
// =====================================================

void setup() {

  Serial.begin(115200);

  // Initialize LCD
  pinMode(PIN_BL, OUTPUT);
  digitalWrite(PIN_BL, HIGH);

  if (!gfx->begin()) {

    Serial.println("LCD INITIALIZATION FAILED!");

    while (1) {
      delay(1000);
    }
  }

  drawStaticGaugeFace();
  updateDashboard();

  Serial.println();
  Serial.println("================================");
  Serial.println("EXPERIMENT 04 - LIVE OBD DASHBOARD");
  Serial.println("================================");

  // Connect to OBDBLE
  if (!connectOBD()) {

    Serial.println("OBD CONNECTION FAILED!");

    return;
  }

  // Initialize ELM327
  initializeELM();

  bleReady = true;

  Serial.println();
  Serial.println("SYSTEM READY!");
}

// ECU DATA
// =====================================================

void loop() {

  if (!bleReady) {
    delay(1000);
    return;
  }

  if (!client->isConnected()) {

    bleReady = false;

    Serial.println("BLE CONNECTION LOST!");

    return;
  }

  // Read data
  readRPM();
  readSpeed();
  readCoolant();
  readEngineLoad();
  readBattery();

  // Update
  updateDashboard();

  Serial.println();
  Serial.println("DASHBOARD UPDATED!");

  delay(100);
}
