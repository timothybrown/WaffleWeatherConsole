# Clock Page & Navigation Framework Implementation Plan

> **For agentic workers:** REQUIRED SUB-SKILL: Use superpowers:subagent-driven-development (recommended) or superpowers:executing-plans to implement this plan task-by-task. Steps use checkbox (`- [ ]`) syntax for tracking.

**Goal:** Add a multi-page navigation framework with an adaptive-tick-rate clock page to the ePaper weather console.

**Architecture:** A `currentPage` index in RTC memory drives a page-dispatch pattern in `renderAndRefresh()`. Battery ADC on GPIO1 (gated by GPIO21 load switch) detects USB vs battery power. When on the clock page with USB power, the deep sleep timer drops to 1 second for live seconds; otherwise stays at 60 seconds. Data wake timing changes from counter-based to elapsed-time-based to work across both tick rates.

**Tech Stack:** ESP32-S3 Arduino, GxEPD2, Adafruit GFX, Outfit font (TTF→GFX bitmap conversion), ArduinoJson v7

---

## File Structure

| File | Purpose |
|------|---------|
| `include/config.h` / `config.h.example` | Add VBAT pins, fast wake interval, time-based wake constants, page count |
| `include/layout.h` | Add clock page zone geometry |
| `src/weather_data.h` | Add `humidity_indoor` field |
| `src/json_parser.cpp` | Parse `humidity_indoor` |
| `src/time_utils.h` / `time_utils.cpp` | Add `clockInitWithSeconds()`, `formatDate()` |
| `src/main.cpp` | Navigation state machine, adaptive wake, battery read, trend computation |
| `src/renderer.cpp` / `renderer.h` | Add `renderPageDots()`, refactor dashboard into callable unit |
| `src/renderer_clock.cpp` (new) | Clock page renderer |
| `src/renderer_clock.h` (new) | Clock page header |
| `include/fonts/` (new dir) | Outfit Bold/Regular/Medium GFX headers |
| `test/test_json_parser/test_json_parser.cpp` | Add `humidity_indoor` test |
| `test/test_native/test_time_utils.cpp` | Add `formatDate` tests |
| `platformio.ini` | Add `renderer_clock.cpp` to native build exclusion |

---

### Task 1: Config & Data Layer Changes

**Files:**
- Modify: `include/config.h.example`
- Modify: `include/config.h`
- Modify: `include/layout.h`
- Modify: `src/weather_data.h`

- [ ] **Step 1: Add new config defines to `include/config.h.example`**

After the existing button defines, add VBAT pins. In the timing section, add the new constants:

```cpp
// --- Battery ADC (VBAT through TPS22916 load switch + resistor divider) ---
#define PIN_VBAT_ADC    1
#define PIN_VBAT_EN     21
#define USB_VOLTAGE_THRESHOLD  2800   // Raw ADC value, needs calibration

// --- Pages ---
#define NUM_PAGES       2
#define PAGE_DASHBOARD  0
#define PAGE_CLOCK      1
```

Replace the existing timing block with:

```cpp
// --- Timing ---
#define CLOCK_WAKE_INTERVAL_US      (60ULL * 1000000ULL)   // 60 seconds (battery / dashboard)
#define CLOCK_WAKE_FAST_US          (1ULL * 1000000ULL)    // 1 second (USB + clock page)
#define DATA_WAKE_INTERVAL_S        300                     // 5 minutes
#define FULL_REFRESH_INTERVAL_S     3600                    // 1 hour
#define NTP_SYNC_INTERVAL_S         86400                   // once per day
#define HOURLY_FETCH_INTERVAL_S     3600                    // re-fetch pressure history hourly
#define STALE_DATA_THRESHOLD_S      600                     // 10 minutes
#define TREND_THRESHOLD_C           0.2f                    // °C delta for trend arrows
```

- [ ] **Step 2: Apply the same changes to `include/config.h`**

Mirror the exact same additions and replacements from Step 1 into the real config file.

- [ ] **Step 3: Add clock page zones to `include/layout.h`**

Add after the existing rain zone defines:

```cpp
// --- Clock Page ---
#define CLOCK_AREA_Y    0
#define CLOCK_AREA_H    278       // ~58% of 480
#define CLOCK_INFO_Y    278
#define CLOCK_INFO_H    202       // remaining 42%
#define CLOCK_COL_W     266       // 800 / 3 ≈ 266
#define CLOCK_COL1_X    0
#define CLOCK_COL2_X    266
#define CLOCK_COL3_X    532
```

- [ ] **Step 4: Add `humidity_indoor` to `WeatherObservation` in `src/weather_data.h`**

Add after the `humidity_outdoor` field:

```cpp
    float humidity_indoor;
```

- [ ] **Step 5: Verify build compiles**

Run: `pio run -e seeed_xiao_esp32s3 2>&1 | tail -5`
Expected: `SUCCESS`

- [ ] **Step 6: Commit**

```bash
git add include/config.h.example include/config.h include/layout.h src/weather_data.h
git commit -m "feat: add config, layout, and data structures for clock page and navigation"
```

---

### Task 2: JSON Parser — humidity_indoor

**Files:**
- Modify: `src/json_parser.cpp`
- Modify: `test/test_json_parser/test_json_parser.cpp`

- [ ] **Step 1: Write failing test for `humidity_indoor` parsing**

