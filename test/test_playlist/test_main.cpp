#include <sstream>
#include <string>
#include <vector>
#include <unity.h>
#include "AppNavLogic.hpp"

using app::PlaylistParseError;
using app::Song_t;

namespace
{
    PlaylistParseError parse(const std::string &text, std::vector<Song_t> &songs)
    {
        std::istringstream input(text);
        return app::nav_logic::parsePlaylist(input, songs);
    }
}

void setUp() {}
void tearDown() {}

void test_valid_playlist_is_loaded()
{
    std::vector<Song_t> songs;
    TEST_ASSERT_EQUAL_INT(
        static_cast<int>(PlaylistParseError::NONE),
        static_cast<int>(parse(R"([{"title":"One","audio":"01.mp3"},{"title":"Two","audio":"02.mp3"}])", songs)));
    TEST_ASSERT_EQUAL_UINT(2, songs.size());
    TEST_ASSERT_EQUAL_STRING("One", songs[0].title.c_str());
    TEST_ASSERT_EQUAL_STRING("02.mp3", songs[1].audio.c_str());
}

void test_malformed_json_is_rejected()
{
    std::vector<Song_t> songs;
    TEST_ASSERT_EQUAL_INT(
        static_cast<int>(PlaylistParseError::INVALID_JSON),
        static_cast<int>(parse("[", songs)));
    TEST_ASSERT_TRUE(songs.empty());
}

void test_empty_array_is_rejected()
{
    std::vector<Song_t> songs;
    TEST_ASSERT_EQUAL_INT(
        static_cast<int>(PlaylistParseError::NOT_NONEMPTY_ARRAY),
        static_cast<int>(parse("[]", songs)));
}

void test_non_array_root_is_rejected()
{
    std::vector<Song_t> songs;
    TEST_ASSERT_EQUAL_INT(
        static_cast<int>(PlaylistParseError::NOT_NONEMPTY_ARRAY),
        static_cast<int>(parse(R"({"title":"One","audio":"01.mp3"})", songs)));
}

void test_missing_title_is_rejected_and_partial_results_cleared()
{
    std::vector<Song_t> songs;
    TEST_ASSERT_EQUAL_INT(
        static_cast<int>(PlaylistParseError::INVALID_ENTRY),
        static_cast<int>(parse(R"([{"title":"One","audio":"01.mp3"},{"audio":"02.mp3"}])", songs)));
    TEST_ASSERT_TRUE(songs.empty());
}

void test_missing_audio_is_rejected()
{
    std::vector<Song_t> songs;
    TEST_ASSERT_EQUAL_INT(
        static_cast<int>(PlaylistParseError::INVALID_ENTRY),
        static_cast<int>(parse(R"([{"title":"One"}])", songs)));
}

void test_non_string_fields_are_rejected()
{
    std::vector<Song_t> songs;
    TEST_ASSERT_EQUAL_INT(
        static_cast<int>(PlaylistParseError::INVALID_ENTRY),
        static_cast<int>(parse(R"([{"title":1,"audio":"01.mp3"}])", songs)));
    TEST_ASSERT_EQUAL_INT(
        static_cast<int>(PlaylistParseError::INVALID_ENTRY),
        static_cast<int>(parse(R"([{"title":"One","audio":false}])", songs)));
}

void test_empty_required_fields_are_rejected()
{
    std::vector<Song_t> songs;
    TEST_ASSERT_EQUAL_INT(
        static_cast<int>(PlaylistParseError::EMPTY_FIELD),
        static_cast<int>(parse(R"([{"title":"","audio":"01.mp3"}])", songs)));
    TEST_ASSERT_EQUAL_INT(
        static_cast<int>(PlaylistParseError::EMPTY_FIELD),
        static_cast<int>(parse(R"([{"title":"One","audio":""}])", songs)));
}

void test_next_and_previous_wrap_at_both_ends()
{
    std::size_t position = 0;
    TEST_ASSERT_TRUE(app::nav_logic::prev(position, 3));
    TEST_ASSERT_EQUAL_UINT(2, position);
    TEST_ASSERT_TRUE(app::nav_logic::next(position, 3));
    TEST_ASSERT_EQUAL_UINT(0, position);
    TEST_ASSERT_TRUE(app::nav_logic::next(position, 3));
    TEST_ASSERT_EQUAL_UINT(1, position);
    TEST_ASSERT_TRUE(app::nav_logic::prev(position, 3));
    TEST_ASSERT_EQUAL_UINT(0, position);
}

void test_empty_playlist_navigation_fails_without_changing_position()
{
    std::size_t position = 0;
    TEST_ASSERT_FALSE(app::nav_logic::next(position, 0));
    TEST_ASSERT_FALSE(app::nav_logic::prev(position, 0));
    TEST_ASSERT_EQUAL_UINT(0, position);
}

void test_single_entry_playlist_stays_on_its_only_entry()
{
    std::size_t position = 0;
    TEST_ASSERT_TRUE(app::nav_logic::next(position, 1));
    TEST_ASSERT_EQUAL_UINT(0, position);
    TEST_ASSERT_TRUE(app::nav_logic::prev(position, 1));
    TEST_ASSERT_EQUAL_UINT(0, position);
}

int main(int, char **)
{
    UNITY_BEGIN();
    RUN_TEST(test_valid_playlist_is_loaded);
    RUN_TEST(test_malformed_json_is_rejected);
    RUN_TEST(test_empty_array_is_rejected);
    RUN_TEST(test_non_array_root_is_rejected);
    RUN_TEST(test_missing_title_is_rejected_and_partial_results_cleared);
    RUN_TEST(test_missing_audio_is_rejected);
    RUN_TEST(test_non_string_fields_are_rejected);
    RUN_TEST(test_empty_required_fields_are_rejected);
    RUN_TEST(test_next_and_previous_wrap_at_both_ends);
    RUN_TEST(test_empty_playlist_navigation_fails_without_changing_position);
    RUN_TEST(test_single_entry_playlist_stays_on_its_only_entry);
    return UNITY_END();
}
