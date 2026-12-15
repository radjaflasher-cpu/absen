#include "settings.h"
#include "config.h"
#include "storage.h"

String staSsid = "Dzakie 4G";
String staPass = "radjaflasher1";
String apSsid  = "Absensi-Enroll";
String apPass  = "12345678";

String gsheetUrl = DEFAULT_GSHEET_URL;

volatile unsigned long syncIntervalMs   = DEFAULT_SYNC_INTERVAL_MS;
volatile unsigned long bootPollMs       = DEFAULT_BOOT_POLL_MS;
volatile unsigned long lcdStatusHoldMs  = DEFAULT_LCD_STATUS_HOLD_MS;
volatile unsigned long marqueeStepMs    = DEFAULT_MARQUEE_STEP_MS;
volatile unsigned long postIntervalMs   = DEFAULT_POST_INTERVAL_MS;

String idleTopText = "";
String idleBottomText = "";
String unknownUidTopText = "Tidak terdaftar";
String unknownUidBottomText = "";

volatile bool enrollMode = false;

unsigned long getSyncIntervalMs()   { return syncIntervalMs; }
unsigned long getBootPollMs()       { return bootPollMs; }
unsigned long getLcdStatusHoldMs()  { return lcdStatusHoldMs; }
unsigned long getMarqueeStepMs()    { return marqueeStepMs; }
unsigned long getPostIntervalMs()   { return postIntervalMs; }

unsigned long sanitizeTimingValue(unsigned long v, unsigned long lo, unsigned long hi, unsigned long fb) {
  return (v < lo || v > hi) ? fb : v;
}

void loadWifiConfig() {
  JsonDocument d;
  if (!readJsonFile(WIFI_FILE, d)) return;

  String sSsid = String(d["staSsid"] | d["ssid"] | "");
  String sPass = String(d["staPass"] | d["password"] | "");
  String aSsid = String(d["apSsid"] | "");
  String aPass = String(d["apPass"] | "");

  if (sSsid.length() > 0) { staSsid = sSsid; staPass = sPass; }
  if (aSsid.length() > 0) apSsid = aSsid;
  if (aPass.length() >= 8) apPass = aPass;
}

bool saveWifiConfig() {
  JsonDocument d;
  d["staSsid"] = staSsid; d["staPass"] = staPass;
  d["apSsid"] = apSsid;   d["apPass"] = apPass;
  d["ssid"] = staSsid;    d["password"] = staPass;
  return atomicWriteJson(WIFI_FILE, d);
}

void loadTimingConfig() {
  JsonDocument d;
  if (!readJsonFile(TIMING_FILE, d)) return;

  syncIntervalMs  = sanitizeTimingValue(d["syncIntervalMs"]  | DEFAULT_SYNC_INTERVAL_MS,   1000UL, 3600000UL, DEFAULT_SYNC_INTERVAL_MS);
  bootPollMs      = sanitizeTimingValue(d["bootPollMs"]      | DEFAULT_BOOT_POLL_MS,       200UL,  60000UL,   DEFAULT_BOOT_POLL_MS);
  lcdStatusHoldMs = sanitizeTimingValue(d["lcdStatusHoldMs"] | DEFAULT_LCD_STATUS_HOLD_MS, 500UL,  60000UL,   DEFAULT_LCD_STATUS_HOLD_MS);
  marqueeStepMs   = sanitizeTimingValue(d["marqueeStepMs"]   | DEFAULT_MARQUEE_STEP_MS,    80UL,   5000UL,    DEFAULT_MARQUEE_STEP_MS);
  postIntervalMs  = sanitizeTimingValue(d["postIntervalMs"]  | DEFAULT_POST_INTERVAL_MS,   1000UL, 600000UL,  DEFAULT_POST_INTERVAL_MS);

  String legacy = String(d["idleText"] | "");
  idleTopText          = String(d["idleTopText"] | "");
  idleBottomText       = String(d["idleBottomText"] | (idleTopText.length() == 0 ? legacy : ""));
  unknownUidTopText    = String(d["unknownUidTopText"] | "Tidak terdaftar");
  unknownUidBottomText = String(d["unknownUidBottomText"] | "");
  if (unknownUidTopText.length() == 0) unknownUidTopText = "Tidak terdaftar";
}

bool saveTimingConfig() {
  JsonDocument d;
  d["syncIntervalMs"]       = (unsigned long)syncIntervalMs;
  d["bootPollMs"]           = (unsigned long)bootPollMs;
  d["lcdStatusHoldMs"]      = (unsigned long)lcdStatusHoldMs;
  d["marqueeStepMs"]        = (unsigned long)marqueeStepMs;
  d["postIntervalMs"]       = (unsigned long)postIntervalMs;
  d["idleTopText"]          = idleTopText;
  d["idleBottomText"]       = idleBottomText;
  d["idleText"]             = idleBottomText;
  d["unknownUidTopText"]    = unknownUidTopText;
  d["unknownUidBottomText"] = unknownUidBottomText;
  return atomicWriteJson(TIMING_FILE, d);
}