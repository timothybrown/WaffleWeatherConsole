#include <unity.h>
#include "api_time.h"

#include <cstdlib>
#include <ctime>

static time_t localEpoch(int year, int month, int day, int hour, int minute, int second) {
    setenv("TZ", "EST5EDT,M3.2.0,M11.1.0", 1);
    tzset();

    struct tm local = {};
    local.tm_year = year - 1900;
    local.tm_mon = month - 1;
    local.tm_mday = day;
    local.tm_hour = hour;
    local.tm_min = minute;
    local.tm_sec = second;
    local.tm_isdst = -1;
    return mktime(&local);
}

void test_daily_range_formats_station_day_as_utc_bounds_during_dst() {
    char start[32], end[32];
    time_t now = localEpoch(2026, 4, 30, 12, 0, 0);

    formatDailyUtcRangeForStationDay(now, start, sizeof(start), end, sizeof(end));

    TEST_ASSERT_EQUAL_STRING("2026-04-30T04:00:00Z", start);
    TEST_ASSERT_EQUAL_STRING("2026-05-01T03:59:59Z", end);
}

void test_daily_range_formats_station_day_as_utc_bounds_during_standard_time() {
    char start[32], end[32];
    time_t now = localEpoch(2026, 1, 15, 12, 0, 0);

    formatDailyUtcRangeForStationDay(now, start, sizeof(start), end, sizeof(end));

    TEST_ASSERT_EQUAL_STRING("2026-01-15T05:00:00Z", start);
    TEST_ASSERT_EQUAL_STRING("2026-01-16T04:59:59Z", end);
}

void test_daily_range_handles_spring_forward_day() {
    char start[32], end[32];
    time_t now = localEpoch(2026, 3, 8, 12, 0, 0);

    formatDailyUtcRangeForStationDay(now, start, sizeof(start), end, sizeof(end));

    TEST_ASSERT_EQUAL_STRING("2026-03-08T05:00:00Z", start);
    TEST_ASSERT_EQUAL_STRING("2026-03-09T03:59:59Z", end);
}

void test_daily_range_handles_fall_back_day() {
    char start[32], end[32];
    time_t now = localEpoch(2026, 11, 1, 12, 0, 0);

    formatDailyUtcRangeForStationDay(now, start, sizeof(start), end, sizeof(end));

    TEST_ASSERT_EQUAL_STRING("2026-11-01T04:00:00Z", start);
    TEST_ASSERT_EQUAL_STRING("2026-11-02T04:59:59Z", end);
}

int main() {
    UNITY_BEGIN();
    RUN_TEST(test_daily_range_formats_station_day_as_utc_bounds_during_dst);
    RUN_TEST(test_daily_range_formats_station_day_as_utc_bounds_during_standard_time);
    RUN_TEST(test_daily_range_handles_spring_forward_day);
    RUN_TEST(test_daily_range_handles_fall_back_day);
    return UNITY_END();
}
