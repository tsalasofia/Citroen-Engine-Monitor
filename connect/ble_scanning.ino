#include <BLEDevice.h>
#include <BLEScan.h>
#include <BLEAdvertisedDevice.h>

BLEScan* pBLEScan;

void setup() {
  Serial.begin(115200);

  BLEDevice::init("");

  pBLEScan = BLEDevice::getScan();
  pBLEScan->setActiveScan(true);

  Serial.println("Searching for OBD devices...");

  BLEScanResults* results = pBLEScan->start(10, false);

  for (int i = 0; i < results->getCount(); i++) {
    BLEAdvertisedDevice device = results->getDevice(i);

    Serial.println("----------------------");

    Serial.print("NAME: ");
    Serial.println(device.getName().c_str());

    Serial.print("ADDRESS: ");
    Serial.println(device.getAddress().toString().c_str());
  }

  pBLEScan->clearResults();
}

void loop() {
}
