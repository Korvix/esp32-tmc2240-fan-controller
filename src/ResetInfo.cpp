#include "ResetInfo.h"
#include <Preferences.h>
#include <esp_system.h>

// Kolejnosc jak w esp_reset_reason_t
static const char* const NAMES[] = {"UNKNOWN", "POWERON", "EXT", "SW", "PANIC", "INT_WDT",
                                    "TASK_WDT", "WDT", "DEEPSLEEP", "BROWNOUT", "SDIO"};
static const int N = sizeof(NAMES) / sizeof(NAMES[0]);
static_assert(ESP_RST_SDIO == N - 1, "NAMES nie pasuje do esp_reset_reason_t");

static int    reason_ = 0;
static String counts_;

void resetInfoBegin() {
  int r = (int)esp_reset_reason();
  reason_ = (r >= 0 && r < N) ? r : 0;

  Preferences p;
  if (!p.begin("resets", false)) return;
  p.putUInt(NAMES[reason_], p.getUInt(NAMES[reason_], 0) + 1);
  for (int i = 0; i < N; i++) {
    uint32_t c = p.getUInt(NAMES[i], 0);
    if (!c) continue;
    if (counts_.length()) counts_ += " ";
    counts_ += String(NAMES[i]) + ":" + c;
  }
  p.end();
}

const char* resetReason() { return NAMES[reason_]; }
String resetCounts() { return counts_; }
