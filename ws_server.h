#pragma once
#include <Arduino.h>
#include <WebSocketsServer.h>

void onWebSocketEvent(uint8_t num, WStype_t type, uint8_t* payload, size_t length);

void wsSendNotice(uint8_t clientNum, const String& message);
void wsSendSavedPopup(uint8_t clientNum, const String& message);
void wsSendTimingConfig(uint8_t clientNum);
void wsSendScheduleConfig(uint8_t clientNum);
void wsSendWifiConfig(uint8_t clientNum);
void wsSendServerConfig(uint8_t clientNum);
void wsBroadcastPersonnelList();
void wsBroadcastAlert(const String& top, const String& bottom);
