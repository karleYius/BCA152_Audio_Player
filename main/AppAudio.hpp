#pragma once
#include <cstdio>
#include <mutex>
#include <string>
#include "freertos/FreeRTOS.h"
#include "freertos/queue.h"
#include "esp_err.h"
#include "esp_log.h"
#include "driver/i2s_std.h"
#include "audio_player.h"
#include "audio_http_stream.h"
#include "audio_stream_io.h"
#include "Config.hpp"

namespace
{
    void audio_player_callback(audio_player_cb_ctx_t *obj);
}

namespace app
{
    enum class eAudioEvent
    {
        PLAYING,
        PAUSED,
        STOPPED
    };

    class AppAudio
    {
    private:
        uint8_t m_vol = 50;
        audio_player_state_t m_player_state = AUDIO_PLAYER_STATE_IDLE;
        QueueHandle_t m_event_queue = nullptr;
        bool m_muted = false;
        mutable std::mutex m_state_mutex;
        audio_http_stream_handle_t m_http_stream = nullptr;
        std::string m_current_url;
        std::string m_pending_url;
        bool m_stop_pending = false;
        bool m_start_pending = false;
        bool m_resume_then_stop = false;

        static inline i2s_chan_handle_t s_tx = nullptr;
        static inline volatile uint32_t s_gain = 5000;   // volume x 100, 0 to 10000
        static inline volatile bool s_muted = false;
        static inline volatile bool s_mono = false;      // true when the file is mono

        static esp_err_t muteFn(AUDIO_PLAYER_MUTE_SETTING setting)
        {
            return ESP_OK;
        }

        // The channel always runs in stereo. Mono files are copied to both
        // channels in i2sWrite, so the amplifier never averages sound with silence.
        static esp_err_t i2sClk(uint32_t rate, uint32_t bits_cfg, i2s_slot_mode_t ch)
        {
            esp_err_t err = i2s_channel_disable(s_tx);
            if (err != ESP_OK)
            {
                return err;
            }
            s_mono = (ch == I2S_SLOT_MODE_MONO);
            i2s_std_clk_config_t clk = I2S_STD_CLK_DEFAULT_CONFIG(rate);
            i2s_std_slot_config_t slot = I2S_STD_PHILIPS_SLOT_DEFAULT_CONFIG(
                (i2s_data_bit_width_t)bits_cfg, I2S_SLOT_MODE_STEREO);
            err = i2s_channel_reconfig_std_clock(s_tx, &clk);
            if (err == ESP_OK)
            {
                err = i2s_channel_reconfig_std_slot(s_tx, &slot);
            }
            esp_err_t en = i2s_channel_enable(s_tx);
            return (err != ESP_OK) ? err : en;
        }

        static esp_err_t i2sWrite(const void *buf, size_t len, size_t *written, uint32_t timeout_ms)
        {
            const int16_t *in = reinterpret_cast<const int16_t *>(buf);
            int32_t gain = s_muted ? 0 : (int32_t)s_gain;
            const bool mono = s_mono;
            const size_t total = len / 2;
            const size_t chunk = mono ? 128 : 256;
            // audio_player passes pdMS_TO_TICKS(100) to this callback, while
            // i2s_channel_write expects milliseconds. Convert the received
            // FreeRTOS tick count back to milliseconds (tick rate is 100 Hz).
            const uint32_t i2s_timeout_ms = timeout_ms * portTICK_PERIOD_MS;
            int16_t tmp[256];
            size_t idx = 0;
            size_t done_in_bytes = 0;
            esp_err_t err = ESP_OK;
            while (idx < total)
            {
                size_t n = total - idx;
                if (n > chunk)
                {
                    n = chunk;
                }
                size_t out = 0;
                for (size_t i = 0; i < n; i++)
                {
                    int16_t s = (int16_t)(((int32_t)in[idx + i] * gain) / 10000);
                    tmp[out++] = s;
                    if (mono)
                    {
                        tmp[out++] = s;
                    }
                }
                // I2S can accept only part of a buffer when its DMA queue is
                // temporarily full. Keep writing the remainder instead of
                // dropping it; dropped PCM frames sound accelerated/distorted.
                const size_t out_bytes = out * sizeof(int16_t);
                size_t sent = 0;
                while (sent < out_bytes)
                {
                    size_t w = 0;
                    err = i2s_channel_write(
                        s_tx,
                        reinterpret_cast<const uint8_t *>(tmp) + sent,
                        out_bytes - sent,
                        &w,
                        i2s_timeout_ms);
                    if (w > 0)
                    {
                        sent += w;
                    }
                    // The IDF I2S driver may return a timeout together with
                    // partial progress. Keep the accepted bytes and retry the
                    // remainder; only stop if no progress was made.
                    if (w == 0)
                    {
                        if (err == ESP_OK) err = ESP_ERR_TIMEOUT;
                        break;
                    }
                }

                // Report input PCM bytes actually represented by the samples
                // sent to I2S (mono data is duplicated into two output slots).
                done_in_bytes += mono ? (sent / 2) : sent;
                if (sent < out_bytes)
                {
                    break;
                }
                err = ESP_OK;
                idx += n;
            }
            if (written != nullptr)
            {
                *written = done_in_bytes;
            }
            return err;
        }

