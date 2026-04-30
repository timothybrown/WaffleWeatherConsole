#include <unity.h>
#include "weather_values.h"

void test_previous_display_pressure_uses_cached_display_units() {
    WeatherObservation cached = {};
    cached.pressure_rel = 29.92f;

    TEST_ASSERT_FLOAT_WITHIN(0.001f, 29.92f,
                             previousDisplayPressure(true, cached));
}

void test_previous_display_pressure_missing_without_cached_data() {
    WeatherObservation cached = {};
    cached.pressure_rel = 29.92f;

    TEST_ASSERT_FLOAT_WITHIN(0.001f, WEATHER_INVALID,
                             previousDisplayPressure(false, cached));
}

void test_api_fail_count_saturates_at_uint8_max() {
    TEST_ASSERT_EQUAL_UINT8(1, incrementApiFailCount(0));
    TEST_ASSERT_EQUAL_UINT8(255, incrementApiFailCount(254));
    TEST_ASSERT_EQUAL_UINT8(255, incrementApiFailCount(255));
}

void test_wifi_attempt_limit_uses_configured_attempts() {
    TEST_ASSERT_EQUAL_UINT8(3, wifiAttemptLimit(3));
    TEST_ASSERT_EQUAL_UINT8(1, wifiAttemptLimit(0));
}

int main() {
    UNITY_BEGIN();
    RUN_TEST(test_previous_display_pressure_uses_cached_display_units);
    RUN_TEST(test_previous_display_pressure_missing_without_cached_data);
    RUN_TEST(test_api_fail_count_saturates_at_uint8_max);
    RUN_TEST(test_wifi_attempt_limit_uses_configured_attempts);
    return UNITY_END();
}
