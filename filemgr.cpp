#include "filemgr.h"
#include "config.h"
#include "net.h"
#include "personnel.h"
#include "state.h"
#include "settings.h"
#include "schedule.h"
#include "gsheet.h"
#include "ws_server.h"
#include <LittleFS.h>
#include <ArduinoJson.h>

static bool isAllowedPath(const String& p) {
  if (!p.startsWith("/") || p.indexOf("..") >= 0) return false;
  static const char* allowed[] = {
    "/personnel.json", "/schedule.json", "/timing.json",
    "/wifi.json", "/server.json", "/pending_logs.json", "/today_attendance.json"
  };
  for (size_t i = 0; i < sizeof(allowed) / sizeof(allowed[0]); i++) {
    if (p == allowed[i]) return true;
  }
  return false;
}

static void sendErr(int code, const char* msg) {
  JsonDocument d; d["ok"] = false; d["error"] = msg;
  String s; serializeJson(d, s);
  server.send(code, "application/json", s);
}

static void applyReload(const String& p) {
  if (p == "/personnel.json")            { loadPersonnel(); wsBroadcastPersonnelList(); }
  else if (p == "/pending_logs.json")    { loadPendingQueueFromFS(); }
  else if (p == "/today_attendance.json"){ loadTodayAttendanceFromFS(); }
  else if (p == "/schedule.json")        { loadSchedule(); }
  else if (p == "/timing.json")          { loadTimingConfig(); }
  else if (p == "/wifi.json")            { loadWifiConfig(); }
  else if (p == "/server.json")          { loadServerConfig(); }
}

static void handleList() {
  JsonDocument d;
  JsonArray arr = d["files"].to<JsonArray>();
  File root = LittleFS.open("/");
  File f = root.openNextFile();
  while (f) {
    String n = String(f.name());
    if (!n.startsWith("/")) n = "/" + n;
    if (n.indexOf(".tmp") < 0) {
      JsonObject o = arr.add<JsonObject>();
      o["name"] = n;
      o["size"] = f.size();
      o["managed"] = isAllowedPath(n);
    }
    f.close();
    f = root.openNextFile();
  }
  root.close();

  d["ok"] = true;
  d["total"] = LittleFS.totalBytes();
  d["used"] = LittleFS.usedBytes();
  String s; serializeJson(d, s);
  server.send(200, "application/json", s);
}

static void handleDownload() {
  String p = server.arg("path");
  if (!isAllowedPath(p)) { sendErr(400, "path tidak diizinkan"); return; }
  if (!LittleFS.exists(p)) { sendErr(404, "berkas tidak ada"); return; }

  File f = LittleFS.open(p, "r");
  server.sendHeader("Content-Disposition", "attachment; filename=\"" + p.substring(1) + "\"");
  server.sendHeader("Cache-Control", "no-store");
  server.streamFile(f, "application/json");
  f.close();
}

static void handleUpload() {
  String p = server.arg("path");
  if (!isAllowedPath(p)) { sendErr(400, "path tidak diizinkan"); return; }

  String body = server.arg("plain");
  if (body.length() == 0) { sendErr(400, "isi kosong"); return; }
  if (body.length() > MAX_UPLOAD_BYTES) { sendErr(413, "berkas terlalu besar"); return; }

  if (p.endsWith(".json")) {
    JsonDocument tmp;
    if (deserializeJson(tmp, body)) { sendErr(400, "JSON tidak valid"); return; }
  }

  File f = LittleFS.open(p, "w");
  if (!f) { sendErr(500, "gagal membuka berkas"); return; }
  f.print(body);
  f.close();

  applyReload(p);
  Serial.println("[FILE] unggah " + p + " (" + String(body.length()) + " B)");
  server.send(200, "application/json", "{\"ok\":true}");
}

static void handleDelete() {
  String p = server.arg("path");
  if (!isAllowedPath(p)) { sendErr(400, "path tidak diizinkan"); return; }
  if (!LittleFS.exists(p)) { sendErr(404, "berkas tidak ada"); return; }

  LittleFS.remove(p);

  if (p == "/personnel.json") {
    JsonDocument d; d["personnel"].to<JsonArray>();
    String s; serializeJson(d, s);
    File f = LittleFS.open(p, "w"); f.print(s); f.close();
  }

  applyReload(p);
  Serial.println("[FILE] hapus " + p);
  server.send(200, "application/json", "{\"ok\":true}");
}

void filemgrRoutes(WebServer& srv) {
  srv.on("/api/files", HTTP_GET, handleList);
  srv.on("/api/file/download", HTTP_GET, handleDownload);
  srv.on("/api/file/upload", HTTP_POST, handleUpload);
  srv.on("/api/file/delete", HTTP_POST, handleDelete);
}