In `test/test_json_parser/test_json_parser.cpp`, add `"humidity_indoor": 54.0` to the existing `LATEST_JSON` fixture (after `"humidity_outdoor": 65.0,`), then add the test function:

```cpp
void test_parse_latest_humidity_indoor() {
    WeatherObservation obs = {};
    TEST_ASSERT_TRUE(parseLatestObservation(LATEST_JSON, obs));
    TEST_ASSERT_FLOAT_WITHIN(0.01, 54.0, obs.humidity_indoor);
}
```

And a null test:

```cpp
void test_parse_latest_humidity_indoor_null() {
    const char* json = R"({"temp_outdoor": 20.0, "humidity_indoor": null})";
    WeatherObservation obs = {};
    TEST_ASSERT_TRUE(parseLatestObservation(json, obs));
    TEST_ASSERT_FLOAT_WITHIN(0.01, -999.0, obs.humidity_indoor);
}
```

Add both to `main()`:

```cpp
    RUN_TEST(test_parse_latest_humidity_indoor);
    RUN_TEST(test_parse_latest_humidity_indoor_null);
```

- [ ] **Step 2: Run tests to verify they fail**

Run: `pio test -e native -f test_json_parser -v 2>&1 | tail -20`
Expected: FAIL — `humidity_indoor` not being parsed (will be 0.0, not 54.0 or -999.0)

- [ ] **Step 3: Implement parsing**

In `src/json_parser.cpp`, in the `parseObservation` function, add after the `humidity_outdoor` line:

```cpp
    obs.humidity_indoor = safeFloat(doc["humidity_indoor"], -999);
```

- [ ] **Step 4: Run tests to verify they pass**

Run: `pio test -e native -f test_json_parser -v 2>&1 | tail -20`
Expected: All 10 tests PASS

- [ ] **Step 5: Run full test suite**

Run: `pio test -e native -v 2>&1 | tail -30`
Expected: All 38 tests PASS

- [ ] **Step 6: Commit**

```bash
git add src/json_parser.cpp test/test_json_parser/test_json_parser.cpp
git commit -m "feat: parse humidity_indoor from /latest API response"
```

---

### Task 3: Time Utils — Seconds and Date Formatting

**Files:**
- Modify: `src/time_utils.h`
- Modify: `src/time_utils.cpp`
- Modify: `test/test_native/test_time_utils.cpp`

- [ ] **Step 1: Write failing tests for `formatDate` and `clockInitWithSeconds`**

In `test/test_native/test_time_utils.cpp`, add:

```cpp
void test_format_date_basic() {
    char buf[32];
    // tm_wday: 0=Sun, tm_mon: 0=Jan
    formatDate(4, 3, 17, buf, sizeof(buf));  // Thursday, April 17
    TEST_ASSERT_EQUAL_STRING("Thursday, April 17", buf);
}

void test_format_date_sunday() {
    char buf[32];
    formatDate(0, 0, 1, buf, sizeof(buf));  // Sunday, January 1
    TEST_ASSERT_EQUAL_STRING("Sunday, January 1", buf);
}

void test_format_date_saturday_december() {
    char buf[32];
    formatDate(6, 11, 31, buf, sizeof(buf));  // Saturday, December 31
    TEST_ASSERT_EQUAL_STRING("Saturday, December 31", buf);
}
```

Add all three to the test runner at the bottom of `main()`:

```cpp
    RUN_TEST(test_format_date_basic);
    RUN_TEST(test_format_date_sunday);
    RUN_TEST(test_format_date_saturday_december);
```

- [ ] **Step 2: Run tests to verify they fail**

Run: `pio test -e native -f test_native -v 2>&1 | tail -20`
Expected: FAIL — `formatDate` not defined

- [ ] **Step 3: Add declarations to `src/time_utils.h`**

Add after the existing `formatUpdatedAgo` declaration:

```cpp
void formatDate(uint8_t wday, uint8_t month, uint8_t day, char* buf, size_t bufLen);
bool clockInitWithSeconds(uint8_t* hour, uint8_t* minute, uint8_t* second);
```

- [ ] **Step 4: Implement `formatDate` and `clockInitWithSeconds` in `src/time_utils.cpp`**

Add at the bottom of the file:

```cpp
void formatDate(uint8_t wday, uint8_t month, uint8_t day, char* buf, size_t bufLen) {
    static const char* days[] = {"Sunday","Monday","Tuesday","Wednesday","Thursday","Friday","Saturday"};
    static const char* months[] = {"January","February","March","April","May","June",
                                   "July","August","September","October","November","December"};
    if (wday > 6) wday = 0;
    if (month > 11) month = 0;
    snprintf(buf, bufLen, "%s, %s %d", days[wday], months[month], day);
}

bool clockInitWithSeconds(uint8_t* hour, uint8_t* minute, uint8_t* second) {
#ifndef NATIVE_TEST
    struct tm timeinfo;
    if (getLocalTime(&timeinfo, 100)) {
        *hour = timeinfo.tm_hour;
        *minute = timeinfo.tm_min;
        *second = timeinfo.tm_sec;
        return true;
    }
#endif
    return false;
}
```

- [ ] **Step 5: Run tests to verify they pass**

Run: `pio test -e native -f test_native -v 2>&1 | tail -20`
Expected: All 14 tests PASS

- [ ] **Step 6: Commit**

