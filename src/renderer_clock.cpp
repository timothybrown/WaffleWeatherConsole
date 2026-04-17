#include "renderer_clock.h"
#include "renderer.h"        // for renderPageDots
#include "units.h"           // for tempUnit()
#include "time_utils.h"      // for formatDate
#include "icons.h"           // for selectIcon, drawWeatherIcon
#include "layout.h"
#include "config.h"

#include <cmath>
#include <cstdio>

#include "fonts/OutfitBold72pt7b.h"
#include "fonts/OutfitBold96pt7b.h"
#include "fonts/OutfitBold28pt7b.h"
#include "fonts/OutfitLight24pt7b.h"
#include "fonts/OutfitMedium14pt7b.h"
#include "fonts/OutfitRegular14pt7b.h"
#include "fonts/OutfitMedium10pt7b.h"
#include "fonts/OutfitRegular11pt7b.h"

// ---------------------------------------------------------------------------
// Helpers (local to this file)
// ---------------------------------------------------------------------------

static void drawCenteredText(const char* text, int16_t x, int16_t y, int16_t w) {
    int16_t x1, y1;
    uint16_t tw, th;
    display.getTextBounds(text, 0, 0, &x1, &y1, &tw, &th);
    display.setCursor(x + (w - tw) / 2, y);
    display.print(text);
}

static void drawDegree(int16_t x, int16_t y, int16_t r) {
    display.drawCircle(x, y, r, GxEPD_BLACK);
    display.drawCircle(x, y, r - 1, GxEPD_BLACK);
}

// ---------------------------------------------------------------------------
// WiFi status icon (top-right)
// ---------------------------------------------------------------------------

static void drawWifiIcon(int16_t cx, int16_t cy, bool connected) {
    if (connected) {
        // Three concentric quarter-circle arcs + center dot
        for (int16_t r = 8; r <= 16; r += 4) {
            for (int a = 0; a <= 90; a++) {
                float rad = (float)(a + 180) * 3.14159f / 180.0f;
                int16_t px = cx + (int16_t)(cosf(rad) * r);
                int16_t py = cy + (int16_t)(sinf(rad) * r);
                display.drawPixel(px, py, GxEPD_BLACK);
            }
        }
        display.fillCircle(cx, cy, 2, GxEPD_BLACK);
    } else {
        // X mark
        display.drawLine(cx - 8, cy - 8, cx + 8, cy + 8, GxEPD_BLACK);
        display.drawLine(cx - 8, cy + 8, cx + 8, cy - 8, GxEPD_BLACK);
    }
}

// ---------------------------------------------------------------------------
// Stale data warning triangle
// ---------------------------------------------------------------------------

static void drawStaleWarning(int16_t cx, int16_t cy) {
    // Small triangle with exclamation mark
    int16_t sz = 10;
    display.drawTriangle(cx, cy - sz, cx - sz, cy + sz, cx + sz, cy + sz, GxEPD_BLACK);
    display.drawFastVLine(cx, cy - sz + 5, sz - 2, GxEPD_BLACK);
    display.fillCircle(cx, cy + sz - 3, 1, GxEPD_BLACK);
}

// ---------------------------------------------------------------------------
// Trend arrow character
// ---------------------------------------------------------------------------

static const char* trendChar(int8_t trend) {
    if (trend > 0) return "^";
    if (trend < 0) return "v";
    return ">";
}

// ---------------------------------------------------------------------------
// Clock area (top half)
// ---------------------------------------------------------------------------

