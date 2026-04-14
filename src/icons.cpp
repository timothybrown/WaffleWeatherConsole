#include "icons.h"
#include <cstring>
#include <cctype>

static bool containsCI(const char* haystack, const char* needle) {
    if (!haystack || !needle) return false;
    size_t hLen = strlen(haystack);
    size_t nLen = strlen(needle);
    if (nLen > hLen) return false;
    for (size_t i = 0; i <= hLen - nLen; i++) {
        bool match = true;
        for (size_t j = 0; j < nLen; j++) {
            if (tolower((unsigned char)haystack[i + j]) !=
                tolower((unsigned char)needle[j])) {
                match = false;
                break;
            }
        }
        if (match) return true;
    }
    return false;
}

WeatherIcon selectIcon(const char* zambretti) {
    if (!zambretti || zambretti[0] == '\0') return ICON_SUN;

    if (containsCI(zambretti, "storm") || containsCI(zambretti, "violent"))
        return ICON_STORM;

    if (containsCI(zambretti, "wet")) return ICON_HEAVY_RAIN;
    if (containsCI(zambretti, "much rain")) return ICON_HEAVY_RAIN;

    if (containsCI(zambretti, "rain") || containsCI(zambretti, "shower"))
        return ICON_RAIN;

    if (containsCI(zambretti, "cloudy") || containsCI(zambretti, "overcast"))
        return ICON_CLOUDY;

    if (containsCI(zambretti, "less settled") || containsCI(zambretti, "change") ||
        containsCI(zambretti, "becoming"))
        return ICON_PARTLY_CLOUDY;

    return ICON_SUN;
}

#ifndef NATIVE_TEST
#include <cmath>

void drawWeatherIcon(int16_t x, int16_t y, WeatherIcon icon) {
    int16_t cx = x + 32;
    int16_t cy = y + 32;

    switch (icon) {
    case ICON_SUN:
        display.fillCircle(cx, cy, 14, GxEPD_BLACK);
        for (int i = 0; i < 8; i++) {
            float angle = i * 3.14159f / 4.0f;
            int16_t x1 = cx + (int16_t)(cosf(angle) * 20);
            int16_t y1 = cy + (int16_t)(sinf(angle) * 20);
            int16_t x2 = cx + (int16_t)(cosf(angle) * 28);
            int16_t y2 = cy + (int16_t)(sinf(angle) * 28);
            display.drawLine(x1, y1, x2, y2, GxEPD_BLACK);
            display.drawLine(x1 + 1, y1, x2 + 1, y2, GxEPD_BLACK);
        }
        break;

    case ICON_PARTLY_CLOUDY:
        display.fillCircle(cx - 8, cy - 10, 10, GxEPD_BLACK);
        for (int i = 0; i < 6; i++) {
            float angle = i * 3.14159f / 3.0f;
            int16_t x1 = cx - 8 + (int16_t)(cosf(angle) * 14);
            int16_t y1 = cy - 10 + (int16_t)(sinf(angle) * 14);
            int16_t x2 = cx - 8 + (int16_t)(cosf(angle) * 18);
            int16_t y2 = cy - 10 + (int16_t)(sinf(angle) * 18);
            display.drawLine(x1, y1, x2, y2, GxEPD_BLACK);
        }
        display.fillRoundRect(cx - 20, cy, 40, 20, 10, GxEPD_WHITE);
        display.drawRoundRect(cx - 20, cy, 40, 20, 10, GxEPD_BLACK);
        display.fillCircle(cx - 10, cy, 10, GxEPD_WHITE);
        display.drawCircle(cx - 10, cy, 10, GxEPD_BLACK);
        display.fillCircle(cx + 4, cy - 4, 12, GxEPD_WHITE);
        display.drawCircle(cx + 4, cy - 4, 12, GxEPD_BLACK);
        break;

    case ICON_CLOUDY:
        display.fillRoundRect(cx - 22, cy, 44, 22, 11, GxEPD_BLACK);
        display.fillCircle(cx - 8, cy - 6, 14, GxEPD_BLACK);
        display.fillCircle(cx + 8, cy - 2, 12, GxEPD_BLACK);
        break;

    case ICON_RAIN:
        display.fillRoundRect(cx - 18, cy - 10, 36, 16, 8, GxEPD_BLACK);
        display.fillCircle(cx - 6, cy - 12, 10, GxEPD_BLACK);
        display.fillCircle(cx + 6, cy - 8, 8, GxEPD_BLACK);
        for (int i = 0; i < 3; i++) {
            int16_t rx = cx - 10 + i * 10;
            display.drawLine(rx, cy + 10, rx - 4, cy + 20, GxEPD_BLACK);
            display.drawLine(rx + 1, cy + 10, rx - 3, cy + 20, GxEPD_BLACK);
        }
        break;

    case ICON_HEAVY_RAIN:
        display.fillRoundRect(cx - 18, cy - 10, 36, 16, 8, GxEPD_BLACK);
        display.fillCircle(cx - 6, cy - 12, 10, GxEPD_BLACK);
        display.fillCircle(cx + 6, cy - 8, 8, GxEPD_BLACK);
        for (int i = 0; i < 4; i++) {
            int16_t rx = cx - 14 + i * 9;
            display.drawLine(rx, cy + 10, rx - 6, cy + 24, GxEPD_BLACK);
            display.drawLine(rx + 1, cy + 10, rx - 5, cy + 24, GxEPD_BLACK);
            display.drawLine(rx + 2, cy + 10, rx - 4, cy + 24, GxEPD_BLACK);
        }
        break;

    case ICON_STORM:
        display.fillRoundRect(cx - 18, cy - 12, 36, 16, 8, GxEPD_BLACK);
        display.fillCircle(cx - 6, cy - 14, 10, GxEPD_BLACK);
        display.fillCircle(cx + 6, cy - 10, 8, GxEPD_BLACK);
        display.fillTriangle(cx - 2, cy + 4, cx + 6, cy + 4, cx + 2, cy + 14, GxEPD_BLACK);
        display.fillTriangle(cx - 4, cy + 12, cx + 4, cy + 12, cx, cy + 24, GxEPD_BLACK);
        break;

    default:
        break;
    }
}
#endif
