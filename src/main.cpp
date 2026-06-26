// ESP32-C3 Super Mini — sterownik wentylatora chłodzącego sterowniki TMC2240
// w drukarce Snapmaker U1. Dane temperatury z Moonrakera, regulacja PI,
// interfejs webowy, OTA.

#include <Arduino.h>
#include <WiFi.h>
#include <WiFiManager.h>
#include <ArduinoOTA.h>

#include "Config.h"
#include "FanController.h"
#include "MoonrakerClient.h"
#include "LiveState.h"
#include "WebUI.h"
#include "EventLog.h"

// --- Piny (patrz README / plan) ---
static const int PIN_PWM  = 4;   // GPIO4 → niebieski (PWM Noctua)
static const int PIN_TACH = 3;   // GPIO3 → zielony (tacho)
static const int PIN_LED  = 8;   // wbudowana dioda (logika odwrócona)

// Po ilu kolejnych błędach HTTP wchodzimy w failsafe.
static const int FAILSAFE_THRESHOLD = 3;

EventLog  gLog;
LiveState gLive;

static uint32_t lastPollMs = 0;
static uint32_t lastTickMs = 0;
static uint32_t lastSecMs  = 0;
static bool     lastPrinting = false;
static bool     portalSaved  = false;  // czy użytkownik zapisał dane przez portal

static void ledSet(bool on) { digitalWrite(PIN_LED, on ? LOW : HIGH); } // active-low

static void doPoll() {
  MoonrakerResult r = gMoonraker.poll(gConfig.moonrakerHost, gConfig.moonrakerPort);

  gLive.httpCode  = r.httpCode;
  gLive.elapsedMs = r.elapsedMs;

  if (r.httpOk) {
    gLive.tempX = r.tempX; gLive.validX = r.validX;
    gLive.tempY = r.tempY; gLive.validY = r.validY;
    gLive.printing = r.printing;
    gLive.rawSnippet = r.rawSnippet;
    gLive.errorCount = 0;
    gLive.lastOkMs = millis();
    gLive.failsafeActive = false;

    if (r.printing) {
      float pv;
      if (r.validX && r.validY) pv = max(r.tempX, r.tempY);
      else                      pv = r.validX ? r.tempX : r.tempY;
      gFan.setRegulate(pv);
      lastPrinting = true;
    } else {
      gFan.setOff();
      lastPrinting = false;
    }
  } else {
    gLive.errorCount++;
    if (gLive.errorCount == FAILSAFE_THRESHOLD)
      gLog.addf("Connection lost (HTTP %d) - failsafe", r.httpCode);

    if (gLive.errorCount >= FAILSAFE_THRESHOLD) {
      if (lastPrinting) {
        gLive.failsafeActive = true;
        switch (gConfig.failsafeMode) {
          case FAILSAFE_OFF:  gFan.setOff();  break;
          case FAILSAFE_HOLD: gFan.setHold(); break;
          case FAILSAFE_FULL:
          default:            gFan.setFull(); break;
        }
      } else {
        gFan.setOff();
      }
    }
  }
}

void setup() {
  Serial.begin(115200);
  delay(300);
  gLog.add("=== TMC2240 fan controller - boot ===");

  pinMode(PIN_LED, OUTPUT);
  ledSet(false);

  gConfig.load();
  gLog.addf("Target=%.1fC  min=%.0f%%  max=%.0f%%  Kp=%.2f Ki=%.2f",
            gConfig.targetTemp, gConfig.minPWM, gConfig.maxPWM, gConfig.Kp, gConfig.Ki);

  gFan.begin(PIN_PWM, PIN_TACH);

  // --- WiFi przez WiFiManager (portal przy braku zapisanej sieci) ---
  WiFi.mode(WIFI_STA);
  WiFiManager wm;
  wm.setConfigPortalTimeout(180);  // 3 min na konfigurację, potem restart

  // Dodatkowe pola w portalu: adres i port Moonrakera (drukarki).
  // Portal WiFiManagera nie ma przełącznika języka, więc etykiety po angielsku.
  char portBuf[8];
  snprintf(portBuf, sizeof(portBuf), "%u", gConfig.moonrakerPort);
  WiFiManagerParameter pInfo(
    "<p style='margin:6px 0;font-size:13px'>Printer (Moonraker) address &mdash; "
    "find it in your printer's network settings.</p>");
  WiFiManagerParameter pHost("mhost", "Printer IP address", gConfig.moonrakerHost, 39);
  WiFiManagerParameter pPort("mport", "Moonraker port (default 7125)", portBuf, 6);
  wm.addParameter(&pInfo);
  wm.addParameter(&pHost);
  wm.addParameter(&pPort);
  wm.setSaveConfigCallback([]() { portalSaved = true; });

  gLog.add("Connecting WiFi (portal SSID 'FanCtl-Setup')");
  if (!wm.autoConnect("FanCtl-Setup")) {
    gLog.add("No WiFi - restart");
    delay(1000);
    ESP.restart();
  }
  gLog.addf("WiFi OK, IP=%s", WiFi.localIP().toString().c_str());

  // Jeśli portal był użyty — zapisz wpisany adres drukarki do NVS.
  if (portalSaved) {
    const char* hv = pHost.getValue();
    if (hv && strlen(hv) > 0) strlcpy(gConfig.moonrakerHost, hv, sizeof(gConfig.moonrakerHost));
    int pv = atoi(pPort.getValue());
    if (pv > 0) gConfig.moonrakerPort = (uint16_t)pv;
    gConfig.save();
    gLog.addf("Saved from portal: %s:%u", gConfig.moonrakerHost, gConfig.moonrakerPort);
  }

  // --- OTA z PlatformIO (espota) ---
  ArduinoOTA.setHostname("fanctl-tmc");
  ArduinoOTA.onStart([]() { gLog.add("ArduinoOTA start"); });
  ArduinoOTA.onError([](ota_error_t e) { gLog.addf("ArduinoOTA error %u", e); });
  ArduinoOTA.begin();

  gWeb.begin();

  lastPollMs = millis() - gConfig.pollIntervalMs;  // odpytaj od razu
}

void loop() {
  ArduinoOTA.handle();
  gWeb.loop();

  uint32_t now = millis();

  if (now - lastPollMs >= gConfig.pollIntervalMs) {
    lastPollMs = now;
    doPoll();
  }

  if (now - lastTickMs >= 100) {
    lastTickMs = now;
    gFan.tick();
  }

  if (now - lastSecMs >= 1000) {
    lastSecMs = now;
    gFan.updateRpm();

    // dioda statusu: brak WiFi → miganie; failsafe → szybkie; inaczej → stan wentylatora
    static bool blink = false;
    blink = !blink;
    if (WiFi.status() != WL_CONNECTED) ledSet(blink);
    else if (gLive.failsafeActive)     ledSet(blink);
    else                               ledSet(gFan.fanRunning());
  }
}
