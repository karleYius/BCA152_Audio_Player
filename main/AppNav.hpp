#pragma once

#include <cstddef>
#include <fstream>
#include <string>
#include <vector>
#include "esp_log.h"
#include "json.hpp"

namespace app
{
    struct Song_t
    {
        std::string title;
        std::string audio;
    };
    NLOHMANN_DEFINE_TYPE_NON_INTRUSIVE(Song_t, title, audio);

    class AppNav
    {
    private:
        std::size_t m_pos = 0;
        std::vector<Song_t> m_songs;

    public:
        bool init()
        {
            m_songs.clear();
            m_pos = 0;

            std::ifstream fs{"/spiffs/info.json"};
            if (!fs.is_open())
            {
                ESP_LOGE("nav", "Cannot open /spiffs/info.json");
                return false;
            }

            // ESP-IDF builds C++ with exceptions disabled. Ask nlohmann::json
            // to report malformed input as a discarded value instead of throwing.
            auto entries = nlohmann::json::parse(fs, nullptr, false);
            if (entries.is_discarded())
            {
                ESP_LOGE("nav", "Invalid JSON in /spiffs/info.json");
                return false;
            }
            if (!entries.is_array() || entries.empty())
            {
                ESP_LOGE("nav", "Song list must be a non-empty JSON array");
                return false;
            }

            for (const auto &entry : entries)
            {
                if (!entry.is_object() ||
                    !entry.contains("title") || !entry["title"].is_string() ||
                    !entry.contains("audio") || !entry["audio"].is_string())
                {
                    ESP_LOGE("nav", "Each song must have string title and audio fields");
                    m_songs.clear();
                    return false;
                }

                Song_t song{
                    entry["title"].get_ref<const std::string &>(),
                    entry["audio"].get_ref<const std::string &>()};
                if (song.title.empty() || song.audio.empty())
                {
                    ESP_LOGE("nav", "Song entries must include non-empty title and audio fields");
                    m_songs.clear();
                    return false;
                }
                m_songs.push_back(song);
            }
            return true;
        }

        bool hasCurrent() const { return !m_songs.empty(); }

        Song_t &getCurrent()
        {
            return m_songs.at(m_pos);
        }

        bool next()
        {
            if (m_songs.empty()) return false;
            m_pos = (m_pos + 1) % m_songs.size();
            return true;
        }

        bool prev()
        {
            if (m_songs.empty()) return false;
            m_pos = (m_pos == 0) ? m_songs.size() - 1 : m_pos - 1;
            return true;
        }
    };
}
