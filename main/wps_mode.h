#pragma once

#include "validate.h"

/*
 * Sendet die konfigurierte SSID und bietet WPS (Tastendruckverfahren) an, bis
 * ein Geraet gekoppelt wurde. Danach wird das WLAN abgeschaltet und die
 * Funktion kehrt zurueck.
 */
void wps_mode_run(const bridge_config_t *cfg);
