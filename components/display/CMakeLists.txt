idf_component_register(
    SRCS
        "display.c"
        "co5300.c"
        "spd2010.c"
    INCLUDE_DIRS "include"
    REQUIRES driver esp_lcd board
)
