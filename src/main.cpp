// ESP32-C3 Super Mini — sterownik wentylatora chłodzącego sterowniki TMC2240
// w drukarce Snapmaker U1. Dane temperatury z Moonrakera, regulacja PI,
// interfejs webowy, OTA.

#include <Arduino.h>
#include <WiFi.h>
#include <WiFiManager.h>
#include <ArduinoOTA.h>
#include <Ticker.h>

#include "Config.h"
#include "FanController.h"
#include "MoonrakerClient.h"
#include "LiveState.h"
#include "WebUI.h"
#include "EventLog.h"
#include "ResetInfo.h"
#include "Version.h"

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

// Klony ESP32-C3 Super Mini mają źle dopasowaną antenę — przy pełnej mocy TX
// (~20 dBm) sygnał jest zniekształcony i sieć/hotspot bywa niewidoczna.
// Obniżenie mocy do 8.5 dBm to znana poprawka. Ustawiamy ją po każdym
// starcie radia (zmiana trybu WiFi może przywrócić domyślną moc).
// Wariant buildu: env esp32-c3-super-mini definiuje LOW_TX_POWER,
// env esp32-c3-super-mini-fulltx zostawia domyślną (pełną) moc.
static void applyTxPower() {
#ifdef LOW_TX_POWER
  WiFi.setTxPower(WIFI_POWER_8_5dBm);
#endif
}

static const uint32_t PORTAL_TIMEOUT_S = 180;

// Szybkie miganie diody, gdy działa portal konfiguracyjny (FanCtl-Setup).
static Ticker portalBlink;

// Portal WiFiManagera blokuje setup(), więc bez tego konsola byłaby pusta.
// Osobne zadanie co 5 s wypisuje, że hotspot działa i co zrobić dalej.
static TaskHandle_t portalMsgTask = nullptr;
static volatile uint32_t portalStartMs = 0;
static void portalMsgLoop(void*) {
  for (;;) {
    uint32_t el = (millis() - portalStartMs) / 1000;
    uint32_t left = el < PORTAL_TIMEOUT_S ? PORTAL_TIMEOUT_S - el : 0;
    Serial.printf("[setup] Wi-Fi setup hotspot 'FanCtl-Setup' is ON (open, 2.4 GHz). "
                  "Connect to it and open http://192.168.4.1 | devices connected: %d | "
                  "restart in %lus\n",
                  WiFi.softAPgetStationNum(), (unsigned long)left);
    vTaskDelay(pdMS_TO_TICKS(5000));
  }
}
static void portalBlinkToggle() {
  static bool on = false;
  on = !on;
  ledSet(on);
}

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
  resetInfoBegin();
  gLog.add("=== TMC2240 fan controller " FW_VERSION " - boot ===");
  gLog.addf("Reset reason: %s (all: %s)", resetReason(), resetCounts().c_str());

  pinMode(PIN_LED, OUTPUT);
  ledSet(false);

  gConfig.load();
  gLog.addf("Target=%.1fC  min=%.0f%%  max=%.0f%%  Kp=%.2f Ki=%.2f",
            gConfig.targetTemp, gConfig.minPWM, gConfig.maxPWM, gConfig.Kp, gConfig.Ki);

  gFan.begin(PIN_PWM, PIN_TACH);

  // --- WiFi przez WiFiManager (portal przy braku zapisanej sieci) ---
  WiFi.mode(WIFI_STA);
  // Bez usypiania radia: plytka jest na zasilaniu sieciowym, a modem sleep
  // dodaje setki ms opoznienia i urywa wysylanie strony.
  WiFi.setSleep(false);
  applyTxPower();
  WiFiManager wm;
  wm.setConfigPortalTimeout(PORTAL_TIMEOUT_S);  // 3 min na konfigurację, potem restart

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
  wm.setAPCallback([](WiFiManager*) {
    applyTxPower();
    portalBlink.attach_ms(250, portalBlinkToggle);
    portalStartMs = millis();
    if (!portalMsgTask) xTaskCreate(portalMsgLoop, "portalMsg", 3072, nullptr, 1, &portalMsgTask);
    gLog.add("Setup portal active: SSID 'FanCtl-Setup', open http://192.168.4.1");
  });

  gLog.add("Connecting WiFi (portal SSID 'FanCtl-Setup')");
  bool wifiOk = wm.autoConnect("FanCtl-Setup");
  portalBlink.detach();
  if (portalMsgTask) { vTaskDelete(portalMsgTask); portalMsgTask = nullptr; }
  ledSet(false);
  if (!wifiOk) {
    gLog.add("No WiFi - restart");
    delay(1000);
    ESP.restart();
  }
  applyTxPower();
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

    // Co 30 s krótki status w konsoli (np. żeby łatwo znaleźć IP płytki).
    static uint8_t statusSec = 0;
    if (++statusSec >= 30) {
      statusSec = 0;
      if (WiFi.status() == WL_CONNECTED)
        Serial.printf("[status] WiFi OK, dashboard: http://%s/ | RSSI %d dBm | printer %s:%u\n",
                      WiFi.localIP().toString().c_str(), WiFi.RSSI(),
                      gConfig.moonrakerHost, gConfig.moonrakerPort);
      else
        Serial.println("[status] WiFi disconnected, reconnecting...");
    }
    if (WiFi.status() != WL_CONNECTED) ledSet(blink);
    else if (gLive.failsafeActive)     ledSet(blink);
    else                               ledSet(gFan.fanRunning());
  }
}
