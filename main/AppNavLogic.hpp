#pragma once

#include <cstddef>
#include <istream>
#include <string>
#include <vector>
#include "json.hpp"

namespace app
{
    struct Song_t
    {
        std::string title;
        std::string audio;
    };
    NLOHMANN_DEFINE_TYPE_NON_INTRUSIVE(Song_t, title, audio);

    enum class PlaylistParseError
    {
        NONE,
        INVALID_JSON,
        NOT_NONEMPTY_ARRAY,
        INVALID_ENTRY,
        EMPTY_FIELD
    };

    namespace nav_logic
    {
        inline PlaylistParseError parsePlaylist(std::istream &input, std::vector<Song_t> &songs)
        {
            songs.clear();
            auto entries = nlohmann::json::parse(input, nullptr, false);
            if (entries.is_discarded())
            {
                return PlaylistParseError::INVALID_JSON;
            }
            if (!entries.is_array() || entries.empty())
            {
                return PlaylistParseError::NOT_NONEMPTY_ARRAY;
            }

            for (const auto &entry : entries)
            {
                if (!entry.is_object() ||
                    !entry.contains("title") || !entry["title"].is_string() ||
                    !entry.contains("audio") || !entry["audio"].is_string())
                {
                    songs.clear();
                    return PlaylistParseError::INVALID_ENTRY;
                }

                Song_t song{
                    entry["title"].get_ref<const std::string &>(),
                    entry["audio"].get_ref<const std::string &>()};
                if (song.title.empty() || song.audio.empty())
                {
                    songs.clear();
                    return PlaylistParseError::EMPTY_FIELD;
                }
                songs.push_back(song);
            }
            return PlaylistParseError::NONE;
        }

        inline bool next(std::size_t &position, std::size_t song_count)
        {
            if (song_count == 0) return false;
            position = (position + 1) % song_count;
            return true;
        }

        inline bool prev(std::size_t &position, std::size_t song_count)
        {
            if (song_count == 0) return false;
            position = (position == 0) ? song_count - 1 : position - 1;
            return true;
        }
    }
}
