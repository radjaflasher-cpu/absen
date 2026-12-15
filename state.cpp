#include "state.h"
#include "config.h"
#include "storage.h"
#include "timeutil.h"

SemaphoreHandle_t stateMutex = nullptr;
std::vector<PendingLog> ramQueue;
bool pendingDirty = false;
std::map<String, String> todayAttendedTimes;
String activeAttendanceDate = "";
bool todayAttDirty = false;
bool todayDataStale = false;
bool initialSheetFetched = false;
String fetchedSheetDate = "";

bool lockState(TickType_t timeoutTicks) {
  if (!stateMutex) return true;
  return (xSemaphoreTake(stateMutex, timeoutTicks) == pdTRUE);
}

void unlockState() {
  if (stateMutex) xSemaphoreGive(stateMutex);
}

// ---------- antrean ----------
void flushPendingQueueToFS_Locked() {
  if (!pendingDirty) return;

  JsonDocument out;
  JsonArray arr = out["queue"].to<JsonArray>();
  for (const auto& it : ramQueue) {
    JsonObject o = arr.add<JsonObject>();
    o["id"] = it.id; o["name"] = it.name; o["uid"] = it.uid;
    o["status"] = it.status; o["time"] = it.time;
    o["tries"] = it.tries; o["rejects"] = it.rejects;
    o["sendAllNames"] = it.sendAllNames;
  }
  if (atomicWriteJson(PENDING_LOG_FILE, out)) pendingDirty = false;
}

void loadPendingQueueFromFS() {
  if (!lockState()) return;
  ramQueue.clear();
  pendingDirty = false;

  JsonDocument d;
  if (readJsonFile(PENDING_LOG_FILE, d) && d["queue"].is<JsonArray>()) {
    for (JsonObject o : d["queue"].as<JsonArray>()) {
      PendingLog it;
      it.id = String(o["id"] | "");
      it.name = String(o["name"] | "");
      it.uid = String(o["uid"] | "");
      it.status = String(o["status"] | "ON_TIME");
      it.time = String(o["time"] | "");
      it.tries = o["tries"] | 0;
      it.rejects = o["rejects"] | 0;
      it.sendAllNames = o["sendAllNames"] | false;
      if (it.uid.length() > 0) ramQueue.push_back(it);
    }
  }
  Serial.println("[QUEUE] Dimuat dari FS: " + String(ramQueue.size()));
  unlockState();
}

void flushTodayAttendanceToFS_Locked() {
  if (!todayAttDirty) return;

  JsonDocument out;
  out["date"] = activeAttendanceDate;
  out["stale"] = todayDataStale;
  JsonArray arr = out["records"].to<JsonArray>();
  for (const auto& kv : todayAttendedTimes) {
    JsonObject o = arr.add<JsonObject>();
    o["id"] = kv.first;
    o["time"] = kv.second;
  }
  if (atomicWriteJson(TODAY_ATT_FILE, out)) todayAttDirty = false;
}

void loadTodayAttendanceFromFS() {
  if (!lockState()) return;
  todayAttendedTimes.clear();
  activeAttendanceDate = "";
  todayAttDirty = false;
  todayDataStale = false;

  JsonDocument d;
  if (readJsonFile(TODAY_ATT_FILE, d)) {
    activeAttendanceDate = String(d["date"] | "");
    if (d["records"].is<JsonArray>()) {
      for (JsonObject o : d["records"].as<JsonArray>()) {
        String pid = String(o["id"] | "");
        String t   = String(o["time"] | "--:--:--");
        pid.trim(); t.trim();
        if (pid.length() > 0 && todayAttendedTimes.find(pid) == todayAttendedTimes.end()) {
          todayAttendedTimes[pid] = t.length() > 0 ? t : "--:--:--";
        }
      }
    }
    String today = getCurrentIsoDate();
    todayDataStale = (today.length() == 0) || (today != activeAttendanceDate);
  }
  Serial.println("[TODAY] Dimuat: " + String(todayAttendedTimes.size()) +
                 " | tgl=" + activeAttendanceDate + (todayDataStale ? " (stale)" : ""));
  unlockState();
}

void flushAllDirtyToFS() {
  if (!lockState()) return;
  flushPendingQueueToFS_Locked();
  flushTodayAttendanceToFS_Locked();
  unlockState();
}

