#ifndef RENDERER_CLOCK_H
#define RENDERER_CLOCK_H

#include "display.h"
#include "weather_data.h"

void renderClockPage(uint8_t hour, uint8_t minute, uint8_t second,
                     uint8_t wday, uint8_t month, uint8_t mday,
                     bool onUSBPower, bool hasTime,
                     const WeatherObservation& obs,
                     int8_t trendIndoor, int8_t trendOutdoor,
                     uint8_t currentPage, uint8_t numPages,
                     bool staleData, uint8_t apiFailCount,
                     uint16_t batteryRaw);

#endif
