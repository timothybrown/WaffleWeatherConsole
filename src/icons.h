#ifndef ICONS_H
#define ICONS_H

#include "weather_data.h"

WeatherIcon selectIcon(const char* zambretti);

#ifndef NATIVE_TEST
#include "display.h"
void drawWeatherIcon(int16_t x, int16_t y, WeatherIcon icon);
#endif

#endif
