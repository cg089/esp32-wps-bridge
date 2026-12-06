/*
 * WPS-Registrar im SoftAP-Modus, nach dem ESP-IDF-Beispiel
 * examples/wifi/wps_softap_registrar.
 */
#include "wps_mode.h"

#include <string.h>

#include "esp_event.h"
#include "esp_log.h"
#include "esp_mac.h"
#include "esp_netif.h"
#include "esp_system.h"
#include "esp_wifi.h"
#include "esp_wps.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"

#include "config_store.h"
#include "ui.h"

#define EV_SUCCESS  (1u << 0)
#define EV_TIMEOUT  (1u << 1)
#define EV_FAILED   (1u << 2)
#define EV_OVERLAP  (1u << 3)

/* Zeit, in der der Abschluss des WPS-Austauschs noch ausgesendet wird */
#define SUCCESS_LINGER_MS  5000
#define FAILED_DELAY_MS    1000
#define OVERLAP_DELAY_MS   10000

static const char *TAG = "wps";

static TaskHandle_t s_task;
static esp_netif_t *s_netif;
static uint8_t s_peer[6];
static esp_wps_config_t s_wps_config = WPS_CONFIG_INIT_DEFAULT(WPS_TYPE_PBC);

static void event_handler(void *arg, esp_event_base_t base, int32_t id, void *data)
{
    switch (id) {
    case WIFI_EVENT_AP_START:
        /*
         * WPS braucht kein IP. Ohne DHCP bleiben Handys, die versehentlich
         * hierher wechseln, nicht haengen. Dieser Handler laeuft nach dem
         * Standard-Handler, der den DHCP-Server startet.
         */
        esp_netif_dhcps_stop(s_netif);
        break;
    case WIFI_EVENT_AP_STACONNECTED: {
        const wifi_event_ap_staconnected_t *ev = data;
        ESP_LOGI(TAG, "Station " MACSTR " verbunden", MAC2STR(ev->mac));
        break;
    }
    case WIFI_EVENT_AP_WPS_RG_SUCCESS: {
        const wifi_event_ap_wps_rg_success_t *ev = data;
        memcpy(s_peer, ev->peer_macaddr, sizeof(s_peer));
        xTaskNotify(s_task, EV_SUCCESS, eSetBits);
        break;
    }
    case WIFI_EVENT_AP_WPS_RG_FAILED: {
        const wifi_event_ap_wps_rg_fail_reason_t *ev = data;
        ESP_LOGW(TAG, "WPS mit " MACSTR " fehlgeschlagen, Grund %d",
                 MAC2STR(ev->peer_macaddr), (int)ev->reason);
        xTaskNotify(s_task, EV_FAILED, eSetBits);
        break;
    }
    case WIFI_EVENT_AP_WPS_RG_TIMEOUT:
        xTaskNotify(s_task, EV_TIMEOUT, eSetBits);
        break;
    case WIFI_EVENT_AP_WPS_RG_PBC_OVERLAP:
        ESP_LOGW(TAG, "Mehrere Geraete versuchen gleichzeitig WPS");
        xTaskNotify(s_task, EV_OVERLAP, eSetBits);
        break;
    default:
        break;
    }
}

