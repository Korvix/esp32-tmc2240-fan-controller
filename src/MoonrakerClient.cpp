#include "MoonrakerClient.h"
#include <HTTPClient.h>
#include <WiFi.h>
#include <ArduinoJson.h>

MoonrakerClient gMoonraker;

MoonrakerResult MoonrakerClient::poll(const char* host, uint16_t port, uint16_t timeoutMs) {
  MoonrakerResult r;

  if (WiFi.status() != WL_CONNECTED) {
    r.httpCode = -1000;  // brak WiFi
    return r;
  }

  // Endpoint: /printer/objects/query?tmc2240 stepper_x&tmc2240 stepper_y
  // Spacje muszą być zakodowane jako %20.
  String url = "http://";
  url += host;
  url += ":";
  url += String(port);
  url += "/printer/objects/query?tmc2240%20stepper_x&tmc2240%20stepper_y";

  HTTPClient http;
  http.setConnectTimeout(timeoutMs);
  http.setTimeout(timeoutMs);

  uint32_t t0 = millis();
  if (!http.begin(url)) {
    r.httpCode = -1001;
    r.elapsedMs = millis() - t0;
    return r;
  }

  int code = http.GET();
  r.httpCode = code;

  if (code != HTTP_CODE_OK) {
    r.elapsedMs = millis() - t0;
    http.end();
    return r;
  }

  String payload = http.getString();
  r.elapsedMs = millis() - t0;
  http.end();

  // zachowaj fragment do podglądu
  r.rawSnippet = payload.substring(0, min((size_t)600, (size_t)payload.length()));

  JsonDocument doc;
  DeserializationError e = deserializeJson(doc, payload);
  if (e) {
    r.httpCode = -1002;  // błąd parsowania
    return r;
  }

  JsonObject status = doc["result"]["status"];
  if (status.isNull()) {
    r.httpCode = -1003;  // nieoczekiwana struktura
    return r;
  }

  JsonVariant sx = status["tmc2240 stepper_x"]["temperature"];
  JsonVariant sy = status["tmc2240 stepper_y"]["temperature"];

  if (!sx.isNull()) { r.tempX = sx.as<float>(); r.validX = true; }
  if (!sy.isNull()) { r.tempY = sy.as<float>(); r.validY = true; }

  r.printing = r.validX || r.validY;
  r.httpOk = true;
  return r;
}
