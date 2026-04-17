#ifndef WEATHER_DATA_H
#define WEATHER_DATA_H

#include <cstdint>

struct WeatherObservation {
    float temp_outdoor;
    float temp_indoor;
    float feels_like;
    float dewpoint;
    float humidity_outdoor;
    float humidity_indoor;
    float pressure_rel;
    float wind_speed;
    float wind_gust;
    float wind_dir;
    float rain_rate;
    float rain_daily;
    float rain_monthly;
    float temp_high;
    float temp_low;
    char zambretti_forecast[64];
    char timestamp[32];
    bool valid;
};

struct HourlyPoint {
    char bucket[32];
    float pressure_rel_avg;
};

#define MAX_HOURLY_POINTS 13

struct PressureHistory {
    HourlyPoint points[MAX_HOURLY_POINTS];
    uint8_t count;
};

enum WeatherIcon : uint8_t {
    ICON_SUN = 0,
    ICON_PARTLY_CLOUDY,
    ICON_CLOUDY,
    ICON_RAIN,
    ICON_HEAVY_RAIN,
    ICON_STORM,
    ICON_COUNT
};

struct DirtyFlags {
    bool header;
    bool heroTemp;
    bool heroForecast;
    bool wind;
    bool barometer;
    bool rain;
};

#endif