```bash
git add src/time_utils.h src/time_utils.cpp test/test_native/test_time_utils.cpp
git commit -m "feat: add formatDate and clockInitWithSeconds for clock page"
```

---

### Task 4: Font Conversion — Outfit TTF to GFX Headers

**Files:**
- Create: `include/fonts/` directory
- Create: `include/fonts/OutfitBold72pt7b.h`
- Create: `include/fonts/OutfitBold96pt7b.h`
- Create: `include/fonts/OutfitBold28pt7b.h`
- Create: `include/fonts/OutfitRegular14pt7b.h`
- Create: `include/fonts/OutfitMedium10pt7b.h`
- Create: `include/fonts/OutfitMedium14pt7b.h`
- Create: `include/fonts/OutfitLight24pt7b.h`
- Create: `include/fonts/OutfitRegular11pt7b.h`

- [ ] **Step 1: Download Outfit font family**

```bash
mkdir -p /tmp/outfit-font
curl -sL "https://fonts.google.com/download?family=Outfit" -o /tmp/outfit-font/Outfit.zip
cd /tmp/outfit-font && unzip -o Outfit.zip
ls /tmp/outfit-font/static/
```

Expected: `Outfit-Bold.ttf`, `Outfit-Regular.ttf`, `Outfit-Medium.ttf`, `Outfit-Light.ttf` (or similar filenames in a `static/` subdirectory)

- [ ] **Step 2: Locate the `fontconvert` tool**

Adafruit GFX includes `fontconvert` as source. Build it if needed:

```bash
FONTCONVERT=$(find ~/.platformio -name fontconvert.c -path "*/Adafruit*" 2>/dev/null | head -1 | xargs dirname)
cd "$FONTCONVERT" && make
ls fontconvert
```

If there's no Makefile, compile directly:

```bash
gcc -o fontconvert fontconvert.c -lfreetype -I/opt/homebrew/include/freetype2 -L/opt/homebrew/lib
```

You may need `brew install freetype` first.

- [ ] **Step 3: Convert fonts at needed sizes**

Create the fonts directory and run conversions. Use limited glyph ranges for large sizes to save flash (32–90 covers digits, punctuation, uppercase, and degree symbol):

```bash
mkdir -p /Users/timb/Development/WaffleWeatherConsole/include/fonts

# Find the TTF files (may be in static/ or root)
BOLD=$(find /tmp/outfit-font -name "Outfit-Bold.ttf" | head -1)
REGULAR=$(find /tmp/outfit-font -name "Outfit-Regular.ttf" | head -1)
MEDIUM=$(find /tmp/outfit-font -name "Outfit-Medium.ttf" | head -1)
LIGHT=$(find /tmp/outfit-font -name "Outfit-Light.ttf" | head -1)

FONTS=/Users/timb/Development/WaffleWeatherConsole/include/fonts

# Large clock fonts — digits + colon + space + AM/PM only (32-90)
$FONTCONVERT/fontconvert "$BOLD" 72 32 90 > "$FONTS/OutfitBold72pt7b.h"
$FONTCONVERT/fontconvert "$BOLD" 96 32 90 > "$FONTS/OutfitBold96pt7b.h"

# Info strip temps
$FONTCONVERT/fontconvert "$BOLD" 28 32 126 > "$FONTS/OutfitBold28pt7b.h"

# Seconds
$FONTCONVERT/fontconvert "$LIGHT" 24 32 90 > "$FONTS/OutfitLight24pt7b.h"

# AM/PM and date
$FONTCONVERT/fontconvert "$MEDIUM" 14 32 126 > "$FONTS/OutfitMedium14pt7b.h"
$FONTCONVERT/fontconvert "$REGULAR" 14 32 126 > "$FONTS/OutfitRegular14pt7b.h"

# Labels and forecast text
$FONTCONVERT/fontconvert "$MEDIUM" 10 32 126 > "$FONTS/OutfitMedium10pt7b.h"

# Humidity / hi-lo
$FONTCONVERT/fontconvert "$REGULAR" 11 32 126 > "$FONTS/OutfitRegular11pt7b.h"
```

- [ ] **Step 4: Fix header guards**

The `fontconvert` tool doesn't add header guards. Add them to each file. Each file should wrap its contents with:

```cpp
#ifndef OUTFIT_BOLD_72PT7B_H
#define OUTFIT_BOLD_72PT7B_H
// ... generated content ...
#endif
```

Use the matching guard name for each file (e.g., `OUTFIT_REGULAR_14PT7B_H`).

- [ ] **Step 5: Verify build compiles with fonts**

