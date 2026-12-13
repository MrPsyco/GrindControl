#include "profile_store.h"
#include "board_crowpanel21.h"
#include "config.h"
#include "servo42c.h"

#include <ArduinoJson.h>
#include <Preferences.h>
#include <math.h>

namespace {
constexpr size_t MAX_PROFILES = 20;
constexpr size_t MAX_NAME_LEN = 24;
constexpr size_t MAX_NOTE_LEN = 32;

Preferences gPrefs;
std::vector<BeanProfile> gProfiles;
int gActiveIndex = 0;
uint32_t gRevision = 1;
uint32_t gNextIdNum = 4;

float sanitizeGrind(float val) {
  float clamped = constrain(val, GrinderMechanics::MIN_SETTING, Servo42C::getMaxSetting());
  return roundf(clamped * 10.0f) / 10.0f;
}

String sanitizeText(const String &raw, size_t maxLen) {
  String s = raw;
  s.trim();
  if (s.length() > maxLen) {
    s = s.substring(0, maxLen);
  }
  return s;
}

String sanitizeId(const String &raw) {
  String out;
  for (size_t i = 0; i < raw.length() && out.length() < 16; ++i) {
    const char c = raw.charAt(i);
    if ((c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') ||
        (c >= '0' && c <= '9') || c == '_' || c == '-') {
      out += c;
    }
  }
  return out;
}

void saveToNvs() {
  JsonDocument doc;
  JsonArray arr = doc.to<JsonArray>();
  for (const auto &p : gProfiles) {
    JsonObject obj = arr.add<JsonObject>();
    obj["id"] = p.id;
    obj["name"] = p.name;
    obj["grind"] = p.grind;
    obj["note"] = p.note;
    obj["gm"] = p.gmProfileId;
  }

  String json;
  serializeJson(doc, json);

  BoardCrowPanel::beginFlashWrite();
  gPrefs.begin("cf64v-beans", false);
  gPrefs.putString("list", json);
  gPrefs.putInt("active", gActiveIndex);
  gPrefs.putUInt("nextid", gNextIdNum);
  gPrefs.end();
  BoardCrowPanel::endFlashWrite();

  gRevision++;
}

void seedDefaults() {
  gProfiles.clear();
  gProfiles.push_back({"b1", "Kimbo Espresso", 14.0f, "Espresso", ""});
  gProfiles.push_back({"b2", "Hausmischung", 16.5f, "Lungo", ""});
  gProfiles.push_back({"b3", "Filter Bohne", 55.0f, "Filter", ""});
  gActiveIndex = 0;
  gNextIdNum = 4;
  saveToNvs();
}

void updateNextIdCounterFromProfiles() {
  uint32_t maxNum = 3;
  for (const auto &p : gProfiles) {
    if (p.id.startsWith("b")) {
      long num = p.id.substring(1).toInt();
      if (num > static_cast<long>(maxNum)) {
        maxNum = static_cast<uint32_t>(num);
      }
    }
  }
  if (gNextIdNum <= maxNum) {
    gNextIdNum = maxNum + 1;
  }
}

bool idExists(const String &id) {
  for (const auto &p : gProfiles) {
    if (p.id == id) {
      return true;
    }
  }
  return false;
}

String generateUniqueId() {
  String candidate;
  do {
    candidate = "b" + String(gNextIdNum++);
  } while (idExists(candidate));
  return candidate;
}
} // namespace

namespace ProfileStore {

void begin() {
  gPrefs.begin("cf64v-beans", false);
  String json = gPrefs.getString("list", "");
  gActiveIndex = gPrefs.getInt("active", 0);
  gNextIdNum = gPrefs.getUInt("nextid", 4);
  gPrefs.end();

  gProfiles.clear();
  if (json.length() > 0) {
    JsonDocument doc;
    if (deserializeJson(doc, json) == DeserializationError::Ok && doc.is<JsonArray>()) {
      JsonArray arr = doc.as<JsonArray>();
      for (JsonObject obj : arr) {
        if (gProfiles.size() >= MAX_PROFILES) {
          break;
        }
        String id = obj["id"] | "";
        String name = sanitizeText(obj["name"] | "", MAX_NAME_LEN);
        if (id.isEmpty() || name.isEmpty()) {
          continue;
        }
        BeanProfile p;
        p.id = id;
        p.name = name;
        p.grind = sanitizeGrind(obj["grind"] | 14.0f);
        p.note = sanitizeText(obj["note"] | "", MAX_NOTE_LEN);
        p.gmProfileId = sanitizeText(obj["gm"] | "", 24);
        gProfiles.push_back(p);
      }
    }
  }

  if (gProfiles.empty()) {
    seedDefaults();
  } else {
    updateNextIdCounterFromProfiles();
    if (gActiveIndex < 0 || gActiveIndex >= static_cast<int>(gProfiles.size())) {
      gActiveIndex = 0;
      gPrefs.begin("cf64v-beans", false);
      gPrefs.putInt("active", gActiveIndex);
      gPrefs.end();
    }
    gRevision++;
  }

  Serial.printf("[PROF] Loaded %u bean profiles (active=%d: %s @ %.1f)\n",
                static_cast<unsigned>(gProfiles.size()),
                gActiveIndex,
                gProfiles[gActiveIndex].name.c_str(),
                gProfiles[gActiveIndex].grind);
}

const std::vector<BeanProfile> &getAll() {
  return gProfiles;
}

int getActiveIndex() {
  return gActiveIndex;
}

const BeanProfile *getActive() {
  if (gProfiles.empty()) {
    return nullptr;
  }
  if (gActiveIndex < 0 || gActiveIndex >= static_cast<int>(gProfiles.size())) {
    return &gProfiles[0];
  }
  return &gProfiles[gActiveIndex];
}

uint32_t getRevision() {
  return gRevision;
}

bool selectByIndex(int idx) {
  if (idx < 0 || idx >= static_cast<int>(gProfiles.size())) {
    return false;
  }
  if (idx == gActiveIndex) {
    return true;
  }
  gActiveIndex = idx;
  BoardCrowPanel::beginFlashWrite();
  gPrefs.begin("cf64v-beans", false);
  gPrefs.putInt("active", gActiveIndex);
  gPrefs.end();
  BoardCrowPanel::endFlashWrite();
  gRevision++;
  return true;
}

bool selectById(const String &id) {
  for (size_t i = 0; i < gProfiles.size(); ++i) {
    if (gProfiles[i].id == id) {
      return selectByIndex(static_cast<int>(i));
    }
  }
  return false;
}

int cycleNext() {
  if (gProfiles.empty()) {
    return 0;
  }
  int next = (gActiveIndex + 1) % static_cast<int>(gProfiles.size());
  selectByIndex(next);
  return next;
}

bool addOrUpdate(const String &id, const String &name, float grind, const String &note, const String &gmProfileId, String *outId) {
  String cleanName = sanitizeText(name, MAX_NAME_LEN);
  if (cleanName.isEmpty()) {
    return false;
  }
  float cleanGrind = sanitizeGrind(grind);
  String cleanNote = sanitizeText(note, MAX_NOTE_LEN);
  String cleanGm = sanitizeText(gmProfileId, 24);

  String cleanId = sanitizeId(id);
  if (cleanId.length() > 0) {
    for (auto &p : gProfiles) {
      if (p.id == cleanId) {
        p.name = cleanName;
        p.grind = cleanGrind;
        p.note = cleanNote;
        p.gmProfileId = cleanGm;
        if (outId != nullptr) {
          *outId = p.id;
        }
        saveToNvs();
        return true;
      }
    }
  }

  if (gProfiles.size() >= MAX_PROFILES) {
    return false;
  }

  String newId = cleanId.length() > 0 ? cleanId : generateUniqueId();
  if (idExists(newId)) {
    newId = generateUniqueId();
  }
  gProfiles.push_back({newId, cleanName, cleanGrind, cleanNote, cleanGm});
  if (outId != nullptr) {
    *outId = newId;
  }
  saveToNvs();
  return true;
}

bool removeById(const String &id) {
  if (gProfiles.size() <= 1) {
    return false;
  }
  for (size_t i = 0; i < gProfiles.size(); ++i) {
    if (gProfiles[i].id == id) {
      gProfiles.erase(gProfiles.begin() + i);
      int removedIdx = static_cast<int>(i);
      if (gActiveIndex > removedIdx) {
        gActiveIndex--;
      } else if (gActiveIndex >= static_cast<int>(gProfiles.size())) {
        gActiveIndex = static_cast<int>(gProfiles.size()) - 1;
      }
      if (gActiveIndex < 0) {
        gActiveIndex = 0;
      }
      saveToNvs();
      return true;
    }
  }
  return false;
}

bool updateActiveGrind(float grind) {
  if (gProfiles.empty()) {
    return false;
  }
  if (gActiveIndex < 0 || gActiveIndex >= static_cast<int>(gProfiles.size())) {
    gActiveIndex = 0;
  }
  gProfiles[gActiveIndex].grind = sanitizeGrind(grind);
  saveToNvs();
  return true;
}

} // namespace ProfileStore
