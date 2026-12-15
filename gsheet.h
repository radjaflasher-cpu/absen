#pragma once
#include <Arduino.h>

String getGsheetUrl();
bool setGsheetUrl(const String& url);
void loadServerConfig();
bool saveServerConfig();
bool isValidServerUrl(const String& url);
int8_t getServerProbe();
bool probeServer();
void legacyResetState();

bool postBatchToSheet(uint8_t maxItems, int& outSent, bool& outRejected);
bool syncTodayFromSheet(bool isInitialBootSync);
void sheetSyncTask(void* pvParameters);
