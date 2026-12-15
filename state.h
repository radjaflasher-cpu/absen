#pragma once
#include <Arduino.h>
#include <ArduinoJson.h>
#include <vector>
#include <map>
#include <algorithm>
#include "freertos/FreeRTOS.h"
#include "freertos/semphr.h"

struct PendingLog {
  String id;
  String name;
  String uid;
  String status;
  String time;
  uint8_t tries = 0;
  uint8_t rejects = 0;
  bool sendAllNames = false;
};

extern SemaphoreHandle_t stateMutex;
extern std::vector<PendingLog> ramQueue;
extern bool pendingDirty;
extern std::map<String, String> todayAttendedTimes;
extern String activeAttendanceDate;
extern bool todayAttDirty;
extern bool todayDataStale;
extern bool initialSheetFetched;
extern String fetchedSheetDate;

bool lockState(TickType_t timeoutTicks = pdMS_TO_TICKS(200));
void unlockState();

void flushPendingQueueToFS_Locked();
void flushTodayAttendanceToFS_Locked();
void flushAllDirtyToFS();
void loadPendingQueueFromFS();
void loadTodayAttendanceFromFS();
void checkAndRolloverDay_Locked(const String& nowIsoDate);
void checkAndRolloverDay();
bool getFirstTapTimeTodayRAM(const String& personId, String& outTime);
void markAttendedTodayRAM(const String& personId, const String& tapTimeStr);
void forgetPersonToday(const String& personId);
void dropPersonFromQueue(const String& personId);

void enqueueAttendanceRAM(const String& id, const String& name, const String& uid,
                          const String& status, const String& tapTime);
void dequeueBatch(int count);
void rotateFailedBatch(int count, bool rejected);
size_t queueSize();
