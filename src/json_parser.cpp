#include "json_parser.h"
#include "weather_values.h"
#include <ArduinoJson.h>
#include <cstring>

static float safeFloat(JsonVariant v, float fallback = 0.0f) {
    return v.is<float>() ? v.as<float>() : fallback;
}

static bool parseObservation(const char* json, WeatherObservation& obs) {
    JsonDocument doc;
    DeserializationError err = deserializeJson(doc, json);
    if (err) {
        return false;
    }

    obs.temp_outdoor = safeFloat(doc["temp_outdoor"], WEATHER_INVALID);
    obs.temp_indoor = safeFloat(doc["temp_indoor"], WEATHER_INVALID);
    obs.feels_like = safeFloat(doc["feels_like"], WEATHER_INVALID);
    obs.dewpoint = safeFloat(doc["dewpoint"], WEATHER_INVALID);
    obs.humidity_outdoor = safeFloat(doc["humidity_outdoor"], WEATHER_INVALID);
    obs.humidity_indoor = safeFloat(doc["humidity_indoor"], WEATHER_INVALID);
    obs.pressure_rel = safeFloat(doc["pressure_rel"], WEATHER_INVALID);
    obs.wind_speed = safeFloat(doc["wind_speed"], WEATHER_INVALID);
    obs.wind_gust = safeFloat(doc["wind_gust"], WEATHER_INVALID);
    obs.wind_dir = safeFloat(doc["wind_dir"], WEATHER_INVALID);
    obs.rain_rate = safeFloat(doc["rain_rate"], WEATHER_INVALID);
    obs.rain_daily = safeFloat(doc["rain_daily"], WEATHER_INVALID);
    obs.rain_monthly = safeFloat(doc["rain_monthly"], WEATHER_INVALID);

    const char* zambretti = doc["zambretti_forecast"];
    if (zambretti) {
        strncpy(obs.zambretti_forecast, zambretti, sizeof(obs.zambretti_forecast) - 1);
        obs.zambretti_forecast[sizeof(obs.zambretti_forecast) - 1] = '\0';
    } else {
        obs.zambretti_forecast[0] = '\0';
    }

    const char* ts = doc["timestamp"];
    if (ts) {
        strncpy(obs.timestamp, ts, sizeof(obs.timestamp) - 1);
        obs.timestamp[sizeof(obs.timestamp) - 1] = '\0';
    } else {
        obs.timestamp[0] = '\0';
    }

    obs.valid = true;
    return true;
}

static bool parseHourly(const char* json, PressureHistory& history) {
    JsonDocument doc;
    DeserializationError err = deserializeJson(doc, json);
    if (err) {
        return false;
    }

    JsonArray arr = doc.as<JsonArray>();
    history.count = 0;
    for (JsonObject obj : arr) {
        if (history.count >= MAX_HOURLY_POINTS) break;
        const char* bucket = obj["bucket"];
        if (bucket) {
            strncpy(history.points[history.count].bucket, bucket,
                    sizeof(history.points[0].bucket) - 1);
            history.points[history.count].bucket[sizeof(history.points[0].bucket) - 1] = '\0';
        }
        history.points[history.count].pressure_rel_avg = safeFloat(obj["pressure_rel_avg"], WEATHER_INVALID);
        history.count++;
    }
    return true;
}

static bool parseDailyHL(const char* json, float& high, float& low) {
    JsonDocument doc;
    DeserializationError err = deserializeJson(doc, json);
    if (err) return false;

    JsonArray arr = doc.as<JsonArray>();
    if (arr.size() == 0) return false;

    JsonObject day = arr[0];
    high = safeFloat(day["temp_outdoor_max"], WEATHER_INVALID);
    low = safeFloat(day["temp_outdoor_min"], WEATHER_INVALID);
    return (isValidWeatherValue(high) || isValidWeatherValue(low));
}

#ifdef NATIVE_TEST
bool parseLatestObservation(const char* json, WeatherObservation& obs) {
    return parseObservation(json, obs);
}
bool parseHourlyAggregates(const char* json, PressureHistory& history) {
    return parseHourly(json, history);
}
bool parseDailyHighLow(const char* json, float& high, float& low) {
    return parseDailyHL(json, high, low);
}
#else
bool parseLatestObservation(const String& json, WeatherObservation& obs) {
    return parseObservation(json.c_str(), obs);
}
bool parseHourlyAggregates(const String& json, PressureHistory& history) {
    return parseHourly(json.c_str(), history);
}
bool parseDailyHighLow(const String& json, float& high, float& low) {
    return parseDailyHL(json.c_str(), high, low);
}
#endif
