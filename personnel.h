#pragma once
#include <Arduino.h>
#include <ArduinoJson.h>

void personnelBegin();
void personnelLock();
void personnelUnlock();

JsonArray personnelArray();
void loadPersonnel();
bool savePersonnel();
String generateNextId();
bool findPersonByUid(const String& uid, String& outId, String& outName);
String findPersonIdByUid(const String& uid);
String findPersonIdByName(const String& name);
String findUidOwnerId(const String& uid, const String& ignoreId);
String collectAllPersonnelNames(const String& priorityName);
