#include "renderer.h"
#include "units.h"
#include "time_utils.h"
#include "layout.h"
#include "icons.h"
#include "render_helpers.h"
#include "weather_values.h"

#include <cmath>

#include <Fonts/FreeSansBold9pt7b.h>
#include <Fonts/FreeSansBold12pt7b.h>
#include <Fonts/FreeSansBold18pt7b.h>
#include <Fonts/FreeSansBold24pt7b.h>
#include <Fonts/FreeSans9pt7b.h>
#include <Fonts/FreeSans12pt7b.h>
#include <Fonts/FreeMono9pt7b.h>

static void drawDashedRect(int16_t x, int16_t y, int16_t w, int16_t h) {
    for (int16_t i = x; i < x + w; i += 6) {
        display.drawFastHLine(i, y, 3, GxEPD_BLACK);
        display.drawFastHLine(i, y + h - 1, 3, GxEPD_BLACK);
    }
    for (int16_t i = y; i < y + h; i += 6) {
        display.drawFastVLine(x, i, 3, GxEPD_BLACK);
        display.drawFastVLine(x + w - 1, i, 3, GxEPD_BLACK);
    }
}

static void drawRightAligned(const char* text, int16_t x, int16_t y, int16_t w) {
    int16_t x1, y1;
    uint16_t tw, th;
    display.getTextBounds(text, 0, 0, &x1, &y1, &tw, &th);
    display.setCursor(x + w - tw - 4, y);
    display.print(text);
}

void drawWarningIcon(int16_t cx, int16_t cy) {
    // Equilateral-ish triangle outline with exclamation inside
    const int16_t r = 8;
    int16_t x0 = cx,       y0 = cy - r;
    int16_t x1 = cx - r,   y1 = cy + r - 1;
    int16_t x2 = cx + r,   y2 = cy + r - 1;
    for (int d = 0; d < 2; d++) {
        display.drawLine(x0 - d, y0, x1 - d, y1, GxEPD_BLACK);
        display.drawLine(x0 + d, y0, x2 + d, y2, GxEPD_BLACK);
        display.drawLine(x1, y1 + d, x2, y2 + d, GxEPD_BLACK);
    }
    display.fillRect(cx - 1, cy - 3, 2, 5, GxEPD_BLACK);
    display.fillRect(cx - 1, cy + 4, 2, 2, GxEPD_BLACK);
}

void drawStaleIcon(int16_t cx, int16_t cy) {
    // Exclamation in circle
    display.drawCircle(cx, cy, 7, GxEPD_BLACK);
    display.drawCircle(cx, cy, 6, GxEPD_BLACK);
    display.fillRect(cx - 1, cy - 4, 2, 5, GxEPD_BLACK);
    display.fillRect(cx - 1, cy + 3, 2, 2, GxEPD_BLACK);
}

void drawStatusIcons(int16_t rightX, int16_t topY,
                     bool onUSB, uint16_t batteryRaw,
                     uint8_t apiFailCount, bool staleData) {
    int16_t ix = rightX;

    ix -= 23;
    drawPowerIcon(ix, topY - 4, onUSB, batteryRaw);

    if (apiFailCount >= 1) {
        ix -= 20;
        drawWarningIcon(ix, topY + 2);
    }

    if (staleData) {
        ix -= 20;
        drawStaleIcon(ix, topY + 2);
    }
}

void renderHeader(uint8_t hour, uint8_t minute, bool hasTime,
                  bool staleData, bool onUSB, uint16_t batteryRaw, uint8_t apiFailCount) {
    display.fillRect(ZONE_HEADER_X, ZONE_HEADER_Y, ZONE_HEADER_W, ZONE_HEADER_H, GxEPD_WHITE);
    display.drawFastHLine(0, ZONE_HEADER_H - 1, SCREEN_W, GxEPD_BLACK);

    display.setFont(&FreeSansBold9pt7b);

    display.setCursor(8, ZONE_HEADER_Y + 22);
    display.print("WaffleWeather");

    char timeBuf[16];
    if (hasTime) {
        formatTime(hour, minute, timeBuf, sizeof(timeBuf));
    } else {
        snprintf(timeBuf, sizeof(timeBuf), "--:--");
    }
    drawCenteredText(timeBuf, 0, ZONE_HEADER_Y + 22, SCREEN_W);

    drawStatusIcons(SCREEN_W - 4, ZONE_HEADER_Y + 10,
                    onUSB, batteryRaw, apiFailCount, staleData);
}

