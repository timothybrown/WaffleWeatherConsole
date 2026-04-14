#include "renderer.h"
#include "units.h"
#include "time_utils.h"
#include "layout.h"

#include <Fonts/FreeSansBold9pt7b.h>
#include <Fonts/FreeSansBold12pt7b.h>
#include <Fonts/FreeSansBold18pt7b.h>
#include <Fonts/FreeSansBold24pt7b.h>
#include <Fonts/FreeSans9pt7b.h>
#include <Fonts/FreeSans12pt7b.h>
#include <Fonts/FreeMono9pt7b.h>

static void drawCenteredText(const char* text, int16_t x, int16_t y, int16_t w) {
    int16_t x1, y1;
    uint16_t tw, th;
    display.getTextBounds(text, 0, 0, &x1, &y1, &tw, &th);
    display.setCursor(x + (w - tw) / 2, y);
    display.print(text);
}

static void drawRightAligned(const char* text, int16_t x, int16_t y, int16_t w) {
    int16_t x1, y1;
    uint16_t tw, th;
    display.getTextBounds(text, 0, 0, &x1, &y1, &tw, &th);
    display.setCursor(x + w - tw - 4, y);
    display.print(text);
}

void renderHeader(uint8_t hour, uint8_t minute, const char* updatedAgo) {
    display.fillRect(ZONE_HEADER_X, ZONE_HEADER_Y, ZONE_HEADER_W, ZONE_HEADER_H, GxEPD_WHITE);
    display.drawFastHLine(0, ZONE_HEADER_H - 1, SCREEN_W, GxEPD_BLACK);

    display.setFont(&FreeSansBold9pt7b);

    display.setCursor(8, ZONE_HEADER_Y + 22);
    display.print("WaffleWeather");

    char timeBuf[16];
    bool pm = hour >= 12;
    uint8_t h12 = hour % 12;
    if (h12 == 0) h12 = 12;
    snprintf(timeBuf, sizeof(timeBuf), "%d:%02d %s", h12, minute, pm ? "PM" : "AM");
    drawCenteredText(timeBuf, 0, ZONE_HEADER_Y + 22, SCREEN_W);

    display.setFont(&FreeSans9pt7b);
    drawRightAligned(updatedAgo, 0, ZONE_HEADER_Y + 22, SCREEN_W);
}

void renderAllZoneBorders() {
    display.drawFastHLine(0, ZONE_HERO_Y + ZONE_HERO_H - 1, SCREEN_W, GxEPD_BLACK);
    display.drawFastVLine(ZONE_BARO_X, ZONE_WIND_Y, ZONE_WIND_H, GxEPD_BLACK);
    display.drawFastVLine(ZONE_RAIN_X, ZONE_WIND_Y, ZONE_WIND_H, GxEPD_BLACK);
}

void renderHero(const WeatherObservation& obs) {
    // Stub -- implemented in Task 4.2
}

void renderWindCompass(float dir, float speed, float gust) {
    // Stub -- implemented in Task 4.3
}

void renderBarometer(float currentPressure, const PressureHistory& history, float prevPressure) {
    // Stub -- implemented in Task 4.4
}

void renderRain(float rate, float daily, float monthly) {
    // Stub -- implemented in Task 4.5
}

void renderFullDashboard(const WeatherObservation& obs, const PressureHistory& history,
                         float prevPressure, uint8_t hour, uint8_t minute) {
    char updatedAgo[32];
    uint32_t now = getEpochTime();
    formatUpdatedAgo(0, now, updatedAgo, sizeof(updatedAgo));

    display.setFullWindow();
    display.firstPage();
    do {
        display.fillScreen(GxEPD_WHITE);
        renderHeader(hour, minute, updatedAgo);
        renderAllZoneBorders();
        renderHero(obs);
        renderWindCompass(obs.wind_dir, obs.wind_speed, obs.wind_gust);
        renderBarometer(obs.pressure_rel, history, prevPressure);
        renderRain(obs.rain_rate, obs.rain_daily, obs.rain_monthly);
    } while (display.nextPage());
    displayFullRefresh();
}
