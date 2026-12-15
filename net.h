#pragma once
#include <Arduino.h>
#include <WiFi.h>
#include <WebServer.h>
#include <WebSocketsServer.h>
#include <DNSServer.h>

extern WebServer server;
extern WebSocketsServer webSocket;
extern DNSServer dnsServer;
extern String wsToken;

bool wsIsUp();
void wsStart();
void wsStop();
void wsRestart();

void netBegin();
void setEnrollMode(bool enable);
void handleButton();
void logWifiStatusPeriodic();