void renderAllZoneBorders() {
    display.drawFastHLine(0, ZONE_HERO_Y + ZONE_HERO_H - 1, SCREEN_W, GxEPD_BLACK);
    display.drawFastVLine(ZONE_BARO_X, ZONE_WIND_Y, ZONE_WIND_H, GxEPD_BLACK);
    display.drawFastVLine(ZONE_RAIN_X, ZONE_WIND_Y, ZONE_WIND_H, GxEPD_BLACK);
}

void renderHero(const WeatherObservation& obs) {
    display.fillRect(ZONE_HERO_X, ZONE_HERO_Y, ZONE_HERO_W, ZONE_HERO_H, GxEPD_WHITE);

    // -- Outdoor temperature (big hero number) --
    char numBuf[12];
    if (isValidWeatherValue(obs.temp_outdoor))
        snprintf(numBuf, sizeof(numBuf), "%.1f", obs.temp_outdoor);
    else
        snprintf(numBuf, sizeof(numBuf), "--");

    display.setFont(&FreeSansBold24pt7b);
    display.setCursor(ZONE_HERO_X + 20, ZONE_HERO_Y + 60);
    display.print(numBuf);
    int16_t cx = display.getCursorX();
    drawDegree(cx + 5, ZONE_HERO_Y + 28, 5);
    display.setCursor(cx + 14, ZONE_HERO_Y + 60);
    display.print(tempUnit());

    // Measure full rendered width for positioning high/low
    char tempBuf[16];
    snprintf(tempBuf, sizeof(tempBuf), "%s %s", numBuf, tempUnit());
    int16_t hlX1, hlY1;
    uint16_t hlTW, hlTH;
    display.getTextBounds(tempBuf, ZONE_HERO_X + 20, ZONE_HERO_Y + 60, &hlX1, &hlY1, &hlTW, &hlTH);
    int16_t hlX = hlX1 + hlTW + 20;

    display.setFont(&FreeSansBold9pt7b);
    char hiNum[12], loNum[12];
    if (isValidWeatherValue(obs.temp_high))
        snprintf(hiNum, sizeof(hiNum), "%.0f", obs.temp_high);
    else
        snprintf(hiNum, sizeof(hiNum), "--");
    if (isValidWeatherValue(obs.temp_low))
        snprintf(loNum, sizeof(loNum), "%.0f", obs.temp_low);
    else
        snprintf(loNum, sizeof(loNum), "--");

    // Up arrow + high
    int16_t hiY = ZONE_HERO_Y + 46;
    display.fillTriangle(hlX, hiY - 7, hlX - 4, hiY, hlX + 4, hiY, GxEPD_BLACK);
    display.setCursor(hlX + 8, hiY);
    display.print(hiNum);
    int16_t hiCx = display.getCursorX();
    drawDegree(hiCx + 3, hiY - 11, 2);
    display.setCursor(hiCx + 8, hiY);
    display.print(tempUnit());

    // Down arrow + low
    int16_t loY = ZONE_HERO_Y + 66;
    display.fillTriangle(hlX, loY, hlX - 4, loY - 7, hlX + 4, loY - 7, GxEPD_BLACK);
    display.setCursor(hlX + 8, loY);
    display.print(loNum);
    int16_t loCx = display.getCursorX();
    drawDegree(loCx + 3, loY - 11, 2);
    display.setCursor(loCx + 8, loY);
    display.print(tempUnit());

    // Inverted badge for extremes
    bool extreme = false;
#if DEFAULT_IMPERIAL
    extreme = (obs.temp_outdoor > 95.0f || obs.temp_outdoor < 32.0f) &&
              isValidWeatherValue(obs.temp_outdoor);
#else
    extreme = (obs.temp_outdoor > 35.0f || obs.temp_outdoor < 0.0f) &&
              isValidWeatherValue(obs.temp_outdoor);
#endif
    if (extreme) {
        int16_t x1, y1;
        uint16_t tw, th;
        display.getTextBounds(tempBuf, ZONE_HERO_X + 20, ZONE_HERO_Y + 60, &x1, &y1, &tw, &th);
        display.fillRect(x1 - 4, y1 - 4, tw + 22, th + 8, GxEPD_BLACK);
        display.setTextColor(GxEPD_WHITE);
        display.setFont(&FreeSansBold24pt7b);
        display.setCursor(ZONE_HERO_X + 20, ZONE_HERO_Y + 60);
        display.print(numBuf);
        int16_t ecx = display.getCursorX();
        display.drawCircle(ecx + 5, ZONE_HERO_Y + 28, 5, GxEPD_WHITE);
        display.drawCircle(ecx + 5, ZONE_HERO_Y + 28, 4, GxEPD_WHITE);
        display.setCursor(ecx + 14, ZONE_HERO_Y + 60);
        display.print(tempUnit());
        display.setTextColor(GxEPD_BLACK);
    }

    // -- Indoor temperature (small, below outdoor) --
    display.setFont(&FreeSans9pt7b);
    char inNum[12];
    if (isValidWeatherValue(obs.temp_indoor))
        snprintf(inNum, sizeof(inNum), "%.1f", obs.temp_indoor);
    else
        snprintf(inNum, sizeof(inNum), "--");
    display.setCursor(ZONE_HERO_X + 24, ZONE_HERO_Y + 85);
    display.print("In: ");
    display.print(inNum);
    int16_t inCx = display.getCursorX();
    drawDegree(inCx + 3, ZONE_HERO_Y + 74, 2);
    display.setCursor(inCx + 8, ZONE_HERO_Y + 85);
    display.print(tempUnit());

    // -- Secondary values (feels, dew, hum) --
    char feelStr[12], dewStr[12], humStr[12];
    if (isValidWeatherValue(obs.feels_like)) snprintf(feelStr, sizeof(feelStr), "%.1f", obs.feels_like);
    else snprintf(feelStr, sizeof(feelStr), "--");
    if (isValidWeatherValue(obs.dewpoint)) snprintf(dewStr, sizeof(dewStr), "%.1f", obs.dewpoint);
    else snprintf(dewStr, sizeof(dewStr), "--");
    if (isValidWeatherValue(obs.humidity_outdoor)) snprintf(humStr, sizeof(humStr), "%.0f%%", obs.humidity_outdoor);
    else snprintf(humStr, sizeof(humStr), "--%");

    display.setCursor(ZONE_HERO_X + 24, ZONE_HERO_Y + 115);
    display.print("Feels ");
    display.print(feelStr);
    int16_t fCx = display.getCursorX();
    drawDegree(fCx + 2, ZONE_HERO_Y + 104, 2);
    display.setCursor(fCx + 7, ZONE_HERO_Y + 115);
    display.print(tempUnit());
    display.print("   Dew ");
    display.print(dewStr);
    int16_t dCx = display.getCursorX();
    drawDegree(dCx + 2, ZONE_HERO_Y + 104, 2);
    display.setCursor(dCx + 7, ZONE_HERO_Y + 115);
    display.print(tempUnit());
    display.print("   Hum ");
    display.print(humStr);

    // -- Zambretti forecast icon + text (right side) --
    WeatherIcon icon = selectIcon(obs.zambretti_forecast);
    int16_t forecastX = 460;
    int16_t forecastW = SCREEN_W - forecastX;
    drawWeatherIcon(forecastX + (forecastW - 64) / 2, ZONE_HERO_Y + 10, icon);

    // Text below icon, centered in forecast column
    display.setFont(&FreeSansBold9pt7b);
    int16_t x1, y1;
    uint16_t tw, th;
    display.getTextBounds(obs.zambretti_forecast, 0, 0, &x1, &y1, &tw, &th);
    display.setCursor(forecastX + (forecastW - tw) / 2, ZONE_HERO_Y + 90);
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
    if (isValidWeatherValue(dir)) {
        float dirRad = dir * 3.14159f / 180.0f;
        int16_t dotR = radius - 5;
        int16_t dx = cx + (int16_t)(sinf(dirRad) * dotR);
        int16_t dy = cy - (int16_t)(cosf(dirRad) * dotR);
        display.fillCircle(dx, dy, 6, GxEPD_BLACK);
    }

    // Speed in center
    display.setFont(&FreeSansBold18pt7b);
    char speedBuf[12];
    if (isValidWeatherValue(speed)) snprintf(speedBuf, sizeof(speedBuf), "%.1f", speed);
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
    if (isValidWeatherValue(gust)) snprintf(gustBuf, sizeof(gustBuf), "Gust %.1f %s", gust, speedUnit());
    else snprintf(gustBuf, sizeof(gustBuf), "Gust -- %s", speedUnit());
    display.setFont(&FreeSans9pt7b);
    display.getTextBounds(gustBuf, 0, 0, &x1, &y1, &tw, &th);
    display.setCursor(cx - tw / 2, zy + ZONE_WIND_H - 16);
    display.print(gustBuf);
}

