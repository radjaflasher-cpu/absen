#include "personnel.h"
#include "config.h"
#include "storage.h"
#include <vector>

static JsonDocument personnelDoc;
static SemaphoreHandle_t personnelMutex = nullptr;

void personnelBegin() {
  if (!personnelMutex) personnelMutex = xSemaphoreCreateRecursiveMutex();
}

void personnelLock() {
  if (personnelMutex) xSemaphoreTakeRecursive(personnelMutex, pdMS_TO_TICKS(1000));
}

void personnelUnlock() {
  if (personnelMutex) xSemaphoreGiveRecursive(personnelMutex);
}

JsonArray personnelArray() { return personnelDoc["personnel"].as<JsonArray>(); }

void loadPersonnel() {
  personnelLock();
  personnelDoc.clear();
  if (!readJsonFile(PERSONNEL_FILE, personnelDoc) || !personnelDoc["personnel"].is<JsonArray>()) {
    personnelDoc.clear();
    personnelDoc["personnel"].to<JsonArray>();
  }
  personnelUnlock();
}

bool savePersonnel() {
  personnelLock();
  bool ok = atomicWriteJson(PERSONNEL_FILE, personnelDoc);
  personnelUnlock();
  return ok;
}

String generateNextId() {
  personnelLock();
  int maxNum = 0;
  for (JsonObject item : personnelArray()) {
    const char* id = item["id"] | "";
    if (id[0] == 'P' || id[0] == 'p') {
      int n = atoi(id + 1);
      if (n > maxNum) maxNum = n;
    }
  }
  personnelUnlock();
  char b[10];
  snprintf(b, sizeof(b), "P%03d", maxNum + 1);
  return String(b);
}

bool findPersonByUid(const String& uid, String& outId, String& outName) {
  personnelLock();
  bool found = false;
  for (JsonObject item : personnelArray()) {
    for (JsonVariant u : item["uids"].as<JsonArray>()) {
      const char* raw = u.as<const char*>();
      if (!raw) continue;
      if (String(raw).equalsIgnoreCase(uid)) {
        outId = String(item["id"] | "");
        outName = String(item["name"] | "");
        found = true;
        break;
      }
    }
    if (found) break;
  }
  personnelUnlock();
  return found;
}

String findPersonIdByUid(const String& uid) {
  String id, name;
  return findPersonByUid(uid, id, name) ? id : String("");
}

String findPersonIdByName(const String& name) {
  String target = name; target.trim();
  if (target.length() == 0) return "";
  personnelLock();
  String result = "";
  for (JsonObject item : personnelArray()) {
    String n = String(item["name"] | ""); n.trim();
    if (n.equalsIgnoreCase(target)) { result = String(item["id"] | ""); break; }
  }
  personnelUnlock();
  return result;
}

String findUidOwnerId(const String& uid, const String& ignoreId) {
  personnelLock();
  String result = "";
  for (JsonObject item : personnelArray()) {
    String pid = String(item["id"] | "");
    if (ignoreId.length() > 0 && pid == ignoreId) continue;
    for (JsonVariant u : item["uids"].as<JsonArray>()) {
      const char* raw = u.as<const char*>();
      if (!raw) continue;
      if (String(raw).equalsIgnoreCase(uid)) { result = pid; break; }
    }
    if (result.length() > 0) break;
  }
  personnelUnlock();
  return result;
}

String collectAllPersonnelNames(const String& priorityName) {
  std::vector<String> names;
  String p = priorityName; p.trim();
  if (p.length() > 0) names.push_back(p);

  personnelLock();
  for (JsonObject item : personnelArray()) {
    String n = String(item["name"] | ""); n.trim();
    if (n.length() == 0) continue;
    bool dup = false;
    for (auto& e : names) if (e.equalsIgnoreCase(n)) { dup = true; break; }
    if (!dup) names.push_back(n);
  }
  personnelUnlock();

  String joined = "";
  for (size_t i = 0; i < names.size(); i++) {
    if (i) joined += ";";
    joined += names[i];
  }
  return joined;
}
