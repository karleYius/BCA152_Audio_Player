#pragma once

#include <cstdint>

namespace app
{
    enum class ButtonEdge
    {
        NONE,
        PRESSED,
        RELEASED
    };

    class ButtonDebouncer
    {
    private:
        bool m_pressed = false;
        uint8_t m_changed_samples = 0;

    public:
        static constexpr uint8_t STABLE_SAMPLES = 3;

        ButtonEdge update(bool raw_pressed)
        {
            if (raw_pressed != m_pressed)
            {
                if (++m_changed_samples >= STABLE_SAMPLES)
                {
                    m_pressed = raw_pressed;
                    m_changed_samples = 0;
                    return m_pressed ? ButtonEdge::PRESSED : ButtonEdge::RELEASED;
                }
            }
            else
            {
                m_changed_samples = 0;
            }
            return ButtonEdge::NONE;
        }

        bool isPressed() const { return m_pressed; }
    };

    enum class MiddleClickEvent
    {
        NONE,
        CLICK,
        DOUBLE_CLICK
    };

    class MiddleClickClassifier
    {
    private:
        uint8_t m_clicks = 0;
        uint8_t m_wait_ticks = 0;

    public:
        static constexpr uint8_t DOUBLE_CLICK_TICKS = 35;

        MiddleClickEvent update(ButtonEdge edge, bool is_pressed)
        {
            if (edge == ButtonEdge::RELEASED)
            {
                ++m_clicks;
                m_wait_ticks = 0;
                if (m_clicks == 2)
                {
                    m_clicks = 0;
                    return MiddleClickEvent::DOUBLE_CLICK;
                }
            }
            if (m_clicks == 1 && !is_pressed)
            {
                if (++m_wait_ticks >= DOUBLE_CLICK_TICKS)
                {
                    m_clicks = 0;
                    return MiddleClickEvent::CLICK;
                }
            }
            return MiddleClickEvent::NONE;
        }
    };
}
