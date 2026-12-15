#pragma once
#include <Arduino.h>
#include <ArduinoJson.h>

JsonObject scheduleDays();
void setDefaultSchedule();
void loadSchedule();
bool saveScheduleFromObj(JsonObject incoming, String& errOut);
bool isTodayAttendanceDay();
bool evaluateAttendanceSchedule(String& reasonOut, String& statusOut);
