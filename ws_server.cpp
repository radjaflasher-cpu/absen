#include "ws_server.h"
#include "config.h"
#include "settings.h"
#include "state.h"
#include "personnel.h"
#include "schedule.h"
#include "attendance.h"
#include "gsheet.h"
#include "net.h"
#include "lcd_ui.h"
#include <WiFi.h>
#include <ArduinoJson.h>

struct PersonnelGuard {
  PersonnelGuard() { personnelLock(); }
  ~PersonnelGuard() { personnelUnlock(); }
};

static void wsSendJson(uint8_t n, JsonDocument& d) {
  String p; serializeJson(d, p); webSocket.sendTXT(n, p);
}

void wsSendNotice(uint8_t n, const String& m) {
  JsonDocument d; d["type"] = "notice"; d["message"] = m; wsSendJson(n, d);
}

void wsSendSavedPopup(uint8_t n, const String& m) {
  JsonDocument d; d["type"] = "saved_popup"; d["message"] = m; wsSendJson(n, d);
}

void wsSendTimingConfig(uint8_t n) {
  JsonDocument d;
  d["type"] = "timing_config";
  d["syncIntervalMs"] = (unsigned long)syncIntervalMs;
  d["bootPollMs"] = (unsigned long)bootPollMs;
  d["lcdStatusHoldMs"] = (unsigned long)lcdStatusHoldMs;
  d["marqueeStepMs"] = (unsigned long)marqueeStepMs;
  d["postIntervalMs"] = (unsigned long)postIntervalMs;
  d["idleTopText"] = idleTopText;
  d["idleBottomText"] = idleBottomText;
  d["unknownUidTopText"] = unknownUidTopText;
  d["unknownUidBottomText"] = unknownUidBottomText;
  wsSendJson(n, d);
}

void wsSendScheduleConfig(uint8_t n) {
  JsonDocument d; d["type"] = "schedule_config"; d["days"] = scheduleDays(); wsSendJson(n, d);
}

void wsSendWifiConfig(uint8_t n) {
  JsonDocument d;
  d["type"] = "wifi_config";
  d["staSsid"] = staSsid; d["staPass"] = staPass;
  d["apSsid"] = apSsid;   d["apPass"] = apPass;
  wsSendJson(n, d);
}

void wsSendServerConfig(uint8_t n) {
  JsonDocument d;
  d["type"] = "server_config";
  d["gsheetUrl"] = gsheetUrl;
  d["valid"] = isValidServerUrl(gsheetUrl);
  d["probe"] = getServerProbe();
  wsSendJson(n, d);
}

void wsBroadcastPersonnelList() {
  PersonnelGuard g;
  JsonDocument d; d["type"] = "personnel_list"; d["data"] = personnelArray();
  String p; serializeJson(d, p); webSocket.broadcastTXT(p);
}

void wsBroadcastAlert(const String& top, const String& bottom) {
  JsonDocument d; d["type"] = "attendance_alert"; d["top"] = top; d["bottom"] = bottom;
  String p; serializeJson(d, p); webSocket.broadcastTXT(p);
}

static bool tokenMatches(const String& uri) {
  if (wsToken.length() == 0) return false;
  int q = uri.indexOf("?t=");
  if (q < 0) return false;
  String got = uri.substring(q + 3);
  int amp = got.indexOf('&');
  if (amp >= 0) got = got.substring(0, amp);
  return got == wsToken;
}

static void collectNormalizedUids(JsonArray src, std::vector<String>& out) {
  for (JsonVariant u : src) {
    String v = String(u.as<const char*>());
    v.trim(); v.toUpperCase();
    if (v.length() == 0) continue;
    bool dup = false;
    for (auto& e : out) if (e.equalsIgnoreCase(v)) { dup = true; break; }
    if (!dup) out.push_back(v);
  }
}

