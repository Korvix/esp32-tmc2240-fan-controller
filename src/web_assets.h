#pragma once
#include <Arduino.h>

// Dashboard (osadzony w pamięci programu).
// - 3 poziomy zaawansowania (Simple / Standard / Advanced)
// - dwujęzyczny interfejs (domyślnie EN, przełącznik EN/PL)
// - pomoc kontekstowa "?" przy każdym trudniejszym ustawieniu
static const char INDEX_HTML[] PROGMEM = R"HTML(<!DOCTYPE html>
<html lang="en">
<head>
<meta charset="utf-8">
<meta name="viewport" content="width=device-width, initial-scale=1">
<title>TMC2240 Fan Controller</title>
<style>
  :root{--bg:#0f1419;--card:#1b2330;--mut:#8b97a7;--fg:#e6edf3;--acc:#3fb950;--warn:#d29922;--err:#f85149;--blu:#388bfd}
  *{box-sizing:border-box}
  body{margin:0;font-family:system-ui,Segoe UI,Roboto,sans-serif;background:var(--bg);color:var(--fg);font-size:15px}
  .wrap{max-width:880px;margin:0 auto;padding:16px}
  .top{display:flex;justify-content:space-between;align-items:center;gap:10px}
  h1{font-size:20px;margin:4px 0 10px}
  h2{font-size:14px;color:var(--mut);text-transform:uppercase;letter-spacing:.5px;margin:22px 0 10px}
  .langsw button{background:#141b25;color:var(--mut);border:1px solid #2c3a4d;border-radius:6px;padding:5px 9px;font-size:12px;cursor:pointer;margin-left:4px}
  .langsw button.on{background:var(--blu);color:#fff;border-color:var(--blu)}
  .tier-sw{display:flex;gap:6px;background:#141b25;padding:5px;border-radius:10px;margin-bottom:12px}
  .tier-sw button{flex:1;background:transparent;color:var(--mut);border:none;padding:9px;border-radius:7px;font-size:14px;cursor:pointer}
  .tier-sw button.on{background:var(--blu);color:#fff;font-weight:600}
  .hint{background:#13241a;border-left:3px solid var(--acc);padding:10px 12px;border-radius:6px;color:#bfe9c8;font-size:14px;margin-bottom:12px}
  .badges{display:flex;gap:8px;flex-wrap:wrap;margin-bottom:8px}
  .badge{padding:4px 10px;border-radius:20px;font-size:13px;background:#2a3441}
  .b-ok{background:#17331f;color:var(--acc)} .b-err{background:#3a1d1d;color:var(--err)} .b-warn{background:#3a3115;color:var(--warn)}
  .grid{display:grid;grid-template-columns:repeat(auto-fit,minmax(130px,1fr));gap:10px}
  .card{background:var(--card);border-radius:10px;padding:12px}
  .card .lbl{font-size:12px;color:var(--mut)} .card .val{font-size:24px;font-weight:600;margin-top:2px}
  .card .unit{font-size:13px;color:var(--mut)}
  table{width:100%;border-collapse:collapse;background:var(--card);border-radius:10px;overflow:hidden}
  td{padding:7px 12px;border-bottom:1px solid #243040;font-size:14px}
  td:first-child{color:var(--mut)} tr:last-child td{border-bottom:none}
  .panel{background:var(--card);border-radius:10px;padding:14px}
  .setting{border-bottom:1px solid #1f2937}
  .setting:last-of-type{border-bottom:none}
  .row{display:flex;justify-content:space-between;align-items:center;gap:10px;padding:8px 0}
  .row label{color:var(--mut);font-size:14px;flex:1;display:flex;align-items:center;gap:7px}
  input,select{background:#0f1620;border:1px solid #2c3a4d;color:var(--fg);border-radius:6px;padding:6px 8px;width:140px;font-size:14px}
  input[type=checkbox]{width:auto}
  .info{background:#243040;color:var(--blu);border:none;border-radius:50%;width:19px;height:19px;font-size:12px;line-height:1;cursor:pointer;padding:0;margin:0;flex:none;font-weight:700}
  .help{color:#9fb0c3;font-size:13px;line-height:1.5;background:#0e1620;border-radius:6px;padding:9px 11px;margin:0 0 8px}
  button{background:var(--blu);color:#fff;border:none;border-radius:7px;padding:9px 16px;font-size:14px;cursor:pointer;margin-top:6px}
  button.sec{background:#2a3441;color:var(--fg)}
  button.tbtn{background:#243040;color:var(--fg);margin:3px 4px 3px 0;padding:8px 12px}
  button.stop{background:#3a1d1d;color:var(--err)}
  a.btn{display:inline-block;text-decoration:none;background:var(--acc);color:#04210c;border-radius:7px;padding:9px 16px;font-weight:600;margin:6px 8px 0 0}
  .log{background:#0c1117;border-radius:8px;padding:10px;font-family:ui-monospace,Consolas,monospace;font-size:12px;line-height:1.5;max-height:240px;overflow:auto;white-space:pre-wrap}
  pre.raw{background:#0c1117;border-radius:8px;padding:10px;font-size:11px;overflow:auto;max-height:200px}
  .muted{color:var(--mut);font-size:13px}
  .ok{color:var(--acc)} .warn{color:var(--warn)} .err{color:var(--err)}
  .chartbox{background:var(--card);border-radius:10px;padding:10px 12px;margin-bottom:10px}
  .chartbox .clbl{font-size:13px;color:var(--mut);margin-bottom:4px}
  canvas{width:100%;height:110px;display:block}
</style>
</head>
<body>
<div class="wrap">
  <div class="top">
    <h1>🌀 <span data-i18n="title"></span></h1>
    <div class="langsw"><button id="lang-en" onclick="setLang('en')">EN</button><button id="lang-pl" onclick="setLang('pl')">PL</button></div>
  </div>

  <div class="tier-sw">
    <button id="tb1" onclick="setTier(1)" data-i18n="t_simple"></button>
    <button id="tb2" onclick="setTier(2)" data-i18n="t_standard"></button>
    <button id="tb3" onclick="setTier(3)" data-i18n="t_advanced"></button>
  </div>

  <div class="hint" data-max="1" data-i18n-html="hint"></div>

  <div class="badges">
    <span id="b-print" class="badge" data-min="1">…</span>
    <span id="b-mode" class="badge" data-min="1">…</span>
    <span id="b-wifi" class="badge" data-min="2">…</span>
    <span id="b-moon" class="badge" data-min="2">…</span>
  </div>

  <div class="grid">
    <div class="card" data-min="1"><div class="lbl" data-i18n="card_pv"></div><div class="val"><span id="pv">–</span><span class="unit">°C</span></div></div>
    <div class="card" data-min="1"><div class="lbl" data-i18n="card_target"></div><div class="val"><span id="tg">–</span><span class="unit">°C</span></div></div>
    <div class="card" data-min="1"><div class="lbl" data-i18n="card_fan"></div><div class="val"><span id="pwm">–</span><span class="unit">%</span></div></div>
    <div class="card" data-min="1"><div class="lbl" data-i18n="card_rpm"></div><div class="val"><span id="rpm">–</span><span class="unit">RPM</span></div></div>
    <div class="card" data-min="2"><div class="lbl">Temp X</div><div class="val"><span id="tx">–</span><span class="unit">°C</span></div></div>
    <div class="card" data-min="2"><div class="lbl">Temp Y</div><div class="val"><span id="ty">–</span><span class="unit">°C</span></div></div>
  </div>

  <h2 data-min="1" data-i18n="h_test"></h2>
  <div class="panel" data-min="1">
    <p class="muted" style="margin-top:0" data-i18n="test_desc"></p>
    <div>
      <button class="tbtn" onclick="test(30)">30%</button>
      <button class="tbtn" onclick="test(50)">50%</button>
      <button class="tbtn" onclick="test(75)">75%</button>
      <button class="tbtn" onclick="test(100)">100%</button>
      <button class="tbtn stop" onclick="testStop()">■ <span data-i18n="test_stop"></span></button>
    </div>
    <div id="test-state" class="muted" style="margin-top:6px"></div>
  </div>

  <h2 data-min="2" data-i18n="h_charts"></h2>
  <div data-min="2">
    <div class="chartbox"><div class="clbl"><span data-i18n="ch_temp"></span> <span style="color:var(--acc)" data-i18n="ch_temp_d"></span> <span style="color:var(--warn)" data-i18n="ch_temp_t"></span> [°C]</div><canvas id="chT"></canvas></div>
    <div class="chartbox"><div class="clbl"><span data-i18n="ch_fan"></span> [%]</div><canvas id="chP"></canvas></div>
    <div class="chartbox"><div class="clbl"><span data-i18n="ch_rpm"></span> [RPM]</div><canvas id="chR"></canvas></div>
  </div>

  <h2 data-min="1" data-i18n="h_config"></h2>
  <form id="cfg" class="panel" onsubmit="return saveCfg(event)">
    <div class="setting" data-min="1">
      <div class="row"><label><span data-i18n="lbl_target"></span> <button type="button" class="info" onclick="toggleHelp('target')">?</button></label><input name="targetTemp" type="number" step="0.5"></div>
      <div class="help" data-helpfor="target" style="display:none"></div>
    </div>
    <div class="setting" data-min="1">
      <div class="row"><label><span data-i18n="lbl_minpwm"></span> <button type="button" class="info" onclick="toggleHelp('minpwm')">?</button></label><input name="minPWM" type="number" step="1"></div>
      <div class="help" data-helpfor="minpwm" style="display:none"></div>
    </div>
    <div class="setting" data-min="2">
      <div class="row"><label><span data-i18n="lbl_maxpwm"></span> <button type="button" class="info" onclick="toggleHelp('maxpwm')">?</button></label><input name="maxPWM" type="number" step="1"></div>
      <div class="help" data-helpfor="maxpwm" style="display:none"></div>
    </div>
    <div class="setting" data-min="2">
      <div class="row"><label><span data-i18n="lbl_failsafe"></span> <button type="button" class="info" onclick="toggleHelp('failsafe')">?</button></label>
        <select name="failsafeMode"><option value="0" data-i18n="fs_full"></option><option value="1" data-i18n="fs_off"></option><option value="2" data-i18n="fs_last"></option></select>
      </div>
      <div class="help" data-helpfor="failsafe" style="display:none"></div>
    </div>
    <div class="setting" data-min="2">
      <div class="row"><label><span data-i18n="lbl_host"></span> <button type="button" class="info" onclick="toggleHelp('host')">?</button></label><input name="moonrakerHost" type="text"></div>
      <div class="help" data-helpfor="host" style="display:none"></div>
    </div>
    <div class="setting" data-min="2">
      <div class="row"><label><span data-i18n="lbl_port"></span> <button type="button" class="info" onclick="toggleHelp('port')">?</button></label><input name="moonrakerPort" type="number"></div>
      <div class="help" data-helpfor="port" style="display:none"></div>
    </div>
    <div class="setting" data-min="2">
      <div class="row"><label><span data-i18n="lbl_poll"></span> <button type="button" class="info" onclick="toggleHelp('poll')">?</button></label><input name="pollIntervalMs" type="number"></div>
      <div class="help" data-helpfor="poll" style="display:none"></div>
    </div>
    <div class="setting" data-min="3">
      <div class="row"><label>Kp <button type="button" class="info" onclick="toggleHelp('kp')">?</button></label><input name="Kp" type="number" step="0.1"></div>
      <div class="help" data-helpfor="kp" style="display:none"></div>
    </div>
    <div class="setting" data-min="3">
      <div class="row"><label>Ki <button type="button" class="info" onclick="toggleHelp('ki')">?</button></label><input name="Ki" type="number" step="0.01"></div>
      <div class="help" data-helpfor="ki" style="display:none"></div>
    </div>
    <div class="setting" data-min="3">
      <div class="row"><label>Kd <button type="button" class="info" onclick="toggleHelp('kd')">?</button></label><input name="Kd" type="number" step="0.1"></div>
      <div class="help" data-helpfor="kd" style="display:none"></div>
    </div>
    <div class="setting" data-min="3">
      <div class="row"><label><span data-i18n="lbl_offband"></span> <button type="button" class="info" onclick="toggleHelp('offband')">?</button></label><input name="offBand" type="number" step="0.5"></div>
      <div class="help" data-helpfor="offband" style="display:none"></div>
    </div>
    <div class="setting" data-min="3">
      <div class="row"><label><span data-i18n="lbl_onband"></span> <button type="button" class="info" onclick="toggleHelp('onband')">?</button></label><input name="onBand" type="number" step="0.5"></div>
      <div class="help" data-helpfor="onband" style="display:none"></div>
    </div>
    <div class="setting" data-min="3">
      <div class="row"><label><span data-i18n="lbl_ema"></span> <button type="button" class="info" onclick="toggleHelp('ema')">?</button></label><input name="tempEMA" type="number" step="0.05"></div>
      <div class="help" data-helpfor="ema" style="display:none"></div>
    </div>
    <div class="setting" data-min="3">
      <div class="row"><label><span data-i18n="lbl_ksen"></span> <button type="button" class="info" onclick="toggleHelp('ksen')">?</button></label><input name="kickstartEnable" type="checkbox"></div>
      <div class="help" data-helpfor="ksen" style="display:none"></div>
    </div>
    <div class="setting" data-min="3">
      <div class="row"><label><span data-i18n="lbl_ksms"></span> <button type="button" class="info" onclick="toggleHelp('ksms')">?</button></label><input name="kickstartMs" type="number"></div>
      <div class="help" data-helpfor="ksms" style="display:none"></div>
    </div>
    <button type="submit">💾 <span data-i18n="btn_save"></span></button>
    <span id="saved" class="muted"></span>
  </form>

  <h2 data-min="3" data-i18n="h_diag"></h2>
  <table data-min="3">
    <tr><td data-i18n="d_in"></td><td id="d-in">–</td></tr>
    <tr><td data-i18n="d_pid"></td><td id="d-pid">–</td></tr>
    <tr><td data-i18n="d_out"></td><td id="d-out">–</td></tr>
    <tr><td data-i18n="d_kick"></td><td id="d-kick">–</td></tr>
    <tr><td data-i18n="d_http"></td><td id="d-http">–</td></tr>
    <tr><td data-i18n="d_err"></td><td id="d-err">–</td></tr>
    <tr><td data-i18n="d_wifi"></td><td id="d-wifi">–</td></tr>
    <tr><td data-i18n="d_sys"></td><td id="d-sys">–</td></tr>
    <tr><td data-i18n="d_warn"></td><td id="d-warn">–</td></tr>
  </table>

  <h2 data-min="1" data-i18n="h_tools"></h2>
  <div>
    <a class="btn" href="/update" data-min="1" data-i18n="btn_update"></a>
    <button class="sec" onclick="resetWifi()" data-min="2" data-i18n="btn_resetwifi"></button>
    <button class="sec" onclick="loadRaw()" data-min="3" data-i18n="btn_raw"></button>
  </div>
  <pre class="raw" id="raw" style="display:none"></pre>

  <h2 data-min="3" data-i18n="h_log"></h2>
  <div class="log" id="log" data-min="3">…</div>
  <p class="muted"><span data-i18n="footer"></span> · <span id="ver"></span></p>
</div>

<script>
// ---------------- i18n ----------------
const I18N={
 en:{
  title:"TMC2240 Cooling Fan",
  t_simple:"Simple",t_standard:"Standard",t_advanced:"Advanced",
  hint:"Simple mode shows only the essentials. Set the <b>target temperature</b> for the stepper drivers — the fan picks its own speed while printing. When the printer is idle, the fan stays off. More options live in <b>Standard</b> and <b>Advanced</b> mode.",
  printing:"Printing",idle:"Idle",
  mode_off:"Off",mode_reg:"Regulating",mode_fs:"Failsafe 100%",mode_hold:"Failsafe hold",mode_test:"TEST",
  wifi_none:"No WiFi",moon_ok:"Moonraker OK",moon_err:"Moonraker error",
  card_pv:"Driver temp.",card_target:"Target",card_fan:"Fan",card_rpm:"Speed",
  h_test:"Fan test",test_desc:"Force a speed for 10 s — to check wiring and RPM reading without printing.",test_stop:"Stop",
  test_active:"Test active",left:"left",
  h_charts:"Charts (last ~2 min)",ch_temp:"Temperature",ch_temp_d:"— drivers",ch_temp_t:"— target",ch_fan:"Fan",ch_rpm:"Speed",
  h_config:"Configuration",
  lbl_target:"Target temperature [°C]",lbl_minpwm:"Min. fan speed [%]",lbl_maxpwm:"Max. fan speed [%]",
  lbl_failsafe:"Failsafe (connection lost)",lbl_host:"Moonraker address (host)",lbl_port:"Moonraker port",lbl_poll:"Poll interval [ms]",
  lbl_offband:"Off band [°C]",lbl_onband:"On band [°C]",lbl_ema:"Temp. smoothing (EMA 0–1)",lbl_ksen:"Kickstart on start",lbl_ksms:"Kickstart time [ms]",
  fs_full:"Full speed",fs_off:"Off",fs_last:"Last speed",
  btn_save:"Save",saved_ok:"✓ saved",saved_err:"✗ error",
  h_diag:"Diagnostics",d_in:"Inputs",d_pid:"Controller (err / P / I)",d_out:"Output (raw → PWM)",d_kick:"Kickstart / test",
  d_http:"HTTP (code / time)",d_err:"Errors in a row / since last OK",d_wifi:"WiFi (RSSI / IP)",d_sys:"Uptime / free RAM / last reset",d_warn:"Warnings",
  after_ema:"after EMA",never:"never",ago:"ago",warn_stall:"PWM&gt;0 but RPM=0 (fan stopped?)",warn_nodata:"no data from printer",warn_none:"none",
  h_tools:"Tools",btn_update:"⬆ Firmware update",btn_resetwifi:"Reset WiFi",btn_raw:"Show raw JSON",
  h_log:"Event log",footer:"TMC2240 fan controller · Snapmaker U1",
  confirm_rw:"Erase WiFi settings and restart the device?",alert_rw:"Restarting… connect to the configuration hotspot.",
  help_target:"The temperature the controller keeps the stepper drivers at. The fan speeds up the hotter the drivers get above this value. Lower = cooler drivers, but more airflow and noise.",
  help_minpwm:"Lowest speed at which the fan still spins reliably. Many fans stall below a certain point (they buzz but don't turn). If your fan won't start quietly, raise this.",
  help_maxpwm:"Upper limit on fan speed. Lower it if full speed is louder than you need.",
  help_failsafe:"What the fan does if the controller loses contact with the printer during a print. 'Full speed' is safest (drivers won't overheat). 'Off' is quiet but risky. 'Last speed' holds whatever it last used.",
  help_host:"Network address of your printer's Moonraker API — usually the printer's IP address.",
  help_port:"Moonraker's port. Default is 7125.",
  help_poll:"How often the controller asks the printer for the driver temperature, in milliseconds. 2000 = every 2 s. Lower reacts faster but queries the printer more often.",
  help_kp:"Proportional gain. How hard the fan reacts to how far the temperature is from target right now. Higher = ramps up faster when hot. Too high = fan speed oscillates up and down.",
  help_ki:"Integral gain. Slowly corrects a steady offset so the temperature settles exactly on target instead of hovering a little above it. Too high = slow oscillation / overshoot.",
  help_kd:"Derivative gain. Reacts to how fast the temperature is changing to damp overshoot. Left at 0 here because driver temperature readings are noisy.",
  help_offband:"The fan switches OFF when the temperature falls this many °C below target (e.g. target 60, off band 8 → off below 52). Keeps the fan from running when it isn't needed.",
  help_onband:"The fan switches back ON when the temperature rises to within this many °C of target. With the off band it forms a 'dead zone' so the fan doesn't rapidly toggle on and off.",
  help_ema:"Smoothing of the temperature signal to filter noise (0–1). Lower = smoother but slower to react; higher = snappier but jumpier.",
  help_ksen:"Briefly spins the fan at 100% when starting from a standstill, to overcome friction so it reliably gets going.",
  help_ksms:"How long the start-up 100% kick lasts, in milliseconds."
 },
 pl:{
  title:"Wentylator chłodzenia TMC2240",
  t_simple:"Prosty",t_standard:"Standardowy",t_advanced:"Zaawansowany",
  hint:"Tryb prosty pokazuje tylko to, co najważniejsze. Ustaw <b>temperaturę docelową</b> sterowników — wentylator sam dobierze obroty podczas druku. Gdy drukarka nie pracuje, wentylator stoi. Więcej opcji znajdziesz w trybie <b>Standardowym</b> i <b>Zaawansowanym</b>.",
  printing:"Druk trwa",idle:"Bezczynna",
  mode_off:"Wyłączony",mode_reg:"Regulacja",mode_fs:"Failsafe 100%",mode_hold:"Failsafe hold",mode_test:"TEST",
  wifi_none:"Brak WiFi",moon_ok:"Moonraker OK",moon_err:"Moonraker błąd",
  card_pv:"Temp. sterowników",card_target:"Cel",card_fan:"Wentylator",card_rpm:"Obroty",
  h_test:"Test wentylatora",test_desc:"Wymuś obroty na 10 s — do sprawdzenia okablowania i odczytu RPM bez druku.",test_stop:"Stop",
  test_active:"Test aktywny",left:"pozostało",
  h_charts:"Wykresy (ostatnie ~2 min)",ch_temp:"Temperatura",ch_temp_d:"— sterowniki",ch_temp_t:"— cel",ch_fan:"Wentylator",ch_rpm:"Obroty",
  h_config:"Konfiguracja",
  lbl_target:"Temperatura docelowa [°C]",lbl_minpwm:"Min. obroty [%]",lbl_maxpwm:"Maks. obroty [%]",
  lbl_failsafe:"Failsafe (utrata łączności)",lbl_host:"Adres Moonrakera (host)",lbl_port:"Port Moonrakera",lbl_poll:"Interwał odpytania [ms]",
  lbl_offband:"Pasmo wyłączenia [°C]",lbl_onband:"Pasmo włączenia [°C]",lbl_ema:"Wygładzanie temp. (EMA 0–1)",lbl_ksen:"Kickstart przy starcie",lbl_ksms:"Czas kickstartu [ms]",
  fs_full:"Pełna prędkość",fs_off:"Wyłącz",fs_last:"Ostatnia prędkość",
  btn_save:"Zapisz",saved_ok:"✓ zapisano",saved_err:"✗ błąd",
  h_diag:"Diagnostyka",d_in:"Stan wejść",d_pid:"Regulator (err / P / I)",d_out:"Wyjście (surowe → PWM)",d_kick:"Kickstart / test",
  d_http:"HTTP (kod / czas)",d_err:"Błędy z rzędu / od ost. OK",d_wifi:"WiFi (RSSI / IP)",d_sys:"Uptime / wolny RAM / ostatni restart",d_warn:"Ostrzeżenia",
  after_ema:"po EMA",never:"nigdy",ago:"temu",warn_stall:"PWM&gt;0 ale RPM=0 (wentylator stoi?)",warn_nodata:"brak danych z drukarki",warn_none:"brak",
  h_tools:"Narzędzia",btn_update:"⬆ Aktualizacja firmware",btn_resetwifi:"Reset WiFi",btn_raw:"Pokaż surowy JSON",
  h_log:"Log zdarzeń",footer:"Sterownik wentylatora TMC2240 · Snapmaker U1",
  confirm_rw:"Wyczyścić dane WiFi i zrestartować urządzenie?",alert_rw:"Restart… połącz się z hotspotem konfiguracyjnym.",
  help_target:"Temperatura, przy której utrzymywane są sterowniki krokowe. Im bardziej przekraczają tę wartość, tym szybciej kręci się wentylator. Niżej = chłodniejsze sterowniki, ale więcej przepływu i hałasu.",
  help_minpwm:"Najniższe obroty, przy których wentylator pewnie się kręci. Wiele wentylatorów poniżej pewnej wartości staje (buczy, ale się nie obraca). Jeśli nie rusza cicho — zwiększ tę wartość.",
  help_maxpwm:"Górny limit obrotów. Zmniejsz, jeśli pełna prędkość jest głośniejsza niż potrzebujesz.",
  help_failsafe:"Co robi wentylator, gdy w trakcie druku zniknie połączenie z drukarką. 'Pełna prędkość' jest najbezpieczniejsza (sterowniki się nie przegrzeją). 'Wyłącz' — cicho, ale ryzykownie. 'Ostatnia prędkość' — utrzymuje ostatnie obroty.",
  help_host:"Adres sieciowy API Moonraker Twojej drukarki — zwykle adres IP drukarki.",
  help_port:"Port Moonrakera. Domyślnie 7125.",
  help_poll:"Jak często sterownik pyta drukarkę o temperaturę sterowników, w milisekundach. 2000 = co 2 s. Niżej = szybsza reakcja, ale częstsze zapytania do drukarki.",
  help_kp:"Wzmocnienie proporcjonalne. Jak mocno wentylator reaguje na to, jak daleko temperatura jest od celu w danej chwili. Wyżej = szybciej przyspiesza przy gorącu. Za wysoko = obroty oscylują w górę i w dół.",
  help_ki:"Wzmocnienie całkujące. Powoli koryguje stały błąd, by temperatura ustabilizowała się dokładnie na celu, zamiast utrzymywać się trochę powyżej. Za wysoko = powolne oscylacje / przeregulowanie.",
  help_kd:"Wzmocnienie różniczkujące. Reaguje na szybkość zmian temperatury, tłumiąc przeregulowanie. Tu ustawione na 0, bo odczyty temperatury sterowników są zaszumione.",
  help_offband:"Wentylator WYŁĄCZA się, gdy temperatura spadnie o tyle °C poniżej celu (np. cel 60, pasmo 8 → off poniżej 52). Zapobiega kręceniu, gdy nie jest potrzebne.",
  help_onband:"Wentylator WŁĄCZA się ponownie, gdy temperatura zbliży się na tyle °C do celu. Razem z pasmem wyłączenia tworzy 'martwą strefę', by wentylator nie włączał się i nie wyłączał w kółko.",
  help_ema:"Wygładzanie sygnału temperatury, by odfiltrować szum (0–1). Niżej = gładziej, ale wolniejsza reakcja; wyżej = żwawiej, ale skokowo.",
  help_ksen:"Na starcie z postoju krótko kręci wentylator na 100%, by pokonać tarcie i pewnie ruszyć.",
  help_ksms:"Jak długo trwa rozruchowy impuls 100%, w milisekundach."
 }
};
let lang=localStorage.getItem('lang')||'en';
function t(k){return (I18N[lang] && I18N[lang][k]!=null)?I18N[lang][k]:(I18N.en[k]!=null?I18N.en[k]:k);}
function setLang(l){lang=l;localStorage.setItem('lang',l);applyLang();}
function applyLang(){
  document.querySelectorAll('[data-i18n]').forEach(el=>{el.textContent=t(el.dataset.i18n);});
  document.querySelectorAll('[data-i18n-html]').forEach(el=>{el.innerHTML=t(el.dataset.i18nHtml);});
  document.querySelectorAll('.help[data-helpfor]').forEach(el=>{el.textContent=t('help_'+el.dataset.helpfor);});
  $('lang-en').className=lang==='en'?'on':''; $('lang-pl').className=lang==='pl'?'on':'';
  document.documentElement.lang=lang;
  refresh();
}

const $=id=>document.getElementById(id);
function f(x,d=1){return (x==null||isNaN(x))?'–':Number(x).toFixed(d);}
function badge(el,txt,cls){el.textContent=txt;el.className='badge '+cls;}
function toggleHelp(key){const d=document.querySelector('.help[data-helpfor="'+key+'"]');if(d)d.style.display=(d.style.display==='none')?'block':'none';}

// --- Poziomy interfejsu ---
let tier=+(localStorage.getItem('tier')||1);
function setTier(t){tier=t;localStorage.setItem('tier',t);applyTier();}
function applyTier(){
  document.querySelectorAll('[data-min]').forEach(el=>{el.style.display=(tier>=+el.dataset.min)?'':'none';});
  document.querySelectorAll('[data-max]').forEach(el=>{if(!el.hasAttribute('data-min'))el.style.display=(tier<=+el.dataset.max)?'':'none';});
  for(const n of [1,2,3]) $('tb'+n).className=(tier===n)?'on':'';
}

// --- Bufory wykresów ---
const N=120;
const buf={pv:[],tg:[],pwm:[],rpm:[]};
function push(k,v){buf[k].push(v);if(buf[k].length>N)buf[k].shift();}
function drawChart(cv,lines,yMin,yMax){
  if(!cv.offsetParent)return;
  const dpr=window.devicePixelRatio||1, w=cv.clientWidth, h=cv.clientHeight;
  if(cv.width!==w*dpr){cv.width=w*dpr;cv.height=h*dpr;}
  const ctx=cv.getContext('2d');ctx.setTransform(dpr,0,0,dpr,0,0);ctx.clearRect(0,0,w,h);
  const pL=32,pB=4,pT=6,pR=4,pw=w-pL-pR,ph=h-pT-pB;ctx.font='10px sans-serif';ctx.lineWidth=1;
  for(let i=0;i<=2;i++){const y=pT+ph*i/2,v=yMax-(yMax-yMin)*i/2;
    ctx.strokeStyle='#243040';ctx.beginPath();ctx.moveTo(pL,y);ctx.lineTo(w-pR,y);ctx.stroke();
    ctx.fillStyle='#5f6b7a';ctx.fillText(v.toFixed(0),2,y+3);}
  const X=i=>pL+pw*(i/Math.max(N-1,1)), Y=v=>pT+ph*(1-(v-yMin)/Math.max(yMax-yMin,0.001));
  for(const l of lines){ctx.strokeStyle=l.color;ctx.lineWidth=l.w||2;ctx.setLineDash(l.dash||[]);
    ctx.beginPath();let st=false;
    l.data.forEach((v,i)=>{if(v==null||isNaN(v)){st=false;return;}const x=X(i),y=Y(v);st?ctx.lineTo(x,y):ctx.moveTo(x,y);st=true;});
    ctx.stroke();}
  ctx.setLineDash([]);
}
function redraw(){
  const arr=buf.pv.filter(v=>v!=null&&!isNaN(v)).concat(buf.tg.filter(v=>v!=null));
  let tmin=arr.length?Math.min(...arr):0,tmax=arr.length?Math.max(...arr):60;
  tmin=Math.floor(tmin/10)*10-5;tmax=Math.ceil(tmax/10)*10+5;if(tmax-tmin<20)tmax=tmin+20;
  drawChart($('chT'),[{data:buf.pv,color:'#3fb950'},{data:buf.tg,color:'#d29922',dash:[5,4],w:1.5}],tmin,Math.max(tmax,tmin+10));
  drawChart($('chP'),[{data:buf.pwm,color:'#388bfd'}],0,100);
  const rmax=Math.max(1000,...buf.rpm.filter(v=>!isNaN(v)));
  drawChart($('chR'),[{data:buf.rpm,color:'#a371f7'}],0,Math.ceil(rmax/500)*500);
}

async function refresh(){
  try{
    const s=await (await fetch('/api/status')).json();
    $('pv').textContent=f(s.pv);$('tg').textContent=f(s.target);
    $('pwm').textContent=f(s.pwm,0);$('rpm').textContent=s.rpm;
    $('tx').textContent=s.validX?f(s.tempX):'–';$('ty').textContent=s.validY?f(s.tempY):'–';

    badge($('b-print'), s.printing?t('printing'):t('idle'), s.printing?'b-ok':'');
    const modes=[t('mode_off'),t('mode_reg'),t('mode_fs'),t('mode_hold')];
    let ml=modes[s.mode]||'?', mc=s.mode==2?'b-warn':(s.mode==1?'b-ok':'');
    if(s.manual){ml=t('mode_test')+' '+f(s.manualPct,0)+'%';mc='b-warn';}
    badge($('b-mode'), ml, mc);
    $('ver').textContent='v'+s.version;
    badge($('b-wifi'), s.wifiConnected?('WiFi '+s.rssi+'dBm'):t('wifi_none'), s.wifiConnected?'b-ok':'b-err');
    badge($('b-moon'), s.moonOk?t('moon_ok'):t('moon_err'), s.moonOk?'b-ok':'b-err');

    $('test-state').textContent=s.manual?(t('test_active')+': '+f(s.manualPct,0)+'% — '+s.manualRemain+' s '+t('left')):'';

    push('pv', s.printing? s.pv : null);push('tg', s.target);push('pwm', s.pwm);push('rpm', s.rpm);
    if(tier>=2) redraw();

    if(tier>=3){
      $('d-in').innerHTML=`X=${s.validX?f(s.tempX):'null'}  Y=${s.validY?f(s.tempY):'null'}  →  max=${f(s.pvRaw)}  (${t('after_ema')} ${f(s.pv)})`;
      $('d-pid').innerHTML=`err=${f(s.err,2)}  ·  P=${f(s.pTerm,1)}  ·  I=${f(s.iTerm,1)}`;
      $('d-out').innerHTML=`${f(s.rawOut,1)} → ${f(s.pwm,1)}% (duty ${s.duty})`;
      $('d-kick').innerHTML=(s.kick?'<span class="warn">KICKSTART</span> ':'')+(s.manual?'<span class="warn">TEST</span>':'')||'—';
      $('d-http').innerHTML=`${s.httpCode}  ·  ${s.elapsedMs} ms`;
      $('d-err').innerHTML=`${s.errorCount}  ·  ${s.lastOkSec==null?t('never'):(s.lastOkSec+' s '+t('ago'))}`+(s.failsafe?'  <span class="err">[FAILSAFE]</span>':'');
      $('d-wifi').innerHTML=`${s.rssi} dBm  ·  ${s.ip}`;
      $('d-sys').innerHTML=`${s.uptime} s  ·  ${(s.heap/1024).toFixed(0)} kB  ·  ${s.resetReason} (${s.resets})`;
      let w=[];if(s.stalled)w.push('<span class="err">'+t('warn_stall')+'</span>');
      if(s.failsafe)w.push('<span class="warn">'+t('warn_nodata')+'</span>');
      $('d-warn').innerHTML=w.length?w.join(' · '):('<span class="ok">'+t('warn_none')+'</span>');
    }
  }catch(e){badge($('b-moon'),'UI offline','b-err');}
}

async function loadCfg(){
  const c=await (await fetch('/api/config')).json();
  const fm=$('cfg');
  for(const k in c){const el=fm.elements[k];if(!el)continue;
    if(el.type==='checkbox')el.checked=!!c[k];else el.value=c[k];}
}
async function saveCfg(ev){
  ev.preventDefault();
  const fm=$('cfg'),o={};
  for(const el of fm.elements){if(!el.name)continue;
    if(el.type==='checkbox')o[el.name]=el.checked;
    else if(el.type==='number')o[el.name]=parseFloat(el.value);
    else o[el.name]=el.value;}
  const r=await fetch('/api/config',{method:'POST',headers:{'Content-Type':'application/json'},body:JSON.stringify(o)});
  $('saved').textContent=r.ok?t('saved_ok'):t('saved_err');
  setTimeout(()=>$('saved').textContent='',2500);
  return false;
}
async function test(pct){await fetch('/api/test',{method:'POST',headers:{'Content-Type':'application/json'},body:JSON.stringify({pct:pct,ms:10000})});refresh();}
async function testStop(){await fetch('/api/test/stop',{method:'POST'});refresh();}
async function loadLog(){try{const a=await (await fetch('/api/log')).json();$('log').textContent=a.join('\n');}catch(e){}}
async function loadRaw(){const el=$('raw');el.style.display='block';el.textContent=await (await fetch('/api/raw')).text();}
async function resetWifi(){if(!confirm(t('confirm_rw')))return;await fetch('/api/reset-wifi',{method:'POST'});alert(t('alert_rw'));}

applyLang(); applyTier(); loadCfg(); loadLog();
setInterval(refresh,1000);
setInterval(loadLog,3000);
window.addEventListener('resize',redraw);
</script>
</body>
</html>)HTML";

// Strona aktualizacji firmware (OTA przez przeglądarkę) — dwujęzyczna.
static const char UPDATE_HTML[] PROGMEM = R"HTML(<!DOCTYPE html>
<html><head><meta charset="utf-8">
<meta name="viewport" content="width=device-width, initial-scale=1">
<title>Firmware update</title>
<style>
 body{font-family:system-ui,Segoe UI,sans-serif;background:#0f1419;color:#e6edf3;max-width:540px;margin:0 auto;padding:20px}
 h1{font-size:20px} input[type=file]{margin:12px 0;color:#e6edf3}
 button{background:#388bfd;color:#fff;border:none;border-radius:7px;padding:10px 18px;font-size:15px;cursor:pointer}
 .bar{height:14px;background:#1b2330;border-radius:8px;overflow:hidden;margin:14px 0;display:none}
 .bar > i{display:block;height:100%;width:0;background:#3fb950;transition:width .2s}
 a{color:#388bfd} #msg{margin-top:10px}
</style></head><body>
<h1>⬆ <span id="h"></span></h1>
<p id="p"></p>
<input id="file" type="file" accept=".bin"><br>
<button onclick="up()" id="btn"></button>
<div class="bar"><i id="prog"></i></div>
<div id="msg"></div>
<p><a href="/">←</a></p>
<script>
const pl=(localStorage.getItem('lang')||'en')==='pl';
document.getElementById('h').textContent=pl?'Aktualizacja firmware (OTA)':'Firmware update (OTA)';
document.getElementById('p').innerHTML=(pl?'Wybierz plik ':'Choose the ')+'<code>firmware.bin</code>'+(pl?' z ':' from ')+'<code>.pio/build/esp32-c3-super-mini/</code>.';
document.getElementById('btn').textContent=pl?'Wgraj':'Upload';
function up(){
 const f=document.getElementById('file').files[0];
 if(!f){alert(pl?'Wybierz plik .bin':'Choose a .bin file');return;}
 const fd=new FormData();fd.append('firmware',f,f.name);
 const x=new XMLHttpRequest();
 document.querySelector('.bar').style.display='block';
 x.upload.onprogress=e=>{if(e.lengthComputable)document.getElementById('prog').style.width=(e.loaded/e.total*100)+'%';};
 x.onload=()=>{document.getElementById('msg').textContent=x.responseText+(pl?' — urządzenie się restartuje.':' — device is restarting.');};
 x.onerror=()=>{document.getElementById('msg').textContent=pl?'Błąd transmisji.':'Transfer error.';};
 x.open('POST','/update');x.send(fd);
}
</script></body></html>)HTML";
