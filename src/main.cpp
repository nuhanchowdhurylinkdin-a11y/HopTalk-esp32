#include <Arduino.h>

#include "BleGateway.h"
#include "LoRaRelay.h"
#include "PacketManager.h"
#include "UserRegistry.h"

namespace
{
  PacketManager packetManager;
  UserRegistry userRegistry;
  BleGateway bleGateway;
  LoRaRelay loraRelay(packetManager, userRegistry, bleGateway);
} // namespace

void setup()
{
  Serial.begin(115200);
  delay(1000);
  pinMode(32, OUTPUT);
  Serial.println();
  Serial.println("HopTalk starting...");

  packetManager.begin();
  userRegistry.begin();

  if (!loraRelay.begin())
  {
    Serial.println("LoRa init FAILED. Check wiring.");
    digitalWrite(32, HIGH);
    while (true)
      delay(1000);
  }

  bleGateway.begin(packetManager, userRegistry);
}

void loop()
{
  loraRelay.handleReceive();
  loraRelay.handleTransmit();
  packetManager.cleanupExpired();
  delay(1);
}
