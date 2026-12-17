#include <cstdint>
#include <unity.h>
#include "AppAudioLogic.hpp"

void setUp() {}
void tearDown() {}

void test_volume_starts_at_fifty_and_changes_in_ten_point_steps()
{
    app::VolumeControl volume;
    TEST_ASSERT_EQUAL_UINT8(50, volume.volume());
    TEST_ASSERT_EQUAL_UINT8(60, volume.volumeUp());
    TEST_ASSERT_EQUAL_UINT8(50, volume.volumeDown());
}

void test_volume_is_limited_to_zero_and_one_hundred()
{
    app::VolumeControl volume;
    for (int i = 0; i < 10; ++i)
    {
        volume.volumeUp();
    }
    TEST_ASSERT_EQUAL_UINT8(100, volume.volume());
    TEST_ASSERT_EQUAL_UINT8(100, volume.volumeUp());
    TEST_ASSERT_EQUAL_UINT8(100, volume.volume());

    for (int i = 0; i < 10; ++i)
    {
        volume.volumeDown();
    }
    TEST_ASSERT_EQUAL_UINT8(0, volume.volume());
    TEST_ASSERT_EQUAL_UINT8(0, volume.volumeDown());
    TEST_ASSERT_EQUAL_UINT8(0, volume.volume());
}

void test_mute_enable_disable_and_toggle_preserve_volume()
{
    app::VolumeControl volume;
    TEST_ASSERT_EQUAL_UINT8(0, volume.mute(true));
    TEST_ASSERT_TRUE(volume.isMuted());
    TEST_ASSERT_EQUAL_UINT8(50, volume.volume());
    TEST_ASSERT_EQUAL_UINT8(50, volume.mute(false));
    TEST_ASSERT_FALSE(volume.isMuted());
    TEST_ASSERT_EQUAL_UINT8(0, volume.mute(false, true));
    TEST_ASSERT_TRUE(volume.isMuted());
    TEST_ASSERT_EQUAL_UINT8(50, volume.mute(false, true));
    TEST_ASSERT_FALSE(volume.isMuted());
}

void test_mute_does_not_change_configured_gain()
{
    app::VolumeControl volume;
    TEST_ASSERT_EQUAL_INT32(5000, volume.gain());
    volume.mute(true);
    TEST_ASSERT_EQUAL_INT32(5000, volume.gain());
    volume.mute(false);
    volume.volumeUp();
    TEST_ASSERT_EQUAL_INT32(6000, volume.gain());
}

void test_pcm_scaling_matches_integer_truncation()
{
    TEST_ASSERT_EQUAL_INT16(0, app::audio_logic::scaleSample(1234, 0));
    TEST_ASSERT_EQUAL_INT16(617, app::audio_logic::scaleSample(1234, 5000));
    TEST_ASSERT_EQUAL_INT16(-617, app::audio_logic::scaleSample(-1234, 5000));
    TEST_ASSERT_EQUAL_INT16(1, app::audio_logic::scaleSample(3, 5000));
    TEST_ASSERT_EQUAL_INT16(-1, app::audio_logic::scaleSample(-3, 5000));
    TEST_ASSERT_EQUAL_INT16(0, app::audio_logic::scaleSample(-1, 5000));
}

void test_pcm_scaling_preserves_int16_extremes_at_full_gain()
{
    TEST_ASSERT_EQUAL_INT16(32767, app::audio_logic::scaleSample(32767, 10000));
    TEST_ASSERT_EQUAL_INT16(-32768, app::audio_logic::scaleSample(-32768, 10000));
}

void test_mono_pcm_samples_are_duplicated_to_stereo()
{
    const int16_t input[] = {1000, -2000};
    int16_t output[4] = {};
    const std::size_t output_count =
        app::audio_logic::transformPcm(input, 2, output, 5000, true);
    TEST_ASSERT_EQUAL_UINT(4, output_count);
    TEST_ASSERT_EQUAL_INT16(500, output[0]);
    TEST_ASSERT_EQUAL_INT16(500, output[1]);
    TEST_ASSERT_EQUAL_INT16(-1000, output[2]);
    TEST_ASSERT_EQUAL_INT16(-1000, output[3]);
}

void test_stereo_pcm_samples_keep_their_order_without_duplication()
{
    const int16_t input[] = {1000, -2000};
    int16_t output[2] = {};
    const std::size_t output_count =
        app::audio_logic::transformPcm(input, 2, output, 10000, false);
    TEST_ASSERT_EQUAL_UINT(2, output_count);
    TEST_ASSERT_EQUAL_INT16(1000, output[0]);
    TEST_ASSERT_EQUAL_INT16(-2000, output[1]);
}

int main(int, char **)
{
    UNITY_BEGIN();
    RUN_TEST(test_volume_starts_at_fifty_and_changes_in_ten_point_steps);
    RUN_TEST(test_volume_is_limited_to_zero_and_one_hundred);
    RUN_TEST(test_mute_enable_disable_and_toggle_preserve_volume);
    RUN_TEST(test_mute_does_not_change_configured_gain);
    RUN_TEST(test_pcm_scaling_matches_integer_truncation);
    RUN_TEST(test_pcm_scaling_preserves_int16_extremes_at_full_gain);
    RUN_TEST(test_mono_pcm_samples_are_duplicated_to_stereo);
    RUN_TEST(test_stereo_pcm_samples_keep_their_order_without_duplication);
    return UNITY_END();
}
