#include <unity.h>
#include "AppButtonLogic.hpp"

void setUp() {}
void tearDown() {}

void test_debouncer_starts_released_and_ignores_initial_release_samples()
{
    app::ButtonDebouncer button;
    TEST_ASSERT_FALSE(button.isPressed());
    TEST_ASSERT_EQUAL_INT(
        static_cast<int>(app::ButtonEdge::NONE),
        static_cast<int>(button.update(false)));
}

void test_press_and_release_require_three_stable_changed_samples()
{
    app::ButtonDebouncer button;
    TEST_ASSERT_EQUAL_INT(
        static_cast<int>(app::ButtonEdge::NONE),
        static_cast<int>(button.update(true)));
    TEST_ASSERT_EQUAL_INT(
        static_cast<int>(app::ButtonEdge::NONE),
        static_cast<int>(button.update(true)));
    TEST_ASSERT_EQUAL_INT(
        static_cast<int>(app::ButtonEdge::PRESSED),
        static_cast<int>(button.update(true)));
    TEST_ASSERT_TRUE(button.isPressed());
    TEST_ASSERT_EQUAL_INT(
        static_cast<int>(app::ButtonEdge::NONE),
        static_cast<int>(button.update(true)));

    TEST_ASSERT_EQUAL_INT(
        static_cast<int>(app::ButtonEdge::NONE),
        static_cast<int>(button.update(false)));
    TEST_ASSERT_EQUAL_INT(
        static_cast<int>(app::ButtonEdge::NONE),
        static_cast<int>(button.update(false)));
    TEST_ASSERT_EQUAL_INT(
        static_cast<int>(app::ButtonEdge::RELEASED),
        static_cast<int>(button.update(false)));
    TEST_ASSERT_FALSE(button.isPressed());
}

void test_short_bounce_does_not_create_a_press()
{
    app::ButtonDebouncer button;
    TEST_ASSERT_EQUAL_INT(
        static_cast<int>(app::ButtonEdge::NONE),
        static_cast<int>(button.update(true)));
    TEST_ASSERT_EQUAL_INT(
        static_cast<int>(app::ButtonEdge::NONE),
        static_cast<int>(button.update(false)));
    TEST_ASSERT_EQUAL_INT(
        static_cast<int>(app::ButtonEdge::NONE),
        static_cast<int>(button.update(true)));
    TEST_ASSERT_FALSE(button.isPressed());
}

void test_single_click_fires_once_after_the_full_window()
{
    app::MiddleClickClassifier clicks;
    TEST_ASSERT_EQUAL_INT(
        static_cast<int>(app::MiddleClickEvent::NONE),
        static_cast<int>(clicks.update(app::ButtonEdge::RELEASED, false)));
    for (uint8_t tick = 1; tick < app::MiddleClickClassifier::DOUBLE_CLICK_TICKS - 1; ++tick)
    {
        TEST_ASSERT_EQUAL_INT(
            static_cast<int>(app::MiddleClickEvent::NONE),
            static_cast<int>(clicks.update(app::ButtonEdge::NONE, false)));
    }
    TEST_ASSERT_EQUAL_INT(
        static_cast<int>(app::MiddleClickEvent::CLICK),
        static_cast<int>(clicks.update(app::ButtonEdge::NONE, false)));
    TEST_ASSERT_EQUAL_INT(
        static_cast<int>(app::MiddleClickEvent::NONE),
        static_cast<int>(clicks.update(app::ButtonEdge::NONE, false)));
}

