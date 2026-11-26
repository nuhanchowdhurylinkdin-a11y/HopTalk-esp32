#pragma once

#include <Arduino.h>
#include <BLECharacteristic.h>

class PacketManager;
class UserRegistry;

// Owns the BLE service and routes phone data to the packet and user managers.
class BleGateway
{
public:
  void begin(PacketManager &packets, UserRegistry &users);
  void sendToPhone(const uint8_t *data, size_t length);
  void setConnected(bool connected);

private:
  volatile bool connected_ = false;
  BLECharacteristic *txCharacteristic_ = nullptr;
};
