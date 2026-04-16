#ifndef JSON_PARSER_H
#define JSON_PARSER_H

#include "weather_data.h"

#ifdef NATIVE_TEST
bool parseLatestObservation(const char* json, WeatherObservation& obs);
bool parseHourlyAggregates(const char* json, PressureHistory& history);
bool parseDailyHighLow(const char* json, float& high, float& low);
#else
#include <Arduino.h>
bool parseLatestObservation(const String& json, WeatherObservation& obs);
bool parseHourlyAggregates(const String& json, PressureHistory& history);
bool parseDailyHighLow(const String& json, float& high, float& low);
#endif

#endif
