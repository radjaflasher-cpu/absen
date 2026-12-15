#pragma once
#include <Arduino.h>

// ======================= PIN MAPPING =======================
#define RFID_SS_PIN    5
#define RFID_RST_PIN   27
#define RFID_SCK_PIN   18
#define RFID_MISO_PIN  19
#define RFID_MOSI_PIN  23

#define LCD_SDA_PIN    21
#define LCD_SCL_PIN    22
#define LCD_I2C_ADDR   0x27
#define LCD_COLS       16
#define LCD_ROWS       2

#define BTN_PIN        4
#define BAT_ADC_PIN    34
// ===========================================================

// ---- Baterai ----
constexpr float BAT_MIN_V     = 3.30f;
constexpr float BAT_MAX_V     = 4.20f;
constexpr float BAT_DIV_RATIO = 2.00f;

// ---- Nama file LittleFS ----
#define PERSONNEL_FILE   "/personnel.json"
#define WIFI_FILE        "/wifi.json"
#define SCHEDULE_FILE    "/schedule.json"
#define TIMING_FILE      "/timing.json"
#define SERVER_FILE      "/server.json"
#define PENDING_LOG_FILE "/pending_logs.json"
#define TODAY_ATT_FILE   "/today_attendance.json"

// ---- Waktu ----
#define TZ_WIB       "WIB-7"
#define NTP_SERVER_1 "pool.ntp.org"
#define NTP_SERVER_2 "time.google.com"

// ---- Default URL server ----
#define DEFAULT_GSHEET_URL "https://script.google.com/macros/s/AKfycbwEkqEFgehr5_zzFoafYsZc4puglJK95Ye-zbLoE6FbPE5wYEZQQtjMOu8Etw_lJYVixA/exec"
#define GSHEET_URL_PREFIX  "https://script.google.com/macros/s/"
#define GSHEET_URL_SUFFIX  "/exec"

// ---- Default timing ----
constexpr unsigned long DEFAULT_SYNC_INTERVAL_MS   = 60000;
constexpr unsigned long DEFAULT_BOOT_POLL_MS       = 1000;
constexpr unsigned long DEFAULT_LCD_STATUS_HOLD_MS = 6000;
constexpr unsigned long DEFAULT_MARQUEE_STEP_MS    = 380;
constexpr unsigned long DEFAULT_POST_INTERVAL_MS   = 5000;

// ---- Transport ----
constexpr int      HTTP_CONNECT_TIMEOUT_MS  = 8000;
constexpr int      HTTP_READ_TIMEOUT_MS     = 20000;
constexpr int      SERVER_PROBE_TIMEOUT_MS  = 6000;
constexpr uint8_t  BATCH_MAX                = 6;
constexpr uint8_t  BATCH_MAX_TRIES          = 5;
constexpr uint8_t  BATCH_MAX_REJECTS        = 3;
constexpr uint16_t MAX_UPLOAD_BYTES         = 24576;
