#pragma once

#include <Arduino.h>

class BleGateway;
class PacketManager;
class UserRegistry;

// Receives LoRa packets, delivers local ones, and relays packets for other users.
class LoRaRelay
{
public:
  LoRaRelay(PacketManager &packets, UserRegistry &users, BleGateway &ble);
  bool begin();
  void handleReceive();
  void handleTransmit();

private:
  PacketManager &packets_;
  UserRegistry &users_;
  BleGateway &ble_;
  uint32_t nextTxAllowed_ = 0;
  int busyRetries_ = 0;
};
