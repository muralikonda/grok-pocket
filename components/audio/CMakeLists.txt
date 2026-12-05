idf_component_register(
    SRCS
        "audio.c"
        "es8311.c"
        "es7210.c"
    INCLUDE_DIRS "include"
    REQUIRES driver esp_timer board
)
