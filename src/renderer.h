#ifndef RENDERER_H
#define RENDERER_H

#include "display.h"
#include "weather_data.h"

void renderHeader(uint8_t hour, uint8_t minute, bool hasTime,
                  bool staleData, bool onUSB, uint16_t batteryRaw, uint8_t apiFailCount);
void drawWifiIcon(int16_t cx, int16_t cy, bool connected);
void drawStaleIcon(int16_t cx, int16_t cy);
void renderHero(const WeatherObservation& obs);
void renderWindCompass(float dir, float speed, float gust);
void renderBarometer(float currentPressure, const PressureHistory& history, float prevPressure);
void renderRain(float rate, float daily, float monthly);
void renderAllZoneBorders();
void renderFullDashboard(const WeatherObservation& obs, const PressureHistory& history,
                         float prevPressure, uint8_t hour, uint8_t minute);
void renderStaleOverlay();
void renderErrorHeader(uint8_t hour, uint8_t minute, bool hasTime, const char* errorMsg);
void renderPlaceholderDashboard(uint8_t hour, uint8_t minute, bool hasTime, const char* errorMsg);

void renderPageDots(uint8_t currentPage, uint8_t numPages, int16_t y);
void drawPowerIcon(int16_t x, int16_t y, bool onUSB, uint16_t batteryRaw);

#endif
