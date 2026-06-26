#pragma once
#include <Arduino.h>

// Tryb pracy ustawiany przez logikę nadrzędną (main) na podstawie danych
// z Moonrakera.
enum FanMode : uint8_t {
  FM_OFF       = 0,  // drukarka bezczynna lub świadomie wyłączony
  FM_REGULATE  = 1,  // druk trwa — regulacja PI do temperatury docelowej
  FM_FULL      = 2,  // failsafe: pełna prędkość
  FM_HOLD      = 3,  // failsafe: utrzymaj ostatnią prędkość
};

class FanController {
public:
  void begin(int pwmPin, int tachPin);

  // Ustaw tryb regulacji i bieżącą temperaturę (max ze sterowników).
  void setRegulate(float processValue);
  void setOff();
  void setFull();
  void setHold();

  // Test ręczny: wymuś zadane obroty na określony czas (ms). Nadpisuje
  // regulację. Czas ograniczony wewnętrznie ze względów bezpieczeństwa.
  void setManual(float percent, uint32_t durationMs);
  void stopManual();
  bool     manualActive()      const { return millis() < manualUntilMs_; }
  uint32_t manualRemainingMs() const { uint32_t n = millis(); return n < manualUntilMs_ ? manualUntilMs_ - n : 0; }
  float    manualPct()         const { return manualPct_; }

  // Krok regulatora — wołać cyklicznie (np. co 100 ms). Zwraca/ustawia PWM.
  void tick();

  // Przeliczenie RPM z licznika impulsów tacho — wołać co ~1 s.
  void updateRpm();

  // --- Gettery diagnostyczne ---
  FanMode mode()        const { return mode_; }
  float   pv()          const { return pv_; }       // wejście po EMA
  float   pvRaw()       const { return pvRaw_; }     // surowe wejście
  float   error()       const { return err_; }
  float   pTerm()       const { return pTerm_; }
  float   iTerm()       const { return iTerm_; }
  float   rawOutput()   const { return rawOut_; }
  float   pwmPercent()  const { return pwmPct_; }
  uint32_t dutyRaw()    const { return dutyRaw_; }
  bool    fanRunning()  const { return pwmPct_ > 0.01f; }
  bool    kickstartActive() const { return kickActive_; }
  int     rpm()         const { return rpm_; }
  bool    stalled()     const { return pwmPct_ > 5.0f && rpm_ == 0; }

private:
  void writePwm(float percent);

  // piny / LEDC
  int pwmPin_  = -1;
  int tachPin_ = -1;

  // stan regulatora
  FanMode mode_   = FM_OFF;
  float pvRaw_    = NAN;
  float pv_       = NAN;     // po wygładzaniu EMA
  float err_      = 0;
  float pTerm_    = 0;
  float iTerm_    = 0;       // stan całki (w jednostkach %)
  float rawOut_   = 0;
  float pwmPct_   = 0;
  uint32_t dutyRaw_ = 0;

  bool  fanOn_    = false;   // czy wentylator jest w stanie "włączony" (histereza)
  uint32_t lastTickMs_ = 0;

  // kickstart
  bool  kickActive_   = false;
  uint32_t kickEndMs_ = 0;

  // test ręczny
  uint32_t manualUntilMs_ = 0;
  float manualPct_        = 0;
  bool  manualWasActive_  = false;

  // RPM
  uint32_t lastRpmMs_ = 0;
  int   rpm_ = 0;
};

extern FanController gFan;
