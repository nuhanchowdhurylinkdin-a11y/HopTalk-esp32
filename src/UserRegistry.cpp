#include "UserRegistry.h"

void UserRegistry::begin()
{
  mutex_ = xSemaphoreCreateMutex();
}

bool UserRegistry::isValidId(const String &id) const
{
  if (id.length() != 16)
    return false;

  for (int i = 0; i < id.length(); i++)
  {
    const char ch = id[i];
    const bool isHex =
        (ch >= '0' && ch <= '9') ||
        (ch >= 'a' && ch <= 'f') ||
        (ch >= 'A' && ch <= 'F');
    if (!isHex)
      return false;
  }
  return true;
}

bool UserRegistry::containsId(const std::vector<String> &ids, const String &id) const
{
  for (const String &entry : ids)
  {
    if (entry == id)
      return true;
  }
  return false;
}

bool UserRegistry::containsReceiver(const uint8_t *idBytes)
{
  String id;
  for (int i = 0; i < 8; i++)
  {
    if (idBytes[i] < 16)
      id += "0";
    id += String(idBytes[i], HEX);
  }

  xSemaphoreTake(mutex_, portMAX_DELAY);
  bool found = false;
  for (const String &activeId : activeIds_)
  {
    if (activeId.equalsIgnoreCase(id))
    {
      found = true;
      break;
    }
  }
  xSemaphoreGive(mutex_);
  return found;
}

void UserRegistry::handleBleWrite(const String &value)
{
  if (value.length() == 0)
    return;

  if (value.length() == 1 && (uint8_t)value[0] == 0xF0)
  {
    stagedIds_.clear();
    receivingSnapshot_ = true;
    Serial.println("User ID snapshot started");
    return;
  }

  if (value.length() == 1 && (uint8_t)value[0] == 0xF1)
  {
    if (!receivingSnapshot_)
      return;

    xSemaphoreTake(mutex_, portMAX_DELAY);
    activeIds_ = stagedIds_;
    const size_t count = activeIds_.size();
    xSemaphoreGive(mutex_);

    for (const String &id : stagedIds_)
      Serial.printf("  in list: %s\n", id.c_str());

    stagedIds_.clear();
    receivingSnapshot_ = false;
    Serial.printf("User ID snapshot committed: %u IDs\n", (unsigned)count);
    return;
  }

  if (receivingSnapshot_)
  {
    const String id(value.c_str());
    if (!isValidId(id))
    {
      Serial.println("Invalid ID prefix in snapshot");
      return;
    }

    if (!containsId(stagedIds_, id))
      stagedIds_.push_back(id);
    return;
  }

  const uint8_t operation = (uint8_t)value[0];
  const String id(value.substring(1).c_str());
  if (!isValidId(id))
    return;

  if (operation == 0xA1)
  {
    xSemaphoreTake(mutex_, portMAX_DELAY);
    const bool exists = containsId(activeIds_, id);
    if (!exists)
      activeIds_.push_back(id);
    xSemaphoreGive(mutex_);

    if (exists)
      Serial.printf("ID already in list: %s\n", id.c_str());
    else
      Serial.printf("ID added: %s\n", id.c_str());
  }
  else if (operation == 0xA2)
  {
    bool removed = false;
    xSemaphoreTake(mutex_, portMAX_DELAY);
    for (auto it = activeIds_.begin(); it != activeIds_.end(); ++it)
    {
      if (*it == id)
      {
        activeIds_.erase(it);
        removed = true;
        break;
      }
    }
    xSemaphoreGive(mutex_);

    if (removed)
      Serial.printf("ID removed: %s\n", id.c_str());
    else
      Serial.printf("ID to remove was not found: %s\n", id.c_str());
  }
  else
  {
    Serial.printf("Unknown ID operation: 0x%02X\n", operation);
  }
}