        void applyVolume() { s_gain = (uint32_t)m_vol * 100; }

        bool startUrlLocked(const std::string &url)
        {
            audio_http_stream_config_t http_cfg = DEFAULT_AUDIO_HTTP_STREAM_CONFIG(url.c_str());
            http_cfg.enable_auto_reconnect = false;
            audio_http_stream_handle_t stream = audio_http_stream_open(&http_cfg);
            if (stream == nullptr)
            {
                ESP_LOGE("audio", "Could not open HTTP stream: %s", url.c_str());
                return false;
            }

            audio_stream_io_handle_t io = nullptr;
            esp_err_t err = audio_http_stream_get_io(stream, &io);
            if (err != ESP_OK || io == nullptr)
            {
                ESP_LOGE("audio", "Could not get HTTP stream I/O for %s: %s",
                         url.c_str(), esp_err_to_name(err));
                audio_http_stream_close(stream);
                return false;
            }

            err = audio_player_play_io(io);
            if (err != ESP_OK)
            {
                ESP_LOGE("audio", "Could not queue HTTP playback for %s: %s",
                         url.c_str(), esp_err_to_name(err));
                audio_stream_io_close(io);
                audio_http_stream_close(stream);
                return false;
            }

            m_http_stream = stream;
            m_current_url = url;
            m_start_pending = true;
            return true;
        }

        void requestUrlLocked(const std::string &url)
        {
            if (m_http_stream != nullptr)
            {
                m_pending_url = url;
                if (m_stop_pending) return;

                if (m_player_state == AUDIO_PLAYER_STATE_PAUSE)
                {
                    // The component consumes STOP while paused but can remain in
                    // PAUSE without emitting STOPPED. Resume first, then request
                    // STOP after its PLAYING callback so the normal cleanup and
                    // pending-URL handoff can run.
                    m_resume_then_stop = true;
                    esp_err_t err = audio_player_resume();
                    if (err != ESP_OK)
                    {
                        m_resume_then_stop = false;
                        ESP_LOGE("audio", "Could not resume paused stream for song change: %s",
                                 esp_err_to_name(err));
                        m_pending_url.clear();
                        return;
                    }
                    if (m_http_stream != nullptr)
                    {
                        audio_http_stream_resume(m_http_stream);
                    }
                    return;
                }

                if (m_player_state == AUDIO_PLAYER_STATE_PLAYING || m_start_pending)
                {
                    esp_err_t err = audio_player_stop();
                    if (err != ESP_OK)
                    {
                        ESP_LOGE("audio", "Could not stop the current stream: %s", esp_err_to_name(err));
                        m_pending_url.clear();
                        return;
                    }
                    m_stop_pending = true;
                }
                // If the player is already idle, the queued STOPPED event will
                // retire the prior stream and start this request safely.
                return;
            }
            startUrlLocked(url);
        }

        void closeCurrentStreamLocked()
        {
            if (m_http_stream != nullptr)
            {
                audio_http_stream_close(m_http_stream);
                m_http_stream = nullptr;
            }
            m_current_url.clear();
            m_start_pending = false;
            m_stop_pending = false;
            m_resume_then_stop = false;
        }

    public:
        void init()
        {
            i2s_chan_config_t chan_cfg = I2S_CHANNEL_DEFAULT_CONFIG(I2S_NUM_0, I2S_ROLE_MASTER);
            chan_cfg.auto_clear = true;
            ESP_ERROR_CHECK(i2s_new_channel(&chan_cfg, &s_tx, NULL));

            i2s_std_config_t std_cfg = {
                .clk_cfg = I2S_STD_CLK_DEFAULT_CONFIG(44100),
                .slot_cfg = I2S_STD_PHILIPS_SLOT_DEFAULT_CONFIG(I2S_DATA_BIT_WIDTH_16BIT, I2S_SLOT_MODE_STEREO),
                .gpio_cfg = {
                    .mclk = I2S_GPIO_UNUSED,
                    .bclk = cfg::I2S_BCLK,
                    .ws = cfg::I2S_LRC,
                    .dout = cfg::I2S_DIN,
                    .din = I2S_GPIO_UNUSED,
                    .invert_flags = {
                        .mclk_inv = false,
                        .bclk_inv = false,
                        .ws_inv = false,
                    },
                },
            };
            ESP_ERROR_CHECK(i2s_channel_init_std_mode(s_tx, &std_cfg));
            ESP_ERROR_CHECK(i2s_channel_enable(s_tx));

            audio_player_config_t config = {};
            config.mute_fn = muteFn;
            config.clk_set_fn = i2sClk;
            config.write_fn = i2sWrite;
            config.priority = 5;
            ESP_ERROR_CHECK(audio_player_new(config));
            applyVolume();
            m_event_queue = xQueueCreate(10, sizeof(app::eAudioEvent));
            if (m_event_queue == nullptr)
            {
                ESP_LOGE("audio", "Failed to create audio event queue");
                return;
            }
            audio_player_callback_register(audio_player_callback, this);
        }

