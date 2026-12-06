idf_component_register(
    SRCS "main.c" "wps_mode.c" "setup_mode.c" "config_store.c" "ui.c"
         "validate.c" "dns_reply.c"
    INCLUDE_DIRS "."
    EMBED_TXTFILES "index.html"
    PRIV_REQUIRES esp_wifi wpa_supplicant esp_netif esp_event nvs_flash
                  esp_http_server esp_driver_gpio esp_timer lwip
)
