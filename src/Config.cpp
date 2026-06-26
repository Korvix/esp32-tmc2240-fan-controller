#include "Config.h"
#include <Preferences.h>
#include <ArduinoJson.h>

Config gConfig;

static const char* NVS_NS = "fanctl";

template <typename T>
static T clampVal(T v, T lo, T hi) {
  if (v < lo) return lo;
  if (v > hi) return hi;
  return v;
}

void Config::clamp() {
  moonrakerPort  = clampVal<uint16_t>(moonrakerPort, 1, 65535);
  pollIntervalMs = clampVal<uint16_t>(pollIntervalMs, 500, 30000);
  targetTemp     = clampVal<float>(targetTemp, 20.0f, 110.0f);
  minPWM         = clampVal<float>(minPWM, 0.0f, 100.0f);
  maxPWM         = clampVal<float>(maxPWM, 0.0f, 100.0f);
  if (maxPWM < minPWM) maxPWM = minPWM;
  Kp             = clampVal<float>(Kp, 0.0f, 100.0f);
  Ki             = clampVal<float>(Ki, 0.0f, 50.0f);
  Kd             = clampVal<float>(Kd, 0.0f, 100.0f);
  offBand        = clampVal<float>(offBand, 0.0f, 50.0f);
  onBand         = clampVal<float>(onBand, 0.0f, 50.0f);
  tempEMA        = clampVal<float>(tempEMA, 0.05f, 1.0f);
  kickstartMs    = clampVal<uint16_t>(kickstartMs, 0, 5000);
  failsafeMode   = clampVal<uint8_t>(failsafeMode, 0, 2);
}

void Config::load() {
  Preferences p;
  if (!p.begin(NVS_NS, true)) {
    // brak zapisanej konfiguracji — zostają wartości domyślne
    return;
  }
  String host = p.getString("host", moonrakerHost);
  strlcpy(moonrakerHost, host.c_str(), sizeof(moonrakerHost));
  moonrakerPort  = p.getUShort("port", moonrakerPort);
  pollIntervalMs = p.getUShort("poll", pollIntervalMs);
  targetTemp     = p.getFloat("target", targetTemp);
  minPWM         = p.getFloat("minpwm", minPWM);
  maxPWM         = p.getFloat("maxpwm", maxPWM);
  Kp             = p.getFloat("kp", Kp);
  Ki             = p.getFloat("ki", Ki);
  Kd             = p.getFloat("kd", Kd);
  offBand        = p.getFloat("offband", offBand);
  onBand         = p.getFloat("onband", onBand);
  tempEMA        = p.getFloat("ema", tempEMA);
  kickstartEnable= p.getBool("ksen", kickstartEnable);
  kickstartMs    = p.getUShort("ksms", kickstartMs);
  failsafeMode   = p.getUChar("fsmode", failsafeMode);
  p.end();
  clamp();
}

void Config::save() {
  clamp();
  Preferences p;
  if (!p.begin(NVS_NS, false)) return;
  p.putString("host", moonrakerHost);
  p.putUShort("port", moonrakerPort);
  p.putUShort("poll", pollIntervalMs);
  p.putFloat("target", targetTemp);
  p.putFloat("minpwm", minPWM);
  p.putFloat("maxpwm", maxPWM);
  p.putFloat("kp", Kp);
  p.putFloat("ki", Ki);
  p.putFloat("kd", Kd);
  p.putFloat("offband", offBand);
  p.putFloat("onband", onBand);
  p.putFloat("ema", tempEMA);
  p.putBool("ksen", kickstartEnable);
  p.putUShort("ksms", kickstartMs);
  p.putUChar("fsmode", failsafeMode);
  p.end();
}

bool Config::applyJson(const String& body, String& err) {
  JsonDocument doc;
  DeserializationError e = deserializeJson(doc, body);
  if (e) { err = String("Bledny JSON: ") + e.c_str(); return false; }

  if (doc["moonrakerHost"].is<const char*>())
    strlcpy(moonrakerHost, doc["moonrakerHost"].as<const char*>(), sizeof(moonrakerHost));
  if (doc["moonrakerPort"].is<int>())   moonrakerPort  = doc["moonrakerPort"].as<uint16_t>();
  if (doc["pollIntervalMs"].is<int>())  pollIntervalMs = doc["pollIntervalMs"].as<uint16_t>();
  if (doc["targetTemp"].is<float>())    targetTemp     = doc["targetTemp"].as<float>();
  if (doc["minPWM"].is<float>())        minPWM         = doc["minPWM"].as<float>();
  if (doc["maxPWM"].is<float>())        maxPWM         = doc["maxPWM"].as<float>();
  if (doc["Kp"].is<float>())            Kp             = doc["Kp"].as<float>();
  if (doc["Ki"].is<float>())            Ki             = doc["Ki"].as<float>();
  if (doc["Kd"].is<float>())            Kd             = doc["Kd"].as<float>();
  if (doc["offBand"].is<float>())       offBand        = doc["offBand"].as<float>();
  if (doc["onBand"].is<float>())        onBand         = doc["onBand"].as<float>();
  if (doc["tempEMA"].is<float>())       tempEMA        = doc["tempEMA"].as<float>();
  if (doc["kickstartEnable"].is<bool>())kickstartEnable= doc["kickstartEnable"].as<bool>();
  if (doc["kickstartMs"].is<int>())     kickstartMs    = doc["kickstartMs"].as<uint16_t>();
  if (doc["failsafeMode"].is<int>())    failsafeMode   = doc["failsafeMode"].as<uint8_t>();

  clamp();
  save();
  return true;
}

String Config::toJson() const {
  JsonDocument doc;
  doc["moonrakerHost"]   = moonrakerHost;
  doc["moonrakerPort"]   = moonrakerPort;
  doc["pollIntervalMs"]  = pollIntervalMs;
  doc["targetTemp"]      = targetTemp;
  doc["minPWM"]          = minPWM;
  doc["maxPWM"]          = maxPWM;
  doc["Kp"]              = Kp;
  doc["Ki"]              = Ki;
  doc["Kd"]              = Kd;
  doc["offBand"]         = offBand;
  doc["onBand"]          = onBand;
  doc["tempEMA"]         = tempEMA;
  doc["kickstartEnable"] = kickstartEnable;
  doc["kickstartMs"]     = kickstartMs;
  doc["failsafeMode"]    = failsafeMode;
  String out;
  serializeJson(doc, out);
  return out;
}
