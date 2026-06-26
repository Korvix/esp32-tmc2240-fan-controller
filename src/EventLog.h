#pragma once
#include <Arduino.h>

// Prosty pierścieniowy log zdarzeń trzymany w RAM — pokazywany w interfejsie
// webowym (/api/log) oraz dublowany na port szeregowy (USB).
class EventLog {
public:
  static const int CAP = 50;

  void add(const String& msg) {
    String line = String(millis() / 1000) + "s  " + msg;
    buf_[head_] = line;
    head_ = (head_ + 1) % CAP;
    if (count_ < CAP) count_++;
    Serial.println(line);
  }

  // printf-podobne
  void addf(const char* fmt, ...) {
    char tmp[160];
    va_list ap;
    va_start(ap, fmt);
    vsnprintf(tmp, sizeof(tmp), fmt, ap);
    va_end(ap);
    add(String(tmp));
  }

  // Zwróć zdarzenia (najnowsze pierwsze) jako tablicę JSON.
  String toJsonArray() const {
    String out = "[";
    for (int i = 0; i < count_; i++) {
      int idx = (head_ - 1 - i + CAP) % CAP;
      if (i) out += ",";
      out += "\"";
      // ucieczka cudzysłowów/backslashy
      for (size_t k = 0; k < buf_[idx].length(); k++) {
        char c = buf_[idx][k];
        if (c == '"' || c == '\\') out += '\\';
        out += c;
      }
      out += "\"";
    }
    out += "]";
    return out;
  }

private:
  String buf_[CAP];
  int head_ = 0;
  int count_ = 0;
};

extern EventLog gLog;
