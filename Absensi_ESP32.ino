#include "config.h"
#include "settings.h"
#include "state.h"
#include "storage.h"
#include "battery.h"
#include "timeutil.h"
#include "rfid.h"
#include "lcd_ui.h"
#include "schedule.h"
#include "personnel.h"
#include "attendance.h"
#include "gsheet.h"
#include "net.h"
#include "ws_server.h"
#include "webui.h"
#include <LittleFS.h>

TaskHandle_t sheetSyncTaskHandle = nullptr;

void setup() {
  Serial.begin(115200);
  delay(200);
  Serial.println("\n=== BOOT ABSENSI ESP32 ===");

  stateMutex = xSemaphoreCreateMutex();
  personnelBegin();

  netBegin();
  batteryBegin();

  lcdBegin();
  lcdPrint2Lines("Init Sistem...", "Tunggu sebentar");

  rfidBegin();

  if (!LittleFS.begin(true)) {
    Serial.println("[FS] LittleFS gagal");
    lcdPrint2Lines("LittleFS Error", "Cek partisi");
    return;
  }

  loadWifiConfig();
  loadTimingConfig();
  loadServerConfig();
  loadSchedule();
  loadPersonnel();
  loadPendingQueueFromFS();
  loadTodayAttendanceFromFS();

  webSocket.onEvent(onWebSocketEvent);

  xTaskCreatePinnedToCore(sheetSyncTask, "SheetSyncTask", 8192, nullptr, 1, &sheetSyncTaskHandle, 0);

  setEnrollMode(false);
}

void loop() {
  handleButton();
  logWifiStatusPeriodic();

  server.handleClient();
  if (wsIsUp()) webSocket.loop();

  if (enrollMode) {
    dnsServer.processNextRequest();
  } else {
    updateStatusMarquee();
    updateSplitIdleDisplay();
  }

  String uid;
  if (rfidReadUid(uid)) {
    if (enrollMode) {
      String m = "{\"type\":\"uid_scanned\",\"uid\":\"" + uid + "\"}";
      webSocket.broadcastTXT(m);
      lcdPrint2Lines("Scan UID:", uid);
    } else {
      processAttendanceUid(uid, false);
    }
  }
}
