idf_component_register(SRCS "main.c" "hw.c" "radio.c" "brain.c" "talk.c" "ui.c" "gfx.c" "karen_face.c" INCLUDE_DIRS "."
                       REQUIRES esp_driver_i2c esp_driver_gpio esp_driver_rmt esp_driver_i2s esp_wifi esp_event esp_netif nvs_flash bt ieee802154 esp_coex esp_timer app_update esp_partition)
target_compile_options(${COMPONENT_LIB} PRIVATE -O2 -Wno-misleading-indentation -Wno-format-truncation -Wno-missing-field-initializers -Wno-unused-function -Wno-unused-const-variable)
