#pragma once
#include <Arduino.h>

class WebUI {
public:
  void begin();
  void loop();   // obsługa ElegantOTA (auto-restart po wgraniu)
};

extern WebUI gWeb;
