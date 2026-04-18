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
    RUN_TEST(test_format_date_basic);
    RUN_TEST(test_format_date_sunday);
    RUN_TEST(test_format_date_saturday_december);
    return UNITY_END();
}
