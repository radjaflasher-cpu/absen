#include "net.h"
#include "config.h"
#include "settings.h"
#include "state.h"
#include "timeutil.h"
#include "lcd_ui.h"
#include "webui.h"
#include "ws_server.h"
#include <esp_system.h>

WebServer server(80);
WebSocketsServer webSocket(81);
DNSServer dnsServer;

String wsToken = "";

static int lastBtnState = HIGH;
static unsigned long lastDebounce = 0;
static const unsigned long DEBOUNCE_MS = 50;
static bool wsUp = false;
static bool apUp = false;

bool wsIsUp() { return wsUp; }

static void generateWsToken() {
  static const char* hex = "0123456789abcdef";
  wsToken = "";
  for (int i = 0; i < 24; i++) wsToken += hex[esp_random() & 0x0F];
}

void wsStart() {
  if (wsUp) return;
  generateWsToken();
  webSocket.begin();
  wsUp = true;
  Serial.println("[WS] aktif");
}

void wsStop() {
  if (!wsUp) return;
  webSocket.close();
  wsUp = false;
  wsToken = "";
  Serial.println("[WS] dihentikan");
}

void wsRestart() {
  wsStop();
  wsStart();
}

void netBegin() {
  pinMode(BTN_PIN, INPUT_PULLUP);
}

void setEnrollMode(bool enable) {
  enrollMode = enable;

  if (enable) {
    if (apUp) return;
    apUp = true;

    flushAllDirtyToFS();
    WiFi.mode(WIFI_AP);
    WiFi.softAP(apSsid.c_str(), apPass.c_str(), 1, false, 1);

    IPAddress apIP = WiFi.softAPIP();
    dnsServer.setErrorReplyCode(DNSReplyCode::NoError);
    dnsServer.start(53, "*", apIP);

    webuiBegin();
    wsStart();
    Serial.println("[MODE] ENROLL AP | " + apSsid + " | " + apIP.toString());
    lcdPrint2Lines("MODE ENROLL AP", apIP.toString());
  } else {
    if (apUp) {
      apUp = false;
      dnsServer.stop();
      server.stop();
      wsStop();
      WiFi.softAPdisconnect(true);
    }
    WiFi.mode(WIFI_STA);
    if (staSsid.length() > 0) {
      WiFi.begin(staSsid.c_str(), staPass.c_str());
    } else {
      Serial.println("[WIFI] SSID STA belum diisi");
    }
    startNtp();
    Serial.println("[MODE] ABSENSI STA | " + staSsid);
    lcdPrint2Lines("MODE ABSENSI", "Konek WiFi...");
  }
}

void handleButton() {
  int reading = digitalRead(BTN_PIN);
  if (reading != lastBtnState) lastDebounce = millis();
  if (millis() - lastDebounce > DEBOUNCE_MS) {
    static int stable = HIGH;
    if (reading != stable) {
      stable = reading;
      if (stable == LOW) setEnrollMode(!enrollMode);
    }
  }
  lastBtnState = reading;
}

void logWifiStatusPeriodic() {
  static unsigned long lastLog = 0;
  static wl_status_t lastStatus = WL_IDLE_STATUS;
  static bool lastEnroll = false;

  bool cur = enrollMode;
  if (cur != lastEnroll) { lastEnroll = cur; lastStatus = WL_IDLE_STATUS; }

  wl_status_t st = WiFi.status();
  if (st == lastStatus && millis() - lastLog < 3000) return;
  lastStatus = st; lastLog = millis();

  if (cur) Serial.println("[WIFI] AP aktif " + WiFi.softAPIP().toString());
  else if (st == WL_CONNECTED) Serial.println("[WIFI] STA ok " + WiFi.localIP().toString());
  else Serial.println("[WIFI] STA belum konek, status=" + String((int)st));
}