static void renderClockArea(uint8_t hour, uint8_t minute, uint8_t second,
                            uint8_t wday, uint8_t month, uint8_t mday,
                            bool onUSBPower, bool hasTime,
                            bool staleData, uint8_t apiFailCount,
                            uint8_t currentPage, uint8_t numPages) {
    display.fillRect(0, CLOCK_AREA_Y, SCREEN_W, CLOCK_AREA_H, GxEPD_WHITE);

    // --- Status icons (top-right corner) ---
    int16_t iconX = SCREEN_W - 30;
    int16_t iconY = 18;

    if (staleData) {
        drawStaleWarning(iconX - 28, iconY);
    }
    drawWifiIcon(iconX, iconY, apiFailCount < 3);

    // --- Time display ---
    if (!hasTime) {
        display.setFont(&Outfit_Bold72pt7b);
        drawCenteredText("--:--", 0, CLOCK_AREA_H / 2 + 30, SCREEN_W);
    } else {
        // Format 12-hour time
        uint8_t displayHour = hour % 12;
        if (displayHour == 0) displayHour = 12;
        bool isPM = hour >= 12;

        char hmBuf[8];
        snprintf(hmBuf, sizeof(hmBuf), "%d:%02d", displayHour, minute);

        if (onUSBPower) {
            // USB mode: HH:MM (72pt) + seconds (24pt) + AM/PM (14pt) stacked right

            char secBuf[4];
            snprintf(secBuf, sizeof(secBuf), "%02d", second);
            const char* ampm = isPM ? "PM" : "AM";

            // Measure main time
            display.setFont(&Outfit_Bold72pt7b);
            int16_t x1, y1;
            uint16_t hmW, hmH;
            display.getTextBounds(hmBuf, 0, 0, &x1, &y1, &hmW, &hmH);

            // Measure seconds
            display.setFont(&Outfit_Light24pt7b);
            int16_t sx1, sy1;
            uint16_t secW, secH;
            display.getTextBounds(secBuf, 0, 0, &sx1, &sy1, &secW, &secH);

            // Measure AM/PM
            display.setFont(&Outfit_Medium14pt7b);
            int16_t ax1, ay1;
            uint16_t ampmW, ampmH;
            display.getTextBounds(ampm, 0, 0, &ax1, &ay1, &ampmW, &ampmH);

            // Right-side stack width is the wider of seconds and AM/PM
            int16_t stackW = secW > ampmW ? secW : ampmW;
            int16_t gap = 8;
            int16_t totalW = hmW + gap + stackW;
            int16_t startX = (SCREEN_W - totalW) / 2;

            // Baseline Y for the big time — vertically center in clock area
            int16_t baseY = CLOCK_AREA_H / 2 + (int16_t)(hmH / 2) - 10;

            // Draw HH:MM
            display.setFont(&Outfit_Bold72pt7b);
            display.setCursor(startX, baseY);
            display.print(hmBuf);

            // Seconds — top-aligned with HH:MM top
            int16_t stackX = startX + hmW + gap;
            display.setFont(&Outfit_Light24pt7b);
            display.setCursor(stackX, baseY - (int16_t)(hmH) + secH + 4);
            display.print(secBuf);

            // AM/PM — below seconds
            display.setFont(&Outfit_Medium14pt7b);
            display.setCursor(stackX, baseY);
            display.print(ampm);
        } else {
            // Battery mode: HH:MM PM in one line (try 96pt, fall back to 72pt)
            const char* ampm = isPM ? "PM" : "AM";
            char fullBuf[16];
            snprintf(fullBuf, sizeof(fullBuf), "%s %s", hmBuf, ampm);

            display.setFont(&Outfit_Bold96pt7b);
            int16_t x1, y1;
            uint16_t tw, th;
            display.getTextBounds(fullBuf, 0, 0, &x1, &y1, &tw, &th);

            if (tw > SCREEN_W - 40) {
                // Fall back to 72pt
                display.setFont(&Outfit_Bold72pt7b);
                display.getTextBounds(fullBuf, 0, 0, &x1, &y1, &tw, &th);
            }

            int16_t baseY = CLOCK_AREA_H / 2 + (int16_t)(th / 2) - 10;
            drawCenteredText(fullBuf, 0, baseY, SCREEN_W);
        }
    }

    // --- Date line ---
    char dateBuf[48];
    if (hasTime) {
        formatDate(wday, month, mday, dateBuf, sizeof(dateBuf));
    } else {
        snprintf(dateBuf, sizeof(dateBuf), "--");
    }
    display.setFont(&Outfit_Regular14pt7b);
    drawCenteredText(dateBuf, 0, CLOCK_AREA_H - 36, SCREEN_W);

    // --- Page dots ---
    renderPageDots(currentPage, numPages, CLOCK_AREA_H - 12);
}

