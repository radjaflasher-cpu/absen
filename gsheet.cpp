#include "gsheet.h"
#include "config.h"
#include "settings.h"
#include "state.h"
#include "storage.h"
#include "timeutil.h"
#include "personnel.h"
#include <WiFi.h>
#include <LittleFS.h>
#include <HTTPClient.h>
#include <WiFiClientSecure.h>

static volatile bool rosterPushed = false;
static volatile int8_t serverProbe = -1;   // -1 belum tahu, 0 legacy, 1 batch

String getGsheetUrl() { return gsheetUrl; }
int8_t getServerProbe() { return serverProbe; }

bool isValidServerUrl(const String& url) {
  return url.startsWith(GSHEET_URL_PREFIX) && url.endsWith(GSHEET_URL_SUFFIX) && url.length() > 60;
}

bool setGsheetUrl(const String& url) {
  if (!isValidServerUrl(url)) return false;
  if (url != gsheetUrl) {
    serverProbe = -1;
    legacyResetState();
  }
  gsheetUrl = url;
  rosterPushed = false;
  initialSheetFetched = false;
  return true;
}

void legacyResetState() {
  rosterPushed = false;
}

void loadServerConfig() {
  JsonDocument d;
  if (!readJsonFile(SERVER_FILE, d)) return;
  String url = String(d["gsheetUrl"] | "");
  url.trim();
  if (isValidServerUrl(url)) gsheetUrl = url;
}

bool saveServerConfig() {
  JsonDocument d;
  d["gsheetUrl"] = gsheetUrl;
  return atomicWriteJson(SERVER_FILE, d);
}

String urlEncode(const String& str) {
  String out = "";
  const char* hexd = "0123456789ABCDEF";
  for (size_t i = 0; i < str.length(); i++) {
    unsigned char c = (unsigned char)str.charAt(i);
    if (isalnum(c) || c == '-' || c == '_' || c == '.' || c == '~') out += (char)c;
    else {
      out += '%';
      out += hexd[(c >> 4) & 0x0F];
      out += hexd[c & 0x0F];
    }
  }
  return out;
}

static void prepareHttp(HTTPClient& http, WiFiClientSecure& client) {
  client.setInsecure();
  http.setFollowRedirects(HTTPC_STRICT_FOLLOW_REDIRECTS);
  http.setConnectTimeout(HTTP_CONNECT_TIMEOUT_MS);
  http.setTimeout(HTTP_READ_TIMEOUT_MS);
}

bool probeServer() {
  if (WiFi.status() != WL_CONNECTED) return false;
  if (gsheetUrl.length() == 0) return false;

  WiFiClientSecure client;
  HTTPClient http;
  prepareHttp(http, client);

  String url = gsheetUrl + "?action=ping";
  http.begin(client, url);
  int code = http.GET();
  String body = (code > 0) ? http.getString() : "";
  http.end();

  if (code <= 0) { Serial.println("[PROBE] gagal HTTP=" + String(code)); return false; }

  JsonDocument rd;
  if (deserializeJson(rd, body)) {
    serverProbe = 0;
    Serial.println("[PROBE] bukan JSON -> legacy");
    return true;
  }
  if (rd["version"].is<const char*>()) {
    serverProbe = 1;
    Serial.println("[PROBE] server batch v" + String(rd["version"].as<const char*>()));
    return true;
  }
  String err = String(rd["error"] | "");
  serverProbe = (err.indexOf("action") >= 0 || err.indexOf("wajib") >= 0) ? 0 : 1;
  Serial.println("[PROBE] hasil=" + String(serverProbe));
  return true;
}

// ---------- mode kompatibel ----------
static bool postLegacySingle(const PendingLog& it, bool& rejected) {
  rejected = false;
  String url = gsheetUrl + "?id=" + urlEncode(it.id) +
               "&name=" + urlEncode(it.name) + "&uid=" + urlEncode(it.uid) +
               "&status=" + urlEncode(it.status);
  if (it.sendAllNames) {
    String all = collectAllPersonnelNames(it.name);
    if (all.length() > 0) url += "&names=" + urlEncode(all);
  }

  WiFiClientSecure client;
  HTTPClient http;
  prepareHttp(http, client);

  http.begin(client, url);
  int code = http.GET();
  String body = (code > 0) ? http.getString() : "";
  http.end();

  bool ok = false;
  if (code > 0) {
    JsonDocument rd;
    if (!deserializeJson(rd, body) && (rd["ok"] | false)) {
      ok = true;
      if (it.sendAllNames) rosterPushed = true;
    } else {
      rejected = true;
    }
  }
  Serial.println("[GSHEET] legacy 1 -> HTTP=" + String(code) + (ok ? " OK" : " GAGAL"));
  return ok;
}

