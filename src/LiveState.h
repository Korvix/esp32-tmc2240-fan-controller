#pragma once
#include <Arduino.h>

// Stan aktualizowany przez main (po każdym odpytaniu Moonrakera) i czytany
// przez WebUI do budowy /api/status oraz /api/raw.
struct LiveState {
  // ostatni odczyt
  float  tempX = NAN, tempY = NAN;
  bool   validX = false, validY = false;
  bool   printing = false;

  // łączność
  int    httpCode = 0;
  long   elapsedMs = 0;
  int    errorCount = 0;       // kolejne nieudane odpytania
  uint32_t lastOkMs = 0;       // millis ostatniego udanego odczytu (0 = nigdy)
  bool   failsafeActive = false;

  String rawSnippet;
};

extern LiveState gLive;