void renderBarometer(float currentPressure, const PressureHistory& history, float prevPressure) {
    int16_t zx = ZONE_BARO_X;
    int16_t zy = ZONE_BARO_Y;
    display.fillRect(zx, zy, ZONE_BARO_W, ZONE_BARO_H, GxEPD_WHITE);

    // Zone label
    display.setFont(&FreeMono9pt7b);
    display.setCursor(zx + 8, zy + 16);
    display.print("BAROMETER");

    // Chart area
    int16_t chartX = zx + 40;
    int16_t chartY = zy + 28;
    int16_t chartW = ZONE_BARO_W - 56;
    int16_t chartH = 140;

    uint8_t validCount = 0;
    for (uint8_t i = 0; i < history.count; i++) {
        if (isValidWeatherValue(history.points[i].pressure_rel_avg)) validCount++;
    }

    if (validCount < 2) {
        display.setFont(&FreeSans9pt7b);
        display.setCursor(chartX + 20, chartY + chartH / 2);
        display.print("Waiting for data...");
    } else {
        float minP = 0, maxP = 0;
        bool seeded = false;
        for (uint8_t i = 0; i < history.count; i++) {
            float p = history.points[i].pressure_rel_avg;
            if (!isValidWeatherValue(p)) continue;
            if (!seeded) { minP = maxP = p; seeded = true; continue; }
            if (p < minP) minP = p;
            if (p > maxP) maxP = p;
        }
        if (isValidWeatherValue(currentPressure)) {
            if (currentPressure < minP) minP = currentPressure;
            if (currentPressure > maxP) maxP = currentPressure;
        }
        // Padding: ~1 hPa equivalent (0.03 inHg in imperial, 1.0 hPa in metric)
#if DEFAULT_IMPERIAL
        float padding = 0.03f;
        float minRange = 0.06f;
#else
        float padding = 1.0f;
        float minRange = 2.0f;
#endif
        minP -= padding;
        maxP += padding;
        float range = maxP - minP;
        if (range < minRange) range = minRange;

        // Dotted gridline at midpoint
        int16_t midY = chartY + chartH / 2;
        for (int16_t gx = chartX; gx < chartX + chartW; gx += 4) {
            display.drawPixel(gx, midY, GxEPD_BLACK);
        }

        // Y-axis labels
        display.setFont(nullptr);
        char minBuf[10], maxBuf[10];
        snprintf(maxBuf, sizeof(maxBuf), "%.1f", maxP);
        snprintf(minBuf, sizeof(minBuf), "%.1f", minP);
        display.setCursor(zx + 2, chartY);
        display.print(maxBuf);
        display.setCursor(zx + 2, chartY + chartH - 8);
        display.print(minBuf);

        // X-axis labels
        display.setCursor(chartX, chartY + chartH + 4);
        display.print("12h");
        display.setCursor(chartX + chartW - 18, chartY + chartH + 4);
        display.print("now");

        // Plot dots and lines (API returns newest first, so reverse to plot oldest on left)
        int16_t prevX = -1, prevY = -1;
        for (int8_t i = history.count - 1; i >= 0; i--) {
            float p = history.points[i].pressure_rel_avg;
            if (!isValidWeatherValue(p)) {
                prevX = prevY = -1;
                continue;
            }
            float xFrac = (float)(history.count - 1 - i) / (float)(history.count - 1);
            int16_t px = chartX + (int16_t)(xFrac * chartW);
            float yFrac = (p - minP) / range;
            int16_t py = chartY + chartH - (int16_t)(yFrac * chartH);

            display.fillCircle(px, py, 3, GxEPD_BLACK);

            if (prevX >= 0) {
                display.drawLine(prevX, prevY, px, py, GxEPD_BLACK);
            }
            prevX = px;
            prevY = py;
        }

        // Most recent dot gets concentric ring
        if (prevX >= 0) {
            display.drawCircle(prevX, prevY, 6, GxEPD_BLACK);
        }
    }

    // Current value + trend symbol below chart
    display.setFont(&FreeSansBold12pt7b);
    char valBuf[24];
    if (isValidWeatherValue(currentPressure)) {
        snprintf(valBuf, sizeof(valBuf), "%.1f %s", currentPressure, pressureUnit());
    } else {
        snprintf(valBuf, sizeof(valBuf), "-- %s", pressureUnit());
    }
    int16_t valX = zx + 20;
    int16_t valY = zy + ZONE_BARO_H - 30;
    int16_t valX1, valY1;
    uint16_t valW, valH;
    display.getTextBounds(valBuf, valX, valY, &valX1, &valY1, &valW, &valH);
    display.setCursor(valX, valY);
    display.print(valBuf);

    if (isValidWeatherValue(prevPressure) && isValidWeatherValue(currentPressure)) {
        float diff = currentPressure - prevPressure;
        drawRenderSymbol(trendSymbolForDelta(diff, 0.03f),
                         (int16_t)(valX1 + valW + 14),
                         (int16_t)(valY1 + valH / 2),
                         5);
    }
}