void test_two_clicks_inside_window_are_double_click()
{
    app::MiddleClickClassifier clicks;
    TEST_ASSERT_EQUAL_INT(
        static_cast<int>(app::MiddleClickEvent::NONE),
        static_cast<int>(clicks.update(app::ButtonEdge::RELEASED, false)));
    for (int tick = 0; tick < 10; ++tick)
    {
        TEST_ASSERT_EQUAL_INT(
            static_cast<int>(app::MiddleClickEvent::NONE),
            static_cast<int>(clicks.update(app::ButtonEdge::NONE, false)));
    }
    TEST_ASSERT_EQUAL_INT(
        static_cast<int>(app::MiddleClickEvent::NONE),
        static_cast<int>(clicks.update(app::ButtonEdge::PRESSED, true)));
    TEST_ASSERT_EQUAL_INT(
        static_cast<int>(app::MiddleClickEvent::DOUBLE_CLICK),
        static_cast<int>(clicks.update(app::ButtonEdge::RELEASED, false)));
    TEST_ASSERT_EQUAL_INT(
        static_cast<int>(app::MiddleClickEvent::NONE),
        static_cast<int>(clicks.update(app::ButtonEdge::NONE, false)));
}

void test_second_release_on_timeout_boundary_is_double_click()
{
    app::MiddleClickClassifier clicks;
    TEST_ASSERT_EQUAL_INT(
        static_cast<int>(app::MiddleClickEvent::NONE),
        static_cast<int>(clicks.update(app::ButtonEdge::RELEASED, false)));
    for (uint8_t tick = 1; tick < app::MiddleClickClassifier::DOUBLE_CLICK_TICKS - 1; ++tick)
    {
        TEST_ASSERT_EQUAL_INT(
            static_cast<int>(app::MiddleClickEvent::NONE),
            static_cast<int>(clicks.update(app::ButtonEdge::NONE, false)));
    }
    TEST_ASSERT_EQUAL_INT(
        static_cast<int>(app::MiddleClickEvent::DOUBLE_CLICK),
        static_cast<int>(clicks.update(app::ButtonEdge::RELEASED, false)));
}

void test_clicks_outside_window_are_two_single_clicks()
{
    app::MiddleClickClassifier clicks;
    TEST_ASSERT_EQUAL_INT(
        static_cast<int>(app::MiddleClickEvent::NONE),
        static_cast<int>(clicks.update(app::ButtonEdge::RELEASED, false)));
    for (uint8_t tick = 1; tick < app::MiddleClickClassifier::DOUBLE_CLICK_TICKS - 1; ++tick)
    {
        TEST_ASSERT_EQUAL_INT(
            static_cast<int>(app::MiddleClickEvent::NONE),
            static_cast<int>(clicks.update(app::ButtonEdge::NONE, false)));
    }
    TEST_ASSERT_EQUAL_INT(
        static_cast<int>(app::MiddleClickEvent::CLICK),
        static_cast<int>(clicks.update(app::ButtonEdge::NONE, false)));

    TEST_ASSERT_EQUAL_INT(
        static_cast<int>(app::MiddleClickEvent::NONE),
        static_cast<int>(clicks.update(app::ButtonEdge::RELEASED, false)));
    for (uint8_t tick = 1; tick < app::MiddleClickClassifier::DOUBLE_CLICK_TICKS - 1; ++tick)
    {
        TEST_ASSERT_EQUAL_INT(
            static_cast<int>(app::MiddleClickEvent::NONE),
            static_cast<int>(clicks.update(app::ButtonEdge::NONE, false)));
    }
    TEST_ASSERT_EQUAL_INT(
        static_cast<int>(app::MiddleClickEvent::CLICK),
        static_cast<int>(clicks.update(app::ButtonEdge::NONE, false)));
}

int main(int, char **)
{
    UNITY_BEGIN();
    RUN_TEST(test_debouncer_starts_released_and_ignores_initial_release_samples);
    RUN_TEST(test_press_and_release_require_three_stable_changed_samples);
    RUN_TEST(test_short_bounce_does_not_create_a_press);
    RUN_TEST(test_single_click_fires_once_after_the_full_window);
    RUN_TEST(test_two_clicks_inside_window_are_double_click);
    RUN_TEST(test_second_release_on_timeout_boundary_is_double_click);
    RUN_TEST(test_clicks_outside_window_are_two_single_clicks);
    return UNITY_END();
}
