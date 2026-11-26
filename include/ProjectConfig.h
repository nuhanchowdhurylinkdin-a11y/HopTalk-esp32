#pragma once

#include <Arduino.h>

namespace ProjectConfig
{
constexpr char BLE_SERVICE_UUID[] = "BE28A6AE-FE7A-4394-8858-F48BD1D62026";
constexpr char BLE_RX_UUID[] = "4AF882CE-9582-4515-BEAB-1941400E169B";
constexpr char BLE_TX_UUID[] = "718CEFEA-4CE7-4A32-BC46-8C24BC97BD7E";

constexpr int LORA_SS = 5;
constexpr int LORA_RST = 14;
constexpr int LORA_DIO0 = 26;
constexpr long LORA_FREQ = 433E6;

constexpr size_t RECEIVER_ID_OFFSET = 17;
constexpr size_t MIN_PACKET_SIZE = 25;
constexpr size_t MAX_PACKET_SIZE = 200;
constexpr size_t MAX_QUEUE = 300;
constexpr size_t MAX_SEEN_PACKETS = 100;
constexpr uint32_t SEEN_PACKET_TTL_MS = 120000UL;
constexpr int BUSY_RSSI_DBM = -100;
constexpr int MAX_BUSY_RETRIES = 10;
} // namespace ProjectConfig
