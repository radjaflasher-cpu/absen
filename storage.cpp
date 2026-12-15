#include "storage.h"
#include <LittleFS.h>

static uint32_t tmpSeq = 0;

bool readJsonFile(const char* path, JsonDocument& doc) {
  if (!LittleFS.exists(path)) return false;
  File f = LittleFS.open(path, "r");
  if (!f) return false;
  DeserializationError err = deserializeJson(doc, f);
  f.close();
  return !err;
}

bool atomicWriteJson(const char* path, JsonDocument& doc) {
  String tmp = String(path) + ".tmp" + String(++tmpSeq);
  File f = LittleFS.open(tmp, "w");
  if (!f) return false;

  size_t written = serializeJson(doc, f);
  f.close();

  if (written == 0) { LittleFS.remove(tmp); return false; }

  if (LittleFS.exists(path)) LittleFS.remove(path);
  if (!LittleFS.rename(tmp, path)) { LittleFS.remove(tmp); return false; }
  return true;
}
