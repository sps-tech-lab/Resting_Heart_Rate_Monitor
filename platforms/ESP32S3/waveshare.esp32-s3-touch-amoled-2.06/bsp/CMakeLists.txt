idf_component_register(SRCS "bsp.cpp" "capture.cpp" "panel.cpp" "screen.cpp"
    INCLUDE_DIRS "." REQUIRES logger
    PRIV_REQUIRES fatfs esp_driver_sdmmc sdmmc esp_timer esp_psram esp_driver_spi esp_driver_gpio esp_driver_i2c)
