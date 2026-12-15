#pragma once
#include <Arduino.h>

extern String staSsid, staPass, apSsid, apPass;
extern String gsheetUrl;
extern volatile unsigned long syncIntervalMs, bootPollMs, lcdStatusHoldMs, marqueeStepMs, postIntervalMs;
extern String idleTopText, idleBottomText, unknownUidTopText, unknownUidBottomText;
extern volatile bool enrollMode;

unsigned long getSyncIntervalMs();
unsigned long getBootPollMs();
unsigned long getLcdStatusHoldMs();
unsigned long getMarqueeStepMs();
unsigned long getPostIntervalMs();

void loadWifiConfig();
bool saveWifiConfig();
void loadTimingConfig();
bool saveTimingConfig();
unsigned long sanitizeTimingValue(unsigned long v, unsigned long lo, unsigned long hi, unsigned long fb);