static void handleSavePersonnel(uint8_t num, JsonDocument& req) {
  String id = String(req["id"] | "");
  String name = String(req["name"] | ""); name.trim();
  if (name.length() == 0) { wsSendNotice(num, "Nama personil kosong"); return; }

  std::vector<String> uids;
  collectNormalizedUids(req["uids"].as<JsonArray>(), uids);

  PersonnelGuard g;

  for (auto& v : uids) {
    String owner = findUidOwnerId(v, id);
    if (owner.length() > 0) {
      wsSendNotice(num, "UID " + v + " sudah dipakai " + owner);
      return;
    }
  }

  String targetId = id.length() > 0 ? id : generateNextId();

  JsonArray arr = personnelArray();
  bool updated = false;
  for (JsonObject item : arr) {
    if (String(item["id"] | "") != id || id.length() == 0) continue;
    item["name"] = name;
    JsonArray uArr = item["uids"].to<JsonArray>();
    uArr.clear();
    for (auto& v : uids) uArr.add(v);
    updated = true;
    break;
  }
  if (!updated) {
    JsonObject created = arr.add<JsonObject>();
    created["id"] = targetId;
    created["name"] = name;
    JsonArray uArr = created["uids"].to<JsonArray>();
    for (auto& v : uids) uArr.add(v);
  }

  if (savePersonnel()) {
    JsonDocument d; d["type"] = "personnel_list"; d["data"] = personnelArray();
    String p; serializeJson(d, p); webSocket.broadcastTXT(p);
    wsSendSavedPopup(num, "Data personil (" + targetId + ") tersimpan.");
  } else {
    wsSendNotice(num, "Gagal menyimpan ke LittleFS");
  }
}

static void handleDeletePersonnel(uint8_t num, JsonDocument& req) {
  String id = String(req["id"] | "");
  if (id.length() == 0) return;

  PersonnelGuard g;
  JsonArray arr = personnelArray();
  bool found = false;
  for (size_t i = 0; i < arr.size(); i++) {
    if (String(arr[i]["id"] | "") == id) { arr.remove(i); found = true; break; }
  }
  if (!found) { wsSendNotice(num, "ID " + id + " tidak ada"); return; }

  if (savePersonnel()) {
    forgetPersonToday(id);
    dropPersonFromQueue(id);
    wsSendNotice(num, "Data " + id + " dihapus");
    JsonDocument d; d["type"] = "personnel_list"; d["data"] = personnelArray();
    String p; serializeJson(d, p); webSocket.broadcastTXT(p);
  } else {
    wsSendNotice(num, "Gagal menyimpan ke LittleFS");
  }
}

