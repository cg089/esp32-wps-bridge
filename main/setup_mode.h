#pragma once

#include "validate.h"

#define SETUP_SSID "WPS-Bridge-Setup"

/*
 * Oeffnet das Setup-WLAN mit der Weboberflaeche. Endet immer mit einem
 * Neustart: nach Speichern, Loeschen oder Inaktivitaet.
 */
void setup_mode_run(const bridge_config_t *cfg);
