#pragma once
#include <Arduino.h>

void lcdBegin();
String pad16(const String& s);
void lcdPrint2Lines(const String& l1, const String& l2, unsigned long holdMs = 0);
void startStatusMarquee(const String& top, const String& bottom, unsigned long holdMs);
void startAlreadyAttendedMarquee(const String& personName, const String& firstTapTime);
void showWrongAttendanceAlert(const String& top, const String& bottom);
void updateStatusMarquee();
void updateSplitIdleDisplay();