void renderRain(float rate, float daily, float monthly) {
    int16_t zx = ZONE_RAIN_X;
    int16_t zy = ZONE_RAIN_Y;
    display.fillRect(zx, zy, ZONE_RAIN_W, ZONE_RAIN_H, GxEPD_WHITE);

    // Active rain: thicker border
    bool raining = rate > 0.001f && isValidWeatherValue(rate);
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
    if (isValidWeatherValue(rate)) snprintf(rateBuf, sizeof(rateBuf), "%.2f", rate);
    else snprintf(rateBuf, sizeof(rateBuf), "--");
    display.setCursor(zx + 16, zy + 60);
    display.print(rateBuf);
    display.setFont(&FreeSans9pt7b);
    display.print(" ");
    display.print(rainRateUnit());

    // Today
    display.setFont(&FreeSans9pt7b);
    char dayBuf[24];
    if (isValidWeatherValue(daily)) snprintf(dayBuf, sizeof(dayBuf), "Today  %.2f %s", daily, rainUnit());
    else snprintf(dayBuf, sizeof(dayBuf), "Today  -- %s", rainUnit());
    display.setCursor(zx + 16, zy + 110);
    display.print(dayBuf);

    // Month
    char monBuf[24];
    if (isValidWeatherValue(monthly)) snprintf(monBuf, sizeof(monBuf), "Month  %.1f %s", monthly, rainUnit());
    else snprintf(monBuf, sizeof(monBuf), "Month  -- %s", rainUnit());
    display.setCursor(zx + 16, zy + 140);
    display.print(monBuf);
}