        QueueHandle_t getEventQueue(void) const { return m_event_queue; }

        uint8_t mute(bool m, bool toggle = false)
        {
            m_muted = toggle ? !m_muted : m;
            s_muted = m_muted;
            return m_muted ? 0 : m_vol;
        }

        bool isMuted(void) const { return m_muted; }
        uint8_t getVolume(void) const { return m_vol; }

        void togglePlay(const std::string &url)
        {
            std::lock_guard<std::mutex> lock(m_state_mutex);
            if (url == m_current_url && m_player_state == AUDIO_PLAYER_STATE_PLAYING)
            {
                esp_err_t err = audio_player_pause();
                if (err == ESP_OK && m_http_stream != nullptr) audio_http_stream_pause(m_http_stream);
                else if (err != ESP_OK) ESP_LOGE("audio", "Pause request failed: %s", esp_err_to_name(err));
                return;
            }
            if (url == m_current_url && m_player_state == AUDIO_PLAYER_STATE_PAUSE)
            {
                esp_err_t err = audio_player_resume();
                if (err == ESP_OK && m_http_stream != nullptr) audio_http_stream_resume(m_http_stream);
                else if (err != ESP_OK) ESP_LOGE("audio", "Resume request failed: %s", esp_err_to_name(err));
                return;
            }
            if (m_start_pending) return;
            requestUrlLocked(url);
        }

        void playUrl(const std::string &url)
        {
            std::lock_guard<std::mutex> lock(m_state_mutex);
            if (url == m_current_url && (m_player_state == AUDIO_PLAYER_STATE_PLAYING ||
                                         m_player_state == AUDIO_PLAYER_STATE_PAUSE || m_start_pending))
                return;
            requestUrlLocked(url);
        }

        bool isActive() const
        {
            std::lock_guard<std::mutex> lock(m_state_mutex);
            return m_player_state == AUDIO_PLAYER_STATE_PLAYING ||
                   m_player_state == AUDIO_PLAYER_STATE_PAUSE || m_start_pending;
        }

        void handlePlayerEvent(eAudioEvent evt)
        {
            std::lock_guard<std::mutex> lock(m_state_mutex);
            if (evt == eAudioEvent::PLAYING || evt == eAudioEvent::PAUSED)
            {
                m_start_pending = false;
                if (evt == eAudioEvent::PLAYING && m_resume_then_stop &&
                    !m_pending_url.empty())
                {
                    m_resume_then_stop = false;
                    esp_err_t err = audio_player_stop();
                    if (err == ESP_OK)
                    {
                        m_stop_pending = true;
                    }
                    else
                    {
                        ESP_LOGE("audio", "Could not stop resumed stream for song change: %s",
                                 esp_err_to_name(err));
                        m_pending_url.clear();
                    }
                }
                return;
            }
            closeCurrentStreamLocked();
            if (!m_pending_url.empty())
            {
                std::string next_url = std::move(m_pending_url);
                m_pending_url.clear();
                startUrlLocked(next_url);
            }
        }

        uint8_t volumeUp(void)
        {
            if (m_vol < 100)
            {
                m_vol += 10;
                applyVolume();
            }
            return m_vol;
        }

        uint8_t volumeDown(void)
        {
            if (m_vol > 0)
            {
                m_vol -= 10;
                applyVolume();
            }
            return m_vol;
        }

        void setState(audio_player_state_t state)
        {
            std::lock_guard<std::mutex> lock(m_state_mutex);
            m_player_state = state;
        }
    };
}

namespace
{
    void audio_player_callback(audio_player_cb_ctx_t *param)
    {
        app::AppAudio &app_audio = *(reinterpret_cast<app::AppAudio *>(param->user_ctx));
        audio_player_state_t state = audio_player_get_state();
        app_audio.setState(state);
        app::eAudioEvent evt = app::eAudioEvent::STOPPED;
        if (state == AUDIO_PLAYER_STATE_PLAYING)
        {
            evt = app::eAudioEvent::PLAYING;
        }
        else if (state == AUDIO_PLAYER_STATE_PAUSE)
        {
            evt = app::eAudioEvent::PAUSED;
        }
        QueueHandle_t queue = app_audio.getEventQueue();
        if (queue != nullptr) xQueueSend(queue, (void *)(&evt), 0);
    }
}