static void start_softap(const bridge_config_t *cfg)
{
    s_netif = esp_netif_create_default_wifi_ap();

    wifi_init_config_t init = WIFI_INIT_CONFIG_DEFAULT();
    ESP_ERROR_CHECK(esp_wifi_init(&init));
    ESP_ERROR_CHECK(esp_wifi_set_storage(WIFI_STORAGE_RAM));
    ESP_ERROR_CHECK(esp_event_handler_register(WIFI_EVENT, ESP_EVENT_ANY_ID, event_handler, NULL));

    wifi_config_t wifi = {
        .ap = {
            .channel = cfg->channel,
            .max_connection = 4,
            .authmode = WIFI_AUTH_WPA2_PSK,
            .pairwise_cipher = WIFI_CIPHER_TYPE_CCMP,
            .pmf_cfg = { .required = false },
        },
    };
    size_t ssid_len = strlen(cfg->ssid);
    memcpy(wifi.ap.ssid, cfg->ssid, ssid_len);
    wifi.ap.ssid_len = (uint8_t)ssid_len;
    memcpy(wifi.ap.password, cfg->pass, strlen(cfg->pass));

    ESP_ERROR_CHECK(esp_wifi_set_mode(WIFI_MODE_AP));
    ESP_ERROR_CHECK(esp_wifi_set_country_code("DE", false));    /* Kanaele 1-13 */
    ESP_ERROR_CHECK(esp_wifi_set_config(WIFI_IF_AP, &wifi));
    ESP_ERROR_CHECK(esp_wifi_start());
}

/* Bei Fehlern Neustart nach kurzer Pause, damit der ESP nicht stumm haengt. */
static void arm_wps(bool disable_first)
{
    esp_err_t err = ESP_OK;

    if (disable_first) err = esp_wifi_ap_wps_disable();
    if (err == ESP_OK) err = esp_wifi_ap_wps_enable(&s_wps_config);
    if (err == ESP_OK) err = esp_wifi_ap_wps_start(NULL);
    if (err != ESP_OK) {
        ESP_LOGE(TAG, "WPS laesst sich nicht starten: %s. Neustart.", esp_err_to_name(err));
        vTaskDelay(pdMS_TO_TICKS(5000));
        esp_restart();
    }
    ESP_LOGI(TAG, "WPS PBC aktiv");
}

void wps_mode_run(const bridge_config_t *cfg)
{
    s_task = xTaskGetCurrentTaskHandle();

    start_softap(cfg);
    ESP_LOGI(TAG, "Sende SSID \"%s\" auf Kanal %u", cfg->ssid, (unsigned)cfg->channel);
    arm_wps(false);
    ui_set_led(UI_LED_READY);

    for (;;) {
        uint32_t events = 0;
        xTaskNotifyWait(0, UINT32_MAX, &events, portMAX_DELAY);

        if (events & EV_SUCCESS) break;

        uint32_t delay_ms = 0;
        if (events & EV_OVERLAP) {
            delay_ms = OVERLAP_DELAY_MS;
        } else if (events & EV_FAILED) {
            delay_ms = FAILED_DELAY_MS;
        }
        if (delay_ms) {
            /* Ein Erfolg waehrend der Pause hat Vorrang. */
            uint32_t late = 0;
            xTaskNotifyWait(0, UINT32_MAX, &late, pdMS_TO_TICKS(delay_ms));
            if (late & EV_SUCCESS) break;
        }
        arm_wps(true);
    }

    ESP_LOGI(TAG, "Gekoppelt mit " MACSTR, MAC2STR(s_peer));
    ui_set_led(UI_LED_SUCCESS);
    if (config_store_set_last_peer(s_peer) != ESP_OK) {
        ESP_LOGW(TAG, "Letzte Kopplung konnte nicht gespeichert werden");
    }
    vTaskDelay(pdMS_TO_TICKS(SUCCESS_LINGER_MS));

    /* Kein ESP_ERROR_CHECK: ein Abbruch wuerde neu starten und WPS wieder oeffnen. */
    esp_err_t err = esp_wifi_ap_wps_disable();
    if (err != ESP_OK) {
        ESP_LOGW(TAG, "WPS beenden: %s", esp_err_to_name(err));
    }
    err = esp_wifi_stop();
    if (err != ESP_OK) {
        ESP_LOGE(TAG, "WLAN laesst sich nicht abschalten: %s. Bitte den ESP abstecken.",
                 esp_err_to_name(err));
        ui_set_led(UI_LED_OFF);
        return;
    }
    ESP_LOGI(TAG, "WLAN abgeschaltet. Taste kurz druecken fuer eine neue Kopplung.");
}
