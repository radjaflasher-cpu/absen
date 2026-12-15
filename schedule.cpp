#include "schedule.h"
#include "config.h"
#include "storage.h"
#include "timeutil.h"
#include "settings.h"

static JsonDocument scheduleDoc;

static const char* DAY_KEYS[7] = {"sun","mon","tue","wed","thu","fri","sat"};

JsonObject scheduleDays() { return scheduleDoc["days"].as<JsonObject>(); }

static int hhmmToMinutes(const String& hhmm) {
  int c = hhmm.indexOf(':');
  if (c < 0) return -1;
  if (hhmm.length() != 5) return -1;
  int h = hhmm.substring(0, c).toInt();
  int m = hhmm.substring(c + 1).toInt();
  if (h < 0 || h > 23 || m < 0 || m > 59) return -1;
  return h * 60 + m;
}

static bool isValidHhmm(const String& s) { return hhmmToMinutes(s) >= 0; }

static bool inRange(int now, int start, int end) {
  if (start < 0 || end < 0) return false;
  if (start <= end) return (now >= start && now <= end);
  return (now >= start || now <= end);
}

void setDefaultSchedule() {
  scheduleDoc.clear();
  JsonObject days = scheduleDoc["days"].to<JsonObject>();
  static const char* keys[7] = {"mon","tue","wed","thu","fri","sat","sun"};
  for (int i = 0; i < 7; i++) {
    JsonObject d = days[keys[i]].to<JsonObject>();
    d["enabled"]   = (i < 5);
    d["start"]     = "09:00";
    d["end"]       = "09:05";
    d["lateStart"] = "09:06";
    d["lateEnd"]   = "21:00";
  }
}

void loadSchedule() {
  setDefaultSchedule();
  JsonDocument tmp;
  if (!readJsonFile(SCHEDULE_FILE, tmp) || !tmp["days"].is<JsonObject>()) return;

  JsonObject src = tmp["days"].as<JsonObject>();
  JsonObject dst = scheduleDoc["days"].to<JsonObject>();
  static const char* keys[7] = {"mon","tue","wed","thu","fri","sat","sun"};
  for (int i = 0; i < 7; i++) {
    if (!src[keys[i]].is<JsonObject>()) continue;
    JsonObject s = src[keys[i]].as<JsonObject>();
    JsonObject d = dst[keys[i]].to<JsonObject>();
    String st = String(s["start"] | "09:00");
    String en = String(s["end"] | "09:05");
    String ls = String(s["lateStart"] | "09:06");
    String le = String(s["lateEnd"] | "21:00");
    d["enabled"]   = s["enabled"] | false;
    d["start"]     = isValidHhmm(st) ? st : String("09:00");
    d["end"]       = isValidHhmm(en) ? en : String("09:05");
    d["lateStart"] = isValidHhmm(ls) ? ls : String("09:06");
    d["lateEnd"]   = isValidHhmm(le) ? le : String("21:00");
  }
}

bool saveScheduleFromObj(JsonObject incoming, String& errOut) {
  errOut = "";

  JsonObject dst = scheduleDoc["days"].to<JsonObject>();
  static const char* keys[7] = {"mon","tue","wed","thu","fri","sat","sun"};
  static const char* labels[7] = {"Minggu","Senin","Selasa","Rabu","Kamis","Jumat","Sabtu"};

  for (int i = 0; i < 7; i++) {
    if (!incoming[keys[i]].is<JsonObject>()) continue;
    JsonObject s = incoming[keys[i]].as<JsonObject>();

    String st = String(s["start"] | "09:00");
    String en = String(s["end"] | "09:05");
    String ls = String(s["lateStart"] | "09:06");
    String le = String(s["lateEnd"] | "21:00");
    st.trim(); en.trim(); ls.trim(); le.trim();

    const String* vals[4] = {&st, &en, &ls, &le};
    static const char* fieldNames[4] = {"mulai absen","akhir absen","mulai terlambat","akhir terlambat"};
    for (int f = 0; f < 4; f++) {
      if (!isValidHhmm(*vals[f])) {
        errOut = "Jam " + String(fieldNames[f]) + " hari " + String(labels[i]) + " tidak valid";
        return false;
      }
    }
  }

  for (int i = 0; i < 7; i++) {
    if (!incoming[keys[i]].is<JsonObject>()) continue;
    JsonObject s = incoming[keys[i]].as<JsonObject>();
    JsonObject d = dst[keys[i]].to<JsonObject>();
    String st = String(s["start"] | "09:00"); st.trim();
    String en = String(s["end"] | "09:05"); en.trim();
    String ls = String(s["lateStart"] | "09:06"); ls.trim();
    String le = String(s["lateEnd"] | "21:00"); le.trim();
    d["enabled"]   = s["enabled"] | false;
    d["start"]     = st;
    d["end"]       = en;
    d["lateStart"] = ls;
    d["lateEnd"]   = le;
  }

  JsonDocument out;
  out["days"] = scheduleDoc["days"];
  if (!atomicWriteJson(SCHEDULE_FILE, out)) { errOut = "Gagal menyimpan jadwal ke LittleFS"; return false; }
  return true;
}

bool isTodayAttendanceDay() {
  struct tm t;
  if (!hasValidLocalTime(t)) return true;
  int w = t.tm_wday;
  if (w < 0 || w > 6) return true;
  JsonObject day = scheduleDoc["days"][DAY_KEYS[w]].as<JsonObject>();
  return (day["enabled"] | false);
}

bool evaluateAttendanceSchedule(String& reasonOut, String& statusOut) {
  statusOut = "ON_TIME";
  struct tm t;
  if (!hasValidLocalTime(t)) { reasonOut = "Jam belum sinkron"; return true; }

  int w = t.tm_wday;
  if (w < 0 || w > 6) { reasonOut = "Waktu Invalid"; return false; }

  JsonObject day = scheduleDoc["days"][DAY_KEYS[w]].as<JsonObject>();
  if (!(day["enabled"] | false)) { reasonOut = "Bukan Hari Absen"; return false; }

  int onS = hhmmToMinutes(String(day["start"] | "09:00"));
  int onE = hhmmToMinutes(String(day["end"] | "09:05"));
  int lS  = hhmmToMinutes(String(day["lateStart"] | "09:06"));
  int lE  = hhmmToMinutes(String(day["lateEnd"] | "21:00"));
  int now = t.tm_hour * 60 + t.tm_min;

  if (onS < 0 || onE < 0 || lS < 0 || lE < 0) { reasonOut = "Jadwal Invalid"; return false; }
  if (inRange(now, onS, onE)) { statusOut = "ON_TIME"; return true; }
  if (inRange(now, lS, lE))   { statusOut = "LATE";    return true; }

  reasonOut = "Diluar Jam Absen";
  return false;
}
