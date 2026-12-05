idf_component_register(
    SRCS "network.c"
    INCLUDE_DIRS "include"
    REQUIRES esp_wifi esp_http_client nvs_flash esp_event json board esp-tls mbedtls
)
