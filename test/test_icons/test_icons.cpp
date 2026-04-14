#include <unity.h>
#include "icons.h"

void test_icon_sun_fine() {
    TEST_ASSERT_EQUAL(ICON_SUN, selectIcon("Settled fine"));
}

void test_icon_sun_fair() {
    TEST_ASSERT_EQUAL(ICON_SUN, selectIcon("Fine weather"));
}

void test_icon_partly_cloudy_change() {
    TEST_ASSERT_EQUAL(ICON_PARTLY_CLOUDY, selectIcon("Becoming less settled"));
}

void test_icon_cloudy() {
    TEST_ASSERT_EQUAL(ICON_CLOUDY, selectIcon("Fairly cloudy, improving"));
}

void test_icon_rain() {
    TEST_ASSERT_EQUAL(ICON_RAIN, selectIcon("Rain at times, worse later"));
}

void test_icon_heavy_rain() {
    TEST_ASSERT_EQUAL(ICON_HEAVY_RAIN, selectIcon("Changeable, much rain"));
}

void test_icon_storm() {
    TEST_ASSERT_EQUAL(ICON_STORM, selectIcon("Stormy, much rain"));
}

void test_icon_storm_violent() {
    TEST_ASSERT_EQUAL(ICON_STORM, selectIcon("Very unsettled, violent storms"));
}

void test_icon_empty_string() {
    TEST_ASSERT_EQUAL(ICON_SUN, selectIcon(""));
}

void test_icon_null() {
    TEST_ASSERT_EQUAL(ICON_SUN, selectIcon(nullptr));
}

void test_icon_unknown_text() {
    TEST_ASSERT_EQUAL(ICON_SUN, selectIcon("Something unexpected"));
}

int main() {
    UNITY_BEGIN();
    RUN_TEST(test_icon_sun_fine);
    RUN_TEST(test_icon_sun_fair);
    RUN_TEST(test_icon_partly_cloudy_change);
    RUN_TEST(test_icon_cloudy);
    RUN_TEST(test_icon_rain);
    RUN_TEST(test_icon_heavy_rain);
    RUN_TEST(test_icon_storm);
    RUN_TEST(test_icon_storm_violent);
    RUN_TEST(test_icon_empty_string);
    RUN_TEST(test_icon_null);
    RUN_TEST(test_icon_unknown_text);
    return UNITY_END();
}
