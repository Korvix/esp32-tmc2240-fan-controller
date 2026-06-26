#pragma once
#include <Arduino.h>

// Wynik pojedynczego odpytania Moonrakera.
struct MoonrakerResult {
  bool   httpOk     = false;  // czy zapytanie HTTP się powiodło i sparsowało
  int    httpCode   = 0;      // kod HTTP (lub <0 = błąd klienta)
  long   elapsedMs  = 0;      // czas odpowiedzi
  float  tempX      = NAN;    // temperatura stepper_x
  float  tempY      = NAN;    // temperatura stepper_y
  bool   validX     = false;  // false gdy pole było null
  bool   validY     = false;
  bool   printing   = false;  // true gdy jakakolwiek temperatura jest ważna
  String rawSnippet;          // surowa odpowiedź (do podglądu /api/raw)
};

class MoonrakerClient {
public:
  // Wykonaj zapytanie. Blokujące (HTTPClient), wywoływane co pollInterval.
  MoonrakerResult poll(const char* host, uint16_t port, uint16_t timeoutMs = 1500);
};

extern MoonrakerClient gMoonraker;
