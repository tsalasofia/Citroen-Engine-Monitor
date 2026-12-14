//test test test
// WOKWI UI PREVIEW SKETCH
// =====================================================
#include <Arduino_GFX_Library.h>

// LCD pins - ESP32 LEFT SIDE ONLY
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

// GC9A01 driver - REAL WAVESHARE DISPLAY
Arduino_GFX *gfx =
  new Arduino_GC9A01(bus, PIN_RST, 0, true);

// Round screen geometry (Waveshare 1.28" is 240x240)
const int CENTER_X = 120;
const int CENTER_Y = 120;
const int RADIUS   = 118;

// Simulated telemetry variables
int rpm = 850;
int rpmStep = 140;
int speedKmh = 0;
int coolantTemp = 88;
float batteryVolt = 14.1;

void drawStaticGaugeFace() {
  gfx->fillScreen(RGB565_BLACK);

  // Outer rings representing the 240x240 round Waveshare screen
  gfx->drawCircle(CENTER_X, CENTER_Y, RADIUS, RGB565_DARKGREY);
  gfx->drawCircle(CENTER_X, CENTER_Y, RADIUS - 3, RGB565_CYAN);

  // Header status badge
  gfx->setTextSize(1);
  gfx->setTextColor(RGB565_GREEN);
  gfx->setCursor(92, 24);
  gfx->print("OBD2 LINKED");

  // Horizontal divider lines
  gfx->drawFastHLine(35, 98, 170, RGB565_DARKGREY);
  gfx->drawFastHLine(35, 162, 170, RGB565_DARKGREY);

  // Static labels
  gfx->setTextColor(RGB565_LIGHTGREY);
  gfx->setTextSize(1);

  gfx->setCursor(108, 84);
  gfx->print("RPM");

  gfx->setCursor(103, 148);
  gfx->print("KM/H");

  gfx->setCursor(52, 172);
  gfx->print("COOLANT");

  gfx->setCursor(142, 172);
  gfx->print("BATTERY");
}

void updateTelemetry(int currentRpm, int currentSpeed, int tempC, float volts) {
  // 1. Update RPM (and color shifts to red near redline)
  gfx->fillRect(55, 45, 130, 34, RGB565_BLACK);
  gfx->setTextSize(4);
  if (currentRpm > 5500) {
    gfx->setTextColor(RGB565_RED);
  } else if (currentRpm > 4000) {
    gfx->setTextColor(RGB565_YELLOW);
  } else {
    gfx->setTextColor(RGB565_WHITE);
  }
  // Center-align roughly
  int rpmX = (currentRpm >= 1000) ? 72 : 84;
  gfx->setCursor(rpmX, 46);
  gfx->print(currentRpm);

  // 2. Update Speed
  gfx->fillRect(65, 108, 110, 34, RGB565_BLACK);
  gfx->setTextSize(4);
  gfx->setTextColor(RGB565_CYAN);
  int speedX = (currentSpeed >= 100) ? 84 : (currentSpeed >= 10 ? 96 : 108);
  gfx->setCursor(speedX, 110);
  gfx->print(currentSpeed);

  // 3. Update Coolant Temp & Battery Voltage
  gfx->fillRect(45, 185, 150, 22, RGB565_BLACK);
  gfx->setTextSize(2);

  gfx->setTextColor(tempC > 105 ? RGB565_RED : RGB565_ORANGE);
  gfx->setCursor(52, 186);
  gfx->print(tempC);
  gfx->print("C");

  gfx->setTextColor(RGB565_GREEN);
  gfx->setCursor(135, 186);
  gfx->print(volts, 1);
  gfx->print("V");
}

void setup() {
  Serial.begin(115200);

  pinMode(PIN_BL, OUTPUT);
  digitalWrite(PIN_BL, HIGH);

  gfx->begin();
  drawStaticGaugeFace();
}

void loop() {
  // Simulate revving engine up and down 
  rpm += rpmStep;
  if (rpm >= 6400) {
    rpm = 6400;
    rpmStep = -180;
  } else if (rpm <= 850) {
    rpm = 850;
    rpmStep = 140;
  }

  // Derive simulated speed and slight temperature/voltage changes
  speedKmh = map(rpm, 850, 6400, 0, 145);
  coolantTemp = (rpm > 4500) ? 92 : 88;
  batteryVolt = (rpm > 1200) ? 14.2 : 13.8;

  updateTelemetry(rpm, speedKmh, coolantTemp, batteryVolt);

  delay(120);
}
