#pragma once
#include "freertos/FreeRTOS.h"
#include "freertos/queue.h"
#include "freertos/task.h"
#include "driver/gpio.h"
#include "esp_log.h"
#include "Config.hpp"
#include "AppButtonLogic.hpp"

namespace app
{
    enum class eBtnEvent
    {
        L_PRESSED,
        L_RELEASED,
        M_CLICK,
        M_DCLICK,
        R_PRESSED,
        R_RELEASED
    };

    class AppButton
    {
    private:
        QueueHandle_t m_event_queue = nullptr;

        void send(eBtnEvent evt)
        {
            xQueueSend(m_event_queue, &evt, 0);
        }

        static void pollTask(void *param)
        {
            AppButton &self = *(reinterpret_cast<AppButton *>(param));
            ButtonDebouncer left;
            ButtonDebouncer mid;
            ButtonDebouncer right;
            MiddleClickClassifier mid_clicks;

            while (true)
            {
                ButtonEdge l = left.update(gpio_get_level(cfg::BTN_LEFT) == 0);
                if (l == ButtonEdge::PRESSED)
                {
                    self.send(eBtnEvent::L_PRESSED);
                }
                else if (l == ButtonEdge::RELEASED)
                {
                    self.send(eBtnEvent::L_RELEASED);
                }

                ButtonEdge r = right.update(gpio_get_level(cfg::BTN_RIGHT) == 0);
                if (r == ButtonEdge::PRESSED)
                {
                    self.send(eBtnEvent::R_PRESSED);
                }
                else if (r == ButtonEdge::RELEASED)
                {
                    self.send(eBtnEvent::R_RELEASED);
                }

                ButtonEdge m = mid.update(gpio_get_level(cfg::BTN_MID) == 0);
                MiddleClickEvent click = mid_clicks.update(m, mid.isPressed());
                if (click == MiddleClickEvent::CLICK)
                {
                    self.send(eBtnEvent::M_CLICK);
                }
                else if (click == MiddleClickEvent::DOUBLE_CLICK)
                {
                    self.send(eBtnEvent::M_DCLICK);
                }

                vTaskDelay(pdMS_TO_TICKS(10));
            }
        }

    public:
        bool init(void)
        {
            m_event_queue = xQueueCreate(10, sizeof(eBtnEvent));
            if (m_event_queue == nullptr)
            {
                ESP_LOGE("button", "Failed to create button event queue");
                return false;
            }

            gpio_config_t io = {};
            io.pin_bit_mask = (1ULL << static_cast<int>(cfg::BTN_LEFT)) |
                              (1ULL << static_cast<int>(cfg::BTN_MID)) |
                              (1ULL << static_cast<int>(cfg::BTN_RIGHT));
            io.mode = GPIO_MODE_INPUT;
            io.pull_up_en = GPIO_PULLUP_ENABLE;
            io.pull_down_en = GPIO_PULLDOWN_DISABLE;
            io.intr_type = GPIO_INTR_DISABLE;
            esp_err_t err = gpio_config(&io);
            if (err != ESP_OK)
            {
                ESP_LOGE("button", "Failed to configure button GPIOs: %s", esp_err_to_name(err));
                vQueueDelete(m_event_queue);
                m_event_queue = nullptr;
                return false;
            }

            if (xTaskCreate(pollTask, "btn_poll", 3 * 1024, this, 3, nullptr) != pdPASS)
            {
                ESP_LOGE("button", "Failed to create button polling task");
                vQueueDelete(m_event_queue);
                m_event_queue = nullptr;
                return false;
            }
            return true;
        }

        QueueHandle_t getEventQueue(void) const { return m_event_queue; }
    };
}
