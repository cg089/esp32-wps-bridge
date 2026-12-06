#include "config_store.h"

#include <string.h>

#include "nvs.h"
#include "nvs_flash.h"

#define NAMESPACE "wpsbridge"

esp_err_t config_store_init(void)
{
    esp_err_t err = nvs_flash_init();
    if (err == ESP_ERR_NVS_NO_FREE_PAGES || err == ESP_ERR_NVS_NEW_VERSION_FOUND) {
        err = nvs_flash_erase();
        if (err == ESP_OK) err = nvs_flash_init();
    }
    return err;
}

/* Laesst "target" unveraendert, wenn der Schluessel fehlt oder nicht passt. */
static void load_string(nvs_handle_t h, const char *key, char *target, size_t size)
{
    char buf[PASS_MAX_LEN + 1];
    size_t len = sizeof(buf);

    if (nvs_get_str(h, key, buf, &len) == ESP_OK && len <= size) {
        memcpy(target, buf, len);
    }
}

void config_store_load(bridge_config_t *cfg)
{
    nvs_handle_t h;

    config_set_defaults(cfg);
    if (nvs_open(NAMESPACE, NVS_READONLY, &h) != ESP_OK) return;

    load_string(h, "ssid", cfg->ssid, sizeof(cfg->ssid));
    load_string(h, "pass", cfg->pass, sizeof(cfg->pass));
    load_string(h, "setup_pass", cfg->setup_pass, sizeof(cfg->setup_pass));

    uint8_t channel;
    if (nvs_get_u8(h, "channel", &channel) == ESP_OK &&
        channel >= CHANNEL_MIN && channel <= CHANNEL_MAX) {
        cfg->channel = channel;
    }
    nvs_close(h);

    if (validate_passphrase(cfg->setup_pass) != VAL_OK) {
        strcpy(cfg->setup_pass, DEFAULT_SETUP_PASS);
    }
}

esp_err_t config_store_save(const bridge_config_t *cfg)
{
    nvs_handle_t h;
    esp_err_t err = nvs_open(NAMESPACE, NVS_READWRITE, &h);
    if (err != ESP_OK) return err;

    err = nvs_set_str(h, "ssid", cfg->ssid);
    if (err == ESP_OK) err = nvs_set_str(h, "pass", cfg->pass);
    if (err == ESP_OK) err = nvs_set_str(h, "setup_pass", cfg->setup_pass);
    if (err == ESP_OK) err = nvs_set_u8(h, "channel", cfg->channel);
    if (err == ESP_OK) err = nvs_commit(h);
    nvs_close(h);
    return err;
}

esp_err_t config_store_erase(void)
{
    nvs_handle_t h;
    esp_err_t err = nvs_open(NAMESPACE, NVS_READWRITE, &h);
    if (err != ESP_OK) return err;

    err = nvs_erase_all(h);
    if (err == ESP_OK) err = nvs_commit(h);
    nvs_close(h);
    return err;
}

bool config_store_get_last_peer(uint8_t mac[6])
{
    nvs_handle_t h;
    size_t len = 6;

    if (nvs_open(NAMESPACE, NVS_READONLY, &h) != ESP_OK) return false;
    bool ok = nvs_get_blob(h, "last_peer", mac, &len) == ESP_OK && len == 6;
    nvs_close(h);
    return ok;
}

esp_err_t config_store_set_last_peer(const uint8_t mac[6])
{
    nvs_handle_t h;
    esp_err_t err = nvs_open(NAMESPACE, NVS_READWRITE, &h);
    if (err != ESP_OK) return err;

    err = nvs_set_blob(h, "last_peer", mac, 6);
    if (err == ESP_OK) err = nvs_commit(h);
    nvs_close(h);
    return err;
}
