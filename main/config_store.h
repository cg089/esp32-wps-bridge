#pragma once

#include <stdbool.h>
#include <stdint.h>

#include "esp_err.h"
#include "validate.h"

esp_err_t config_store_init(void);

/* Liefert immer eine benutzbare Struktur; fehlende Werte sind Standardwerte. */
void config_store_load(bridge_config_t *cfg);
esp_err_t config_store_save(const bridge_config_t *cfg);
esp_err_t config_store_erase(void);

bool config_store_get_last_peer(uint8_t mac[6]);
esp_err_t config_store_set_last_peer(const uint8_t mac[6]);
