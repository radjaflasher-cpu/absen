#pragma once
#include <Arduino.h>
#include <time.h>

bool hasValidLocalTime(struct tm& outTm);
String getCurrentTimeHMS();
String getCurrentIsoDate();
String getCurrentDayDateStr();
void startNtp();