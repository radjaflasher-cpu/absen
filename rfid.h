#pragma once
#include <Arduino.h>

void rfidBegin();
bool rfidReadUid(String& outUid);