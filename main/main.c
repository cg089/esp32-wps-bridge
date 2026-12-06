/*
 * WPS-Bruecke: uebergibt per WPS die Zugangsdaten eines WLANs, dessen
 * Access Points selbst kein WPS koennen.
 */
#include <stdbool.h>
#include <stdint.h>

#include "esp_attr.h"
#include "esp_event.h"
#include "esp_log.h"
#include "esp_netif.h"
#include "esp_system.h"

#include "config_store.h"
#include "setup_mode.h"
#include "ui.h"
#include "wps_mode.h"

#define SETUP_MAGIC 0x57505342u     /* "WPSB" */

static const char *TAG = "main";

/* Ueberlebt esp_restart(), nach dem Einstecken ist der Inhalt zufaellig. */
static RTC_NOINIT_ATTR uint32_t s_boot_request;
static bool s_in_setup;

static bool take_setup_request(void)
{
    bool requested = esp_reset_reason() == ESP_RST_SW && s_boot_request == SETUP_MAGIC;
    s_boot_request = 0;
    return requested;
}

/* Jeder Moduswechsel ist ein Neustart; so muss nichts abgebaut werden. */
static void on_press(ui_press_t press)
{
    s_boot_request = (press == UI_PRESS_LONG && !s_in_setup) ? SETUP_MAGIC : 0;
    esp_restart();
}

void app_main(void)
{
    static bridge_config_t cfg;
    bool setup_requested = take_setup_request();

    ESP_ERROR_CHECK(config_store_init());
    config_store_load(&cfg);

    s_in_setup = setup_requested || !config_is_complete(&cfg);
    ui_init(on_press);

    ESP_ERROR_CHECK(esp_netif_init());
    ESP_ERROR_CHECK(esp_event_loop_create_default());

    if (s_in_setup) {
        ESP_LOGI(TAG, "Starte Setup");
        setup_mode_run(&cfg);
    } else {
        wps_mode_run(&cfg);
    }
}
