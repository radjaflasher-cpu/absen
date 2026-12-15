#include "attendance.h"
#include "config.h"
#include "state.h"
#include "personnel.h"
#include "schedule.h"
#include "timeutil.h"
#include "lcd_ui.h"
#include "settings.h"

void processAttendanceUid(const String& rawUid, bool isVirtual) {
  static unsigned long lastVirtualMs = 0;
  if (isVirtual) {
    if (millis() - lastVirtualMs < 1500) return;
    lastVirtualMs = millis();
  }

  String uid = rawUid; uid.trim(); uid.toUpperCase();
  if (uid.length() == 0) return;
  if (isVirtual) Serial.println("[VIRTUAL] UID: " + uid);

  checkAndRolloverDay();

  String tapTime = getCurrentTimeHMS();
  String foundId, foundName;
  bool known = findPersonByUid(uid, foundId, foundName);

  if (!isTodayAttendanceDay()) {
    Serial.println("[ABSEN] Bukan hari absen: " + uid + " @ " + tapTime);
    showWrongAttendanceAlert(known ? foundName : unknownUidTopText, "Bukan Hari Absen");
    return;
  }

  String firstTap;
  if (known && getFirstTapTimeTodayRAM(foundId, firstTap)) {
    if (firstTap == "--:--:--" && tapTime != "--:--:--") {
      markAttendedTodayRAM(foundId, tapTime);
      firstTap = tapTime;
    }
    Serial.println("[ABSEN] Sudah absen: " + foundId + " " + foundName + " @ " + firstTap);
    startAlreadyAttendedMarquee(foundName, firstTap);
    return;
  }

  String reason, status;
  if (!evaluateAttendanceSchedule(reason, status)) {
    Serial.println("[ABSEN] Ditolak: " + reason + " | " + uid + " @ " + tapTime);
    showWrongAttendanceAlert(known ? foundName : unknownUidTopText, reason + " (" + tapTime + ")");
    return;
  }

  if (!known) {
    Serial.println("[ABSEN] UID asing: " + uid + " @ " + tapTime);
    String bot = unknownUidBottomText; bot.trim();
    showWrongAttendanceAlert(unknownUidTopText, bot.length() > 0 ? bot : tapTime);
    return;
  }

  if (tapTime == "--:--:--") {
    Serial.println("[ABSEN] Jam belum sinkron: " + foundId + " " + foundName);
    lcdPrint2Lines(foundName, "Jam belum sinkron", getLcdStatusHoldMs());
  } else {
    Serial.println("[ABSEN] OK: " + foundId + " " + foundName + " [" + status + "] @ " + tapTime);
    lcdPrint2Lines(foundName, tapTime, getLcdStatusHoldMs());
  }

  markAttendedTodayRAM(foundId, tapTime);
  enqueueAttendanceRAM(foundId, foundName, uid, status, tapTime);
}
