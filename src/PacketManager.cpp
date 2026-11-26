#include "PacketManager.h"
#include "ProjectConfig.h"

void PacketManager::begin()
{
  mutex_ = xSemaphoreCreateMutex();
}

PacketStatus PacketManager::queueIfNew(const std::vector<uint8_t> &packet)
{
  const uint32_t now = millis();
  xSemaphoreTake(mutex_, portMAX_DELAY);
  pruneExpiredLocked(now);

  if (isRememberedLocked(packet))
  {
    xSemaphoreGive(mutex_);
    return PacketStatus::Duplicate;
  }

  if (seenPackets_.size() >= ProjectConfig::MAX_SEEN_PACKETS ||
      outgoingQueue_.size() >= ProjectConfig::MAX_QUEUE)
  {
    xSemaphoreGive(mutex_);
    return PacketStatus::Full;
  }

  seenPackets_.push_back({packet, now});
  outgoingQueue_.push_back(packet);
  xSemaphoreGive(mutex_);
  return PacketStatus::Added;
}

PacketStatus PacketManager::rememberIfNew(const std::vector<uint8_t> &packet)
{
  const uint32_t now = millis();
  xSemaphoreTake(mutex_, portMAX_DELAY);
  pruneExpiredLocked(now);

  if (isRememberedLocked(packet))
  {
    xSemaphoreGive(mutex_);
    return PacketStatus::Duplicate;
  }

  if (seenPackets_.size() >= ProjectConfig::MAX_SEEN_PACKETS)
  {
    xSemaphoreGive(mutex_);
    return PacketStatus::Full;
  }

  seenPackets_.push_back({packet, now});
  xSemaphoreGive(mutex_);
  return PacketStatus::Added;
}

bool PacketManager::copyNext(std::vector<uint8_t> &packet)
{
  xSemaphoreTake(mutex_, portMAX_DELAY);
  if (outgoingQueue_.empty())
  {
    xSemaphoreGive(mutex_);
    return false;
  }

  packet = outgoingQueue_.front();
  xSemaphoreGive(mutex_);
  return true;
}

void PacketManager::removeNext()
{
  xSemaphoreTake(mutex_, portMAX_DELAY);
  if (!outgoingQueue_.empty())
    outgoingQueue_.erase(outgoingQueue_.begin());
  xSemaphoreGive(mutex_);
}

void PacketManager::cleanupExpired()
{
  const uint32_t now = millis();
  if ((uint32_t)(now - lastCleanupMs_) < 1000)
    return;

  xSemaphoreTake(mutex_, portMAX_DELAY);
  pruneExpiredLocked(now);
  xSemaphoreGive(mutex_);
  lastCleanupMs_ = now;
}

void PacketManager::pruneExpiredLocked(uint32_t now)
{
  for (auto it = seenPackets_.begin(); it != seenPackets_.end();)
  {
    if ((uint32_t)(now - it->seenAt) >= ProjectConfig::SEEN_PACKET_TTL_MS)
      it = seenPackets_.erase(it);
    else
      ++it;
  }
}

bool PacketManager::isRememberedLocked(const std::vector<uint8_t> &packet) const
{
  for (const SeenPacket &seen : seenPackets_)
  {
    if (seen.bytes == packet)
      return true;
  }
  return false;
}
