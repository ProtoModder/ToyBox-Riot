idf_component_register(SRCS "main.c" "panel.c" "ui.c" "moon.c" "card.c" "setup.c" "monitor.c" "job.c" INCLUDE_DIRS "." REQUIRES esp_driver_uart esp_wifi esp_netif esp_event nvs_flash esp_timer esp_driver_gpio esp_driver_spi lwip esp_http_server esp_https_server sdmmc esp_driver_sdmmc fatfs mbedtls esp_rom)
target_link_libraries(${COMPONENT_LIB} PUBLIC "${CMAKE_CURRENT_LIST_DIR}/../api/target/xtensa-esp32-none-elf/release/libalpha_moon.a")


