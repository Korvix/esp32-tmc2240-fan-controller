#pragma once
#include <Arduino.h>

// Przyczyna ostatniego restartu + liczniki w NVS (log w RAM ginie przy restarcie).
void resetInfoBegin();              // raz, na starcie setup()
const char* resetReason();          // np. "POWERON", "BROWNOUT", "TASK_WDT"
String resetCounts();               // np. "POWERON:3 SW:1" - przetrwaja tez kolejne OTA
