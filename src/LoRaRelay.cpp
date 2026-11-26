#include "LoRaRelay.h"

#include <LoRa.h>
#include <SPI.h>
#include <vector>

#include "BleGateway.h"
#include "PacketManager.h"
#include "ProjectConfig.h"
#include "UserRegistry.h"

LoRaRelay::LoRaRelay(PacketManager &packets, UserRegistry &users, BleGateway &ble)
    : packets_(packets), users_(users), ble_(ble)
{
}

bool LoRaRelay::begin()
{
  LoRa.setPins(ProjectConfig::LORA_SS, ProjectConfig::LORA_RST, ProjectConfig::LORA_DIO0);
  if (!LoRa.begin(ProjectConfig::LORA_FREQ))
    return false;

  LoRa.setSpreadingFactor(7);
  LoRa.setSignalBandwidth(125E3);
  LoRa.setCodingRate4(5);
  LoRa.enableCrc();
  LoRa.receive();
  Serial.println("LoRa init OK");
  return true;
}

void LoRaRelay::handleReceive()
{
  const int packetSize = LoRa.parsePacket();
  if (packetSize <= 0)
    return;

  uint8_t buffer[256];
  int length = 0;
  while (LoRa.available() && length < (int)sizeof(buffer))
    buffer[length++] = LoRa.read();

  Serial.printf("LoRa RX: %d bytes, RSSI %d\n", length, LoRa.packetRssi());

  if (length < (int)ProjectConfig::MIN_PACKET_SIZE ||
      length > (int)ProjectConfig::MAX_PACKET_SIZE ||
      (buffer[0] != 0x01 && buffer[0] != 0x02))
    return;

  const std::vector<uint8_t> packet(buffer, buffer + length);
  const uint8_t *receiverId = buffer + ProjectConfig::RECEIVER_ID_OFFSET;
  if (users_.containsReceiver(receiverId))
  {
    const PacketStatus result = packets_.rememberIfNew(packet);
    if (result == PacketStatus::Added)
      ble_.sendToPhone(buffer, length);
    else if (result == PacketStatus::Duplicate)
      Serial.println("Duplicate LoRa packet, ignored");
    else
      Serial.println("Duplicate cache full, packet dropped");
    return;
  }

  const PacketStatus result = packets_.queueIfNew(packet);
  if (result == PacketStatus::Added)
    Serial.printf("Queued packet for relay: %u bytes\n", (unsigned)length);
  else if (result == PacketStatus::Duplicate)
    Serial.println("Duplicate LoRa packet, ignored");
  else
    Serial.println("Queue or duplicate cache full, relay dropped");
}

void LoRaRelay::handleTransmit()
{
  if (millis() < nextTxAllowed_)
    return;

  std::vector<uint8_t> packet;
  if (!packets_.copyNext(packet))
    return;

  if (LoRa.rssi() > ProjectConfig::BUSY_RSSI_DBM &&
      busyRetries_ < ProjectConfig::MAX_BUSY_RETRIES)
  {
    busyRetries_++;
    nextTxAllowed_ = millis() + random(50, 300);
    return;
  }
  busyRetries_ = 0;

  LoRa.beginPacket();
  LoRa.write(packet.data(), packet.size());
  LoRa.endPacket();
  LoRa.receive();

  packets_.removeNext();
  Serial.printf("LoRa TX %u bytes\n", (unsigned)packet.size());
  nextTxAllowed_ = millis() + random(50, 300);
}