// ---------------------------------------------------------------------------
// Info strip (bottom half)
// ---------------------------------------------------------------------------

static void renderInfoStrip(const WeatherObservation& obs,
                            int8_t trendIndoor, int8_t trendOutdoor) {
    display.fillRect(0, CLOCK_INFO_Y, SCREEN_W, CLOCK_INFO_H, GxEPD_WHITE);

    // --- Dividers ---
    // Horizontal divider at top of info area (2px)
    display.drawFastHLine(0, CLOCK_INFO_Y, SCREEN_W, GxEPD_BLACK);
    display.drawFastHLine(0, CLOCK_INFO_Y + 1, SCREEN_W, GxEPD_BLACK);

    // Vertical dividers (2px)
    display.drawFastVLine(CLOCK_COL2_X, CLOCK_INFO_Y, CLOCK_INFO_H, GxEPD_BLACK);
    display.drawFastVLine(CLOCK_COL2_X + 1, CLOCK_INFO_Y, CLOCK_INFO_H, GxEPD_BLACK);
    display.drawFastVLine(CLOCK_COL3_X, CLOCK_INFO_Y, CLOCK_INFO_H, GxEPD_BLACK);
    display.drawFastVLine(CLOCK_COL3_X + 1, CLOCK_INFO_Y, CLOCK_INFO_H, GxEPD_BLACK);

    int16_t labelY = CLOCK_INFO_Y + 24;
    int16_t tempY  = CLOCK_INFO_Y + 80;
    int16_t humY   = CLOCK_INFO_Y + 115;
    int16_t extraY = CLOCK_INFO_Y + 150;

    // =====================================================================
    // INDOOR column (left)
    // =====================================================================
    display.setFont(&Outfit_Medium10pt7b);
    drawCenteredText("INDOOR", CLOCK_COL1_X, labelY, CLOCK_COL_W);

    // Temperature
    char tempBuf[12];
    if (obs.temp_indoor > -998)
        snprintf(tempBuf, sizeof(tempBuf), "%.0f", obs.temp_indoor);
    else
        snprintf(tempBuf, sizeof(tempBuf), "--");

    display.setFont(&Outfit_Bold28pt7b);
    int16_t x1, y1;
    uint16_t tw, th;
    display.getTextBounds(tempBuf, 0, 0, &x1, &y1, &tw, &th);
    int16_t tempX = CLOCK_COL1_X + (CLOCK_COL_W - tw) / 2;
    display.setCursor(tempX, tempY);
    display.print(tempBuf);
    int16_t cx = display.getCursorX();
    drawDegree(cx + 4, tempY - (int16_t)(th) + 4, 4);

    // Trend arrow to the right of degree circle
    if (obs.temp_indoor > -998) {
        display.setFont(&Outfit_Medium14pt7b);
        display.setCursor(cx + 14, tempY - 6);
        display.print(trendChar(trendIndoor));
    }

    // Humidity
    char humBuf[12];
    if (obs.humidity_indoor > -998)
        snprintf(humBuf, sizeof(humBuf), "%.0f%%", obs.humidity_indoor);
    else
        snprintf(humBuf, sizeof(humBuf), "--%");
    display.setFont(&Outfit_Regular14pt7b);
    drawCenteredText(humBuf, CLOCK_COL1_X, humY, CLOCK_COL_W);

    // =====================================================================
    // FORECAST column (center)
    // =====================================================================
    display.setFont(&Outfit_Medium10pt7b);

    const char* forecast = obs.zambretti_forecast;
    bool hasForecast = forecast[0] != '\0';

    if (hasForecast) {
        // Weather icon centered in column
        WeatherIcon icon = selectIcon(forecast);
        int16_t iconX = CLOCK_COL2_X + (CLOCK_COL_W - 64) / 2;
        int16_t iconY = CLOCK_INFO_Y + 20;
        drawWeatherIcon(iconX, iconY, icon);

        // Forecast text below icon
        display.setFont(&Outfit_Regular11pt7b);
        drawCenteredText(forecast, CLOCK_COL2_X, CLOCK_INFO_Y + 110, CLOCK_COL_W);
    } else {
        display.setFont(&Outfit_Bold28pt7b);
        drawCenteredText("--", CLOCK_COL2_X, tempY, CLOCK_COL_W);
    }

    // =====================================================================
    // OUTDOOR column (right)
    // =====================================================================
    int16_t col3W = SCREEN_W - CLOCK_COL3_X;  // remaining width

    display.setFont(&Outfit_Medium10pt7b);
    drawCenteredText("OUTDOOR", CLOCK_COL3_X, labelY, col3W);

    // Temperature
    char outTempBuf[12];
    if (obs.temp_outdoor > -998)
        snprintf(outTempBuf, sizeof(outTempBuf), "%.0f", obs.temp_outdoor);
    else
        snprintf(outTempBuf, sizeof(outTempBuf), "--");

    display.setFont(&Outfit_Bold28pt7b);
    display.getTextBounds(outTempBuf, 0, 0, &x1, &y1, &tw, &th);
    int16_t outTempX = CLOCK_COL3_X + (col3W - tw) / 2;
    display.setCursor(outTempX, tempY);
    display.print(outTempBuf);
    cx = display.getCursorX();
    drawDegree(cx + 4, tempY - (int16_t)(th) + 4, 4);

    // Trend arrow
    if (obs.temp_outdoor > -998) {
        display.setFont(&Outfit_Medium14pt7b);
        display.setCursor(cx + 14, tempY - 6);
        display.print(trendChar(trendOutdoor));
    }

    // Humidity
    char outHumBuf[12];
    if (obs.humidity_outdoor > -998)
        snprintf(outHumBuf, sizeof(outHumBuf), "%.0f%%", obs.humidity_outdoor);
    else
        snprintf(outHumBuf, sizeof(outHumBuf), "--%");
    display.setFont(&Outfit_Regular14pt7b);
    drawCenteredText(outHumBuf, CLOCK_COL3_X, humY, col3W);

    // High/Low line
    char hiLoBuf[24];
    char hiBuf[8], loBuf[8];
    if (obs.temp_high > -998)
        snprintf(hiBuf, sizeof(hiBuf), "%.0f", obs.temp_high);
    else
        snprintf(hiBuf, sizeof(hiBuf), "--");
    if (obs.temp_low > -998)
        snprintf(loBuf, sizeof(loBuf), "%.0f", obs.temp_low);
    else
        snprintf(loBuf, sizeof(loBuf), "--");

    display.setFont(&Outfit_Regular11pt7b);

    // Draw up-arrow + high, down-arrow + low, centered
    snprintf(hiLoBuf, sizeof(hiLoBuf), "^%s  v%s", hiBuf, loBuf);
    drawCenteredText(hiLoBuf, CLOCK_COL3_X, extraY, col3W);
}

// ---------------------------------------------------------------------------
// Public entry point
// ---------------------------------------------------------------------------

void renderClockPage(uint8_t hour, uint8_t minute, uint8_t second,
                     uint8_t wday, uint8_t month, uint8_t mday,
                     bool onUSBPower, bool hasTime,
                     const WeatherObservation& obs,
                     int8_t trendIndoor, int8_t trendOutdoor,
                     uint8_t currentPage, uint8_t numPages,
                     bool staleData, uint8_t apiFailCount) {
    renderClockArea(hour, minute, second, wday, month, mday,
                    onUSBPower, hasTime, staleData, apiFailCount,
                    currentPage, numPages);
    renderInfoStrip(obs, trendIndoor, trendOutdoor);
}
