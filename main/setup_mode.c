#include "setup_mode.h"

#include <stdio.h>
#include <string.h>

#include "esp_event.h"
#include "esp_http_server.h"
#include "esp_log.h"
#include "esp_mac.h"
#include "esp_netif.h"
#include "esp_system.h"
#include "esp_timer.h"
#include "esp_wifi.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "lwip/sockets.h"

#include "config_store.h"
#include "dns_reply.h"
#include "ui.h"

#define IDLE_TIMEOUT_US   (10LL * 60 * 1000000)
#define BODY_MAX          1024
#define PORTAL_URL        "http://192.168.4.1/"

static const char *TAG = "setup";

extern const char index_html_start[] asm("_binary_index_html_start");

static bridge_config_t s_cfg;
static volatile int64_t s_last_activity;
static volatile bool s_restart_requested;

static void touch(void)
{
    s_last_activity = esp_timer_get_time();
}

/* ---------- HTTP ---------- */

typedef struct {
    const char *de;
    const char *en;
} text_t;

static const text_t T_ERROR     = { "Fehler", "Error" };
static const text_t T_NOT_SAVED = { "Nicht gespeichert", "Not saved" };
static const text_t T_SAVED     = { "Gespeichert", "Saved" };
static const text_t T_DELETED   = { "Gelöscht", "Deleted" };
static const text_t T_BACK      = { "Zurück", "Back" };

static const text_t M_BAD_REQUEST = {
    "Die Anfrage ist zu groß oder unvollständig.",
    "The request is too large or incomplete.",
};
static const text_t M_SAVE_FAILED = {
    "Speichern im Flash ist fehlgeschlagen.",
    "Saving to flash failed.",
};
static const text_t M_SAVED = {
    "Der ESP startet neu und ist gleich per WPS koppelbereit. "
    "Dieses Setup-WLAN verschwindet. Künftig genügt Einstecken.",
    "The ESP restarts and will be ready for WPS pairing in a moment. "
    "This setup Wi-Fi disappears. From now on, just plug it in.",
};
static const text_t M_RESET_FAILED = {
    "Löschen ist fehlgeschlagen.",
    "Deleting failed.",
};
static const text_t M_RESET_DONE = {
    "Alle Einstellungen sind gelöscht. Der ESP startet neu ins Setup.",
    "All settings are deleted. The ESP restarts into setup.",
};

static const char *pick(text_t text, lang_t lang)
{
    return lang == LANG_EN ? text.en : text.de;
}

/* title and text are fixed firmware strings, never user input. */
static esp_err_t send_message(httpd_req_t *req, const char *status, lang_t lang,
                              text_t title, const char *text)
{
    char page[900];

    snprintf(page, sizeof(page),
             "<!doctype html><html lang=\"%s\"><meta charset=\"utf-8\">"
             "<meta name=\"viewport\" content=\"width=device-width,initial-scale=1\">"
             "<title>%s</title><body style=\"font-family:system-ui;margin:2em\">"
             "<h2>%s</h2><p>%s</p><p><a href=\"/\">%s</a></p></body></html>",
             lang == LANG_EN ? "en" : "de",
             pick(title, lang), pick(title, lang), text, pick(T_BACK, lang));

    httpd_resp_set_status(req, status);
    httpd_resp_set_type(req, "text/html; charset=utf-8");
    return httpd_resp_sendstr(req, page);
}

static esp_err_t index_handler(httpd_req_t *req)
{
    touch();
    httpd_resp_set_type(req, "text/html; charset=utf-8");
    httpd_resp_set_hdr(req, "Cache-Control", "no-store");
    return httpd_resp_sendstr(req, index_html_start);
}

