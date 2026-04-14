#ifndef JSON_PARSER_H
#define JSON_PARSER_H

#include "weather_data.h"

#ifdef NATIVE_TEST
bool parseLatestObservation(const char* json, WeatherObservation& obs);
bool parseHourlyAggregates(const char* json, PressureHistory& history);
#else
#include <Arduino.h>
bool parseLatestObservation(const String& json, WeatherObservation& obs);
bool parseHourlyAggregates(const String& json, PressureHistory& history);
#endif

#endif
