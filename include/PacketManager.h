#pragma once

#include <Arduino.h>
#include <vector>

enum class PacketStatus
{
  Added,
  Duplicate,
  Full
};

// Holds packets waiting for LoRa transmission and suppresses recent duplicates.
class PacketManager
{
public:
  void begin();
  PacketStatus queueIfNew(const std::vector<uint8_t> &packet);
  PacketStatus rememberIfNew(const std::vector<uint8_t> &packet);
  bool copyNext(std::vector<uint8_t> &packet);
  void removeNext();
  void cleanupExpired();

private:
  struct SeenPacket
  {
    std::vector<uint8_t> bytes;
    uint32_t seenAt;
  };

  void pruneExpiredLocked(uint32_t now);
  bool isRememberedLocked(const std::vector<uint8_t> &packet) const;

  SemaphoreHandle_t mutex_ = nullptr;
  std::vector<std::vector<uint8_t>> outgoingQueue_;
  std::vector<SeenPacket> seenPackets_;
  uint32_t lastCleanupMs_ = 0;
};
