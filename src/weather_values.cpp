#include "weather_values.h"

bool isValidWeatherValue(float value) {
    return value > WEATHER_VALID_THRESHOLD;
}

float previousDisplayPressure(bool hasData, const WeatherObservation& cachedObs) {
    if (!hasData || !isValidWeatherValue(cachedObs.pressure_rel)) {
        return WEATHER_INVALID;
    }
    return cachedObs.pressure_rel;
}

uint8_t incrementApiFailCount(uint8_t current) {
    if (current == UINT8_MAX) {
        return current;
    }
    return current + 1;
}

uint8_t wifiAttemptLimit(uint8_t configuredAttempts) {
    return configuredAttempts == 0 ? 1 : configuredAttempts;
}
