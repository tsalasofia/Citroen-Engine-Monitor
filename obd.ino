//2/12/2026 hardware will be  ESP32 DEV + wired in Waveshare 1.28" round LCD + ELM327 v2.1 BLE
// Libraries: "GFX Library for Arduino" BluetoothSerial is built in.
// Board: ESP32 Dev Module, Partition Scheme: "Huge APP (3MB No OTA)"
//=====================================================
// ========= THIS IS A TEMPORARY SKETCH ===============
//=====================================================

#include <Arduino_GFX_Library.h>
#include "BluetoothSerial.h"

// ---- Pins (might change ) ----
#define PIN_DC   27
#define PIN_CS   5
#define PIN_SCK  18
#define PIN_MOSI 23
#define PIN_RST  33
#define PIN_BL   22

// IMPORANT CHECK !!! OR REPLACE. WILL BLANK THESE OUT LATER 
const char* OBD_NAME = "OBDBLE";

Arduino_DataBus *bus = new Arduino_ESP32SPI(PIN_DC, PIN_CS, PIN_SCK, PIN_MOSI, GFX_NOT_DEFINED, VSPI);
Arduino_GFX *gfx = new Arduino_GC9A01(bus, PIN_RST, 0, true);
BluetoothSerial SerialBT;

// ---------- OBD ----------
String readResponse(uint32_t timeoutMs = 1500) {
  String s;
  uint32_t t = millis();
  while (millis() - t < timeoutMs) {
    while (SerialBT.available()) {
      char c = SerialBT.read();
      if (c == '>') return s;
      s += c;
    }
  }
  return s;
}

String sendCmd(const char* cmd, uint32_t timeoutMs = 1500) {
  while (SerialBT.available()) SerialBT.read();
  SerialBT.print(cmd);
  SerialBT.print("\r");
  String r = readResponse(timeoutMs);
  r.replace(" ", "");
  r.replace("\r", "");
  r.replace("\n", "");
  return r;
}

// Returns true and fills a/b with the data bytes
bool queryPid(const char* cmd, const char* prefix, int &a, int &b) {
  String r = sendCmd(cmd);
  int i = r.indexOf(prefix);
  if (i < 0 || r.length() < (unsigned)i + 6) return false;
  a = strtol(r.substring(i + 4, i + 6).c_str(), NULL, 16);
  b = (r.length() >= (unsigned)i + 8) ? strtol(r.substring(i + 6, i + 8).c_str(), NULL, 16) : 0;
  return true;
}
// TEMPORARY 
bool connectObd() {
  gfx->fillScreen(BLACK);
  gfx->setTextColor(WHITE, BLACK);
  gfx->setTextSize(2);
  gfx->setCursor(45, 105);
  gfx->print("Connecting...");
  if (!SerialBT.connect(OBD_NAME)) return false;
  sendCmd("ATZ");
  sendCmd("ATE0");   // echo off
  sendCmd("ATL0");   // linefeeds off
  sendCmd("ATS0");   // spaces off
  sendCmd("ATSP0");  // auto protocol
  //sendCmd("0100", 15000);  // first request triggers K-line bus init, can take several seconds
  return true;
}

// ---------- UI ----------
void label(const char* t, int x, int y, uint16_t col) {
  gfx->setTextColor(col, BLACK);
  gfx->setTextSize(2);
  gfx->setCursor(x, y);
  gfx->print(t);
}

void drawStatic() {
  gfx->fillScreen(BLACK);
  label("RPM",  102, 24,  DARKGREY);
  label("km/h", 96,  136, DARKGREY);
  label("THR",  52,  158, DARKGREY);
  label("COOL", 146, 158, DARKGREY);
}

void value(const char* txt, int x, int y, int size, uint16_t col) {
  gfx->setTextColor(col, BLACK);  // bg colour overwrites old digits, no flicker
  gfx->setTextSize(size);
  gfx->setCursor(x, y);
  gfx->print(txt);
}

void showRpm(int rpm)   { char b[8]; snprintf(b, sizeof(b), "%4d", rpm);   value(b, 72,  44,  4, rpm > 5500 ? RED : WHITE); }
void showSpeed(int kmh) { char b[8]; snprintf(b, sizeof(b), "%3d", kmh);   value(b, 57,  78,  7, GREEN); }
void showThr(int pct)   { char b[8]; snprintf(b, sizeof(b), "%3d%%", pct); value(b, 34,  176, 3, CYAN); }
void showCool(int c)    { char b[8]; snprintf(b, sizeof(b), "%3dC", c);    value(b, 132, 176, 3, c > 105 ? RED : ORANGE); }

// ---------- main ----------
void setup() {
  pinMode(PIN_BL, OUTPUT);
  digitalWrite(PIN_BL, HIGH);
  gfx->begin();
  SerialBT.begin("ESP32-gauge", true);  // true = master
  while (!connectObd()) delay(1000);
  drawStatic();
}

void loop() {
  if (!SerialBT.connected()) {
    while (!connectObd()) delay(1000);
    drawStatic();
  }
// ============ CALCULATIONS ==========
  int a, b;
  if (queryPid("010C", "410C", a, b)) showRpm(((a * 256) + b) / 4);
  if (queryPid("010D", "410D", a, b)) showSpeed(a);
  if (queryPid("0111", "4111", a, b)) showThr(a * 100 / 255);
  if (queryPid("0105", "4105", a, b)) showCool(a - 40);
}
