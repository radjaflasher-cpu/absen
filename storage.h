#pragma once
#include <Arduino.h>
#include <ArduinoJson.h>
#include <LittleFS.h>

bool readJsonFile(const char* path, JsonDocument& doc);
bool atomicWriteJson(const char* path, JsonDocument& doc);
