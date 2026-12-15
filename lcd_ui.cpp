#include "lcd_ui.h"
#include "config.h"
#include "settings.h"
#include "timeutil.h"
#include "battery.h"
#include "ws_server.h"
#include <Wire.h>
#include <LiquidCrystal_I2C.h>

static LiquidCrystal_I2C lcd(LCD_I2C_ADDR, LCD_COLS, LCD_ROWS);

static bool marqueeActive = false;
static unsigned long marqueeEndMs = 0, marqueeLastStepMs = 0;
static int marqueeOffset = 0;
static String marqueeTopText, marqueeBottomText;
static unsigned long idleMarqueeLastStepMs = 0;
static int idleMarqueeOffset = 0;
static unsigned long lcdHoldUntilMs = 0, lastIdleLcdUpdateMs = 0;

static String lastLine[LCD_ROWS];

void lcdBegin() {
  Wire.begin(LCD_SDA_PIN, LCD_SCL_PIN);
  lcd.init();
  lcd.backlight();
}

String pad16(const String& s) {
  String out = s.substring(0, LCD_COLS);
  while (out.length() < LCD_COLS) out += ' ';
  return out;
}

static void writeLine(uint8_t row, const String& text) {
  String padded = pad16(text);
  if (row < LCD_ROWS && padded == lastLine[row]) return;
  if (row < LCD_ROWS) lastLine[row] = padded;
  lcd.setCursor(0, row);
  lcd.print(padded);
}

void lcdPrint2Lines(const String& l1, const String& l2, unsigned long holdMs) {
  marqueeActive = false;
  writeLine(0, l1);
  writeLine(1, l2);
  lcdHoldUntilMs = (holdMs > 0) ? (millis() + holdMs) : 0;
}

static String marqueeWindow(const String& text, int offset) {
  String clean = text; clean.trim();
  if (clean.length() <= LCD_COLS) return pad16(clean);
  String padded = clean + "    " + clean;
  int len = (int)clean.length() + 4;
  int idx = offset % len;
  return pad16(padded.substring(idx, idx + LCD_COLS));
}

static void renderStatusFrame() {
  writeLine(0, marqueeWindow(marqueeTopText, marqueeOffset));
  writeLine(1, marqueeWindow(marqueeBottomText, marqueeOffset));
}

void startStatusMarquee(const String& top, const String& bottom, unsigned long holdMs) {
  unsigned long now = millis();
  unsigned long safe = (holdMs > 0) ? holdMs : getLcdStatusHoldMs();
  marqueeActive = true;
  marqueeEndMs = now + safe;
  marqueeLastStepMs = now;
  marqueeOffset = 0;
  marqueeTopText = top;
  marqueeBottomText = bottom;
  lcdHoldUntilMs = marqueeEndMs;
  renderStatusFrame();
}

void startAlreadyAttendedMarquee(const String& personName, const String& firstTapTime) {
  String t = firstTapTime.length() > 0 ? firstTapTime : "--:--:--";
  startStatusMarquee(personName, "Sudah absen pada pukul " + t, getLcdStatusHoldMs());
}

void showWrongAttendanceAlert(const String& top, const String& bottom) {
  startStatusMarquee(top, bottom, getLcdStatusHoldMs());
  wsBroadcastAlert(top, bottom);
}

void updateStatusMarquee() {
  if (!marqueeActive) return;
  unsigned long now = millis();
  if (now >= marqueeEndMs) { marqueeActive = false; return; }
  if (now - marqueeLastStepMs >= getMarqueeStepMs()) {
    marqueeLastStepMs = now;
    marqueeOffset++;
    renderStatusFrame();
  }
}

static String clockWithBattery() {
  String t = getCurrentTimeHMS();
  String b = String(getBatteryPercent()) + "%";
  int sp = LCD_COLS - (int)t.length() - (int)b.length();
  if (sp < 1) sp = 1;
  String line = t;
  for (int i = 0; i < sp; i++) line += ' ';
  return pad16(line + b);
}

void updateSplitIdleDisplay() {
  if (millis() < lcdHoldUntilMs) return;

  String top = idleTopText;  top.trim();
  String bot = idleBottomText; bot.trim();
  bool hasTop = top.length() > 0;
  bool hasBot = bot.length() > 0;

  if (!hasTop && !hasBot) {
    if (millis() - lastIdleLcdUpdateMs >= 500) {
      lastIdleLcdUpdateMs = millis();
      writeLine(0, getCurrentDayDateStr());
      writeLine(1, clockWithBattery());
    }
    return;
  }

  bool stepNow = (millis() - idleMarqueeLastStepMs >= getMarqueeStepMs());
  if (!stepNow && millis() - lastIdleLcdUpdateMs < 500) return;

  if (stepNow) {
    idleMarqueeLastStepMs = millis();
    idleMarqueeOffset++;
  }
  lastIdleLcdUpdateMs = millis();

  writeLine(0, hasTop ? marqueeWindow(top, idleMarqueeOffset) : getCurrentDayDateStr());
  writeLine(1, hasBot ? marqueeWindow(bot, idleMarqueeOffset) : clockWithBattery());
}
