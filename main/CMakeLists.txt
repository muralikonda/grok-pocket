idf_component_register(
    SRCS "main.c"
    INCLUDE_DIRS "."
    REQUIRES
        board
        audio
        display
        network
        power
        touch
        ui
        nvs_flash
        esp_wifi
        esp_http_client
        esp_event
        driver
        esp_timer
        esp_pm
)
