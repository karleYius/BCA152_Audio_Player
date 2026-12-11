idf_component_register(SRCS "audio_player.cpp"
                       INCLUDE_DIRS "."
                       PRIV_REQUIRES driver spiffs esp_wifi esp_event esp_netif nvs_flash)

spiffs_create_partition_image(storage ../spiffs FLASH_IN_PROJECT)