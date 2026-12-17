#pragma once

#include <fstream>
#include <vector>
#include "esp_log.h"
#include "AppNavLogic.hpp"

namespace app
{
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

            const PlaylistParseError parse_error = nav_logic::parsePlaylist(fs, m_songs);
            if (parse_error == PlaylistParseError::INVALID_JSON)
            {
                ESP_LOGE("nav", "Invalid JSON in /spiffs/info.json");
                return false;
            }
            if (parse_error == PlaylistParseError::NOT_NONEMPTY_ARRAY)
            {
                ESP_LOGE("nav", "Song list must be a non-empty JSON array");
                return false;
            }
            if (parse_error == PlaylistParseError::INVALID_ENTRY)
            {
                ESP_LOGE("nav", "Each song must have string title and audio fields");
                return false;
            }
            if (parse_error == PlaylistParseError::EMPTY_FIELD)
            {
                ESP_LOGE("nav", "Song entries must include non-empty title and audio fields");
                return false;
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
            return nav_logic::next(m_pos, m_songs.size());
        }

        bool prev()
        {
            return nav_logic::prev(m_pos, m_songs.size());
        }
    };
}
