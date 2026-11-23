#pragma once

#include <Arduino.h>
#include <vector>

struct BeanProfile {
  String id;
  String name;
  float grind = 14.0f;
  String note;
  String gmProfileId;
};

namespace ProfileStore {
void begin();

const std::vector<BeanProfile> &getAll();
int getActiveIndex();
const BeanProfile *getActive();
uint32_t getRevision();

bool selectByIndex(int idx);
bool selectById(const String &id);
int cycleNext();

bool addOrUpdate(const String &id, const String &name, float grind, const String &note, const String &gmProfileId, String *outId = nullptr);
bool removeById(const String &id);
bool updateActiveGrind(float grind);
} // namespace ProfileStore
