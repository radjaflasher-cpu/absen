#include "timeutil.h"
#include "config.h"

bool hasValidLocalTime(struct tm& outTm) {
  if (!getLocalTime(&outTm, 15)) return false;
  return ((outTm.tm_year + 1900) >= 2024);
}

String getCurrentTimeHMS() {
  struct tm t;
  if (!hasValidLocalTime(t)) return "--:--:--";
  char b[12];
  snprintf(b, sizeof(b), "%02d:%02d:%02d", t.tm_hour, t.tm_min, t.tm_sec);
  return String(b);
}

String getCurrentIsoDate() {
  struct tm t;
  if (!hasValidLocalTime(t)) return "";
  char b[16];
  snprintf(b, sizeof(b), "%04d-%02d-%02d", t.tm_year + 1900, t.tm_mon + 1, t.tm_mday);
  return String(b);
}

String getCurrentDayDateStr() {
  struct tm t;
  if (!hasValidLocalTime(t)) return "Menunggu Waktu";
  static const char* h[] = {"Min","Sen","Sel","Rab","Kam","Jum","Sab"};
  int w = (t.tm_wday >= 0 && t.tm_wday <= 6) ? t.tm_wday : 0;
  char b[24];
  snprintf(b, sizeof(b), "%s, %02d-%02d-%04d", h[w], t.tm_mday, t.tm_mon + 1, t.tm_year + 1900);
  return String(b);
}

void startNtp() {
  configTzTime(TZ_WIB, NTP_SERVER_1, NTP_SERVER_2);
}