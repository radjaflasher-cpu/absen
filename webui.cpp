#include "webui.h"
#include "net.h"
#include "settings.h"
#include "filemgr.h"
#include "web_index.h"
#include "web_style.h"
#include "web_app.h"

void redirectToCaptivePortal() {
  String target = "http://" + WiFi.softAPIP().toString() + "/";
  server.sendHeader("Location", target, true);
  server.send(302, "text/plain", "");
}

static void serveProgmem(const char* data, const char* mime) {
  server.sendHeader("Cache-Control", "no-store");
  server.send_P(200, mime, data);
}

static void serveIndex() {
  String page = WEB_INDEX;
  page.replace("%%WS_TOKEN%%", wsToken);
  server.sendHeader("Cache-Control", "no-store");
  server.send(200, "text/html; charset=utf-8", page);
}

void webuiBegin() {
  static bool registered = false;
  if (!registered) {
    registered = true;

    server.on("/", serveIndex);
    server.on("/index.html", serveIndex);
    server.on("/style.css", []() { serveProgmem(WEB_STYLE, "text/css"); });
    server.on("/app.js", []() { serveProgmem(WEB_APP, "application/javascript"); });

    filemgrRoutes(server);

    server.on("/generate_204", redirectToCaptivePortal);
    server.on("/gen_204", redirectToCaptivePortal);
    server.on("/hotspot-detect.html", redirectToCaptivePortal);
    server.on("/library/test/success.html", redirectToCaptivePortal);
    server.on("/ncsi.txt", redirectToCaptivePortal);
    server.on("/connecttest.txt", redirectToCaptivePortal);
    server.on("/redirect", redirectToCaptivePortal);

    server.onNotFound([]() {
      if (enrollMode) redirectToCaptivePortal();
      else server.send(404, "text/plain", "File not found");
    });
  }
  server.begin();
}
