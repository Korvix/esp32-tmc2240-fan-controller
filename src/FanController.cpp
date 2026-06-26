#include "FanController.h"
#include "Config.h"
#include "EventLog.h"

FanController gFan;

// --- LEDC (PWM) ---
static const int   LEDC_CH   = 0;
static const int   LEDC_RES  = 10;     // 10-bit → duty 0..1023
static const int   LEDC_FREQ = 25000;  // 25 kHz (standard Noctua/Intel 4-pin)
static const uint32_t DUTY_MAX = (1u << LEDC_RES) - 1;

// --- Tacho (licznik impulsów w ISR) ---
static volatile uint32_t s_tachCount = 0;
static void IRAM_ATTR tachISR() { s_tachCount++; }

static float clampf(float v, float lo, float hi) {
  if (v < lo) return lo;
  if (v > hi) return hi;
  return v;
}

void FanController::begin(int pwmPin, int tachPin) {
  pwmPin_  = pwmPin;
  tachPin_ = tachPin;

  ledcSetup(LEDC_CH, LEDC_FREQ, LEDC_RES);
  ledcAttachPin(pwmPin_, LEDC_CH);
  writePwm(0);

  pinMode(tachPin_, INPUT_PULLUP);
  attachInterrupt(digitalPinToInterrupt(tachPin_), tachISR, FALLING);

  lastTickMs_ = millis();
  lastRpmMs_  = millis();
}

void FanController::writePwm(float percent) {
  percent = clampf(percent, 0.0f, 100.0f);
  pwmPct_ = percent;
  dutyRaw_ = (uint32_t)lroundf(percent / 100.0f * DUTY_MAX);
  ledcWrite(LEDC_CH, dutyRaw_);
}

void FanController::setRegulate(float processValue) {
  mode_ = FM_REGULATE;
  pvRaw_ = processValue;
  // wygładzanie EMA
  if (isnan(pv_)) pv_ = processValue;
  else pv_ = pv_ * (1.0f - gConfig.tempEMA) + processValue * gConfig.tempEMA;
}

void FanController::setOff()  { mode_ = FM_OFF; }
void FanController::setFull() { mode_ = FM_FULL; }
void FanController::setHold() { mode_ = FM_HOLD; }

void FanController::setManual(float percent, uint32_t durationMs) {
  percent = clampf(percent, 0.0f, 100.0f);
  if (durationMs > 120000) durationMs = 120000;  // limit bezpieczeństwa: max 2 min
  manualPct_ = percent;
  manualUntilMs_ = millis() + durationMs;
  gLog.addf("Manual test: %.0f%% for %us", percent, durationMs / 1000);
}

void FanController::stopManual() {
  if (manualActive()) gLog.add("Manual test stopped");
  manualUntilMs_ = 0;
}

void FanController::tick() {
  uint32_t now = millis();
  float dt = (now - lastTickMs_) / 1000.0f;
  if (dt <= 0) dt = 0.001f;
  lastTickMs_ = now;

  // Test ręczny nadpisuje wszystko, dopóki trwa.
  if (manualActive()) {
    manualWasActive_ = true;
    writePwm(manualPct_);
    return;
  }
  if (manualWasActive_) {
    // wyjście z testu — wyzeruj stan regulatora, by wznowić czysto
    manualWasActive_ = false;
    iTerm_ = 0; fanOn_ = false; kickActive_ = false;
  }

  // Kickstart ma priorytet, dopóki trwa.
  if (kickActive_) {
    if (now < kickEndMs_) { writePwm(100.0f); return; }
    kickActive_ = false;
  }

  switch (mode_) {
    case FM_OFF: {
      if (fanOn_) gLog.add("Fan OFF (idle)");
      fanOn_ = false;
      iTerm_ = 0; pTerm_ = 0; rawOut_ = 0; err_ = 0;
      writePwm(0);
      return;
    }

    case FM_FULL: {
      err_ = 0; pTerm_ = 0; iTerm_ = gConfig.maxPWM; rawOut_ = 100;
      writePwm(100.0f);
      return;
    }

    case FM_HOLD: {
      // utrzymaj ostatnią prędkość (nic nie zmieniaj)
      writePwm(pwmPct_);
      return;
    }

    case FM_REGULATE:
    default:
      break;
  }

  // --- Tryb REGULATE ---
  if (isnan(pv_)) { writePwm(0); return; }

  const float target = gConfig.targetTemp;

  // Histereza włączania / wyłączania.
  if (!fanOn_) {
    if (pv_ >= target - gConfig.onBand) {
      fanOn_ = true;
      iTerm_ = gConfig.minPWM;  // bumpless start: zacznij od minimum
      if (gConfig.kickstartEnable && gConfig.kickstartMs > 0) {
        kickActive_ = true;
        kickEndMs_ = now + gConfig.kickstartMs;
        gLog.addf("Fan start (kickstart %ums), temp=%.1f", gConfig.kickstartMs, pv_);
        writePwm(100.0f);
        return;
      }
      gLog.addf("Fan start, temp=%.1f", pv_);
    } else {
      writePwm(0);
      return;
    }
  } else {
    if (pv_ < target - gConfig.offBand) {
      fanOn_ = false;
      iTerm_ = 0;
      gLog.addf("Fan stop (cool enough), temp=%.1f", pv_);
      writePwm(0);
      return;
    }
  }

  // --- Regulator PI (odwrotnie działający: temp > cel → więcej obrotów) ---
  err_ = pv_ - target;
  pTerm_ = gConfig.Kp * err_;

  float candidate = pTerm_ + iTerm_ + gConfig.Kd * 0.0f;  // Kd zarezerwowane
  bool satHi = candidate > gConfig.maxPWM;
  bool satLo = candidate < gConfig.minPWM;
  // anti-windup: nie całkuj dalej w stronę nasycenia
  if (!((satHi && err_ > 0) || (satLo && err_ < 0))) {
    iTerm_ += gConfig.Ki * err_ * dt;
    iTerm_ = clampf(iTerm_, 0.0f, gConfig.maxPWM);
  }

  rawOut_ = pTerm_ + iTerm_;
  float out = clampf(rawOut_, gConfig.minPWM, gConfig.maxPWM);
  writePwm(out);
}

void FanController::updateRpm() {
  uint32_t now = millis();
  float dt = (now - lastRpmMs_) / 1000.0f;
  if (dt < 0.2f) return;
  lastRpmMs_ = now;

  noInterrupts();
  uint32_t pulses = s_tachCount;
  s_tachCount = 0;
  interrupts();

  // Noctua: 2 impulsy na obrót.
  rpm_ = (int)lroundf((pulses * 30.0f) / dt);
}