// ---------------- kirim batch ----------------
bool postBatchToSheet(uint8_t maxItems, int& outSent, bool& outRejected) {
  outSent = 0;
  outRejected = false;
  if (WiFi.status() != WL_CONNECTED) return false;
  if (gsheetUrl.length() == 0) return false;

  if (serverProbe < 0 && !probeServer()) return false;

  if (serverProbe == 0) {
    PendingLog first;
    bool have = false;
    if (lockState()) {
      if (!ramQueue.empty()) { first = ramQueue.front(); have = true; }
      unlockState();
    }
    if (!have) return false;
    bool rej = false;
    if (postLegacySingle(first, rej)) { outSent = 1; return true; }
    outRejected = rej;
    return false;
  }

  JsonDocument batch;
  JsonArray arr = batch["records"].to<JsonArray>();
  uint8_t n = 0;
  bool pushRoster = false;

  if (lockState()) {
    pushRoster = !rosterPushed;
    for (const auto& it : ramQueue) {
      if (n >= maxItems) break;
      JsonObject o = arr.add<JsonObject>();
      o["id"] = it.id; o["name"] = it.name; o["uid"] = it.uid;
      o["status"] = it.status; o["time"] = it.time;
      n++;
    }
    unlockState();
  }
  if (n == 0) return false;

  String payload;
  serializeJson(batch, payload);

  String url = gsheetUrl + "?action=submit_batch&d=" + urlEncode(payload);
  if (pushRoster) {
    String all = collectAllPersonnelNames("");
    if (all.length() > 0) url += "&names=" + urlEncode(all);
  }

  WiFiClientSecure client;
  HTTPClient http;
  prepareHttp(http, client);

  http.begin(client, url);
  int code = http.GET();
  String body = (code > 0) ? http.getString() : "";
  http.end();

  bool ok = false;
  if (code > 0) {
    JsonDocument rd;
    if (!deserializeJson(rd, body) && (rd["ok"] | false)) {
      ok = true;
      outSent = n;
      if (pushRoster) rosterPushed = true;
    } else {
      outRejected = true;
      String err = String(rd["error"] | "");
      Serial.println("[GSHEET] Server menolak: " + (err.length() ? err : body.substring(0, 120)));
      if (err.indexOf("action") >= 0) serverProbe = 0;
    }
  }

  if (!ok && body.indexOf("wajib diisi") >= 0) {
    serverProbe = 0;
    Serial.println("[GSHEET] Deployment lama terdeteksi -> mode kompatibel 1-per-1");
    PendingLog first;
    bool have = false;
    if (lockState()) {
      if (!ramQueue.empty()) { first = ramQueue.front(); have = true; }
      unlockState();
    }
    bool rej = false;
    if (have && postLegacySingle(first, rej)) { outSent = 1; outRejected = false; return true; }
    outRejected = rej;
    return false;
  }

  Serial.println("[GSHEET] batch " + String(n) + " -> HTTP=" + String(code) + (ok ? " OK" : " GAGAL"));
  return ok;
}