void renderStaleOverlay() {
    drawDashedRect(ZONE_HERO_X + 2, ZONE_HERO_Y + 2, ZONE_HERO_W - 4, ZONE_HERO_H - 4);
    display.setFont(&FreeSans9pt7b);
    display.setCursor(ZONE_HERO_X + ZONE_HERO_W - 80, ZONE_HERO_Y + ZONE_HERO_H - 10);
    display.print("(stale)");
}

void renderErrorHeader(uint8_t hour, uint8_t minute, bool hasTime, const char* errorMsg) {
    display.fillRect(ZONE_HEADER_X, ZONE_HEADER_Y, ZONE_HEADER_W, ZONE_HEADER_H, GxEPD_WHITE);
    display.drawFastHLine(0, ZONE_HEADER_H - 1, SCREEN_W, GxEPD_BLACK);

    display.setFont(&FreeSansBold9pt7b);
    display.setCursor(8, ZONE_HEADER_Y + 22);
    display.print("WaffleWeather");

    char timeBuf[16];
    if (hasTime) {
        formatTime(hour, minute, timeBuf, sizeof(timeBuf));
    } else {
        snprintf(timeBuf, sizeof(timeBuf), "--:--");
    }
    drawCenteredText(timeBuf, 0, ZONE_HEADER_Y + 22, SCREEN_W);

    display.setFont(&FreeSans9pt7b);
    drawRightAligned(errorMsg, 0, ZONE_HEADER_Y + 22, SCREEN_W);
}

