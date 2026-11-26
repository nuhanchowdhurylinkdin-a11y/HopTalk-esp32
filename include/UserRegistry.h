#pragma once

#include <Arduino.h>
#include <vector>

// Stores phone-managed user IDs and checks packet receiver IDs against them.
class UserRegistry
{
public:
  void begin();
  void handleBleWrite(const String &value);
  bool containsReceiver(const uint8_t *idBytes);

private:
  bool isValidId(const String &id) const;
  bool containsId(const std::vector<String> &ids, const String &id) const;

  SemaphoreHandle_t mutex_ = nullptr;
  std::vector<String> activeIds_;
  std::vector<String> stagedIds_;
  bool receivingSnapshot_ = false;
};
