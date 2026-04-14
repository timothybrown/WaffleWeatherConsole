#include "renderer.h"
#include "units.h"
#include "time_utils.h"
#include "layout.h"
#include "icons.h"

#include <cmath>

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
    display.fillRect(ZONE_HERO_X, ZONE_HERO_Y, ZONE_HERO_W, ZONE_HERO_H, GxEPD_WHITE);

    // -- Outdoor temperature (big hero number) --
    char tempBuf[16];
    if (obs.temp_outdoor > -998) {
        snprintf(tempBuf, sizeof(tempBuf), "%.1f%s", obs.temp_outdoor, tempUnit());
    } else {
        snprintf(tempBuf, sizeof(tempBuf), "--%s", tempUnit());
    }

    display.setFont(&FreeSansBold24pt7b);
    display.setCursor(ZONE_HERO_X + 20, ZONE_HERO_Y + 60);
    display.print(tempBuf);

    // Inverted badge for extremes
    bool extreme = false;
#if DEFAULT_IMPERIAL
    extreme = (obs.temp_outdoor > 95.0f || obs.temp_outdoor < 32.0f) && obs.temp_outdoor > -998;
#else
    extreme = (obs.temp_outdoor > 35.0f || obs.temp_outdoor < 0.0f) && obs.temp_outdoor > -998;
#endif
    if (extreme) {
        int16_t x1, y1;
        uint16_t tw, th;
        display.getTextBounds(tempBuf, ZONE_HERO_X + 20, ZONE_HERO_Y + 60, &x1, &y1, &tw, &th);
        display.fillRect(x1 - 4, y1 - 4, tw + 8, th + 8, GxEPD_BLACK);
        display.setTextColor(GxEPD_WHITE);
        display.setCursor(ZONE_HERO_X + 20, ZONE_HERO_Y + 60);
        display.print(tempBuf);
        display.setTextColor(GxEPD_BLACK);
    }

    // -- Indoor temperature (small, below outdoor) --
    display.setFont(&FreeSans9pt7b);
    char indoorBuf[24];
    if (obs.temp_indoor > -998) {
        snprintf(indoorBuf, sizeof(indoorBuf), "In: %.1f%s", obs.temp_indoor, tempUnit());
    } else {
        snprintf(indoorBuf, sizeof(indoorBuf), "In: --%s", tempUnit());
    }
    display.setCursor(ZONE_HERO_X + 24, ZONE_HERO_Y + 85);
    display.print(indoorBuf);

    // -- Secondary values (feels, dew, hum) --
    char secBuf[64];
    char feelStr[12], dewStr[12], humStr[12];
    if (obs.feels_like > -998) snprintf(feelStr, sizeof(feelStr), "%.1f", obs.feels_like);
    else snprintf(feelStr, sizeof(feelStr), "--");
    if (obs.dewpoint > -998) snprintf(dewStr, sizeof(dewStr), "%.1f", obs.dewpoint);
    else snprintf(dewStr, sizeof(dewStr), "--");
    if (obs.humidity_outdoor > -998) snprintf(humStr, sizeof(humStr), "%.0f%%", obs.humidity_outdoor);
    else snprintf(humStr, sizeof(humStr), "--%");

    snprintf(secBuf, sizeof(secBuf), "Feels %s%s   Dew %s%s   Hum %s",
             feelStr, tempUnit(), dewStr, tempUnit(), humStr);
    display.setCursor(ZONE_HERO_X + 24, ZONE_HERO_Y + 115);
    display.print(secBuf);

    // -- Zambretti forecast icon + text (right side) --
    WeatherIcon icon = selectIcon(obs.zambretti_forecast);
    drawWeatherIcon(ZONE_HERO_X + 560, ZONE_HERO_Y + 20, icon);

    display.setFont(&FreeSansBold12pt7b);
    display.setCursor(ZONE_HERO_X + 560 + 70, ZONE_HERO_Y + 55);
    display.print(obs.zambretti_forecast);
}