/* Liefert nie ein Passwort aus. */
static esp_err_t config_handler(httpd_req_t *req)
{
    char ssid[SSID_MAX_LEN * 6 + 1];
    char peer[18] = "";
    char json[320];
    uint8_t mac[6];

    touch();
    if (!json_escape(s_cfg.ssid, ssid, sizeof(ssid))) ssid[0] = '\0';
    if (config_store_get_last_peer(mac)) {
        snprintf(peer, sizeof(peer), MACSTR, MAC2STR(mac));
    }
    snprintf(json, sizeof(json),
             "{\"ssid\":\"%s\",\"channel\":%u,\"has_pass\":%s,"
             "\"default_setup_pass\":%s,\"last_peer\":\"%s\"}",
             ssid, (unsigned)s_cfg.channel,
             s_cfg.pass[0] ? "true" : "false",
             strcmp(s_cfg.setup_pass, DEFAULT_SETUP_PASS) == 0 ? "true" : "false",
             peer);

    httpd_resp_set_type(req, "application/json");
    httpd_resp_set_hdr(req, "Cache-Control", "no-store");
    return httpd_resp_sendstr(req, json);
}

static bool read_body(httpd_req_t *req, char *buf, size_t size)
{
    size_t total = req->content_len;
    size_t got = 0;
    int timeouts = 0;

    if (total >= size) return false;
    while (got < total) {
        int n = httpd_req_recv(req, buf + got, total - got);
        if (n == HTTPD_SOCK_ERR_TIMEOUT && ++timeouts < 3) continue;
        if (n <= 0) return false;
        got += (size_t)n;
    }
    buf[got] = '\0';
    return true;
}

static esp_err_t save_handler(httpd_req_t *req)
{
    char body[BODY_MAX];
    bridge_config_t next;

    touch();
    if (!read_body(req, body, sizeof(body))) {
        return send_message(req, "400 Bad Request", LANG_DE, T_ERROR, pick(M_BAD_REQUEST, LANG_DE));
    }
    lang_t lang = lang_from_form(body);

    validate_error_t error = config_apply_form(&s_cfg, body, &next);
    if (error != VAL_OK) {
        return send_message(req, "400 Bad Request", lang, T_NOT_SAVED, validate_error_text(error, lang));
    }
    if (config_store_save(&next) != ESP_OK) {
        return send_message(req, "500 Internal Server Error", lang, T_ERROR, pick(M_SAVE_FAILED, lang));
    }
    s_cfg = next;
    esp_err_t err = send_message(req, "200 OK", lang, T_SAVED, pick(M_SAVED, lang));
    s_restart_requested = true;
    return err;
}

static esp_err_t reset_handler(httpd_req_t *req)
{
    char body[BODY_MAX];

    touch();
    lang_t lang = read_body(req, body, sizeof(body)) ? lang_from_form(body) : LANG_DE;

    if (config_store_erase() != ESP_OK) {
        return send_message(req, "500 Internal Server Error", lang, T_ERROR, pick(M_RESET_FAILED, lang));
    }
    esp_err_t err = send_message(req, "200 OK", lang, T_DELETED, pick(M_RESET_DONE, lang));
    s_restart_requested = true;
    return err;
}

/* Captive Portal: alle unbekannten Adressen auf die Startseite umleiten. */
static esp_err_t redirect_handler(httpd_req_t *req, httpd_err_code_t code)
{
    httpd_resp_set_status(req, "302 Found");
    httpd_resp_set_hdr(req, "Location", PORTAL_URL);
    return httpd_resp_sendstr(req, "Continue to setup / Weiter zur Einrichtung");
}

static void start_http_server(void)
{
    httpd_handle_t server;
    httpd_config_t config = HTTPD_DEFAULT_CONFIG();
    config.stack_size = 8192;
    config.lru_purge_enable = true;
    ESP_ERROR_CHECK(httpd_start(&server, &config));

    const httpd_uri_t routes[] = {
        { .uri = "/",           .method = HTTP_GET,  .handler = index_handler },
        { .uri = "/api/config", .method = HTTP_GET,  .handler = config_handler },
        { .uri = "/save",       .method = HTTP_POST, .handler = save_handler },
        { .uri = "/reset",      .method = HTTP_POST, .handler = reset_handler },
    };
    for (size_t i = 0; i < sizeof(routes) / sizeof(routes[0]); i++) {
        ESP_ERROR_CHECK(httpd_register_uri_handler(server, &routes[i]));
    }
    ESP_ERROR_CHECK(httpd_register_err_handler(server, HTTPD_404_NOT_FOUND, redirect_handler));
}