void onWebSocketEvent(uint8_t num, WStype_t type, uint8_t* payload, size_t length) {
  if (type == WStype_CONNECTED) {
    String uri((const char*)payload, length);
    if (!tokenMatches(uri)) {
      Serial.printf("[WS] #%u token ditolak (%s)\n", num, uri.c_str());
      webSocket.disconnect(num);
      return;
    }
    Serial.printf("[WS] #%u masuk\n", num);
    return;
  }
  if (type == WStype_DISCONNECTED) { Serial.printf("[WS] #%u keluar\n", num); return; }
  if (type != WStype_TEXT) return;

  JsonDocument req;
  if (deserializeJson(req, payload, length)) return;
  String t = req["type"] | "";

  if (t == "virtual_scan") {
    String uid = String(req["uid"] | ""); uid.trim(); uid.toUpperCase();
    if (uid.length() > 0) processAttendanceUid(uid, true);
    return;
  }
  if (t == "uid_scanned") {
    String uid = String(req["uid"] | ""); uid.trim(); uid.toUpperCase();
    if (uid.length() == 0) return;
    JsonDocument d; d["type"] = "uid_scanned"; d["uid"] = uid;
    String p; serializeJson(d, p); webSocket.broadcastTXT(p);
    lcdPrint2Lines("Sim UID:", uid);
    return;
  }
  if (t == "get_personnel") { wsBroadcastPersonnelList(); return; }
  if (t == "get_wifi")      { wsSendWifiConfig(num); return; }
  if (t == "get_schedule")  { wsSendScheduleConfig(num); return; }
  if (t == "get_timing")    { wsSendTimingConfig(num); return; }
  if (t == "get_server")    { wsSendServerConfig(num); return; }

  if (t == "save_server") {
    String url = String(req["url"] | ""); url.trim();
    if (!isValidServerUrl(url)) {
      wsSendNotice(num, "URL harus https://script.google.com/macros/s/.../exec");
      return;
    }
    setGsheetUrl(url);
    if (saveServerConfig()) {
      wsSendServerConfig(num);
      wsSendSavedPopup(num, "URL server tersimpan.");
    } else {
      wsSendNotice(num, "Gagal menyimpan URL ke LittleFS");
    }
    return;
  }

  if (t == "save_timing") {
    syncIntervalMs  = sanitizeTimingValue(req["syncIntervalMs"]  | (unsigned long)syncIntervalMs,  1000UL, 3600000UL, (unsigned long)syncIntervalMs);
    bootPollMs      = sanitizeTimingValue(req["bootPollMs"]      | (unsigned long)bootPollMs,      200UL,  60000UL,   (unsigned long)bootPollMs);
    lcdStatusHoldMs = sanitizeTimingValue(req["lcdStatusHoldMs"] | (unsigned long)lcdStatusHoldMs, 500UL,  60000UL,   (unsigned long)lcdStatusHoldMs);
    marqueeStepMs   = sanitizeTimingValue(req["marqueeStepMs"]   | (unsigned long)marqueeStepMs,   80UL,   5000UL,    (unsigned long)marqueeStepMs);
    postIntervalMs  = sanitizeTimingValue(req["postIntervalMs"]  | (unsigned long)postIntervalMs,  1000UL, 600000UL,  (unsigned long)postIntervalMs);

    if (!req["idleTopText"].isNull())    idleTopText = String(req["idleTopText"] | "");
    if (!req["idleBottomText"].isNull()) idleBottomText = String(req["idleBottomText"] | "");
    if (!req["unknownUidTopText"].isNull()) {
      String s = String(req["unknownUidTopText"] | ""); s.trim();
      unknownUidTopText = s.length() > 0 ? s : String("Tidak terdaftar");
    }
    if (!req["unknownUidBottomText"].isNull()) unknownUidBottomText = String(req["unknownUidBottomText"] | "");

    if (saveTimingConfig()) {
      wsSendTimingConfig(num);
      wsSendSavedPopup(num, "Pengaturan waktu & tampilan tersimpan.");
    } else {
      wsSendNotice(num, "Gagal menyimpan pengaturan waktu");
    }
    return;
  }

  if (t == "save_schedule") {
    if (!req["days"].is<JsonObject>()) { wsSendNotice(num, "Data jadwal kosong"); return; }
    String err;
    if (saveScheduleFromObj(req["days"].as<JsonObject>(), err)) {
      wsSendScheduleConfig(num);
      wsSendSavedPopup(num, "Jadwal absen tersimpan.");
    } else {
      wsSendNotice(num, err.length() > 0 ? err : "Gagal menyimpan jadwal");
    }
    return;
  }

  if (t == "save_wifi_sta") {
    String ssid = String(req["ssid"] | ""); ssid.trim();
    if (ssid.length() == 0) { wsSendNotice(num, "SSID STA kosong"); return; }
    staSsid = ssid;
    staPass = String(req["password"] | "");
    if (saveWifiConfig()) { wsSendWifiConfig(num); wsSendSavedPopup(num, "Wi-Fi STA tersimpan."); }
    else wsSendNotice(num, "Gagal menyimpan Wi-Fi STA");
    return;
  }

  if (t == "save_wifi_ap") {
    String ssid = String(req["ssid"] | ""); ssid.trim();
    String pass = String(req["password"] | "");
    if (ssid.length() == 0) { wsSendNotice(num, "SSID AP kosong"); return; }
    if (pass.length() > 0 && pass.length() < 8) { wsSendNotice(num, "Password AP minimal 8 karakter"); return; }
    apSsid = ssid;
    if (pass.length() >= 8) apPass = pass;
    if (saveWifiConfig()) {
      if (enrollMode) {
        wsStop();
        WiFi.softAP(apSsid.c_str(), apPass.c_str(), 1, false, 1);
        wsStart();
      }
      wsSendWifiConfig(num);
      wsSendSavedPopup(num, "Wi-Fi AP tersimpan.");
    } else {
      wsSendNotice(num, "Gagal menyimpan Wi-Fi AP");
    }
    return;
  }

  if (t == "save_personnel")    { handleSavePersonnel(num, req); return; }
  if (t == "delete_personnel")  { handleDeletePersonnel(num, req); return; }
}