void renderPlaceholderDashboard(uint8_t hour, uint8_t minute, bool hasTime, const char* errorMsg) {
    WeatherObservation empty = {};
    empty.temp_outdoor = WEATHER_INVALID;
    empty.temp_indoor = WEATHER_INVALID;
    empty.feels_like = WEATHER_INVALID;
    empty.dewpoint = WEATHER_INVALID;
    empty.humidity_outdoor = WEATHER_INVALID;
    empty.pressure_rel = WEATHER_INVALID;
    empty.wind_speed = WEATHER_INVALID;
    empty.wind_gust = WEATHER_INVALID;
    empty.wind_dir = WEATHER_INVALID;
    empty.rain_rate = WEATHER_INVALID;
    empty.rain_daily = WEATHER_INVALID;
    empty.rain_monthly = WEATHER_INVALID;
    empty.temp_high = WEATHER_INVALID;
    empty.temp_low = WEATHER_INVALID;
    empty.zambretti_forecast[0] = '\0';

    PressureHistory emptyHist = {};

    display.fillScreen(GxEPD_WHITE);
    renderErrorHeader(hour, minute, hasTime, errorMsg);
    renderAllZoneBorders();
    renderHero(empty);
    renderWindCompass(WEATHER_INVALID, WEATHER_INVALID, WEATHER_INVALID);
    renderBarometer(WEATHER_INVALID, emptyHist, WEATHER_INVALID);
    renderRain(WEATHER_INVALID, WEATHER_INVALID, WEATHER_INVALID);
}

void renderPageDots(uint8_t currentPage, uint8_t numPages, int16_t y) {
    int16_t dotRadius = 4;
    int16_t dotSpacing = 14;
    int16_t totalW = numPages * dotSpacing - (dotSpacing - dotRadius * 2);
    int16_t startX = (SCREEN_W - totalW) / 2;

    for (uint8_t i = 0; i < numPages; i++) {
        int16_t cx = startX + i * dotSpacing + dotRadius;
        if (i == currentPage) {
            display.fillCircle(cx, y, dotRadius, GxEPD_BLACK);
        } else {
            display.drawCircle(cx, y, dotRadius, GxEPD_BLACK);
        }
    }
}

void drawPowerIcon(int16_t x, int16_t y, bool onUSB, uint16_t batteryRaw) {
    // Battery outline: 20x12 body + 3x6 nub
    display.drawRect(x, y, 20, 12, GxEPD_BLACK);
    display.drawRect(x + 1, y + 1, 18, 10, GxEPD_BLACK);
    display.fillRect(x + 20, y + 3, 3, 6, GxEPD_BLACK);

    if (onUSB) {
        // Lightning bolt inside battery
        display.fillTriangle(x + 11, y + 2, x + 7, y + 6, x + 10, y + 6, GxEPD_BLACK);
        display.fillTriangle(x + 10, y + 5, x + 13, y + 5, x + 9, y + 9, GxEPD_BLACK);
    } else {
        // batteryRaw is estimated battery millivolts (calibrated ADC * 2)
        static uint8_t lastBars = 3;
        uint8_t bars;
        if (batteryRaw > 3900) bars = 3;       // >3.9V full
        else if (batteryRaw > 3600) bars = 2;  // >3.6V medium
        else if (batteryRaw > 3300) bars = 1;  // >3.3V low
        else bars = 0;                          // critical

        if (bars < lastBars) {
            uint16_t upThresh[] = {0, 3400, 3700, 4000};
            if (batteryRaw >= upThresh[lastBars]) bars = lastBars;
        }
        lastBars = bars;

        for (uint8_t i = 0; i < bars; i++) {
            display.fillRect(x + 3 + i * 5, y + 3, 4, 6, GxEPD_BLACK);
        }
    }
}
