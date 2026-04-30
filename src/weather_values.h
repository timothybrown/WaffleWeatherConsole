#ifndef WEATHER_VALUES_H
#define WEATHER_VALUES_H

#include <stdint.h>
#include "weather_data.h"

inline constexpr float WEATHER_INVALID = -999.0f;
inline constexpr float WEATHER_VALID_THRESHOLD = -998.0f;

bool isValidWeatherValue(float value);
float previousDisplayPressure(bool hasData, const WeatherObservation& cachedObs);
uint8_t incrementApiFailCount(uint8_t current);
uint8_t wifiAttemptLimit(uint8_t configuredAttempts);

#endif