// ---------- harian ----------
void checkAndRolloverDay_Locked(const String& nowIsoDate) {
  if (nowIsoDate.length() == 0) return;

  if (activeAttendanceDate.length() == 0) {
    activeAttendanceDate = nowIsoDate;
    todayDataStale = false;
    todayAttDirty = true;
    flushTodayAttendanceToFS_Locked();
    return;
  }
  if (activeAttendanceDate != nowIsoDate) {
    Serial.println("[DAY] Ganti hari " + activeAttendanceDate + " -> " + nowIsoDate);
    activeAttendanceDate = nowIsoDate;
    todayAttendedTimes.clear();
    todayDataStale = false;
    todayAttDirty = true;
    flushTodayAttendanceToFS_Locked();
    if (fetchedSheetDate != nowIsoDate) initialSheetFetched = false;
    return;
  }
  if (todayDataStale) {
    todayDataStale = false;
    Serial.println("[DAY] Data hari ini tervalidasi");
  }
}

void checkAndRolloverDay() {
  String iso = getCurrentIsoDate();
  if (iso.length() == 0) return;
  if (!lockState()) return;
  checkAndRolloverDay_Locked(iso);
  unlockState();
}

bool getFirstTapTimeTodayRAM(const String& personId, String& outTime) {
  if (personId.length() == 0) return false;
  checkAndRolloverDay();
  if (!lockState()) return false;
  bool found = false;
  if (!todayDataStale) {
    auto it = todayAttendedTimes.find(personId);
    if (it != todayAttendedTimes.end()) { found = true; outTime = it->second; }
  }
  unlockState();
  return found;
}

void markAttendedTodayRAM(const String& personId, const String& tapTimeStr) {
  if (personId.length() == 0) return;
  String iso = getCurrentIsoDate();
  if (!lockState()) return;
  if (iso.length() > 0) checkAndRolloverDay_Locked(iso);
  todayDataStale = false;
  auto it = todayAttendedTimes.find(personId);
  if (it == todayAttendedTimes.end()) {
    todayAttendedTimes[personId] = tapTimeStr;
    todayAttDirty = true;
  } else if (it->second == "--:--:--" && tapTimeStr != "--:--:--") {
    it->second = tapTimeStr;
    todayAttDirty = true;
  }
  unlockState();
}

void forgetPersonToday(const String& personId) {
  if (personId.length() == 0) return;
  if (!lockState()) return;
  if (todayAttendedTimes.erase(personId) > 0) {
    todayAttDirty = true;
    flushTodayAttendanceToFS_Locked();
  }
  unlockState();
}

void dropPersonFromQueue(const String& personId) {
  if (personId.length() == 0) return;
  if (!lockState()) return;
  size_t before = ramQueue.size();
  ramQueue.erase(std::remove_if(ramQueue.begin(), ramQueue.end(),
    [&](const PendingLog& it) { return it.id == personId; }), ramQueue.end());
  if (ramQueue.size() != before) {
    pendingDirty = true;
    flushPendingQueueToFS_Locked();
  }
  unlockState();
}

// ---------- antrean operasi ----------
void enqueueAttendanceRAM(const String& id, const String& name, const String& uid,
                          const String& status, const String& tapTime) {
  if (!lockState()) return;
  PendingLog it;
  it.id = id; it.name = name; it.uid = uid;
  it.status = status; it.time = tapTime;
  it.tries = 0;
  it.rejects = 0;
  it.sendAllNames = ramQueue.empty();
  ramQueue.push_back(it);
  pendingDirty = true;
  size_t n = ramQueue.size();
  unlockState();

  flushAllDirtyToFS();
  Serial.println("[QUEUE] +1 (" + String(n) + ") " + name + " @ " + tapTime + " [" + status + "]");
}

void dequeueBatch(int count) {
  if (count <= 0) return;
  if (!lockState()) return;
  for (int i = 0; i < count && !ramQueue.empty(); i++) ramQueue.erase(ramQueue.begin());
  pendingDirty = true;
  flushPendingQueueToFS_Locked();
  flushTodayAttendanceToFS_Locked();
  unlockState();
}

void rotateFailedBatch(int count, bool rejected) {
  if (count <= 0) return;
  if (!lockState()) return;
  int n = min((int)ramQueue.size(), count);
  std::vector<PendingLog> moved;
  for (int i = 0; i < n; i++) {
    PendingLog it = ramQueue.front();
    ramQueue.erase(ramQueue.begin());

    if (rejected) {
      it.rejects = (uint8_t)min((int)it.rejects + 1, 255);
      if (it.rejects >= BATCH_MAX_REJECTS) {
        Serial.println("[QUEUE] buang (ditolak server): " + it.name + " @ " + it.time);
        continue;
      }
    } else {
      it.tries = (uint8_t)min((int)it.tries + 1, 255);
      if (it.tries >= BATCH_MAX_TRIES) it.tries = 0;
    }
    moved.push_back(it);
  }
  for (auto& m : moved) ramQueue.push_back(m);
  pendingDirty = true;
  flushPendingQueueToFS_Locked();
  unlockState();
}

size_t queueSize() {
  if (!lockState()) return 0;
  size_t n = ramQueue.size();
  unlockState();
  return n;
}
