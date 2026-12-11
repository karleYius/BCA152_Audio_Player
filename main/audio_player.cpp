#include "esp_spiffs.h"
#include "esp_log.h"
#include "nvs_flash.h"
#include "AppUi.hpp"
#include "AppButton.hpp"
#include "AppAudio.hpp"
#include "AppWifi.hpp"

namespace
{
    app::AppButton m_app_btn;
    app::AppAudio m_app_audio;
    app::AppUi m_app_ui;
    app::AppWifi m_app_wifi;
}

extern "C" void app_main(void)
{
    esp_err_t nvs_err = nvs_flash_init();
    if (nvs_err == ESP_ERR_NVS_NO_FREE_PAGES || nvs_err == ESP_ERR_NVS_NEW_VERSION_FOUND)
    {
        ESP_ERROR_CHECK(nvs_flash_erase());
        nvs_err = nvs_flash_init();
    }
    ESP_ERROR_CHECK(nvs_err);

    // Mount SPIFFS for the local song-title/URL playlist metadata.
    esp_vfs_spiffs_conf_t conf = {};
    conf.base_path = "/spiffs";
    conf.partition_label = "storage";
    conf.max_files = 10;
    conf.format_if_mount_failed = false;
    esp_err_t err = esp_vfs_spiffs_register(&conf);
    if (err != ESP_OK)
    {
        ESP_LOGE("main", "Failed to mount SPIFFS: %s", esp_err_to_name(err));
    }

    if (!m_app_wifi.init())
    {
        ESP_LOGE("main", "Wi-Fi initialization failed; song streaming will be unavailable");
    }

    if (!m_app_btn.init())
    {
        ESP_LOGE("main", "Button initialization failed; stopping application startup");
        return;
    }
    m_app_audio.init();
    if (!m_app_ui.init(&m_app_btn, &m_app_audio))
    {
        ESP_LOGE("main", "UI initialization failed; stopping application startup");
        return;
    }
}
