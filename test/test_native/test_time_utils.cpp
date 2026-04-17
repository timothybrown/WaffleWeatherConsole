#include <unity.h>
#include "time_utils.h"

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

void test_format_date_basic() {
    char buf[32];
    // tm_wday: 0=Sun, tm_mon: 0=Jan
    formatDate(4, 3, 17, buf, sizeof(buf));  // Thursday, April 17
    TEST_ASSERT_EQUAL_STRING("Thursday, April 17", buf);
}

void test_format_date_sunday() {
    char buf[32];
    formatDate(0, 0, 1, buf, sizeof(buf));  // Sunday, January 1
    TEST_ASSERT_EQUAL_STRING("Sunday, January 1", buf);
}

void test_format_date_saturday_december() {
    char buf[32];
    formatDate(6, 11, 31, buf, sizeof(buf));  // Saturday, December 31
    TEST_ASSERT_EQUAL_STRING("Saturday, December 31", buf);
}

int main() {
    UNITY_BEGIN();
    RUN_TEST(test_format_time_am);
    RUN_TEST(test_format_time_pm);
    RUN_TEST(test_format_time_noon);
    RUN_TEST(test_format_time_midnight);
    RUN_TEST(test_format_updated_ago_seconds);
    RUN_TEST(test_format_updated_ago_minutes);
    RUN_TEST(test_format_updated_ago_hours);
    RUN_TEST(test_format_updated_ago_zero_epoch);
    RUN_TEST(test_format_date_basic);
    RUN_TEST(test_format_date_sunday);
    RUN_TEST(test_format_date_saturday_december);
    return UNITY_END();
}
