#pragma once

#include <cstring>
#include "esp_err.h"
#include "esp_event.h"
#include "esp_log.h"
#include "esp_netif.h"
#include "esp_wifi.h"
#include "WifiSecrets.hpp"

namespace app
{
    class AppWifi
    {
    private:
        static constexpr const char *TAG = "wifi";

        static void eventHandler(void *, esp_event_base_t event_base, int32_t event_id, void *)
        {
            if (event_base == WIFI_EVENT && event_id == WIFI_EVENT_STA_START)
            {
                esp_wifi_connect();
            }
            else if (event_base == WIFI_EVENT && event_id == WIFI_EVENT_STA_DISCONNECTED)
            {
                ESP_LOGW(TAG, "Wi-Fi disconnected; retrying hotspot connection");
                esp_wifi_connect();
            }
            else if (event_base == IP_EVENT && event_id == IP_EVENT_STA_GOT_IP)
            {
                ESP_LOGI(TAG, "Connected to hotspot; laptop song server URL: %s",
                         wifi_secrets::SONG_SERVER_BASE_URL);
            }
        }

    public:
        bool init()
        {
            esp_err_t err = esp_netif_init();
            if (err != ESP_OK && err != ESP_ERR_INVALID_STATE)
            {
                ESP_LOGE(TAG, "esp_netif_init failed: %s", esp_err_to_name(err));
                return false;
            }

            err = esp_event_loop_create_default();
            if (err != ESP_OK && err != ESP_ERR_INVALID_STATE)
            {
                ESP_LOGE(TAG, "Event loop creation failed: %s", esp_err_to_name(err));
                return false;
            }

            if (esp_netif_create_default_wifi_sta() == nullptr)
            {
                ESP_LOGE(TAG, "Failed to create Wi-Fi station interface");
                return false;
            }

            wifi_init_config_t init_cfg = WIFI_INIT_CONFIG_DEFAULT();
            err = esp_wifi_init(&init_cfg);
            if (err != ESP_OK)
            {
                ESP_LOGE(TAG, "esp_wifi_init failed: %s", esp_err_to_name(err));
                return false;
            }

            err = esp_event_handler_register(WIFI_EVENT, ESP_EVENT_ANY_ID, eventHandler, nullptr);
            if (err != ESP_OK)
            {
                ESP_LOGE(TAG, "Wi-Fi event registration failed: %s", esp_err_to_name(err));
                return false;
            }
            err = esp_event_handler_register(IP_EVENT, IP_EVENT_STA_GOT_IP, eventHandler, nullptr);
            if (err != ESP_OK)
            {
                ESP_LOGE(TAG, "IP event registration failed: %s", esp_err_to_name(err));
                return false;
            }

            err = esp_wifi_set_storage(WIFI_STORAGE_RAM);
            if (err != ESP_OK)
            {
                ESP_LOGE(TAG, "Wi-Fi storage setup failed: %s", esp_err_to_name(err));
                return false;
            }
            err = esp_wifi_set_mode(WIFI_MODE_STA);
            if (err != ESP_OK)
            {
                ESP_LOGE(TAG, "Wi-Fi station mode setup failed: %s", esp_err_to_name(err));
                return false;
            }

            wifi_config_t wifi_cfg = {.sta = {}};
            std::strncpy(reinterpret_cast<char *>(wifi_cfg.sta.ssid), wifi_secrets::SSID,
                         sizeof(wifi_cfg.sta.ssid) - 1);
            std::strncpy(reinterpret_cast<char *>(wifi_cfg.sta.password), wifi_secrets::PASSWORD,
                         sizeof(wifi_cfg.sta.password) - 1);
            wifi_cfg.sta.threshold.authmode = WIFI_AUTH_WPA2_PSK;
            err = esp_wifi_set_config(WIFI_IF_STA, &wifi_cfg);
            if (err != ESP_OK)
            {
                ESP_LOGE(TAG, "Hotspot credentials rejected: %s", esp_err_to_name(err));
                return false;
            }

            err = esp_wifi_start();
            if (err != ESP_OK)
            {
                ESP_LOGE(TAG, "Wi-Fi start failed: %s", esp_err_to_name(err));
                return false;
            }

            ESP_LOGI(TAG, "Connecting to laptop hotspot '%s'", wifi_secrets::SSID);
            return true;
        }
    };
}
