#include <BLEDevice.h>
#include <BLEUtils.h>
#include <BLEScan.h>
#include <BLEClient.h>

static BLEUUID serviceUUID("FFF0");
static BLEUUID rxUUID("FFF1");
static BLEUUID txUUID("FFF2");

BLEClient* client;
BLERemoteCharacteristic* rxCharacteristic;
BLERemoteCharacteristic* txCharacteristic;

String responseBuffer = "";
bool responseReady = false;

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
    } else {
      responseBuffer += c;
    }
  }
}

void sendCommand(String command) {

  responseBuffer = "";
  responseReady = false;

  Serial.println();
  Serial.println("-----------------------------");
  Serial.print("COMMAND: ");
  Serial.println(command);

  Serial.println("WAITING FOR RESPONSE...");

  command += "\r";

  txCharacteristic->writeValue(
    (uint8_t*)command.c_str(),
    command.length(),
    false
  );

  unsigned long startTime = millis();

  while (!responseReady && millis() - startTime < 5000) {
    delay(10);
  }

  if (responseReady) {
    Serial.println();
    Serial.println("ELM327 COMPLETE RESPONSE:");
    Serial.println(responseBuffer);

    Serial.println("PROMPT RECEIVED: COMMAND COMPLETE");
  } else {
    Serial.println("TIMEOUT!");
  }
}

void setup() {

  Serial.begin(115200);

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
    return;
  }

  Serial.println("OBDBLE FOUND!");

  client = BLEDevice::createClient();

  Serial.println("Connecting...");

  if (!client->connect(target)) {
    Serial.println("CONNECTION FAILED!");
    return;
  }

  Serial.println("CONNECTED!");

  BLERemoteService* service =
      client->getService(serviceUUID);

  if (service == nullptr) {
    Serial.println("SERVICE NOT FOUND!");
    return;
  }

  rxCharacteristic = service->getCharacteristic(rxUUID);
  txCharacteristic = service->getCharacteristic(txUUID);

  if (rxCharacteristic == nullptr ||
      txCharacteristic == nullptr) {
    Serial.println("CHARACTERISTICS NOT FOUND!");
    return;
  }

  rxCharacteristic->registerForNotify(notifyCallback);

  Serial.println("NOTIFICATIONS ENABLED!");

  delay(500);

  Serial.println();
  Serial.println("INITIALIZING ELM327...");

  sendCommand("ATZ");
  delay(500);

  sendCommand("ATE0");
  delay(200);

  sendCommand("ATL0");
  delay(200);

  sendCommand("ATS0");
  delay(200);

  sendCommand("ATSP0");
  delay(500);

  Serial.println();
  Serial.println("INITIALIZATION COMPLETE!");

  sendCommand("010C");
  delay(200);

  sendCommand("0105");
  delay(200);

  sendCommand("010D");
  delay(200);

  sendCommand("0104");
}

void loop() {
}
