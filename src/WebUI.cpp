#include "WebUI.h"
#include "web_assets.h"
#include "Config.h"
#include "FanController.h"
#include "MoonrakerClient.h"
#include "LiveState.h"
#include "EventLog.h"
#include "ResetInfo.h"
#include "Version.h"

#include <WiFi.h>
#include <WiFiManager.h>
#include <WebServer.h>
#include <Update.h>
#include <ArduinoJson.h>

WebUI gWeb;

static WebServer server(80);

static String buildStatusJson() {
  JsonDocument d;
  d["validX"] = gLive.validX;
  d["tempX"]  = gLive.validX ? gLive.tempX : (float)NAN;
  d["validY"] = gLive.validY;
  d["tempY"]  = gLive.validY ? gLive.tempY : (float)NAN;
  d["printing"] = gLive.printing;

  d["pv"]     = gFan.pv();
  d["pvRaw"]  = gFan.pvRaw();
  d["target"] = gConfig.targetTemp;
  d["pwm"]    = gFan.pwmPercent();
  d["duty"]   = gFan.dutyRaw();
  d["rpm"]    = gFan.rpm();
  d["mode"]   = (int)gFan.mode();

  d["err"]    = gFan.error();
  d["pTerm"]  = gFan.pTerm();
  d["iTerm"]  = gFan.iTerm();
  d["rawOut"] = gFan.rawOutput();
  d["kick"]   = gFan.kickstartActive();
  d["stalled"]= gFan.stalled();
  d["manual"]       = gFan.manualActive();
  d["manualPct"]    = gFan.manualPct();
  d["manualRemain"] = gFan.manualRemainingMs() / 1000;

  d["httpCode"]  = gLive.httpCode;
  d["moonOk"]    = (gLive.httpCode == 200);
  d["elapsedMs"] = gLive.elapsedMs;
  d["errorCount"]= gLive.errorCount;
  d["failsafe"]  = gLive.failsafeActive;
  if (gLive.lastOkMs == 0) d["lastOkSec"] = (const char*)nullptr;
  else d["lastOkSec"] = (millis() - gLive.lastOkMs) / 1000;

  bool wc = (WiFi.status() == WL_CONNECTED);
  d["wifiConnected"] = wc;
  d["rssi"] = wc ? WiFi.RSSI() : 0;
  d["ip"]   = wc ? WiFi.localIP().toString() : String("–");
  d["uptime"] = millis() / 1000;
  d["heap"]   = ESP.getFreeHeap();
  d["version"] = FW_VERSION;
  d["resetReason"] = resetReason();
  d["resets"] = resetCounts();

  String out;
  serializeJson(d, out);
  return out;
}

void WebUI::begin() {
  // Strona główna
  server.on("/", HTTP_GET, []() {
    server.send_P(200, "text/html", INDEX_HTML);
  });

  // Stan live + diagnostyka
  server.on("/api/status", HTTP_GET, []() {
    server.send(200, "application/json", buildStatusJson());
  });

  // Konfiguracja — odczyt
  server.on("/api/config", HTTP_GET, []() {
    server.send(200, "application/json", gConfig.toJson());
  });

  // Surowa odpowiedź Moonrakera
  server.on("/api/raw", HTTP_GET, []() {
    server.send(200, "text/plain",
                gLive.rawSnippet.length() ? gLive.rawSnippet : String("(brak danych)"));
  });

  // Log zdarzeń
  server.on("/api/log", HTTP_GET, []() {
    server.send(200, "application/json", gLog.toJsonArray());
  });

  // Konfiguracja — zapis (JSON w body, dostępny jako arg "plain")
  server.on("/api/config", HTTP_POST, []() {
    String body = server.hasArg("plain") ? server.arg("plain") : String();
    String err;
    if (gConfig.applyJson(body, err)) {
      gLog.add("Configuration saved (web)");
      server.send(200, "application/json", "{\"ok\":true}");
    } else {
      server.send(400, "application/json", String("{\"ok\":false,\"err\":\"") + err + "\"}");
    }
  });

  // Reset danych WiFi
  server.on("/api/reset-wifi", HTTP_POST, []() {
    server.send(200, "application/json", "{\"ok\":true}");
    gLog.add("WiFi reset - restart");
    delay(200);
    WiFiManager wm;
    wm.resetSettings();
    ESP.restart();
  });

  // Test ręczny wentylatora — start
  server.on("/api/test", HTTP_POST, []() {
    String body = server.hasArg("plain") ? server.arg("plain") : String();
    JsonDocument doc;
    if (deserializeJson(doc, body)) { server.send(400, "application/json", "{\"ok\":false}"); return; }
    float pct = doc["pct"] | 50.0f;
    uint32_t ms = doc["ms"] | 10000;
    gFan.setManual(pct, ms);
    server.send(200, "application/json", "{\"ok\":true}");
  });

  // Test ręczny — stop
  server.on("/api/test/stop", HTTP_POST, []() {
    gFan.stopManual();
    server.send(200, "application/json", "{\"ok\":true}");
  });

  // --- OTA przez przeglądarkę: http://<IP>/update ---
  server.on("/update", HTTP_GET, []() {
    server.send_P(200, "text/html", UPDATE_HTML);
  });
  server.on("/update", HTTP_POST,
    []() {  // wywołanie po zakończeniu uploadu
      server.sendHeader("Connection", "close");
      server.send(200, "text/plain", Update.hasError() ? "BLAD" : "OK");
      delay(500);
      ESP.restart();
    },
    []() {  // obsługa strumienia pliku
      HTTPUpload& up = server.upload();
      if (up.status == UPLOAD_FILE_START) {
        gLog.addf("OTA start: %s", up.filename.c_str());
        if (!Update.begin(UPDATE_SIZE_UNKNOWN)) Update.printError(Serial);
      } else if (up.status == UPLOAD_FILE_WRITE) {
        if (Update.write(up.buf, up.currentSize) != up.currentSize) Update.printError(Serial);
      } else if (up.status == UPLOAD_FILE_END) {
        if (Update.end(true)) gLog.addf("OTA OK: %u B - restart", up.totalSize);
        else                  Update.printError(Serial);
      } else if (up.status == UPLOAD_FILE_ABORTED) {
        Update.abort();  // bez tego kolejna proba odpada na Update.begin()
        gLog.add("OTA aborted");
      }
    });

  server.begin();
  gLog.add("Web server started (port 80)");
}

void WebUI::loop() {
  server.handleClient();
}