void renderWindCompass(float dir, float speed, float gust) {
    int16_t zx = ZONE_WIND_X;
    int16_t zy = ZONE_WIND_Y;
    display.fillRect(zx, zy, ZONE_WIND_W, ZONE_WIND_H, GxEPD_WHITE);

    int16_t cx = zx + ZONE_WIND_W / 2;
    int16_t cy = zy + 130;
    int16_t radius = 95;

    // Outer ring (2px)
    display.drawCircle(cx, cy, radius, GxEPD_BLACK);
    display.drawCircle(cx, cy, radius - 1, GxEPD_BLACK);

    // 16 tick marks
    for (int i = 0; i < 16; i++) {
        float angle = i * 22.5f * 3.14159f / 180.0f;
        int16_t innerR = (i % 4 == 0) ? radius - 10 : radius - 6;
        int16_t x1 = cx + (int16_t)(sinf(angle) * innerR);
        int16_t y1 = cy - (int16_t)(cosf(angle) * innerR);
        int16_t x2 = cx + (int16_t)(sinf(angle) * (radius - 2));
        int16_t y2 = cy - (int16_t)(cosf(angle) * (radius - 2));
        display.drawLine(x1, y1, x2, y2, GxEPD_BLACK);
    }

    // Cardinal labels
    static const char* cardinals[] = {"N", "NE", "E", "SE", "S", "SW", "W", "NW"};
    static const float cardAngles[] = {0, 45, 90, 135, 180, 225, 270, 315};
    int16_t labelR = radius - 18;

    for (int i = 0; i < 8; i++) {
        bool isCardinal = (i % 2 == 0);
        display.setFont(isCardinal ? &FreeSansBold9pt7b : &FreeSans9pt7b);

        float angle = cardAngles[i] * 3.14159f / 180.0f;
        int16_t lx = cx + (int16_t)(sinf(angle) * labelR);
        int16_t ly = cy - (int16_t)(cosf(angle) * labelR);

        int16_t x1, y1;
        uint16_t tw, th;
        display.getTextBounds(cardinals[i], 0, 0, &x1, &y1, &tw, &th);
        display.setCursor(lx - tw / 2, ly + th / 2);
        display.print(cardinals[i]);
    }

    // Direction dot
    if (dir > -998) {
        float dirRad = dir * 3.14159f / 180.0f;
        int16_t dotR = radius - 5;
        int16_t dx = cx + (int16_t)(sinf(dirRad) * dotR);
        int16_t dy = cy - (int16_t)(cosf(dirRad) * dotR);
        display.fillCircle(dx, dy, 6, GxEPD_BLACK);
    }

    // Speed in center
    display.setFont(&FreeSansBold18pt7b);
    char speedBuf[12];
    if (speed > -998) snprintf(speedBuf, sizeof(speedBuf), "%.1f", speed);
    else snprintf(speedBuf, sizeof(speedBuf), "--");
    int16_t x1, y1;
    uint16_t tw, th;
    display.getTextBounds(speedBuf, 0, 0, &x1, &y1, &tw, &th);
    display.setCursor(cx - tw / 2, cy + 6);
    display.print(speedBuf);

    display.setFont(&FreeSans9pt7b);
    display.getTextBounds(speedUnit(), 0, 0, &x1, &y1, &tw, &th);
    display.setCursor(cx - tw / 2, cy + 22);
    display.print(speedUnit());

    // Gust below compass
    char gustBuf[24];
    if (gust > -998) snprintf(gustBuf, sizeof(gustBuf), "Gust %.1f %s", gust, speedUnit());
    else snprintf(gustBuf, sizeof(gustBuf), "Gust -- %s", speedUnit());
    display.setFont(&FreeSans9pt7b);
    display.getTextBounds(gustBuf, 0, 0, &x1, &y1, &tw, &th);
    display.setCursor(cx - tw / 2, zy + ZONE_WIND_H - 16);
    display.print(gustBuf);
}

void renderBarometer(float currentPressure, const PressureHistory& history, float prevPressure) {
    // Stub -- implemented in Task 4.4
}

void renderRain(float rate, float daily, float monthly) {
    int16_t zx = ZONE_RAIN_X;
    int16_t zy = ZONE_RAIN_Y;
    display.fillRect(zx, zy, ZONE_RAIN_W, ZONE_RAIN_H, GxEPD_WHITE);

    // Active rain: thicker border
    bool raining = rate > 0.001f && rate > -998;
    if (raining) {
        display.drawRect(zx + 1, zy + 1, ZONE_RAIN_W - 2, ZONE_RAIN_H - 2, GxEPD_BLACK);
        display.drawRect(zx + 2, zy + 2, ZONE_RAIN_W - 4, ZONE_RAIN_H - 4, GxEPD_BLACK);
    }

    // Zone label
    display.setFont(&FreeMono9pt7b);
    display.setCursor(zx + 12, zy + 20);
    display.print("RAIN");

    // Rain rate
    display.setFont(&FreeSansBold12pt7b);
    char rateBuf[16];
    if (rate > -998) snprintf(rateBuf, sizeof(rateBuf), "%.2f", rate);
    else snprintf(rateBuf, sizeof(rateBuf), "--");
    display.setCursor(zx + 16, zy + 60);
    display.print(rateBuf);
    display.setFont(&FreeSans9pt7b);
    display.print(" ");
    display.print(rainRateUnit());

    // Today
    display.setFont(&FreeSans9pt7b);
    char dayBuf[24];
    if (daily > -998) snprintf(dayBuf, sizeof(dayBuf), "Today  %.2f %s", daily, rainUnit());
    else snprintf(dayBuf, sizeof(dayBuf), "Today  -- %s", rainUnit());
    display.setCursor(zx + 16, zy + 110);
    display.print(dayBuf);

    // Month
    char monBuf[24];
    if (monthly > -998) snprintf(monBuf, sizeof(monBuf), "Month  %.1f %s", monthly, rainUnit());
    else snprintf(monBuf, sizeof(monBuf), "Month  -- %s", rainUnit());
    display.setCursor(zx + 16, zy + 140);
    display.print(monBuf);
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
