#include <unity.h>
#include "json_parser.h"

static const char* LATEST_JSON = R"({
    "timestamp": "2026-04-08T16:30:00+00:00",
    "temp_outdoor": 22.5,
    "temp_indoor": 21.3,
    "dewpoint": 15.2,
    "feels_like": 22.1,
    "humidity_outdoor": 65.0,
    "humidity_indoor": 54.0,
    "pressure_rel": 1015.5,
    "wind_speed": 8.5,
    "wind_gust": 12.3,
    "wind_dir": 225.0,
    "rain_rate": 0.0,
    "rain_daily": 2.5,
    "rain_monthly": 25.0,
    "zambretti_forecast": "Settled fine"
})";

static const char* HOURLY_JSON = R"([
    {"bucket": "2026-04-08T11:00:00+00:00", "pressure_rel_avg": 1014.2},
    {"bucket": "2026-04-08T12:00:00+00:00", "pressure_rel_avg": 1014.8},
    {"bucket": "2026-04-08T13:00:00+00:00", "pressure_rel_avg": 1015.1},
    {"bucket": "2026-04-08T14:00:00+00:00", "pressure_rel_avg": 1015.3},
    {"bucket": "2026-04-08T15:00:00+00:00", "pressure_rel_avg": 1015.4},
    {"bucket": "2026-04-08T16:00:00+00:00", "pressure_rel_avg": 1015.5}
])";

void test_parse_latest_basic_fields() {
    WeatherObservation obs = {};
    TEST_ASSERT_TRUE(parseLatestObservation(LATEST_JSON, obs));
    TEST_ASSERT_TRUE(obs.valid);
    TEST_ASSERT_FLOAT_WITHIN(0.01, 22.5, obs.temp_outdoor);
    TEST_ASSERT_FLOAT_WITHIN(0.01, 21.3, obs.temp_indoor);
    TEST_ASSERT_FLOAT_WITHIN(0.01, 225.0, obs.wind_dir);
    TEST_ASSERT_EQUAL_STRING("Settled fine", obs.zambretti_forecast);
}

void test_parse_latest_null_fields() {
    const char* json = R"({"temp_outdoor": null, "wind_speed": 5.0, "zambretti_forecast": null})";
    WeatherObservation obs = {};
    TEST_ASSERT_TRUE(parseLatestObservation(json, obs));
    TEST_ASSERT_FLOAT_WITHIN(0.01, -999.0, obs.temp_outdoor);
    TEST_ASSERT_FLOAT_WITHIN(0.01, 5.0, obs.wind_speed);
    TEST_ASSERT_EQUAL_STRING("", obs.zambretti_forecast);
}

void test_parse_latest_invalid_json() {
    WeatherObservation obs = {};
    TEST_ASSERT_FALSE(parseLatestObservation("{bad json", obs));
}

void test_parse_hourly() {
    PressureHistory hist = {};
    TEST_ASSERT_TRUE(parseHourlyAggregates(HOURLY_JSON, hist));
    TEST_ASSERT_EQUAL(6, hist.count);
    TEST_ASSERT_FLOAT_WITHIN(0.01, 1014.2, hist.points[0].pressure_rel_avg);
    TEST_ASSERT_FLOAT_WITHIN(0.01, 1015.5, hist.points[5].pressure_rel_avg);
}

void test_parse_hourly_empty() {
    PressureHistory hist = {};
    TEST_ASSERT_TRUE(parseHourlyAggregates("[]", hist));
    TEST_ASSERT_EQUAL(0, hist.count);
}

void test_parse_hourly_null_pressure_uses_invalid_sentinel() {
    const char* json = R"([{"bucket":"2026-04-08T11:00:00+00:00","pressure_rel_avg":null}])";
    PressureHistory hist = {};
    TEST_ASSERT_TRUE(parseHourlyAggregates(json, hist));
    TEST_ASSERT_EQUAL(1, hist.count);
    TEST_ASSERT_FLOAT_WITHIN(0.01, -999.0, hist.points[0].pressure_rel_avg);
}

void test_parse_daily_high_low() {
    const char* json = R"([{"bucket":"2026-04-15T00:00:00+00:00","station_id":"test","temp_outdoor_max":28.5,"temp_outdoor_min":14.2}])";
    float high = -999, low = -999;
    TEST_ASSERT_TRUE(parseDailyHighLow(json, high, low));
    TEST_ASSERT_FLOAT_WITHIN(0.01, 28.5, high);
    TEST_ASSERT_FLOAT_WITHIN(0.01, 14.2, low);
}

void test_parse_daily_high_low_empty() {
    float high = -999, low = -999;
    TEST_ASSERT_FALSE(parseDailyHighLow("[]", high, low));
}

void test_parse_daily_high_low_null() {
    const char* json = R"([{"bucket":"2026-04-15T00:00:00+00:00","station_id":"test","temp_outdoor_max":null,"temp_outdoor_min":null}])";
    float high = -999, low = -999;
    TEST_ASSERT_FALSE(parseDailyHighLow(json, high, low));
}

void test_parse_latest_humidity_indoor() {
    WeatherObservation obs = {};
    TEST_ASSERT_TRUE(parseLatestObservation(LATEST_JSON, obs));
    TEST_ASSERT_FLOAT_WITHIN(0.01, 54.0, obs.humidity_indoor);
}

void test_parse_latest_humidity_indoor_null() {
    const char* json = R"({"temp_outdoor": 20.0, "humidity_indoor": null})";
    WeatherObservation obs = {};
    TEST_ASSERT_TRUE(parseLatestObservation(json, obs));
    TEST_ASSERT_FLOAT_WITHIN(0.01, -999.0, obs.humidity_indoor);
}

int main() {
    UNITY_BEGIN();
    RUN_TEST(test_parse_latest_basic_fields);
    RUN_TEST(test_parse_latest_null_fields);
    RUN_TEST(test_parse_latest_invalid_json);
    RUN_TEST(test_parse_hourly);
    RUN_TEST(test_parse_hourly_empty);
    RUN_TEST(test_parse_hourly_null_pressure_uses_invalid_sentinel);
    RUN_TEST(test_parse_daily_high_low);
    RUN_TEST(test_parse_daily_high_low_empty);
    RUN_TEST(test_parse_daily_high_low_null);
    RUN_TEST(test_parse_latest_humidity_indoor);
    RUN_TEST(test_parse_latest_humidity_indoor_null);
    return UNITY_END();
}