// ---------------- ambil data hari ini ----------------
bool syncTodayFromSheet(bool isInitialBootSync) {
  if (serverProbe == 0) return false;

  String iso = getCurrentIsoDate();
  if (iso.length() == 0) return false;
  if (WiFi.status() != WL_CONNECTED) return false;
  if (gsheetUrl.length() == 0) return false;

  if (lockState()) { checkAndRolloverDay_Locked(iso); unlockState(); }

  WiFiClientSecure client;
  HTTPClient http;
  prepareHttp(http, client);

  String url = gsheetUrl + "?action=get_today&date=" + urlEncode(iso);
  if (isInitialBootSync) {
    String all = collectAllPersonnelNames("");
    if (all.length() > 0) url += "&names=" + urlEncode(all);
  }

  http.begin(client, url);
  int code = http.GET();
  if (code <= 0) { http.end(); Serial.println("[TODAY] HTTP=" + String(code)); return false; }
  String body = http.getString();
  http.end();

  JsonDocument resp;
  if (deserializeJson(resp, body)) { Serial.println("[TODAY] Bukan JSON"); return false; }
  if (!(resp["ok"] | false)) {
    String err = String(resp["error"] | "?");
    Serial.println("[TODAY] Ditolak: " + err);
    if (err.indexOf("action") >= 0) serverProbe = 0;
    return false;
  }

  std::map<String, String> fetched;
  JsonArray recs;
  if (resp["records"].is<JsonArray>()) recs = resp["records"].as<JsonArray>();
  else if (resp["data"].is<JsonArray>()) recs = resp["data"].as<JsonArray>();
  else if (resp.is<JsonArray>()) recs = resp.as<JsonArray>();

  for (JsonVariant v : recs) {
    if (!v.is<JsonObject>()) continue;
    JsonObject o = v.as<JsonObject>();
    String pid = String(o["id"] | ""), uid = String(o["uid"] | ""), nm = String(o["name"] | "");
    String ts = String(o["time"] | "--:--:--");
    pid.trim(); uid.trim(); uid.toUpperCase(); nm.trim(); ts.trim();
    if (ts.length() == 0) ts = "--:--:--";

    String resolved = pid;
    if (resolved.length() == 0 && uid.length() > 0) resolved = findPersonIdByUid(uid);
    if (resolved.length() == 0 && nm.length() > 0) resolved = findPersonIdByName(nm);
    if (resolved.length() > 0 && fetched.find(resolved) == fetched.end()) fetched[resolved] = ts;
  }

  bool changed = false;
  size_t total = 0;
  if (lockState()) {
    std::map<String, String> next = fetched;
    for (const auto& q : ramQueue) {
      if (q.id.length() > 0 && next.find(q.id) == next.end()) {
        auto old = todayAttendedTimes.find(q.id);
        next[q.id] = (old != todayAttendedTimes.end()) ? old->second : "--:--:--";
      }
    }
    changed = (activeAttendanceDate != iso) || (next != todayAttendedTimes);
    activeAttendanceDate = iso;
    todayAttendedTimes = next;
    todayDataStale = false;
    if (changed || !LittleFS.exists(TODAY_ATT_FILE)) {
      todayAttDirty = true;
      flushTodayAttendanceToFS_Locked();
    }
    initialSheetFetched = true;
    fetchedSheetDate = iso;
    total = todayAttendedTimes.size();
    unlockState();
  }

  if (changed) Serial.println("[TODAY] Sheet berubah, total=" + String(total));
  return true;
}

// ---------------- task sinkronisasi ----------------
void sheetSyncTask(void* pvParameters) {
  (void)pvParameters;
  unsigned long lastFetchMs = 0, lastPostMs = 0, bootBackoff = 1000;

  for (;;) {
    checkAndRolloverDay();

    if (enrollMode || WiFi.status() != WL_CONNECTED || gsheetUrl.length() == 0) {
      flushAllDirtyToFS();
      vTaskDelay(pdMS_TO_TICKS(1000));
      continue;
    }

    if (serverProbe < 0 && !probeServer()) {
      vTaskDelay(pdMS_TO_TICKS(5000));
      continue;
    }

    size_t q = queueSize();

    // antrean selalu didahulukan, apa pun status sinkronisasi boot
    if (q > 0 && millis() - lastPostMs >= getPostIntervalMs()) {
      lastPostMs = millis();
      int sent = 0;
      bool rejected = false;
      if (postBatchToSheet(BATCH_MAX, sent, rejected)) dequeueBatch(sent);
      else rotateFailedBatch(sent > 0 ? sent : (int)min(q, (size_t)BATCH_MAX), rejected);
      continue;
    }

    if (serverProbe == 1) {
      bool needBoot = false;
      struct tm t;
      if (hasValidLocalTime(t) && lockState()) {
        needBoot = !initialSheetFetched;
        unlockState();
      }

      if (needBoot && q == 0) {
        if (syncTodayFromSheet(true)) {
          bootBackoff = 1000;
          vTaskDelay(pdMS_TO_TICKS(getBootPollMs()));
        } else {
          bootBackoff = min(bootBackoff * 2UL, 30000UL);
          vTaskDelay(pdMS_TO_TICKS(bootBackoff));
        }
        continue;
      }

      if (millis() - lastFetchMs >= getSyncIntervalMs()) {
        lastFetchMs = millis();
        bool first = false;
        if (lockState()) { first = !initialSheetFetched; unlockState(); }
        syncTodayFromSheet(first);
        continue;
      }
    }

    vTaskDelay(pdMS_TO_TICKS(250));
  }
}
