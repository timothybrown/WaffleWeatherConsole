#include <unity.h>
#include "time_utils.h"

void test_clock_increment_normal() {
    uint8_t h = 10, m = 30;
    clockIncrement(&h, &m);
    TEST_ASSERT_EQUAL(10, h);
    TEST_ASSERT_EQUAL(31, m);
}

void test_clock_increment_hour_rollover() {
    uint8_t h = 10, m = 59;
    clockIncrement(&h, &m);
    TEST_ASSERT_EQUAL(11, h);
    TEST_ASSERT_EQUAL(0, m);
}

void test_clock_increment_day_rollover() {
    uint8_t h = 23, m = 59;
    clockIncrement(&h, &m);
    TEST_ASSERT_EQUAL(0, h);
    TEST_ASSERT_EQUAL(0, m);
}

void test_format_time_am() {
    char buf[16];
    formatTime(9, 5, buf, sizeof(buf));
    TEST_ASSERT_EQUAL_STRING("9:05 AM", buf);
}

void test_format_time_pm() {
    char buf[16];
    formatTime(14, 30, buf, sizeof(buf));
    TEST_ASSERT_EQUAL_STRING("2:30 PM", buf);
}

void test_format_time_noon() {
    char buf[16];
    formatTime(12, 0, buf, sizeof(buf));
    TEST_ASSERT_EQUAL_STRING("12:00 PM", buf);
}

void test_format_time_midnight() {
    char buf[16];
    formatTime(0, 0, buf, sizeof(buf));
    TEST_ASSERT_EQUAL_STRING("12:00 AM", buf);
}

void test_format_updated_ago_seconds() {
    char buf[32];
    formatUpdatedAgo(1000, 1030, buf, sizeof(buf));
    TEST_ASSERT_EQUAL_STRING("Updated <1m ago", buf);
}

void test_format_updated_ago_minutes() {
    char buf[32];
    formatUpdatedAgo(1000, 1300, buf, sizeof(buf));
    TEST_ASSERT_EQUAL_STRING("Updated 5m ago", buf);
}

void test_format_updated_ago_hours() {
    char buf[32];
    formatUpdatedAgo(1000, 8600, buf, sizeof(buf));
    TEST_ASSERT_EQUAL_STRING("Updated 2h ago", buf);
}

void test_format_updated_ago_zero_epoch() {
    char buf[32];
    formatUpdatedAgo(0, 1000, buf, sizeof(buf));
    TEST_ASSERT_EQUAL_STRING("Updated --", buf);
}

int main() {
    UNITY_BEGIN();
    RUN_TEST(test_clock_increment_normal);
    RUN_TEST(test_clock_increment_hour_rollover);
    RUN_TEST(test_clock_increment_day_rollover);
    RUN_TEST(test_format_time_am);
    RUN_TEST(test_format_time_pm);
    RUN_TEST(test_format_time_noon);
    RUN_TEST(test_format_time_midnight);
    RUN_TEST(test_format_updated_ago_seconds);
    RUN_TEST(test_format_updated_ago_minutes);
    RUN_TEST(test_format_updated_ago_hours);
    RUN_TEST(test_format_updated_ago_zero_epoch);
    return UNITY_END();
}
