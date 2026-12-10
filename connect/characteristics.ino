//Discover the communication characteristics inside service FFF0 and identify their properties
#include <BLEDevice.h>
#include <BLEUtils.h>
#include <BLEScan.h>
#include <BLEClient.h>

static BLEUUID serviceUUID("FFF0");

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
    Serial.println("DEVICE NOT FOUND!");
    return;
  }

  BLEClient* client = BLEDevice::createClient();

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

  Serial.println("SERVICE FFF0 FOUND!");

  auto characteristics = service->getCharacteristics();

  for (auto it = characteristics->begin();
       it != characteristics->end(); ++it) {

    BLERemoteCharacteristic* characteristic = it->second;

    Serial.println("----------------------");

    Serial.print("UUID: ");
    Serial.println(characteristic->getUUID().toString().c_str());

    Serial.print("READ: ");
    Serial.println(characteristic->canRead());

    Serial.print("WRITE: ");
    Serial.println(characteristic->canWrite());

    Serial.print("NOTIFY: ");
    Serial.println(characteristic->canNotify());
  }

  delete target;
}

void loop() {
}
