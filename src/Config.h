#pragma once
#include <Arduino.h>

// Tryb działania wentylatora przy utracie łączności z drukarką
enum FailsafeMode : uint8_t {
  FAILSAFE_FULL = 0,  // pełna prędkość (bezpiecznie)
  FAILSAFE_OFF  = 1,  // wyłącz wentylator
  FAILSAFE_HOLD = 2,  // utrzymaj ostatnią prędkość
};

// Wszystkie strojone parametry — zapisywane trwale w NVS (Preferences).
struct Config {
  // --- Połączenie z Moonrakerem ---
  char     moonrakerHost[40] = "192.168.0.82";
  uint16_t moonrakerPort     = 7125;
  uint16_t pollIntervalMs    = 2000;   // co ile odpytywać API

  // --- Cel regulacji ---
  float    targetTemp        = 60.0f;  // docelowa temperatura sterowników [°C]

  // --- Zakres pracy wentylatora ---
  float    minPWM            = 22.0f;  // minimalne obroty robocze [%] (poniżej Noctua staje)
  float    maxPWM            = 100.0f; // maksymalne obroty [%]

  // --- Regulator PI(D) ---
  float    Kp                = 4.0f;
  float    Ki                = 0.15f;
  float    Kd                = 0.0f;

  // --- Histereza włączania/wyłączania ---
  float    offBand           = 8.0f;   // wyłącz gdy temp < target - offBand
  float    onBand            = 2.0f;   // włącz gdy temp >= target - onBand

  // --- Wygładzanie temperatury (EMA) ---
  float    tempEMA           = 0.40f;  // 0..1 — wyżej = mniejsze wygładzanie

  // --- Rozruch (kickstart) ---
  bool     kickstartEnable   = true;
  uint16_t kickstartMs       = 600;    // czas impulsu 100% przy starcie

  // --- Failsafe ---
  uint8_t  failsafeMode      = FAILSAFE_FULL;

  void load();   // wczytaj z NVS (lub domyślne)
  void save();   // zapisz do NVS

  // Zastosuj wartości z JSON-a (z formularza web). Zwraca true jeśli OK.
  bool applyJson(const String& body, String& err);

  // Zwróć bieżącą konfigurację jako JSON (do formularza).
  String toJson() const;

private:
  void clamp();  // ogranicz wartości do sensownych zakresów
};

extern Config gConfig;
