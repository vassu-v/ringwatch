// Bluetooth LE time sync. The watch advertises as "Ringwatch" with one service and one
// characteristic. Anything that can write to it can set the time:
//
//   6 bytes  uint32 UTC seconds (little-endian) + int16 timezone in minutes (little-endian)
//            -> what tools/sync.html sends (one tap from Chrome)
//   text "9:17"            -> sets local time, keeps timezone   (nRF Connect app, by hand)
//   text "1733300000,330"  -> UTC seconds + timezone minutes
//
// Reading the characteristic returns the watch's current time as text, e.g. "9:17 UTC+330".
// No pairing or security yet: anyone nearby could change the time. Fine for the desk build.
#pragma once
#include <BLEDevice.h>
#include <BLEServer.h>
#include <BLEUtils.h>
#include <string.h>
#include "clock.h"

#define RW_SERVICE_UUID "8f1d0000-6b2a-4c6e-9a51-2f6e5c7a9b10"
#define RW_TIME_UUID    "8f1d0001-6b2a-4c6e-9a51-2f6e5c7a9b10"

static volatile bool bleSynced = false;     // set by the BLE task, cleared by loop()

class RwTimeCallbacks : public BLECharacteristicCallbacks {
  void onWrite(BLECharacteristic *c) override {
    auto v = c->getValue();                  // std::string (core 2.x) or String (core 3.x)
    const size_t n = v.length();
    const uint8_t *p = (const uint8_t *)v.c_str();

    if (n == 6) {
      const uint32_t utc = p[0] | (p[1] << 8) | (p[2] << 16) | ((uint32_t)p[3] << 24);
      const int16_t tz = (int16_t)(p[4] | (p[5] << 8));
      applyTz(tz);
      setUtc((time_t)utc);
    } else {
      char buf[32];
      const size_t k = n < sizeof buf - 1 ? n : sizeof buf - 1;
      memcpy(buf, p, k);
      buf[k] = 0;
      int h, m, tz;
      long e;
      if (sscanf(buf, "%d:%d", &h, &m) == 2 && h >= 0 && h < 24 && m >= 0 && m < 60) setLocalHM(h, m);
      else if (sscanf(buf, "%ld,%d", &e, &tz) == 2) { applyTz(tz); setUtc((time_t)e); }
      else if (sscanf(buf, "%ld", &e) == 1 && e > 100000) setUtc((time_t)e);
      else return;                           // not a time we understand: ignore
    }
    bleSynced = true;
  }

  void onRead(BLECharacteristic *c) override {
    int h, m;
    localHM(h, m);
    char b[24];
    snprintf(b, sizeof b, "%d:%02d UTC%+d", h, m, tzMinutes);
    c->setValue((uint8_t *)b, strlen(b));
  }
};

static volatile bool bleConnected = false;  // the watch stays awake while a phone is connected

class RwServerCallbacks : public BLEServerCallbacks {
  void onConnect(BLEServer *) override { bleConnected = true; }
  void onDisconnect(BLEServer *) override {
    bleConnected = false;
    BLEDevice::startAdvertising();          // stay findable
  }
};

static void bleBegin() {
  BLEDevice::init("Ringwatch");
  BLEServer *srv = BLEDevice::createServer();
  srv->setCallbacks(new RwServerCallbacks());
  BLEService *svc = srv->createService(RW_SERVICE_UUID);
  BLECharacteristic *ch = svc->createCharacteristic(
      RW_TIME_UUID, BLECharacteristic::PROPERTY_READ | BLECharacteristic::PROPERTY_WRITE);
  ch->setCallbacks(new RwTimeCallbacks());
  svc->start();
  BLEAdvertising *adv = BLEDevice::getAdvertising();
  adv->addServiceUUID(RW_SERVICE_UUID);
  adv->setScanResponse(true);
  BLEDevice::startAdvertising();
}