/* ---------- DNS ---------- */

static void dns_task(void *arg)
{
    const uint8_t ip[4] = { 192, 168, 4, 1 };
    uint8_t query[512];
    uint8_t reply[512 + 16];

    int sock = socket(AF_INET, SOCK_DGRAM, IPPROTO_UDP);
    struct sockaddr_in addr = {
        .sin_family = AF_INET,
        .sin_port = htons(53),
        .sin_addr.s_addr = htonl(INADDR_ANY),
    };
    if (sock < 0 || bind(sock, (struct sockaddr *)&addr, sizeof(addr)) < 0) {
        ESP_LOGW(TAG, "Kein DNS-Server; Oberflaeche nur ueber " PORTAL_URL);
        if (sock >= 0) close(sock);
        vTaskDelete(NULL);
        return;
    }
    for (;;) {
        struct sockaddr_in from;
        socklen_t from_len = sizeof(from);
        int n = recvfrom(sock, query, sizeof(query), 0, (struct sockaddr *)&from, &from_len);
        if (n <= 0) {
            vTaskDelay(pdMS_TO_TICKS(100));
            continue;
        }
        size_t len = dns_build_reply(query, (size_t)n, ip, reply, sizeof(reply));
        if (len) {
            sendto(sock, reply, len, 0, (struct sockaddr *)&from, from_len);
        }
    }
}

/* ---------- WLAN ---------- */

static void start_softap(const char *password)
{
    esp_netif_create_default_wifi_ap();

    wifi_init_config_t init = WIFI_INIT_CONFIG_DEFAULT();
    ESP_ERROR_CHECK(esp_wifi_init(&init));
    ESP_ERROR_CHECK(esp_wifi_set_storage(WIFI_STORAGE_RAM));

    wifi_config_t wifi = {
        .ap = {
            .ssid = SETUP_SSID,
            .ssid_len = sizeof(SETUP_SSID) - 1,
            .channel = 1,
            .max_connection = 4,
            .authmode = WIFI_AUTH_WPA2_PSK,
            .pairwise_cipher = WIFI_CIPHER_TYPE_CCMP,
        },
    };
    memcpy(wifi.ap.password, password, strlen(password));

    ESP_ERROR_CHECK(esp_wifi_set_mode(WIFI_MODE_AP));
    ESP_ERROR_CHECK(esp_wifi_set_config(WIFI_IF_AP, &wifi));
    ESP_ERROR_CHECK(esp_wifi_start());
}

void setup_mode_run(const bridge_config_t *cfg)
{
    s_cfg = *cfg;
    bool has_config = config_is_complete(cfg);

    start_softap(s_cfg.setup_pass);
    start_http_server();
    if (xTaskCreate(dns_task, "dns", 4096, NULL, 4, NULL) != pdPASS) {
        ESP_LOGW(TAG, "DNS-Task konnte nicht gestartet werden");
    }
    ui_set_led(UI_LED_SETUP);
    ESP_LOGI(TAG, "Setup-WLAN \"%s\" offen, Oberflaeche auf " PORTAL_URL, SETUP_SSID);

    touch();
    while (!s_restart_requested) {
        vTaskDelay(pdMS_TO_TICKS(500));
        if (has_config && esp_timer_get_time() - s_last_activity > IDLE_TIMEOUT_US) {
            ESP_LOGI(TAG, "10 Minuten ohne Aktivitaet, zurueck zur Kopplung");
            break;
        }
    }
    vTaskDelay(pdMS_TO_TICKS(1500));    /* Antwortseite noch ausliefern */
    esp_restart();
}
