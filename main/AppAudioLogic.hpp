#pragma once

#include <cstddef>
#include <cstdint>

namespace app
{
    class VolumeControl
    {
    private:
        uint8_t m_volume = 50;
        bool m_muted = false;

    public:
        uint8_t mute(bool muted, bool toggle = false)
        {
            m_muted = toggle ? !m_muted : muted;
            return m_muted ? 0 : m_volume;
        }

        bool isMuted() const { return m_muted; }
        uint8_t volume() const { return m_volume; }

        uint8_t volumeUp()
        {
            if (m_volume < 100)
            {
                m_volume += 10;
            }
            return m_volume;
        }

        uint8_t volumeDown()
        {
            if (m_volume > 0)
            {
                m_volume -= 10;
            }
            return m_volume;
        }

        int32_t gain() const
        {
            return static_cast<int32_t>(m_volume) * 100;
        }
    };

    namespace audio_logic
    {
        inline int16_t scaleSample(int16_t sample, int32_t gain)
        {
            return static_cast<int16_t>((static_cast<int32_t>(sample) * gain) / 10000);
        }

        inline std::size_t transformPcm(
            const int16_t *input,
            std::size_t sample_count,
            int16_t *output,
            int32_t gain,
            bool mono)
        {
            std::size_t output_count = 0;
            for (std::size_t i = 0; i < sample_count; ++i)
            {
                const int16_t sample = scaleSample(input[i], gain);
                output[output_count++] = sample;
                if (mono)
                {
                    output[output_count++] = sample;
                }
            }
            return output_count;
        }
    }
}
