#pragma once
// Numer wersji firmware - widoczny w stopce strony, /api/status i logu.
// "lowtx" = moc Wi-Fi 8.5 dBm, "fulltx" = pelna moc (patrz platformio.ini).
#define FW_NUMBER "1.0.2"
#ifdef LOW_TX_POWER
  #define FW_VERSION FW_NUMBER "-lowtx"
#else
  #define FW_VERSION FW_NUMBER "-fulltx"
#endif
