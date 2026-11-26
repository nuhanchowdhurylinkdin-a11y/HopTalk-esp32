#include "BleGateway.h"

#include <BLE2902.h>
#include <BLEDevice.h>
#include <BLEServer.h>
#include <BLEUtils.h>
#include <vector>

#include "PacketManager.h"
#include "ProjectConfig.h"
#include "UserRegistry.h"

namespace
{
  class ServerCallbacks : public BLEServerCallbacks
  {
  public:
    explicit ServerCallbacks(BleGateway &gateway) : gateway_(gateway) {}

    void onConnect(BLEServer *server) override
    {
      (void)server;
      gateway_.setConnected(true);
      Serial.println("BLE client connected");
    }

    void onDisconnect(BLEServer *server) override
    {
      (void)server;
      gateway_.setConnected(false);
      Serial.println("BLE client disconnected");
      delay(500);
      BLEDevice::startAdvertising();
      Serial.println("Advertising restarted");
    }

  private:
    BleGateway &gateway_;
  };

  class RxCallbacks : public BLECharacteristicCallbacks
  {
  public:
    RxCallbacks(PacketManager &packets, UserRegistry &users)
        : packets_(packets), users_(users) {}

    void onWrite(BLECharacteristic *characteristic) override
    {
      uint8_t *data = characteristic->getData();
      const size_t length = characteristic->getLength();
      if (length == 0)
        return;

      if (data[0] == 0x01 || data[0] == 0x02)
      {
        handleMessagePacket(data, length);
        return;
      }

      users_.handleBleWrite(characteristic->getValue());
    }

  private:
    void handleMessagePacket(const uint8_t *data, size_t length)
    {
      if (length < ProjectConfig::MIN_PACKET_SIZE)
      {
        Serial.println("LoRa packet too short");
        return;
      }
      if (length > ProjectConfig::MAX_PACKET_SIZE)
      {
        Serial.println("Packet too big");
        return;
      }

      const std::vector<uint8_t> packet(data, data + length);
      const PacketStatus result = packets_.queueIfNew(packet);
      if (result == PacketStatus::Added)
        Serial.printf("Queued packet from phone: %u bytes\n", (unsigned)length);
      else if (result == PacketStatus::Duplicate)
        Serial.println("Duplicate packet from phone, ignored");
      else
        Serial.println("Queue or duplicate cache full, packet dropped");
    }

    PacketManager &packets_;
    UserRegistry &users_;
  };
} // namespace

void BleGateway::begin(PacketManager &packets, UserRegistry &users)
{
  BLEDevice::init("HopTalk-GW");
  Serial.println("BLE initialized as HopTalk-GW");
  BLEDevice::setMTU(247);

  BLEServer *server = BLEDevice::createServer();
  server->setCallbacks(new ServerCallbacks(*this));
  BLEService *service = server->createService(ProjectConfig::BLE_SERVICE_UUID);

  BLECharacteristic *rxCharacteristic = service->createCharacteristic(
      ProjectConfig::BLE_RX_UUID,
      BLECharacteristic::PROPERTY_WRITE | BLECharacteristic::PROPERTY_WRITE_NR);
  rxCharacteristic->setCallbacks(new RxCallbacks(packets, users));

  txCharacteristic_ = service->createCharacteristic(
      ProjectConfig::BLE_TX_UUID, BLECharacteristic::PROPERTY_NOTIFY);
  txCharacteristic_->addDescriptor(new BLE2902());

  service->start();
  Serial.println("BLE service started");

  BLEAdvertising *advertising = BLEDevice::getAdvertising();
  advertising->addServiceUUID(ProjectConfig::BLE_SERVICE_UUID);
  advertising->setScanResponse(true);
  BLEDevice::startAdvertising();
  Serial.println("Advertising started; waiting for a phone connection");
}

void BleGateway::sendToPhone(const uint8_t *data, size_t length)
{
  if (!connected_)
  {
    Serial.println("No phone connected!");
    return;
  }

  if (length == 0 || length > 244)
  {
    Serial.println("Cannot send: bad size");
    return;
  }

  txCharacteristic_->setValue((uint8_t *)data, length);
  txCharacteristic_->notify();
  Serial.printf("Sent to phone: %u bytes\n", (unsigned)length);
}

void BleGateway::setConnected(bool connected)
{
  connected_ = connected;
}