Create a minimal include test — temporarily add to `src/renderer_clock.cpp` (which we'll create properly in the next task):

```cpp
#include "fonts/OutfitBold72pt7b.h"
#include "fonts/OutfitBold28pt7b.h"
```

Run: `pio run -e seeed_xiao_esp32s3 2>&1 | tail -5`
Expected: `SUCCESS` (and check flash usage hasn't exploded — should still be well under 50%)

Remove the temporary test includes.

- [ ] **Step 6: Commit**

```bash
git add include/fonts/
git commit -m "feat: add Outfit font family converted for GFX at clock page sizes"
```

---

### Task 5: Clock Page Renderer

**Files:**
- Create: `src/renderer_clock.h`
- Create: `src/renderer_clock.cpp`
- Modify: `platformio.ini`

- [ ] **Step 1: Create `src/renderer_clock.h`**

```cpp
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
                     bool staleData, uint8_t apiFailCount);

#endif
```

- [ ] **Step 2: Create `src/renderer_clock.cpp`**

```cpp
#include "renderer_clock.h"
#include "renderer.h"
#include "units.h"
#include "time_utils.h"
#include "icons.h"
#include "layout.h"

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

static void drawCentered(const char* text, int16_t x, int16_t y, int16_t w) {
    int16_t x1, y1;
    uint16_t tw, th;
    display.getTextBounds(text, 0, 0, &x1, &y1, &tw, &th);
    display.setCursor(x + (w - tw) / 2, y);
    display.print(text);
}

static void drawDegreeSmall(int16_t x, int16_t y) {
    display.drawCircle(x, y, 3, GxEPD_BLACK);
    display.drawCircle(x, y, 2, GxEPD_BLACK);
}

static const char* trendChar(int8_t trend) {
    if (trend > 0) return "^";
    if (trend < 0) return "v";
    return ">";
}

static void drawStatusIcons(bool staleData, uint8_t apiFailCount) {
    int16_t ix = SCREEN_W - 30;
    int16_t iy = 12;

    if (apiFailCount >= 3) {
        // Disconnected WiFi: X mark
        display.drawLine(ix, iy, ix + 12, iy + 10, GxEPD_BLACK);
        display.drawLine(ix + 12, iy, ix, iy + 10, GxEPD_BLACK);
    } else {
        // WiFi signal: 3 arcs
        for (int r = 4; r <= 12; r += 4) {
            for (int a = -45; a <= 45; a += 2) {
                float rad = a * 3.14159f / 180.0f;
                int16_t px = ix + 6 + (int16_t)(sinf(rad) * r);
                int16_t py = iy + 12 - (int16_t)(cosf(rad) * r);
                display.drawPixel(px, py, GxEPD_BLACK);
            }
        }
        display.fillCircle(ix + 6, iy + 12, 2, GxEPD_BLACK);
    }

    if (staleData) {
        // Warning triangle to left of WiFi
        int16_t tx = ix - 20;
        display.drawTriangle(tx + 6, iy, tx, iy + 12, tx + 12, iy + 12, GxEPD_BLACK);
        display.drawTriangle(tx + 6, iy + 1, tx + 1, iy + 12, tx + 11, iy + 12, GxEPD_BLACK);
        // Exclamation dot
        display.fillRect(tx + 5, iy + 4, 2, 4, GxEPD_BLACK);
        display.fillRect(tx + 5, iy + 9, 2, 2, GxEPD_BLACK);
    }
}

static void renderInfoColumn(int16_t x, int16_t w,
                             const char* label, float temp, float humidity,
                             int8_t trend,
                             float high, float low, bool showHiLo) {
    // Label
    display.setFont(&OutfitMedium10pt7b);
    drawCentered(label, x, CLOCK_INFO_Y + 24, w);

    // Temperature
    char tempBuf[12];
    if (temp > -998)
        snprintf(tempBuf, sizeof(tempBuf), "%.0f", temp);
    else
        snprintf(tempBuf, sizeof(tempBuf), "--");

    display.setFont(&OutfitBold28pt7b);
    int16_t x1, y1;
    uint16_t tw, th;
    display.getTextBounds(tempBuf, 0, 0, &x1, &y1, &tw, &th);

    int16_t tempX = x + (w - tw) / 2;
    int16_t tempY = CLOCK_INFO_Y + 80;
    display.setCursor(tempX, tempY);
    display.print(tempBuf);

    int16_t degX = display.getCursorX();
    drawDegreeSmall(degX + 4, tempY - th + 4);

    // Trend arrow to right of degree
    if (temp > -998) {
        display.setFont(&OutfitMedium14pt7b);
        display.setCursor(degX + 12, tempY - 8);
        display.print(trendChar(trend));
    }

    // Humidity
    char humBuf[12];
    if (humidity > -998)
        snprintf(humBuf, sizeof(humBuf), "%.0f%%", humidity);
    else
        snprintf(humBuf, sizeof(humBuf), "--%");

    display.setFont(&OutfitRegular11pt7b);
    drawCentered(humBuf, x, CLOCK_INFO_Y + 110, w);

    // High/Low
    if (showHiLo) {
        char hiloBuf[24];
        char hiBuf[8], loBuf[8];
        if (high > -998) snprintf(hiBuf, sizeof(hiBuf), "%.0f", high);
        else snprintf(hiBuf, sizeof(hiBuf), "--");
        if (low > -998) snprintf(loBuf, sizeof(loBuf), "%.0f", low);
        else snprintf(loBuf, sizeof(loBuf), "--");
        snprintf(hiloBuf, sizeof(hiloBuf), "%c%s  %c%s", 0x18, hiBuf, 0x19, loBuf);

        display.setFont(&OutfitRegular11pt7b);
        drawCentered(hiloBuf, x, CLOCK_INFO_Y + 140, w);
    }
}

void renderClockPage(uint8_t hour, uint8_t minute, uint8_t second,
                     uint8_t wday, uint8_t month, uint8_t mday,
                     bool onUSBPower, bool hasTime,
                     const WeatherObservation& obs,
                     int8_t trendIndoor, int8_t trendOutdoor,
                     uint8_t currentPage, uint8_t numPages,
                     bool staleData, uint8_t apiFailCount) {
    // --- Clock area (top) ---
    display.fillRect(0, CLOCK_AREA_Y, SCREEN_W, CLOCK_AREA_H, GxEPD_WHITE);

    // Status icons
    drawStatusIcons(staleData, apiFailCount);

    // Time
    bool pm = hour >= 12;
    uint8_t h12 = hour % 12;
    if (h12 == 0) h12 = 12;

    if (onUSBPower && hasTime) {
        // USB: HH:MM with seconds + PM stacked right
        char timeBuf[8];
        snprintf(timeBuf, sizeof(timeBuf), "%d:%02d", h12, minute);

        display.setFont(&OutfitBold72pt7b);
        int16_t x1, y1;
        uint16_t tw, th;
        display.getTextBounds(timeBuf, 0, 0, &x1, &y1, &tw, &th);

        char secBuf[4];
        snprintf(secBuf, sizeof(secBuf), "%02d", second);
        display.setFont(&OutfitLight24pt7b);
        int16_t sx1, sy1;
        uint16_t stw, sth;
        display.getTextBounds(secBuf, 0, 0, &sx1, &sy1, &stw, &sth);

        const char* ampm = pm ? "PM" : "AM";
        display.setFont(&OutfitMedium14pt7b);
        int16_t ax1, ay1;
        uint16_t atw, ath;
        display.getTextBounds(ampm, 0, 0, &ax1, &ay1, &atw, &ath);

        uint16_t suffixW = (stw > atw) ? stw : atw;
        uint16_t totalW = tw + 6 + suffixW;
        int16_t startX = (SCREEN_W - totalW) / 2;
        int16_t timeY = CLOCK_AREA_H / 2 + th / 3;

        display.setFont(&OutfitBold72pt7b);
        display.setCursor(startX, timeY);
        display.print(timeBuf);

        int16_t suffixX = startX + tw + 6;

        display.setFont(&OutfitLight24pt7b);
        display.setCursor(suffixX, timeY - th + sth + 4);
        display.print(secBuf);

        display.setFont(&OutfitMedium14pt7b);
        display.setCursor(suffixX, timeY - th + sth + ath + 12);
        display.print(ampm);
    } else {
        // Battery or no time: HH:MM PM (no seconds, bigger font)
        char timeBuf[16];
        if (hasTime)
            snprintf(timeBuf, sizeof(timeBuf), "%d:%02d %s", h12, minute, pm ? "PM" : "AM");
        else
            snprintf(timeBuf, sizeof(timeBuf), "--:--");

        display.setFont(&OutfitBold96pt7b);
        int16_t x1, y1;
        uint16_t tw, th;
        display.getTextBounds(timeBuf, 0, 0, &x1, &y1, &tw, &th);

        // If text is too wide, fall back to 72pt
        if (tw > SCREEN_W - 40) {
            display.setFont(&OutfitBold72pt7b);
            display.getTextBounds(timeBuf, 0, 0, &x1, &y1, &tw, &th);
        }

        int16_t timeY = CLOCK_AREA_H / 2 + th / 3;
        display.setCursor((SCREEN_W - tw) / 2, timeY);
        display.print(timeBuf);
    }

    // Date
    if (hasTime) {
        char dateBuf[32];
        formatDate(wday, month, mday, dateBuf, sizeof(dateBuf));
        display.setFont(&OutfitRegular14pt7b);
        drawCentered(dateBuf, 0, CLOCK_AREA_H - 40, SCREEN_W);
    }

    // Page dots
    renderPageDots(currentPage, numPages, CLOCK_AREA_H - 14);

    // --- Divider ---
    display.drawFastHLine(0, CLOCK_INFO_Y, SCREEN_W, GxEPD_BLACK);
    display.drawFastHLine(0, CLOCK_INFO_Y + 1, SCREEN_W, GxEPD_BLACK);

    // Column dividers
    display.drawFastVLine(CLOCK_COL2_X, CLOCK_INFO_Y, CLOCK_INFO_H, GxEPD_BLACK);
    display.drawFastVLine(CLOCK_COL2_X + 1, CLOCK_INFO_Y, CLOCK_INFO_H, GxEPD_BLACK);
    display.drawFastVLine(CLOCK_COL3_X, CLOCK_INFO_Y, CLOCK_INFO_H, GxEPD_BLACK);
    display.drawFastVLine(CLOCK_COL3_X + 1, CLOCK_INFO_Y, CLOCK_INFO_H, GxEPD_BLACK);

    // --- Info strip (bottom) ---
    display.fillRect(0, CLOCK_INFO_Y + 2, SCREEN_W, CLOCK_INFO_H - 2, GxEPD_WHITE);

    // Indoor column
    renderInfoColumn(CLOCK_COL1_X, CLOCK_COL_W,
                     "INDOOR", obs.temp_indoor, obs.humidity_indoor,
                     trendIndoor, -999, -999, false);

    // Zambretti center column
    if (obs.zambretti_forecast[0] != '\0') {
        WeatherIcon icon = selectIcon(obs.zambretti_forecast);
        int16_t iconX = CLOCK_COL2_X + (CLOCK_COL_W - 64) / 2;
        drawWeatherIcon(iconX, CLOCK_INFO_Y + 30, icon);

        display.setFont(&OutfitMedium10pt7b);
        drawCentered(obs.zambretti_forecast, CLOCK_COL2_X, CLOCK_INFO_Y + 120, CLOCK_COL_W);
    } else {
        display.setFont(&OutfitMedium14pt7b);
        drawCentered("--", CLOCK_COL2_X, CLOCK_INFO_Y + 80, CLOCK_COL_W);
    }

    // Outdoor column
    renderInfoColumn(CLOCK_COL3_X, SCREEN_W - CLOCK_COL3_X,
                     "OUTDOOR", obs.temp_outdoor, obs.humidity_outdoor,
                     trendOutdoor, obs.temp_high, obs.temp_low, true);
}
```

- [ ] **Step 3: Add `renderPageDots` declaration to `src/renderer.h`**

Add after the existing declarations:

```cpp
void renderPageDots(uint8_t currentPage, uint8_t numPages, int16_t y);
```

- [ ] **Step 4: Implement `renderPageDots` in `src/renderer.cpp`**

Add at the end of the file:

```cpp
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
```

- [ ] **Step 5: Exclude `renderer_clock.cpp` from native test build**

In `platformio.ini`, update the `build_src_filter` line in the `[env:native]` section:

```ini
build_src_filter = +<*> -<main.cpp> -<wifi_manager.cpp> -<api_client.cpp> -<display.cpp> -<renderer.cpp> -<renderer_clock.cpp>
```

- [ ] **Step 6: Verify build compiles**

Run: `pio run -e seeed_xiao_esp32s3 2>&1 | tail -5`
Expected: `SUCCESS`

Run: `pio test -e native -v 2>&1 | tail -10`
Expected: All tests PASS

- [ ] **Step 7: Commit**

```bash
git add src/renderer_clock.h src/renderer_clock.cpp src/renderer.h src/renderer.cpp platformio.ini
git commit -m "feat: add clock page renderer with Outfit fonts and page dots"
```

---

### Task 6: Navigation Framework & Adaptive Wake in main.cpp

**Files:**
- Modify: `src/main.cpp`

This is the largest task — it rewires the wake cycle state machine, adds battery detection, trend computation, page dispatch, and the new button behaviors.

- [ ] **Step 1: Add new includes and RTC memory variables**

At the top of `src/main.cpp`, add the include:

```cpp
#include "renderer_clock.h"
```

Add after the existing `RTC_DATA_ATTR bool hasData = false;` line:

```cpp
RTC_DATA_ATTR uint8_t currentPage = PAGE_DASHBOARD;
RTC_DATA_ATTR bool onUSBPower = false;
RTC_DATA_ATTR uint16_t lastBatteryRaw = 0;
RTC_DATA_ATTR int8_t trendOutdoor = 0;
RTC_DATA_ATTR int8_t trendIndoor = 0;
RTC_DATA_ATTR uint32_t lastFullRefresh = 0;
RTC_DATA_ATTR uint8_t clockSec = 0;
RTC_DATA_ATTR uint8_t clockWday = 0;
RTC_DATA_ATTR uint8_t clockMonth = 0;
RTC_DATA_ATTR uint8_t clockMday = 0;
RTC_DATA_ATTR float prevTempOutdoorC = -999;
RTC_DATA_ATTR float prevTempIndoorC = -999;
```

- [ ] **Step 2: Add battery read function**

Add after `getPressedButton()`:

```cpp
static void readBattery() {
    pinMode(PIN_VBAT_EN, OUTPUT);
    digitalWrite(PIN_VBAT_EN, HIGH);
    delayMicroseconds(100);
    lastBatteryRaw = analogRead(PIN_VBAT_ADC);
    digitalWrite(PIN_VBAT_EN, LOW);
    onUSBPower = (lastBatteryRaw > USB_VOLTAGE_THRESHOLD);
    Serial1.printf("Battery: ADC=%d USB=%s\n", lastBatteryRaw, onUSBPower ? "yes" : "no");
}
```

- [ ] **Step 3: Replace `isDataWake()` with elapsed-time check**

Replace the existing `isDataWake()` function:

```cpp
static bool isDataWake() {
    if (isButtonWake()) return true;
    uint32_t now = getEpochTime();
    if (now < 1000000000) return true;  // no valid time yet, always fetch
    return (now - lastDataEpoch) >= DATA_WAKE_INTERVAL_S;
}
```

- [ ] **Step 4: Add trend computation function**

Add after `readBattery()`:

```cpp
// Called BEFORE convertObservation — both newObs and cachedObs values
// are in the same unit system at this point (cachedObs was converted
// on the previous cycle, so we store raw metric in RTC for comparison).
// We use two dedicated RTC floats to hold the pre-conversion temps.

// Add these RTC vars alongside the other new ones in Step 1:
//   RTC_DATA_ATTR float prevTempOutdoorC = -999;
//   RTC_DATA_ATTR float prevTempIndoorC = -999;

static void computeTrends(const WeatherObservation& newObs) {
    if (prevTempOutdoorC > -998 && newObs.temp_outdoor > -998) {
        float diff = newObs.temp_outdoor - prevTempOutdoorC;
        if (diff > TREND_THRESHOLD_C) trendOutdoor = 1;
        else if (diff < -TREND_THRESHOLD_C) trendOutdoor = -1;
        else trendOutdoor = 0;
    } else {
        trendOutdoor = 0;
    }

    if (prevTempIndoorC > -998 && newObs.temp_indoor > -998) {
        float diff = newObs.temp_indoor - prevTempIndoorC;
        if (diff > TREND_THRESHOLD_C) trendIndoor = 1;
        else if (diff < -TREND_THRESHOLD_C) trendIndoor = -1;
        else trendIndoor = 0;
    } else {
        trendIndoor = 0;
    }

    // Store raw metric values for next comparison
    prevTempOutdoorC = newObs.temp_outdoor;
    prevTempIndoorC = newObs.temp_indoor;
}
```

- [ ] **Step 5: Update `goToSleep()` for adaptive tick rate**

Replace the existing `goToSleep()` function:

```cpp
static void goToSleep() {
    WiFi.disconnect(true);
    WiFi.mode(WIFI_OFF);
    btStop();
    Serial1.flush();

    uint64_t wakeInterval = CLOCK_WAKE_INTERVAL_US;
    if (currentPage == PAGE_CLOCK && onUSBPower) {
        wakeInterval = CLOCK_WAKE_FAST_US;
    }
    esp_sleep_enable_timer_wakeup(wakeInterval);
    Serial1.printf("Sleep: %llu us (page=%d usb=%d)\n", wakeInterval, currentPage, onUSBPower);

    uint64_t buttonMask = (1ULL << PIN_BTN_LEFT) | (1ULL << PIN_BTN_RIGHT) | (1ULL << PIN_BTN_SELECT);
    esp_sleep_enable_ext1_wakeup(buttonMask, ESP_EXT1_WAKEUP_ANY_LOW);

    esp_deep_sleep_start();
}
```

- [ ] **Step 6: Update `renderAndRefresh()` with page dispatch**

Replace the existing `renderAndRefresh()` function:

```cpp
static void renderAndRefresh(bool fullRefresh) {
    uint32_t now = getEpochTime();

    bool needsBaseline = !displayBaselineSet || fullRefresh;

    displayInit(needsBaseline);
    display.setFullWindow();
    display.fillScreen(GxEPD_WHITE);

    if (currentPage >= NUM_PAGES) currentPage = 0;

    bool stale = (lastDataEpoch > 0 && now > 0 &&
                 (now - lastDataEpoch) > STALE_DATA_THRESHOLD_S);

    if (currentPage == PAGE_DASHBOARD) {
        char updatedAgo[32];
        formatUpdatedAgo(lastDataEpoch, now, updatedAgo, sizeof(updatedAgo));

        PressureHistory displayHistory = cachedHistory;
        convertPressureHistory(displayHistory);

        bool hasTime = lastNtpSync > 0;

        if (apiFailCount >= 3 && !hasData) {
            renderPlaceholderDashboard(clockHour, clockMin, hasTime, "(offline)");
        } else {
            renderHeader(clockHour, clockMin, hasTime, updatedAgo);
            renderAllZoneBorders();
            if (hasData) {
                renderHero(cachedObs);
                renderWindCompass(cachedObs.wind_dir, cachedObs.wind_speed, cachedObs.wind_gust);
                renderBarometer(cachedObs.pressure_rel, displayHistory, lastPrevPressure);
                renderRain(cachedObs.rain_rate, cachedObs.rain_daily, cachedObs.rain_monthly);
                if (stale) renderStaleOverlay();
            }
        }
        renderPageDots(currentPage, NUM_PAGES, SCREEN_H - 10);
    } else if (currentPage == PAGE_CLOCK) {
        bool hasTime = lastNtpSync > 0;
        renderClockPage(clockHour, clockMin, clockSec,
                        clockWday, clockMonth, clockMday,
                        onUSBPower, hasTime, cachedObs,
                        trendIndoor, trendOutdoor,
                        currentPage, NUM_PAGES,
                        stale, apiFailCount);
    }

    if (needsBaseline) {
        Serial1.println("Display: full refresh (establishing baseline)");
        display.display(false);
        displayBaselineSet = true;
        lastFullRefresh = now;
    } else {
        Serial1.println("Display: partial refresh");
        display.display(true);
    }

    display.powerOff();
}
```

- [ ] **Step 7: Update `fetchData()` to include trend computation and battery read**

In `fetchData()`, add `readBattery();` as the first line of the function (before WiFi connect).

After the successful parse block where we have the new `obs` but before `convertObservation(obs)`, add:

```cpp
        computeTrends(obs);
```

- [ ] **Step 8: Update `clockInit` call to capture seconds and date fields**

Replace the `clockInit(&clockHour, &clockMin);` call in `setup()` with:

```cpp
    if (clockInitWithSeconds(&clockHour, &clockMin, &clockSec)) {
#ifndef NATIVE_TEST
        struct tm timeinfo;
        if (getLocalTime(&timeinfo, 100)) {
            clockWday = timeinfo.tm_wday;
            clockMonth = timeinfo.tm_mon;
            clockMday = timeinfo.tm_mday;
        }
#endif
    }
```

- [ ] **Step 9: Rewrite button handlers and wake logic in `setup()`**

Replace the button handling block (from `bool fullRefresh = false;` through `} else { Serial1.println("Timer: clock wake"); }`) with:

```cpp
    bool fullRefresh = false;
    bool needsFetch = false;

    if (pressedButton == PIN_BTN_LEFT) {
        currentPage = (currentPage == 0) ? (NUM_PAGES - 1) : (currentPage - 1);
        Serial1.printf("Left: page %d\n", currentPage);
        fullRefresh = true;
    } else if (pressedButton == PIN_BTN_RIGHT) {
        currentPage = (currentPage + 1) % NUM_PAGES;
        Serial1.printf("Right: page %d\n", currentPage);
        fullRefresh = true;
    } else if (pressedButton == PIN_BTN_SELECT) {
        Serial1.println("Select: data fetch + full refresh");
        lastHourlyFetch = 0;
        needsFetch = true;
        fullRefresh = true;
    } else if (isDataWake()) {
        Serial1.println("Timer: data wake");
        needsFetch = true;
        uint32_t now = getEpochTime();
        if (now > 1000000000 && lastFullRefresh > 0 &&
            (now - lastFullRefresh) >= FULL_REFRESH_INTERVAL_S) {
            fullRefresh = true;
        }
    } else {
        Serial1.println("Timer: clock wake");
    }

    if (needsFetch) {
        fetchData();
    }
```

- [ ] **Step 10: Remove old counter-based wake tracking**

Remove the `wakeCounter = (wakeCounter + 1) % DATA_WAKE_EVERY_N;` line before `goToSleep()`. The `wakeCounter` and `dataWakeCounter` RTC variables are no longer needed — they can be left in place for now (harmless) or removed.

- [ ] **Step 11: Verify build compiles**

Run: `pio run -e seeed_xiao_esp32s3 2>&1 | tail -5`
Expected: `SUCCESS`

- [ ] **Step 12: Run native tests (regression check)**

Run: `pio test -e native -v 2>&1 | tail -20`
Expected: All tests PASS

- [ ] **Step 13: Commit**

```bash
git add src/main.cpp
git commit -m "feat: add navigation framework, adaptive tick rate, and page dispatch"
```

---

### Task 7: Dashboard Page Dots & Cleanup

**Files:**
- Modify: `src/renderer.cpp`

- [ ] **Step 1: Add page dots to dashboard placeholder**

In `renderPlaceholderDashboard()`, the function currently ends by rendering the empty dashboard. The page dots are already rendered by `renderAndRefresh()` in main.cpp for the dashboard page, so no change needed here.

- [ ] **Step 2: Verify the full build and tests pass**

Run: `pio run -e seeed_xiao_esp32s3 2>&1 | tail -5`
Expected: `SUCCESS`

Run: `pio test -e native -v 2>&1 | tail -20`
Expected: All tests PASS (should be ~41 tests now)

- [ ] **Step 3: Commit if any cleanup was needed**

```bash
git add -A
git commit -m "chore: dashboard cleanup for multi-page support"
```

---

### Task 8: Integration Testing & Calibration

This task requires the physical device connected via USB.

- [ ] **Step 1: Flash and test dashboard page (page 0)**

```bash
pio run -e seeed_xiao_esp32s3 --target upload && pio device monitor
```

Verify:
- Dashboard renders as before
- Page dots appear at bottom
- Serial output shows `page=0`

- [ ] **Step 2: Test page navigation**

Press Right button → should switch to clock page (page 1). Verify:
- Large time displayed in Outfit font
- Date below time
- Indoor temp + humidity on left
- Zambretti icon + text in center
- Outdoor temp + humidity + hi/lo on right
- Page dots show second dot filled
- Serial: `Right: page 1`

Press Left button → should return to dashboard (page 0). Verify:
- Dashboard renders normally
- Serial: `Left: page 0`

Press Left again → should wrap to clock page (page 1).

- [ ] **Step 3: Test Select button**

On clock page, press Select. Verify:
- Serial shows data fetch
- Full refresh occurs
- Data updates

- [ ] **Step 4: Test adaptive tick rate**

On clock page with USB connected:
- Serial should show `Sleep: 1000000 us (page=1 usb=1)`
- Seconds should tick every second
- Display updates every second with new seconds value

Switch to dashboard page:
- Serial should show `Sleep: 60000000 us (page=0 usb=1)`

- [ ] **Step 5: Calibrate USB voltage threshold**

Read serial output for `Battery: ADC=XXXX USB=yes` while plugged in. Note the value.
Unplug USB, press a button to wake, check `Battery: ADC=XXXX USB=no`.
Adjust `USB_VOLTAGE_THRESHOLD` in `config.h` to a value between the two readings.

- [ ] **Step 6: Test battery mode on clock page**

With USB disconnected, navigate to clock page. Verify:
- No seconds shown (just `12:34 PM`)
- Larger font used
- 60-second tick interval in serial

- [ ] **Step 7: Commit calibrated threshold**

```bash
git add include/config.h include/config.h.example
git commit -m "fix: calibrate USB voltage threshold from hardware testing"
```

---

### Task 9: Final Polish & Commit

- [ ] **Step 1: Run full test suite one final time**

```bash
pio test -e native -v
```

Expected: All tests pass.

- [ ] **Step 2: Clean build from scratch**

```bash
pio run -e seeed_xiao_esp32s3 --target clean && pio run -e seeed_xiao_esp32s3
```

Expected: `SUCCESS` with reasonable flash/RAM usage.

- [ ] **Step 3: Update README.md button controls table**

Update the button controls table to reflect new navigation behavior:

```markdown
| Button | Action |
|--------|--------|
| Left | Previous page |
| Right | Next page |
| Select | Data fetch + full refresh |
```

- [ ] **Step 4: Commit**

```bash
git add README.md
git commit -m "docs: update button controls for multi-page navigation"
```
