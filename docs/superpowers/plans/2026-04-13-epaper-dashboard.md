# WaffleWeather ePaper Dashboard Implementation Plan

> **For agentic workers:** REQUIRED SUB-SKILL: Use superpowers:subagent-driven-development (recommended) or superpowers:executing-plans to implement this plan task-by-task. Steps use checkbox (`- [ ]`) syntax for tracking.

**Goal:** Build ESP32-S3 firmware for a Seeed reTerminal E1001 that displays live weather data from a WaffleWeather backend on a 7.5" monochrome e-ink screen, with a ticking clock and 5-minute data refresh cycle.

**Architecture:** Two-tier deep sleep wake cycle — every 60s for clock update (no WiFi), every 5 min for data fetch. Layout is a hero temperature band on top, wind compass / barometer chart / rain panel below. Partial refresh for changed zones, full refresh hourly.

**Tech Stack:** PlatformIO + Arduino framework, GxEPD2, ArduinoJson v7, Adafruit GFX, ESP32-S3

**Spec:** `docs/superpowers/specs/2026-04-13-epaper-dashboard-design.md`

**Phase 0 Findings (IMPORTANT — applies to ALL tasks):**
- The E1001 uses `Serial1` (GPIO44 RX, GPIO43 TX) for USB serial, NOT the default `Serial`. Initialize as: `Serial1.begin(115200, SERIAL_8N1, 44, 43)`. Use `Serial1` everywhere instead of `Serial` for logging.
- SPI must use HSPI with explicit `selectSPI`: `SPIClass hspi(HSPI); hspi.begin(PIN_SCK, -1, PIN_MOSI, -1); display.epd2.selectSPI(hspi, SPISettings(2000000, MSBFIRST, SPI_MODE0));`
- Upload port is `/dev/cu.usbserial-21230`
- PlatformIO installed via pipx, board `seeed_xiao_esp32s3` confirmed working

---

## Phase 0: Toolchain & Hardware Verification

### Task 0.1: Install PlatformIO CLI

**Files:** None (system setup)

- [ ] **Step 1: Install PlatformIO Core CLI**

```bash
pip install platformio
```

If `pip` is not available or you prefer Homebrew:

```bash
brew install platformio
```

- [ ] **Step 2: Verify installation**

```bash
pio --version
```

Expected: `PlatformIO Core, version 6.x.x`

- [ ] **Step 3: Install ESP32 platform**

```bash
pio pkg install -g -p espressif32
```

---

### Task 0.2: Clone and Flash Community Example

**Files:** Temporary clone (outside project directory)

- [ ] **Step 1: Clone the community examples repo**

```bash
cd /tmp
git clone https://github.com/Handy4ndy/Handy-reTerminal-E1001.git
cd Handy-reTerminal-E1001
```

- [ ] **Step 2: Look at available examples**

```bash
ls -la examples/
```

Look for a Display example — it should demonstrate GxEPD2 init and basic rendering.

- [ ] **Step 3: Connect the reTerminal E1001 via USB-C and identify the serial port**

```bash
ls /dev/cu.usb*
```

Expected: A device like `/dev/cu.usbmodem*` or `/dev/cu.usbserial*`. Note this port.

- [ ] **Step 4: Flash the Display example**

Open the Display example's `platformio.ini` and verify the board is set correctly. Then:

```bash
cd examples/Display
pio run --target upload --upload-port /dev/cu.usbmodemXXXX
```

Replace the port with your actual device.

- [ ] **Step 5: Open serial monitor to verify**

```bash
pio device monitor --port /dev/cu.usbmodemXXXX --baud 115200
```

Expected: Serial output from the example. The display should show something.

---

### Task 0.3: Verify Buttons and Serial

**Files:** Temporary clone from Task 0.2

- [ ] **Step 1: Flash the Buttons example**

```bash
cd /tmp/Handy-reTerminal-E1001/examples/Buttons
pio run --target upload --upload-port /dev/cu.usbmodemXXXX
```

- [ ] **Step 2: Open serial monitor and press each button**

```bash
pio device monitor --port /dev/cu.usbmodemXXXX --baud 115200
```

Press left (GPIO5), middle (GPIO4), and right (GPIO3) buttons. Verify each registers in serial output.

- [ ] **Step 3: Clean up**

```bash
rm -rf /tmp/Handy-reTerminal-E1001
```

Hardware is verified. Toolchain works.

---

## Phase 1: Project Skeleton

### Task 1.1: Create PlatformIO Project

**Files:**
- Create: `platformio.ini`

- [ ] **Step 1: Initialize project directory**

```bash
cd /Users/timb/Development/WaffleWeatherConsole
mkdir -p src include test/native
```

- [ ] **Step 2: Create `platformio.ini`**

```ini
; WaffleWeather ePaper Console
; Seeed Studio reTerminal E1001 (ESP32-S3 + 7.5" e-ink)

[env:seeed_xiao_esp32s3]
platform = espressif32
board = seeed_xiao_esp32s3
framework = arduino
monitor_speed = 115200
lib_deps =
    zinggjm/GxEPD2@^1.6
    bblanchon/ArduinoJson@^7.3
    adafruit/Adafruit GFX Library@^1.12
    adafruit/Adafruit BusIO@^1.16

[env:native]
platform = native
test_framework = unity
lib_deps =
    bblanchon/ArduinoJson@^7.3
build_flags = -DNATIVE_TEST
```

The `native` environment lets us run unit tests for pure logic (conversions, JSON parsing, icon selection) on the host machine without flashing hardware.

- [ ] **Step 3: Verify PlatformIO recognizes the project**

```bash
pio project config
```

Expected: Shows both environments with their settings.

- [ ] **Step 4: Commit**

```bash
git init
git add platformio.ini
git commit -m "feat: initialize PlatformIO project with ESP32-S3 and native test env"
```

---

### Task 1.2: Create Config and Layout Headers

**Files:**
- Create: `include/config.h`
- Create: `include/layout.h`

- [ ] **Step 1: Create `include/config.h`**

```cpp
#ifndef CONFIG_H
#define CONFIG_H

// --- WiFi ---
#define WIFI_SSID     "YOUR_SSID"
#define WIFI_PASSWORD "YOUR_PASSWORD"
#define WIFI_TIMEOUT_MS 10000
#define WIFI_RETRIES    3

// --- API ---
#define API_BASE_URL  "http://waffleweather.local:8000"
#define API_FALLBACK_IP "192.168.1.XXX"
// #define API_KEY    "your-key-here"  // Uncomment if backend requires auth
#define API_TIMEOUT_MS 5000

// --- ePaper SPI Pins ---
#define PIN_SCK   7
#define PIN_MOSI  9
#define PIN_CS    10
#define PIN_DC    11
#define PIN_RST   12
#define PIN_BUSY  13

// --- Buttons (active-low, internal pull-up) ---
#define PIN_BTN_LEFT   5
#define PIN_BTN_MIDDLE 4
#define PIN_BTN_RIGHT  3

// --- Buzzer (future use) ---
#define PIN_BUZZER 45

// --- Timing ---
#define CLOCK_WAKE_INTERVAL_US  (60ULL * 1000000ULL)   // 60 seconds
#define DATA_WAKE_EVERY_N       5                        // every 5th wake = 5 min
#define FULL_REFRESH_EVERY_N    12                       // every 12th data wake = 1 hour
#define NTP_SYNC_INTERVAL_S     86400                    // once per day
#define HOURLY_FETCH_INTERVAL_S 3600                     // re-fetch pressure history hourly
#define STALE_DATA_THRESHOLD_S  600                      // 10 minutes

// --- Units ---
#define DEFAULT_IMPERIAL true

// --- NTP ---
#define NTP_SERVER "pool.ntp.org"
#define TZ_OFFSET_S (-18000) // Eastern Time (UTC-5), adjust for your timezone

#endif
```

- [ ] **Step 2: Create `include/layout.h`**

```cpp
#ifndef LAYOUT_H
#define LAYOUT_H

#include <cstdint>

// Screen dimensions
#define SCREEN_W 800
#define SCREEN_H 480

// --- Header ---
#define ZONE_HEADER_X 0
#define ZONE_HEADER_Y 0
#define ZONE_HEADER_W 800
#define ZONE_HEADER_H 32

// --- Hero (temp + forecast) ---
#define ZONE_HERO_X 0
#define ZONE_HERO_Y 32
#define ZONE_HERO_W 800
#define ZONE_HERO_H 170

// --- Wind Compass ---
#define ZONE_WIND_X 0
#define ZONE_WIND_Y 202
#define ZONE_WIND_W 266
#define ZONE_WIND_H 278

// --- Barometer Chart ---
#define ZONE_BARO_X 266
#define ZONE_BARO_Y 202
#define ZONE_BARO_W 288
#define ZONE_BARO_H 278

// --- Rain ---
#define ZONE_RAIN_X 554
#define ZONE_RAIN_Y 202
#define ZONE_RAIN_W 246
#define ZONE_RAIN_H 278

#endif
```

- [ ] **Step 3: Commit**

```bash
git add include/config.h include/layout.h
git commit -m "feat: add config and layout headers with pin defs and zone geometry"
```

---

### Task 1.3: Create Data Structures

**Files:**
- Create: `src/weather_data.h`

- [ ] **Step 1: Create `src/weather_data.h`**

```cpp
#ifndef WEATHER_DATA_H
#define WEATHER_DATA_H

#include <cstdint>

struct WeatherObservation {
    float temp_outdoor;
    float temp_indoor;
    float feels_like;
    float dewpoint;
    float humidity_outdoor;
    float pressure_rel;
    float wind_speed;
    float wind_gust;
    float wind_dir;
    float rain_rate;
    float rain_daily;
    float rain_monthly;
    char zambretti_forecast[64];
    char timestamp[32];
    bool valid;
};

struct HourlyPoint {
    char bucket[32];
    float pressure_rel_avg;
};

#define MAX_HOURLY_POINTS 7

struct PressureHistory {
    HourlyPoint points[MAX_HOURLY_POINTS];
    uint8_t count;
};

enum WeatherIcon : uint8_t {
    ICON_SUN = 0,
    ICON_PARTLY_CLOUDY,
    ICON_CLOUDY,
    ICON_RAIN,
    ICON_HEAVY_RAIN,
    ICON_STORM,
    ICON_COUNT
};

struct DirtyFlags {
    bool header;
    bool heroTemp;
    bool heroForecast;
    bool wind;
    bool barometer;
    bool rain;
};

#endif
```

- [ ] **Step 2: Commit**

```bash
git add src/weather_data.h
git commit -m "feat: add weather data structures"
```

---

### Task 1.4: Minimal main.cpp — Boot and Sleep

**Files:**
- Create: `src/main.cpp`

- [ ] **Step 1: Create `src/main.cpp`**

```cpp
#include <Arduino.h>
#include "config.h"
#include "weather_data.h"

RTC_DATA_ATTR uint32_t bootCount = 0;

void setup() {
    Serial.begin(115200);
    delay(100);
    bootCount++;

    Serial.printf("WaffleWeather Console - Boot #%u\n", bootCount);
    Serial.printf("Wake reason: %d\n", esp_sleep_get_wakeup_cause());
    Serial.println("Going to sleep for 10 seconds...");

    esp_sleep_enable_timer_wakeup(10 * 1000000ULL);
    esp_deep_sleep_start();
}

void loop() {
    // Never reached — deep sleep restarts from setup()
}
```

- [ ] **Step 2: Compile**

```bash
pio run -e seeed_xiao_esp32s3
```

Expected: BUILD SUCCESS

- [ ] **Step 3: Flash and verify**

```bash
pio run -e seeed_xiao_esp32s3 --target upload
pio device monitor --baud 115200
```

Expected: Boot count incrementing every 10 seconds, wake reason printed.

- [ ] **Step 4: Commit**

```bash
git add src/main.cpp
git commit -m "feat: minimal boot-sleep cycle with serial output"
```

---

## Phase 2: Connectivity

### Task 2.1: WiFi Manager

**Files:**
- Create: `src/wifi_manager.h`
- Create: `src/wifi_manager.cpp`

- [ ] **Step 1: Create `src/wifi_manager.h`**

```cpp
#ifndef WIFI_MANAGER_H
#define WIFI_MANAGER_H

#include <cstdint>

bool wifiConnect(uint8_t* bssid, int32_t* channel);
void wifiDisconnect();

#endif
```

- [ ] **Step 2: Create `src/wifi_manager.cpp`**

```cpp
#include "wifi_manager.h"
#include "config.h"
#include <WiFi.h>

bool wifiConnect(uint8_t* bssid, int32_t* channel) {
    WiFi.mode(WIFI_STA);

    bool hasCached = false;
    for (int i = 0; i < 6; i++) {
        if (bssid[i] != 0) { hasCached = true; break; }
    }

    if (hasCached && *channel > 0) {
        Serial.println("WiFi: fast reconnect with cached BSSID");
        WiFi.begin(WIFI_SSID, WIFI_PASSWORD, *channel, bssid, true);
    } else {
        Serial.println("WiFi: full scan connect");
        WiFi.begin(WIFI_SSID, WIFI_PASSWORD);
    }

    unsigned long start = millis();
    while (WiFi.status() != WL_CONNECTED) {
        if (millis() - start > WIFI_TIMEOUT_MS) {
            Serial.println("WiFi: timeout on attempt");
            WiFi.disconnect(true);
            return false;
        }
        delay(100);
    }

    memcpy(bssid, WiFi.BSSID(), 6);
    *channel = WiFi.channel();
    Serial.printf("WiFi: connected to %s (ch %ld, RSSI %d)\n",
                  WiFi.localIP().toString().c_str(), *channel, WiFi.RSSI());
    return true;
}

void wifiDisconnect() {
    WiFi.disconnect(true);
    WiFi.mode(WIFI_OFF);
}
```

- [ ] **Step 3: Wire into main.cpp for testing**

Update `src/main.cpp`:

```cpp
#include <Arduino.h>
#include "config.h"
#include "weather_data.h"
#include "wifi_manager.h"

RTC_DATA_ATTR uint32_t bootCount = 0;
RTC_DATA_ATTR uint8_t wifiBSSID[6] = {0};
RTC_DATA_ATTR int32_t wifiChannel = 0;

void setup() {
    Serial.begin(115200);
    delay(100);
    bootCount++;

    Serial.printf("WaffleWeather Console - Boot #%u\n", bootCount);

    if (wifiConnect(wifiBSSID, &wifiChannel)) {
        Serial.println("WiFi connected successfully");
        wifiDisconnect();
    } else {
        Serial.println("WiFi connection failed");
    }

    Serial.println("Sleeping 10s...");
    esp_sleep_enable_timer_wakeup(10 * 1000000ULL);
    esp_deep_sleep_start();
}

void loop() {}
```

- [ ] **Step 4: Flash and verify**

```bash
pio run -e seeed_xiao_esp32s3 --target upload
pio device monitor --baud 115200
```

Expected: First boot does full scan, subsequent boots show "fast reconnect with cached BSSID" and connect faster.

- [ ] **Step 5: Commit**

```bash
git add src/wifi_manager.h src/wifi_manager.cpp src/main.cpp
git commit -m "feat: WiFi manager with BSSID caching for fast reconnect"
```

---

### Task 2.2: Time Utilities

**Files:**
- Create: `src/time_utils.h`
- Create: `src/time_utils.cpp`

- [ ] **Step 1: Create `src/time_utils.h`**

```cpp
#ifndef TIME_UTILS_H
#define TIME_UTILS_H

#include <cstdint>

bool ntpSync();
uint32_t getEpochTime();

void clockInit(uint8_t* hour, uint8_t* minute);
void clockIncrement(uint8_t* hour, uint8_t* minute);

void formatTime(uint8_t hour, uint8_t minute, char* buf, size_t bufLen);
void formatUpdatedAgo(uint32_t observationEpoch, uint32_t nowEpoch, char* buf, size_t bufLen);

#endif
```

- [ ] **Step 2: Create `src/time_utils.cpp`**

```cpp
#include "time_utils.h"
#include "config.h"

#ifndef NATIVE_TEST
#include <WiFi.h>
#include <time.h>
#endif

bool ntpSync() {
#ifndef NATIVE_TEST
    configTime(TZ_OFFSET_S, 0, NTP_SERVER);
    struct tm timeinfo;
    if (!getLocalTime(&timeinfo, 5000)) {
        Serial.println("NTP: sync failed");
        return false;
    }
    Serial.printf("NTP: synced to %02d:%02d:%02d\n",
                  timeinfo.tm_hour, timeinfo.tm_min, timeinfo.tm_sec);
    return true;
#else
    return false;
#endif
}

uint32_t getEpochTime() {
#ifndef NATIVE_TEST
    time_t now;
    time(&now);
    return (uint32_t)now;
#else
    return 0;
#endif
}

void clockInit(uint8_t* hour, uint8_t* minute) {
#ifndef NATIVE_TEST
    struct tm timeinfo;
    if (getLocalTime(&timeinfo, 100)) {
        *hour = timeinfo.tm_hour;
        *minute = timeinfo.tm_min;
    }
#endif
}

void clockIncrement(uint8_t* hour, uint8_t* minute) {
    (*minute)++;
    if (*minute >= 60) {
        *minute = 0;
        (*hour)++;
        if (*hour >= 24) {
            *hour = 0;
        }
    }
}

void formatTime(uint8_t hour, uint8_t minute, char* buf, size_t bufLen) {
    bool pm = hour >= 12;
    uint8_t h12 = hour % 12;
    if (h12 == 0) h12 = 12;
    snprintf(buf, bufLen, "%d:%02d %s", h12, minute, pm ? "PM" : "AM");
}

void formatUpdatedAgo(uint32_t observationEpoch, uint32_t nowEpoch, char* buf, size_t bufLen) {
    if (observationEpoch == 0 || nowEpoch == 0) {
        snprintf(buf, bufLen, "Updated --");
        return;
    }
    int32_t diff = (int32_t)(nowEpoch - observationEpoch);
    if (diff < 0) diff = 0;
    if (diff < 60) {
        snprintf(buf, bufLen, "Updated <1m ago");
    } else if (diff < 3600) {
        snprintf(buf, bufLen, "Updated %dm ago", diff / 60);
    } else {
        snprintf(buf, bufLen, "Updated %dh ago", diff / 3600);
    }
}
```

- [ ] **Step 3: Create native test `test/native/test_time_utils.cpp`**

```cpp
#include <unity.h>
#include "time_utils.h"

void test_clock_increment_normal() {
    uint8_t h = 10, m = 30;
    clockIncrement(&h, &m);
    TEST_ASSERT_EQUAL(10, h);
    TEST_ASSERT_EQUAL(31, m);
}

void test_clock_increment_hour_rollover() {
    uint8_t h = 10, m = 59;
    clockIncrement(&h, &m);
    TEST_ASSERT_EQUAL(11, h);
    TEST_ASSERT_EQUAL(0, m);
}

void test_clock_increment_day_rollover() {
    uint8_t h = 23, m = 59;
    clockIncrement(&h, &m);
    TEST_ASSERT_EQUAL(0, h);
    TEST_ASSERT_EQUAL(0, m);
}

void test_format_time_am() {
    char buf[16];
    formatTime(9, 5, buf, sizeof(buf));
    TEST_ASSERT_EQUAL_STRING("9:05 AM", buf);
}

void test_format_time_pm() {
    char buf[16];
    formatTime(14, 30, buf, sizeof(buf));
    TEST_ASSERT_EQUAL_STRING("2:30 PM", buf);
}

void test_format_time_noon() {
    char buf[16];
    formatTime(12, 0, buf, sizeof(buf));
    TEST_ASSERT_EQUAL_STRING("12:00 PM", buf);
}

void test_format_time_midnight() {
    char buf[16];
    formatTime(0, 0, buf, sizeof(buf));
    TEST_ASSERT_EQUAL_STRING("12:00 AM", buf);
}

void test_format_updated_ago_seconds() {
    char buf[32];
    formatUpdatedAgo(1000, 1030, buf, sizeof(buf));
    TEST_ASSERT_EQUAL_STRING("Updated <1m ago", buf);
}

void test_format_updated_ago_minutes() {
    char buf[32];
    formatUpdatedAgo(1000, 1300, buf, sizeof(buf));
    TEST_ASSERT_EQUAL_STRING("Updated 5m ago", buf);
}

void test_format_updated_ago_hours() {
    char buf[32];
    formatUpdatedAgo(1000, 8600, buf, sizeof(buf));
    TEST_ASSERT_EQUAL_STRING("Updated 2h ago", buf);
}

void test_format_updated_ago_zero_epoch() {
    char buf[32];
    formatUpdatedAgo(0, 1000, buf, sizeof(buf));
    TEST_ASSERT_EQUAL_STRING("Updated --", buf);
}

int main() {
    UNITY_BEGIN();
    RUN_TEST(test_clock_increment_normal);
    RUN_TEST(test_clock_increment_hour_rollover);
    RUN_TEST(test_clock_increment_day_rollover);
    RUN_TEST(test_format_time_am);
    RUN_TEST(test_format_time_pm);
    RUN_TEST(test_format_time_noon);
    RUN_TEST(test_format_time_midnight);
    RUN_TEST(test_format_updated_ago_seconds);
    RUN_TEST(test_format_updated_ago_minutes);
    RUN_TEST(test_format_updated_ago_hours);
    RUN_TEST(test_format_updated_ago_zero_epoch);
    return UNITY_END();
}
```

- [ ] **Step 4: Run native tests**

```bash
pio test -e native
```

Expected: All 11 tests pass.

- [ ] **Step 5: Commit**

```bash
git add src/time_utils.h src/time_utils.cpp test/native/test_time_utils.cpp
git commit -m "feat: time utilities with NTP sync and clock management"
```

---

### Task 2.3: API Client

**Files:**
- Create: `src/api_client.h`
- Create: `src/api_client.cpp`

- [ ] **Step 1: Create `src/api_client.h`**

```cpp
#ifndef API_CLIENT_H
#define API_CLIENT_H

#include <Arduino.h>

bool apiGetLatest(String& response);
bool apiGetHourly(String& response, uint8_t hours);

#endif
```

- [ ] **Step 2: Create `src/api_client.cpp`**

```cpp
#include "api_client.h"
#include "config.h"
#include <HTTPClient.h>
#include <ESPmDNS.h>

static String resolveBaseUrl() {
    String url = API_BASE_URL;
    if (url.indexOf(".local") > 0) {
        IPAddress ip = MDNS.queryHost("waffleweather");
        if (ip != IPAddress(0, 0, 0, 0)) {
            url = "http://" + ip.toString() + ":8000";
            Serial.printf("API: mDNS resolved to %s\n", ip.toString().c_str());
        } else {
            url = "http://" + String(API_FALLBACK_IP) + ":8000";
            Serial.println("API: mDNS failed, using fallback IP");
        }
    }
    return url;
}

static bool httpGet(const String& url, String& response) {
    HTTPClient http;
    http.setTimeout(API_TIMEOUT_MS);
    http.begin(url);

#ifdef API_KEY
    http.addHeader("X-API-Key", API_KEY);
#endif

    int code = http.GET();
    if (code == HTTP_CODE_OK) {
        response = http.getString();
        http.end();
        return true;
    }

    Serial.printf("API: HTTP %d from %s\n", code, url.c_str());
    http.end();
    return false;
}

bool apiGetLatest(String& response) {
    String base = resolveBaseUrl();
    String url = base + "/api/v1/observations/latest";
    Serial.printf("API: GET %s\n", url.c_str());
    return httpGet(url, response);
}

bool apiGetHourly(String& response, uint8_t hours) {
    String base = resolveBaseUrl();

    time_t now;
    time(&now);
    time_t start = now - (hours * 3600);

    char startBuf[32], endBuf[32];
    struct tm tmStart, tmEnd;
    gmtime_r(&start, &tmStart);
    gmtime_r(&now, &tmEnd);
    strftime(startBuf, sizeof(startBuf), "%Y-%m-%dT%H:%M:%SZ", &tmStart);
    strftime(endBuf, sizeof(endBuf), "%Y-%m-%dT%H:%M:%SZ", &tmEnd);

    String url = base + "/api/v1/observations/hourly?start=" + startBuf + "&end=" + endBuf;
    Serial.printf("API: GET %s\n", url.c_str());
    return httpGet(url, response);
}
```

- [ ] **Step 3: Commit**

```bash
git add src/api_client.h src/api_client.cpp
git commit -m "feat: API client with mDNS resolution and IP fallback"
```

---

### Task 2.4: JSON Parser

**Files:**
- Create: `src/json_parser.h`
- Create: `src/json_parser.cpp`
- Create: `test/native/test_json_parser.cpp`

- [ ] **Step 1: Create `src/json_parser.h`**

```cpp
#ifndef JSON_PARSER_H
#define JSON_PARSER_H

#include "weather_data.h"

#ifdef NATIVE_TEST
#include <string>
bool parseLatestObservation(const char* json, WeatherObservation& obs);
bool parseHourlyAggregates(const char* json, PressureHistory& history);
#else
#include <Arduino.h>
bool parseLatestObservation(const String& json, WeatherObservation& obs);
bool parseHourlyAggregates(const String& json, PressureHistory& history);
#endif

#endif
```

- [ ] **Step 2: Create `src/json_parser.cpp`**

```cpp
#include "json_parser.h"
#include <ArduinoJson.h>

static float safeFloat(JsonVariant v, float fallback = 0.0f) {
    return v.is<float>() ? v.as<float>() : fallback;
}

static bool parseObservation(const char* json, WeatherObservation& obs) {
    JsonDocument doc;
    DeserializationError err = deserializeJson(doc, json);
    if (err) {
        return false;
    }

    obs.temp_outdoor = safeFloat(doc["temp_outdoor"], -999);
    obs.temp_indoor = safeFloat(doc["temp_indoor"], -999);
    obs.feels_like = safeFloat(doc["feels_like"], -999);
    obs.dewpoint = safeFloat(doc["dewpoint"], -999);
    obs.humidity_outdoor = safeFloat(doc["humidity_outdoor"], -999);
    obs.pressure_rel = safeFloat(doc["pressure_rel"], -999);
    obs.wind_speed = safeFloat(doc["wind_speed"], -999);
    obs.wind_gust = safeFloat(doc["wind_gust"], -999);
    obs.wind_dir = safeFloat(doc["wind_dir"], -999);
    obs.rain_rate = safeFloat(doc["rain_rate"], -999);
    obs.rain_daily = safeFloat(doc["rain_daily"], -999);
    obs.rain_monthly = safeFloat(doc["rain_monthly"], -999);

    const char* zambretti = doc["zambretti_forecast"];
    if (zambretti) {
        strncpy(obs.zambretti_forecast, zambretti, sizeof(obs.zambretti_forecast) - 1);
        obs.zambretti_forecast[sizeof(obs.zambretti_forecast) - 1] = '\0';
    } else {
        obs.zambretti_forecast[0] = '\0';
    }

    const char* ts = doc["timestamp"];
    if (ts) {
        strncpy(obs.timestamp, ts, sizeof(obs.timestamp) - 1);
        obs.timestamp[sizeof(obs.timestamp) - 1] = '\0';
    } else {
        obs.timestamp[0] = '\0';
    }

    obs.valid = true;
    return true;
}

static bool parseHourly(const char* json, PressureHistory& history) {
    JsonDocument doc;
    DeserializationError err = deserializeJson(doc, json);
    if (err) {
        return false;
    }

    JsonArray arr = doc.as<JsonArray>();
    history.count = 0;
    for (JsonObject obj : arr) {
        if (history.count >= MAX_HOURLY_POINTS) break;
        const char* bucket = obj["bucket"];
        if (bucket) {
            strncpy(history.points[history.count].bucket, bucket,
                    sizeof(history.points[0].bucket) - 1);
            history.points[history.count].bucket[sizeof(history.points[0].bucket) - 1] = '\0';
        }
        history.points[history.count].pressure_rel_avg = safeFloat(obj["pressure_rel_avg"]);
        history.count++;
    }
    return true;
}

#ifdef NATIVE_TEST
bool parseLatestObservation(const char* json, WeatherObservation& obs) {
    return parseObservation(json, obs);
}
bool parseHourlyAggregates(const char* json, PressureHistory& history) {
    return parseHourly(json, history);
}
#else
bool parseLatestObservation(const String& json, WeatherObservation& obs) {
    return parseObservation(json.c_str(), obs);
}
bool parseHourlyAggregates(const String& json, PressureHistory& history) {
    return parseHourly(json.c_str(), history);
}
#endif
```

- [ ] **Step 3: Create `test/native/test_json_parser.cpp`**

```cpp
#include <unity.h>
#include "json_parser.h"

static const char* LATEST_JSON = R"({
    "timestamp": "2026-04-08T16:30:00+00:00",
    "temp_outdoor": 22.5,
    "temp_indoor": 21.3,
    "dewpoint": 15.2,
    "feels_like": 22.1,
    "humidity_outdoor": 65.0,
    "pressure_rel": 1015.5,
    "wind_speed": 8.5,
    "wind_gust": 12.3,
    "wind_dir": 225.0,
    "rain_rate": 0.0,
    "rain_daily": 2.5,
    "rain_monthly": 25.0,
    "zambretti_forecast": "Settled fine"
})";

static const char* HOURLY_JSON = R"([
    {"bucket": "2026-04-08T11:00:00+00:00", "pressure_rel_avg": 1014.2},
    {"bucket": "2026-04-08T12:00:00+00:00", "pressure_rel_avg": 1014.8},
    {"bucket": "2026-04-08T13:00:00+00:00", "pressure_rel_avg": 1015.1},
    {"bucket": "2026-04-08T14:00:00+00:00", "pressure_rel_avg": 1015.3},
    {"bucket": "2026-04-08T15:00:00+00:00", "pressure_rel_avg": 1015.4},
    {"bucket": "2026-04-08T16:00:00+00:00", "pressure_rel_avg": 1015.5}
])";

void test_parse_latest_basic_fields() {
    WeatherObservation obs = {};
    TEST_ASSERT_TRUE(parseLatestObservation(LATEST_JSON, obs));
    TEST_ASSERT_TRUE(obs.valid);
    TEST_ASSERT_FLOAT_WITHIN(0.01, 22.5, obs.temp_outdoor);
    TEST_ASSERT_FLOAT_WITHIN(0.01, 21.3, obs.temp_indoor);
    TEST_ASSERT_FLOAT_WITHIN(0.01, 225.0, obs.wind_dir);
    TEST_ASSERT_EQUAL_STRING("Settled fine", obs.zambretti_forecast);
}

void test_parse_latest_null_fields() {
    const char* json = R"({"temp_outdoor": null, "wind_speed": 5.0, "zambretti_forecast": null})";
    WeatherObservation obs = {};
    TEST_ASSERT_TRUE(parseLatestObservation(json, obs));
    TEST_ASSERT_FLOAT_WITHIN(0.01, -999.0, obs.temp_outdoor);
    TEST_ASSERT_FLOAT_WITHIN(0.01, 5.0, obs.wind_speed);
    TEST_ASSERT_EQUAL_STRING("", obs.zambretti_forecast);
}

void test_parse_latest_invalid_json() {
    WeatherObservation obs = {};
    TEST_ASSERT_FALSE(parseLatestObservation("{bad json", obs));
}

void test_parse_hourly() {
    PressureHistory hist = {};
    TEST_ASSERT_TRUE(parseHourlyAggregates(HOURLY_JSON, hist));
    TEST_ASSERT_EQUAL(6, hist.count);
    TEST_ASSERT_FLOAT_WITHIN(0.01, 1014.2, hist.points[0].pressure_rel_avg);
    TEST_ASSERT_FLOAT_WITHIN(0.01, 1015.5, hist.points[5].pressure_rel_avg);
}

void test_parse_hourly_empty() {
    PressureHistory hist = {};
    TEST_ASSERT_TRUE(parseHourlyAggregates("[]", hist));
    TEST_ASSERT_EQUAL(0, hist.count);
}

int main() {
    UNITY_BEGIN();
    RUN_TEST(test_parse_latest_basic_fields);
    RUN_TEST(test_parse_latest_null_fields);
    RUN_TEST(test_parse_latest_invalid_json);
    RUN_TEST(test_parse_hourly);
    RUN_TEST(test_parse_hourly_empty);
    return UNITY_END();
}
```

- [ ] **Step 4: Run native tests**

```bash
pio test -e native
```

Expected: All JSON parser tests pass (plus the time utils tests from Task 2.2).

- [ ] **Step 5: Commit**

```bash
git add src/json_parser.h src/json_parser.cpp test/native/test_json_parser.cpp
git commit -m "feat: JSON parser for latest observation and hourly aggregates"
```

---

### Task 2.5: Serial Integration Test

**Files:**
- Modify: `src/main.cpp`

- [ ] **Step 1: Update `src/main.cpp` to fetch and print live data**

```cpp
#include <Arduino.h>
#include <ESPmDNS.h>
#include "config.h"
#include "weather_data.h"
#include "wifi_manager.h"
#include "time_utils.h"
#include "api_client.h"
#include "json_parser.h"

RTC_DATA_ATTR uint32_t bootCount = 0;
RTC_DATA_ATTR uint8_t wifiBSSID[6] = {0};
RTC_DATA_ATTR int32_t wifiChannel = 0;

void setup() {
    Serial.begin(115200);
    delay(100);
    bootCount++;

    Serial.printf("\n=== WaffleWeather Console - Boot #%u ===\n", bootCount);

    if (!wifiConnect(wifiBSSID, &wifiChannel)) {
        Serial.println("WiFi failed. Sleeping 10s...");
        esp_sleep_enable_timer_wakeup(10 * 1000000ULL);
        esp_deep_sleep_start();
    }

    MDNS.begin("waffleweather");
    ntpSync();

    String response;
    if (apiGetLatest(response)) {
        WeatherObservation obs = {};
        if (parseLatestObservation(response, obs)) {
            Serial.printf("Outdoor: %.1f C\n", obs.temp_outdoor);
            Serial.printf("Indoor:  %.1f C\n", obs.temp_indoor);
            Serial.printf("Feels:   %.1f C\n", obs.feels_like);
            Serial.printf("Wind:    %.1f km/h dir %.0f\n", obs.wind_speed, obs.wind_dir);
            Serial.printf("Pressure: %.1f hPa\n", obs.pressure_rel);
            Serial.printf("Rain:    %.1f mm/h (today %.1f mm)\n", obs.rain_rate, obs.rain_daily);
            Serial.printf("Zambretti: %s\n", obs.zambretti_forecast);
            Serial.printf("Timestamp: %s\n", obs.timestamp);
        } else {
            Serial.println("JSON parse failed for latest");
        }
    } else {
        Serial.println("API request failed for latest");
    }

    if (apiGetHourly(response, 6)) {
        PressureHistory hist = {};
        if (parseHourlyAggregates(response, hist)) {
            Serial.printf("Hourly pressure points: %d\n", hist.count);
            for (int i = 0; i < hist.count; i++) {
                Serial.printf("  %s: %.1f hPa\n",
                              hist.points[i].bucket, hist.points[i].pressure_rel_avg);
            }
        }
    }

    wifiDisconnect();

    Serial.println("Sleeping 30s...");
    esp_sleep_enable_timer_wakeup(30 * 1000000ULL);
    esp_deep_sleep_start();
}

void loop() {}
```

- [ ] **Step 2: Flash and verify**

```bash
pio run -e seeed_xiao_esp32s3 --target upload
pio device monitor --baud 115200
```

Expected: Live weather data printed to serial from your WaffleWeather backend. Verify outdoor temp, wind, pressure, Zambretti forecast, and hourly pressure points all appear with reasonable values.

- [ ] **Step 3: Commit**

```bash
git add src/main.cpp
git commit -m "feat: end-to-end connectivity test — fetch and print live weather data"
```

---

## Phase 3: Display Foundation

### Task 3.1: Unit Conversions

**Files:**
- Create: `src/units.h`
- Create: `src/units.cpp`
- Create: `test/native/test_units.cpp`

- [ ] **Step 1: Create `src/units.h`**

```cpp
#ifndef UNITS_H
#define UNITS_H

#include "weather_data.h"

float celsiusToFahrenheit(float c);
float kmhToMph(float kmh);
float hpaToInhg(float hpa);
float mmToInches(float mm);

void convertObservation(WeatherObservation& obs);
void convertPressureHistory(PressureHistory& history);

const char* tempUnit();
const char* speedUnit();
const char* pressureUnit();
const char* rainUnit();
const char* rainRateUnit();

#endif
```

- [ ] **Step 2: Create `src/units.cpp`**

```cpp
#include "units.h"
#include "config.h"

float celsiusToFahrenheit(float c) { return c * 9.0f / 5.0f + 32.0f; }
float kmhToMph(float kmh) { return kmh * 0.621371f; }
float hpaToInhg(float hpa) { return hpa * 0.02953f; }
float mmToInches(float mm) { return mm * 0.03937f; }

static bool isValid(float v) { return v > -998.0f; }

void convertObservation(WeatherObservation& obs) {
#if DEFAULT_IMPERIAL
    if (isValid(obs.temp_outdoor)) obs.temp_outdoor = celsiusToFahrenheit(obs.temp_outdoor);
    if (isValid(obs.temp_indoor))  obs.temp_indoor = celsiusToFahrenheit(obs.temp_indoor);
    if (isValid(obs.feels_like))   obs.feels_like = celsiusToFahrenheit(obs.feels_like);
    if (isValid(obs.dewpoint))     obs.dewpoint = celsiusToFahrenheit(obs.dewpoint);
    if (isValid(obs.wind_speed))   obs.wind_speed = kmhToMph(obs.wind_speed);
    if (isValid(obs.wind_gust))    obs.wind_gust = kmhToMph(obs.wind_gust);
    if (isValid(obs.pressure_rel)) obs.pressure_rel = hpaToInhg(obs.pressure_rel);
    if (isValid(obs.rain_rate))    obs.rain_rate = mmToInches(obs.rain_rate);
    if (isValid(obs.rain_daily))   obs.rain_daily = mmToInches(obs.rain_daily);
    if (isValid(obs.rain_monthly)) obs.rain_monthly = mmToInches(obs.rain_monthly);
#endif
}

void convertPressureHistory(PressureHistory& history) {
#if DEFAULT_IMPERIAL
    for (uint8_t i = 0; i < history.count; i++) {
        history.points[i].pressure_rel_avg = hpaToInhg(history.points[i].pressure_rel_avg);
    }
#endif
}

const char* tempUnit() {
#if DEFAULT_IMPERIAL
    return "\xB0""F";
#else
    return "\xB0""C";
#endif
}

const char* speedUnit() {
#if DEFAULT_IMPERIAL
    return "mph";
#else
    return "km/h";
#endif
}

const char* pressureUnit() {
#if DEFAULT_IMPERIAL
    return "inHg";
#else
    return "hPa";
#endif
}

const char* rainUnit() {
#if DEFAULT_IMPERIAL
    return "in";
#else
    return "mm";
#endif
}

const char* rainRateUnit() {
#if DEFAULT_IMPERIAL
    return "in/h";
#else
    return "mm/h";
#endif
}
```

- [ ] **Step 3: Create `test/native/test_units.cpp`**

```cpp
#include <unity.h>
#include "units.h"

void test_celsius_to_fahrenheit_freezing() {
    TEST_ASSERT_FLOAT_WITHIN(0.01, 32.0, celsiusToFahrenheit(0.0));
}

void test_celsius_to_fahrenheit_boiling() {
    TEST_ASSERT_FLOAT_WITHIN(0.01, 212.0, celsiusToFahrenheit(100.0));
}

void test_celsius_to_fahrenheit_body_temp() {
    TEST_ASSERT_FLOAT_WITHIN(0.1, 98.6, celsiusToFahrenheit(37.0));
}

void test_kmh_to_mph() {
    TEST_ASSERT_FLOAT_WITHIN(0.01, 6.21, kmhToMph(10.0));
}

void test_hpa_to_inhg() {
    TEST_ASSERT_FLOAT_WITHIN(0.001, 29.92, hpaToInhg(1013.25));
}

void test_mm_to_inches() {
    TEST_ASSERT_FLOAT_WITHIN(0.001, 1.0, mmToInches(25.4));
}

int main() {
    UNITY_BEGIN();
    RUN_TEST(test_celsius_to_fahrenheit_freezing);
    RUN_TEST(test_celsius_to_fahrenheit_boiling);
    RUN_TEST(test_celsius_to_fahrenheit_body_temp);
    RUN_TEST(test_kmh_to_mph);
    RUN_TEST(test_hpa_to_inhg);
    RUN_TEST(test_mm_to_inches);
    return UNITY_END();
}
```

- [ ] **Step 4: Run native tests**

```bash
pio test -e native
```

Expected: All unit conversion tests pass.

- [ ] **Step 5: Commit**

```bash
git add src/units.h src/units.cpp test/native/test_units.cpp
git commit -m "feat: unit conversion functions with native tests"
```

---

### Task 3.2: Display Initialization

**Files:**
- Create: `src/display.h`
- Create: `src/display.cpp`

- [ ] **Step 1: Create `src/display.h`**

```cpp
#ifndef DISPLAY_H
#define DISPLAY_H

#include <GxEPD2_BW.h>
#include <GxEPD2_750_GDEY075T7.h>
#include "config.h"
#include "layout.h"

typedef GxEPD2_BW<GxEPD2_750_GDEY075T7, GxEPD2_750_GDEY075T7::HEIGHT> Display_t;

extern Display_t display;

void displayInit();
void displayFullRefresh();
void displayPartialZone(int16_t x, int16_t y, int16_t w, int16_t h);

#endif
```

- [ ] **Step 2: Create `src/display.cpp`**

```cpp
#include "display.h"
#include <SPI.h>

Display_t display(GxEPD2_750_GDEY075T7(PIN_CS, PIN_DC, PIN_RST, PIN_BUSY));

void displayInit() {
    SPI.begin(PIN_SCK, -1, PIN_MOSI, PIN_CS);
    display.init(115200, true, 50, false);
    display.setRotation(0);
    display.setTextColor(GxEPD_BLACK);
    display.setTextWrap(false);
}

void displayFullRefresh() {
    display.display(false);
    display.hibernate();
}

void displayPartialZone(int16_t x, int16_t y, int16_t w, int16_t h) {
    display.displayWindow(x, y, w, h);
}
```

- [ ] **Step 3: Test with a simple full-screen pattern**

Update `src/main.cpp` to add display test (add after WiFi test, before sleep):

```cpp
#include "display.h"

// Inside setup(), after the API test block:
    Serial.println("Testing display...");
    displayInit();
    display.setFullWindow();
    display.firstPage();
    do {
        display.fillScreen(GxEPD_WHITE);
        display.drawRect(0, 0, SCREEN_W, SCREEN_H, GxEPD_BLACK);
        display.drawLine(0, ZONE_HEADER_H, SCREEN_W, ZONE_HEADER_H, GxEPD_BLACK);
        display.drawLine(0, ZONE_HERO_Y + ZONE_HERO_H, SCREEN_W, ZONE_HERO_Y + ZONE_HERO_H, GxEPD_BLACK);
    } while (display.nextPage());
    displayFullRefresh();
    Serial.println("Display test complete");
```

- [ ] **Step 4: Flash and verify**

```bash
pio run -e seeed_xiao_esp32s3 --target upload
```

Expected: Display shows a white screen with a border and two horizontal lines dividing header, hero, and bottom row.

- [ ] **Step 5: Commit**

```bash
git add src/display.h src/display.cpp src/main.cpp
git commit -m "feat: GxEPD2 display init with zone border test"
```

---

### Task 3.3: Header Renderer

**Files:**
- Create: `src/renderer.h`
- Create: `src/renderer.cpp`

- [ ] **Step 1: Create `src/renderer.h`**

```cpp
#ifndef RENDERER_H
#define RENDERER_H

#include "display.h"
#include "weather_data.h"

void renderHeader(uint8_t hour, uint8_t minute, const char* updatedAgo);
void renderHero(const WeatherObservation& obs);
void renderWindCompass(float dir, float speed, float gust);
void renderBarometer(float currentPressure, const PressureHistory& history, float prevPressure);
void renderRain(float rate, float daily, float monthly);
void renderAllZoneBorders();
void renderFullDashboard(const WeatherObservation& obs, const PressureHistory& history,
                         float prevPressure, uint8_t hour, uint8_t minute);

#endif
```

- [ ] **Step 2: Create `src/renderer.cpp` with header and zone borders**

```cpp
#include "renderer.h"
#include "units.h"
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
    // Placeholder — implemented in Task 4.2
}

void renderWindCompass(float dir, float speed, float gust) {
    // Placeholder — implemented in Task 4.3
}

void renderBarometer(float currentPressure, const PressureHistory& history, float prevPressure) {
    // Placeholder — implemented in Task 4.4
}

void renderRain(float rate, float daily, float monthly) {
    // Placeholder — implemented in Task 4.5
}

void renderFullDashboard(const WeatherObservation& obs, const PressureHistory& history,
                         float prevPressure, uint8_t hour, uint8_t minute) {
    char updatedAgo[32];
    // Will be computed from obs.timestamp — for now, placeholder
    snprintf(updatedAgo, sizeof(updatedAgo), "Updated --");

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
```

- [ ] **Step 3: Update main.cpp to render header with live clock**

Replace the display test block in `src/main.cpp` with:

```cpp
#include "display.h"
#include "renderer.h"
#include "units.h"

// Inside setup(), after API fetch block:
    uint8_t clockHour = 0, clockMin = 0;
    clockInit(&clockHour, &clockMin);

    WeatherObservation obs = {};
    PressureHistory hist = {};
    // (obs and hist already populated from API fetch above)

    convertObservation(obs);
    convertPressureHistory(hist);

    displayInit();
    renderFullDashboard(obs, hist, 0, clockHour, clockMin);
    Serial.println("Dashboard rendered");
```

- [ ] **Step 4: Flash and verify**

```bash
pio run -e seeed_xiao_esp32s3 --target upload
```

Expected: Header shows "WaffleWeather", current time, and "Updated --". Zone border lines visible separating the three bottom zones.

- [ ] **Step 5: Commit**

```bash
git add src/renderer.h src/renderer.cpp src/main.cpp
git commit -m "feat: header renderer and zone borders with live clock"
```

---

## Phase 4: Zone Renderers

### Task 4.1: Weather Icon Drawing

**Files:**
- Create: `src/icons.h`
- Create: `src/icons.cpp`
- Create: `test/native/test_icons.cpp`

- [ ] **Step 1: Create `src/icons.h`**

```cpp
#ifndef ICONS_H
#define ICONS_H

#include "weather_data.h"

WeatherIcon selectIcon(const char* zambretti);

#ifndef NATIVE_TEST
#include "display.h"
void drawWeatherIcon(int16_t x, int16_t y, WeatherIcon icon);
#endif

#endif
```

- [ ] **Step 2: Create `src/icons.cpp`**

```cpp
#include "icons.h"
#include <cstring>

static bool contains(const char* haystack, const char* needle) {
    return strstr(haystack, needle) != nullptr;
}

WeatherIcon selectIcon(const char* zambretti) {
    if (!zambretti || zambretti[0] == '\0') return ICON_SUN;

    if (contains(zambretti, "storm") || contains(zambretti, "violent"))
        return ICON_STORM;

    if (contains(zambretti, "wet")) return ICON_HEAVY_RAIN;
    if (contains(zambretti, "much rain")) return ICON_HEAVY_RAIN;

    if (contains(zambretti, "rain") || contains(zambretti, "shower"))
        return ICON_RAIN;

    if (contains(zambretti, "cloudy") || contains(zambretti, "overcast"))
        return ICON_CLOUDY;

    if (contains(zambretti, "less settled") || contains(zambretti, "change") ||
        contains(zambretti, "becoming"))
        return ICON_PARTLY_CLOUDY;

    return ICON_SUN;
}

#ifndef NATIVE_TEST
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
        // Lightning bolt
        display.fillTriangle(cx - 2, cy + 4, cx + 6, cy + 4, cx + 2, cy + 14, GxEPD_BLACK);
        display.fillTriangle(cx - 4, cy + 12, cx + 4, cy + 12, cx, cy + 24, GxEPD_BLACK);
        break;

    default:
        break;
    }
}
#endif
```

- [ ] **Step 3: Create `test/native/test_icons.cpp`**

```cpp
#include <unity.h>
#include "icons.h"

void test_icon_sun_fine() {
    TEST_ASSERT_EQUAL(ICON_SUN, selectIcon("Settled fine"));
}

void test_icon_sun_fair() {
    TEST_ASSERT_EQUAL(ICON_SUN, selectIcon("Fine weather"));
}

void test_icon_partly_cloudy_change() {
    TEST_ASSERT_EQUAL(ICON_PARTLY_CLOUDY, selectIcon("Becoming less settled"));
}

void test_icon_cloudy() {
    TEST_ASSERT_EQUAL(ICON_CLOUDY, selectIcon("Fairly cloudy, improving"));
}

void test_icon_rain() {
    TEST_ASSERT_EQUAL(ICON_RAIN, selectIcon("Rain at times, worse later"));
}

void test_icon_heavy_rain() {
    TEST_ASSERT_EQUAL(ICON_HEAVY_RAIN, selectIcon("Changeable, much rain"));
}

void test_icon_storm() {
    TEST_ASSERT_EQUAL(ICON_STORM, selectIcon("Stormy, much rain"));
}

void test_icon_storm_violent() {
    TEST_ASSERT_EQUAL(ICON_STORM, selectIcon("Very unsettled, violent storms"));
}

void test_icon_empty_string() {
    TEST_ASSERT_EQUAL(ICON_SUN, selectIcon(""));
}

void test_icon_null() {
    TEST_ASSERT_EQUAL(ICON_SUN, selectIcon(nullptr));
}

void test_icon_unknown_text() {
    TEST_ASSERT_EQUAL(ICON_SUN, selectIcon("Something unexpected"));
}

int main() {
    UNITY_BEGIN();
    RUN_TEST(test_icon_sun_fine);
    RUN_TEST(test_icon_sun_fair);
    RUN_TEST(test_icon_partly_cloudy_change);
    RUN_TEST(test_icon_cloudy);
    RUN_TEST(test_icon_rain);
    RUN_TEST(test_icon_heavy_rain);
    RUN_TEST(test_icon_storm);
    RUN_TEST(test_icon_storm_violent);
    RUN_TEST(test_icon_empty_string);
    RUN_TEST(test_icon_null);
    RUN_TEST(test_icon_unknown_text);
    return UNITY_END();
}
```

- [ ] **Step 4: Run native tests**

```bash
pio test -e native
```

Expected: All 11 icon selection tests pass.

- [ ] **Step 5: Commit**

```bash
git add src/icons.h src/icons.cpp test/native/test_icons.cpp
git commit -m "feat: weather icon selection and procedural drawing"
```

---

### Task 4.2: Hero Zone Renderer

**Files:**
- Modify: `src/renderer.cpp`

- [ ] **Step 1: Implement `renderHero` in `src/renderer.cpp`**

Replace the placeholder `renderHero`:

```cpp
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
```

Add `#include "icons.h"` at the top of `renderer.cpp`.

- [ ] **Step 2: Flash and verify**

```bash
pio run -e seeed_xiao_esp32s3 --target upload
```

Expected: Hero zone shows large outdoor temperature, small indoor temp below it, secondary values (feels/dew/hum) on a third line, and the Zambretti forecast icon + text on the right.

- [ ] **Step 3: Commit**

```bash
git add src/renderer.cpp
git commit -m "feat: hero zone renderer with temp, indoor, secondaries, forecast"
```

---

### Task 4.3: Wind Compass Renderer

**Files:**
- Modify: `src/renderer.cpp`

- [ ] **Step 1: Implement `renderWindCompass` in `src/renderer.cpp`**

Replace the placeholder:

```cpp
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
```

- [ ] **Step 2: Flash and verify**

```bash
pio run -e seeed_xiao_esp32s3 --target upload
```

Expected: Wind compass shows outer ring, tick marks, cardinal/intercardinal labels, direction dot at current bearing, speed in center, gust below.

- [ ] **Step 3: Commit**

```bash
git add src/renderer.cpp
git commit -m "feat: wind compass renderer with direction dot and speed"
```

---

### Task 4.4: Barometer Chart Renderer

**Files:**
- Modify: `src/renderer.cpp`

- [ ] **Step 1: Implement `renderBarometer` in `src/renderer.cpp`**

Replace the placeholder:

```cpp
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

    if (history.count < 2) {
        display.setFont(&FreeSans9pt7b);
        display.setCursor(chartX + 20, chartY + chartH / 2);
        display.print("Waiting for data...");
    } else {
        // Find min/max
        float minP = history.points[0].pressure_rel_avg;
        float maxP = minP;
        for (uint8_t i = 1; i < history.count; i++) {
            if (history.points[i].pressure_rel_avg < minP) minP = history.points[i].pressure_rel_avg;
            if (history.points[i].pressure_rel_avg > maxP) maxP = history.points[i].pressure_rel_avg;
        }
        if (currentPressure > -998) {
            if (currentPressure < minP) minP = currentPressure;
            if (currentPressure > maxP) maxP = currentPressure;
        }
        minP -= 1.0f;
        maxP += 1.0f;
        float range = maxP - minP;
        if (range < 0.1f) range = 0.1f;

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
        display.print("6h");
        display.setCursor(chartX + chartW - 18, chartY + chartH + 4);
        display.print("now");

        // Plot dots and lines
        int16_t prevX = -1, prevY = -1;
        for (uint8_t i = 0; i < history.count; i++) {
            float xFrac = (float)i / (float)(history.count - 1);
            int16_t px = chartX + (int16_t)(xFrac * chartW);
            float yFrac = (history.points[i].pressure_rel_avg - minP) / range;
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

    // Current value + trend arrow below chart
    display.setFont(&FreeSansBold12pt7b);
    char valBuf[24];
    if (currentPressure > -998) {
        snprintf(valBuf, sizeof(valBuf), "%.1f %s", currentPressure, pressureUnit());
    } else {
        snprintf(valBuf, sizeof(valBuf), "-- %s", pressureUnit());
    }
    display.setCursor(zx + 20, zy + ZONE_BARO_H - 30);
    display.print(valBuf);

    // Trend arrow
    if (prevPressure > -998 && currentPressure > -998) {
        float diff = currentPressure - prevPressure;
        const char* arrow;
        if (diff > 0.03f) arrow = " ^";       // rising (0.03 inHg ~ 1 hPa)
        else if (diff < -0.03f) arrow = " v";  // falling
        else arrow = " >";                      // steady
        display.print(arrow);
    }
}
```

- [ ] **Step 2: Flash and verify**

```bash
pio run -e seeed_xiao_esp32s3 --target upload
```

Expected: Barometer zone shows "BAROMETER" label, 6h chart with dots and lines, Y-axis labels, current value with trend arrow. If fewer than 2 hourly points available, shows "Waiting for data..." instead.

- [ ] **Step 3: Commit**

```bash
git add src/renderer.cpp
git commit -m "feat: barometer chart renderer with 6h history and trend arrow"
```

---

### Task 4.5: Rain Zone Renderer

**Files:**
- Modify: `src/renderer.cpp`

- [ ] **Step 1: Implement `renderRain` in `src/renderer.cpp`**

Replace the placeholder:

```cpp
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
```

- [ ] **Step 2: Flash and verify**

```bash
pio run -e seeed_xiao_esp32s3 --target upload
```

Expected: Rain zone shows "RAIN" label, current rate in large font, daily and monthly totals. If rain rate > 0, zone has a thicker border.

- [ ] **Step 3: Update `renderFullDashboard` to wire in `formatUpdatedAgo`**

In `src/renderer.cpp`, update `renderFullDashboard`:

```cpp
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
```

Add `#include "time_utils.h"` at the top of `renderer.cpp`.

- [ ] **Step 4: Flash full dashboard and verify**

```bash
pio run -e seeed_xiao_esp32s3 --target upload
```

Expected: Complete dashboard with all zones rendering live data — hero temp, wind compass, barometer chart, rain.

- [ ] **Step 5: Commit**

```bash
git add src/renderer.cpp
git commit -m "feat: rain zone renderer, complete dashboard with all zones"
```

---

## Phase 5: Wake Cycle & Refresh

### Task 5.1: RTC Memory and Wake Decision Logic

**Files:**
- Modify: `src/main.cpp`

- [ ] **Step 1: Rewrite `src/main.cpp` with full RTC memory and wake logic**

```cpp
#include <Arduino.h>
#include <ESPmDNS.h>
#include "config.h"
#include "weather_data.h"
#include "wifi_manager.h"
#include "time_utils.h"
#include "api_client.h"
#include "json_parser.h"
#include "display.h"
#include "renderer.h"
#include "units.h"

// --- RTC Memory (survives deep sleep) ---
RTC_DATA_ATTR uint32_t bootCount = 0;
RTC_DATA_ATTR uint8_t wakeCounter = 0;
RTC_DATA_ATTR uint8_t dataWakeCounter = 0;
RTC_DATA_ATTR uint8_t clockHour = 0;
RTC_DATA_ATTR uint8_t clockMin = 0;
RTC_DATA_ATTR uint32_t lastNtpSync = 0;
RTC_DATA_ATTR uint32_t lastHourlyFetch = 0;
RTC_DATA_ATTR uint8_t apiFailCount = 0;
RTC_DATA_ATTR uint8_t wifiBSSID[6] = {0};
RTC_DATA_ATTR int32_t wifiChannel = 0;
RTC_DATA_ATTR float lastPressure = -999;

// Cached data for dirty detection
RTC_DATA_ATTR int16_t lastTempOutdoor10 = 0;
RTC_DATA_ATTR int16_t lastTempIndoor10 = 0;
RTC_DATA_ATTR int16_t lastWindSpeed10 = 0;
RTC_DATA_ATTR int16_t lastWindDir = 0;
RTC_DATA_ATTR int16_t lastPressure10 = 0;
RTC_DATA_ATTR int16_t lastRainRate100 = 0;
RTC_DATA_ATTR int16_t lastRainDaily100 = 0;
RTC_DATA_ATTR char lastZambretti[64] = {0};

// Cached pressure history for rendering between hourly fetches
RTC_DATA_ATTR PressureHistory cachedHistory = {};

static bool isButtonWake() {
    return esp_sleep_get_wakeup_cause() == ESP_SLEEP_WAKEUP_EXT1;
}

static bool isDataWake() {
    return isButtonWake() || (wakeCounter == 0);
}

static void goToSleep() {
    esp_sleep_enable_timer_wakeup(CLOCK_WAKE_INTERVAL_US);

    uint64_t buttonMask = (1ULL << PIN_BTN_LEFT) | (1ULL << PIN_BTN_MIDDLE) | (1ULL << PIN_BTN_RIGHT);
    esp_sleep_enable_ext1_wakeup(buttonMask, ESP_EXT1_WAKEUP_ANY_LOW);

    esp_deep_sleep_start();
}

static void doClockWake() {
    clockIncrement(&clockHour, &clockMin);
    Serial.printf("Clock wake: %02d:%02d\n", clockHour, clockMin);

    displayInit();

    char timeBuf[16];
    formatTime(clockHour, clockMin, timeBuf, sizeof(timeBuf));

    display.setPartialWindow(ZONE_HEADER_X, ZONE_HEADER_Y, ZONE_HEADER_W, ZONE_HEADER_H);
    display.firstPage();
    do {
        renderHeader(clockHour, clockMin, "");
    } while (display.nextPage());
    display.hibernate();
}

static DirtyFlags computeDirty(const WeatherObservation& obs) {
    DirtyFlags flags = {};
    flags.header = true;

    int16_t t10 = (int16_t)(obs.temp_outdoor * 10);
    int16_t ti10 = (int16_t)(obs.temp_indoor * 10);
    if (t10 != lastTempOutdoor10 || ti10 != lastTempIndoor10) flags.heroTemp = true;
    lastTempOutdoor10 = t10;
    lastTempIndoor10 = ti10;

    if (strcmp(obs.zambretti_forecast, lastZambretti) != 0) flags.heroForecast = true;
    strncpy(lastZambretti, obs.zambretti_forecast, sizeof(lastZambretti) - 1);

    int16_t ws10 = (int16_t)(obs.wind_speed * 10);
    int16_t wd = (int16_t)obs.wind_dir;
    if (ws10 != lastWindSpeed10 || wd != lastWindDir) flags.wind = true;
    lastWindSpeed10 = ws10;
    lastWindDir = wd;

    int16_t p10 = (int16_t)(obs.pressure_rel * 10);
    if (p10 != lastPressure10) flags.barometer = true;
    lastPressure10 = p10;

    int16_t rr100 = (int16_t)(obs.rain_rate * 100);
    int16_t rd100 = (int16_t)(obs.rain_daily * 100);
    if (rr100 != lastRainRate100 || rd100 != lastRainDaily100) flags.rain = true;
    lastRainRate100 = rr100;
    lastRainDaily100 = rd100;

    return flags;
}

static void doDataWake() {
    Serial.println("Data wake: connecting WiFi...");

    if (!wifiConnect(wifiBSSID, &wifiChannel)) {
        apiFailCount++;
        Serial.printf("WiFi failed (fail count: %d)\n", apiFailCount);
        doClockWake();
        return;
    }

    MDNS.begin("waffleweather");

    uint32_t now = getEpochTime();
    if (now - lastNtpSync > NTP_SYNC_INTERVAL_S || lastNtpSync == 0) {
        if (ntpSync()) {
            lastNtpSync = getEpochTime();
            clockInit(&clockHour, &clockMin);
        }
    }

    String response;
    WeatherObservation obs = {};

    if (apiGetLatest(response) && parseLatestObservation(response, obs)) {
        apiFailCount = 0;

        if (getEpochTime() - lastHourlyFetch > HOURLY_FETCH_INTERVAL_S || lastHourlyFetch == 0) {
            String hourlyResp;
            if (apiGetHourly(hourlyResp, 6) && parseHourlyAggregates(hourlyResp, cachedHistory)) {
                lastHourlyFetch = getEpochTime();
            }
        }

        float prevP = lastPressure;
        lastPressure = obs.pressure_rel;

        convertObservation(obs);

        // Convert a local copy — cachedHistory in RTC must stay metric to avoid double-conversion
        PressureHistory displayHistory = cachedHistory;
        convertPressureHistory(displayHistory);

        bool doFullRefresh = isButtonWake() || (dataWakeCounter % FULL_REFRESH_EVERY_N == 0);

        if (doFullRefresh) {
            displayInit();
            renderFullDashboard(obs, displayHistory,
                                prevP > -998 ? hpaToInhg(prevP) : -999,
                                clockHour, clockMin);
        } else {
            DirtyFlags dirty = computeDirty(obs);
            displayInit();

            if (dirty.heroTemp || dirty.heroForecast) {
                display.setPartialWindow(ZONE_HERO_X, ZONE_HERO_Y, ZONE_HERO_W, ZONE_HERO_H);
                display.firstPage();
                do { renderHero(obs); } while (display.nextPage());
            }
            if (dirty.wind) {
                display.setPartialWindow(ZONE_WIND_X, ZONE_WIND_Y, ZONE_WIND_W, ZONE_WIND_H);
                display.firstPage();
                do { renderWindCompass(obs.wind_dir, obs.wind_speed, obs.wind_gust); } while (display.nextPage());
            }
            if (dirty.barometer) {
                display.setPartialWindow(ZONE_BARO_X, ZONE_BARO_Y, ZONE_BARO_W, ZONE_BARO_H);
                display.firstPage();
                do {
                    renderBarometer(obs.pressure_rel, displayHistory,
                                    prevP > -998 ? hpaToInhg(prevP) : -999);
                } while (display.nextPage());
            }
            if (dirty.rain) {
                display.setPartialWindow(ZONE_RAIN_X, ZONE_RAIN_Y, ZONE_RAIN_W, ZONE_RAIN_H);
                display.firstPage();
                do { renderRain(obs.rain_rate, obs.rain_daily, obs.rain_monthly); } while (display.nextPage());
            }

            display.setPartialWindow(ZONE_HEADER_X, ZONE_HEADER_Y, ZONE_HEADER_W, ZONE_HEADER_H);
            char updatedAgo[32];
            formatUpdatedAgo(0, getEpochTime(), updatedAgo, sizeof(updatedAgo));
            display.firstPage();
            do { renderHeader(clockHour, clockMin, updatedAgo); } while (display.nextPage());

            display.hibernate();
        }

        dataWakeCounter++;
    } else {
        apiFailCount++;
        Serial.printf("API failed (fail count: %d)\n", apiFailCount);
        doClockWake();
    }

    wifiDisconnect();
}

void setup() {
    Serial.begin(115200);
    delay(50);
    bootCount++;
    Serial.printf("\n=== Boot #%u | wake counter %d ===\n", bootCount, wakeCounter);

    if (isDataWake()) {
        doDataWake();
    } else {
        doClockWake();
    }

    wakeCounter = (wakeCounter + 1) % DATA_WAKE_EVERY_N;
    goToSleep();
}

void loop() {}
```

- [ ] **Step 2: Flash and verify**

```bash
pio run -e seeed_xiao_esp32s3 --target upload
pio device monitor --baud 115200
```

Expected: Serial shows alternating "Clock wake" (4 times) and "Data wake" (1 time) in a 5-cycle pattern. Display updates clock every 60 seconds and fetches/renders data every 5 minutes.

- [ ] **Step 3: Commit**

```bash
git add src/main.cpp
git commit -m "feat: two-tier wake cycle with clock and data wakes"
```

---

### Task 5.2: Button Wake Integration

**Files:**
- Modify: `src/main.cpp`

Button wake is already handled in Task 5.1 — `isButtonWake()` triggers `doDataWake()` which does a full refresh. This task verifies it works.

- [ ] **Step 1: Flash and test buttons**

```bash
pio run -e seeed_xiao_esp32s3 --target upload
pio device monitor --baud 115200
```

Let the device go to sleep. Press the middle button.

Expected: Serial shows "Data wake: connecting WiFi..." immediately. Display does a full refresh with fresh data. Left and right buttons also wake but trigger data wake (all buttons are wired to `ext1` mask).

- [ ] **Step 2: Verify in serial that button wake is detected**

Expected serial output when middle button is pressed:
```
=== Boot #X | wake counter Y ===
Data wake: connecting WiFi...
WiFi: fast reconnect with cached BSSID
...
```

The wake reason should be `ESP_SLEEP_WAKEUP_EXT1` (value 3).

- [ ] **Step 3: Commit (if any tweaks were needed)**

```bash
git add src/main.cpp
git commit -m "feat: verify button wake triggers full data refresh"
```

---

## Phase 6: Polish

### Task 6.1: Error State Rendering

**Files:**
- Modify: `src/renderer.cpp`
- Modify: `src/renderer.h`

- [ ] **Step 1: Add error rendering functions to `src/renderer.h`**

```cpp
void renderErrorHeader(uint8_t hour, uint8_t minute, const char* errorMsg);
void renderPlaceholderDashboard(uint8_t hour, uint8_t minute, const char* errorMsg);
```

- [ ] **Step 2: Implement in `src/renderer.cpp`**

```cpp
void renderErrorHeader(uint8_t hour, uint8_t minute, const char* errorMsg) {
    display.fillRect(ZONE_HEADER_X, ZONE_HEADER_Y, ZONE_HEADER_W, ZONE_HEADER_H, GxEPD_WHITE);
    display.drawFastHLine(0, ZONE_HEADER_H - 1, SCREEN_W, GxEPD_BLACK);

    display.setFont(&FreeSansBold9pt7b);
    display.setCursor(8, ZONE_HEADER_Y + 22);
    display.print("WaffleWeather");

    char timeBuf[16];
    formatTime(hour, minute, timeBuf, sizeof(timeBuf));
    drawCenteredText(timeBuf, 0, ZONE_HEADER_Y + 22, SCREEN_W);

    display.setFont(&FreeSans9pt7b);
    drawRightAligned(errorMsg, 0, ZONE_HEADER_Y + 22, SCREEN_W);
}

void renderPlaceholderDashboard(uint8_t hour, uint8_t minute, const char* errorMsg) {
    WeatherObservation empty = {};
    empty.temp_outdoor = -999;
    empty.temp_indoor = -999;
    empty.feels_like = -999;
    empty.dewpoint = -999;
    empty.humidity_outdoor = -999;
    empty.pressure_rel = -999;
    empty.wind_speed = -999;
    empty.wind_gust = -999;
    empty.wind_dir = -999;
    empty.rain_rate = -999;
    empty.rain_daily = -999;
    empty.rain_monthly = -999;
    empty.zambretti_forecast[0] = '\0';

    PressureHistory emptyHist = {};

    display.setFullWindow();
    display.firstPage();
    do {
        display.fillScreen(GxEPD_WHITE);
        renderErrorHeader(hour, minute, errorMsg);
        renderAllZoneBorders();
        renderHero(empty);
        renderWindCompass(-999, -999, -999);
        renderBarometer(-999, emptyHist, -999);
        renderRain(-999, -999, -999);
    } while (display.nextPage());
    displayFullRefresh();
}
```

- [ ] **Step 3: Wire error states into `main.cpp`**

In `doDataWake()`, update the WiFi failure block:

```cpp
    if (!wifiConnect(wifiBSSID, &wifiChannel)) {
        apiFailCount++;
        Serial.printf("WiFi failed (fail count: %d)\n", apiFailCount);
        if (apiFailCount >= 3) {
            displayInit();
            renderPlaceholderDashboard(clockHour, clockMin, "WiFi Error");
        } else {
            doClockWake();
        }
        return;
    }
```

And the API failure block:

```cpp
    } else {
        apiFailCount++;
        Serial.printf("API failed (fail count: %d)\n", apiFailCount);
        if (apiFailCount >= 3) {
            displayInit();
            renderPlaceholderDashboard(clockHour, clockMin, "(offline)");
        } else {
            doClockWake();
        }
    }
```

- [ ] **Step 4: Flash and verify**

Temporarily change `API_BASE_URL` to an invalid host, flash, and verify the display shows "--" placeholders and "WiFi Error" or "(offline)" in the header after 3 failures. Then restore the correct URL.

- [ ] **Step 5: Commit**

```bash
git add src/renderer.h src/renderer.cpp src/main.cpp
git commit -m "feat: error state rendering with placeholder dashboard"
```

---

### Task 6.2: Stale Data Indicator

**Files:**
- Modify: `src/renderer.cpp`

- [ ] **Step 1: Add stale border helper to `src/renderer.cpp`**

```cpp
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
```

- [ ] **Step 2: Add `stale` parameter to `renderFullDashboard`**

Update the signature in both `renderer.h` and `renderer.cpp`:

```cpp
void renderFullDashboard(const WeatherObservation& obs, const PressureHistory& history,
                         float prevPressure, uint8_t hour, uint8_t minute, bool stale);
```

In the implementation, after rendering all zones:

```cpp
    if (stale) {
        drawDashedRect(ZONE_HERO_X + 2, ZONE_HERO_Y + 2, ZONE_HERO_W - 4, ZONE_HERO_H - 4);
        display.setFont(&FreeSans9pt7b);
        display.setCursor(ZONE_HERO_X + ZONE_HERO_W - 80, ZONE_HERO_Y + ZONE_HERO_H - 10);
        display.print("(stale)");
    }
```

- [ ] **Step 3: Compute staleness in `main.cpp`**

In `doDataWake()`, after parsing the observation:

```cpp
        uint32_t now = getEpochTime();
        bool stale = (now - lastDataTimestamp) > STALE_DATA_THRESHOLD_S && lastDataTimestamp > 0;
```

Add `RTC_DATA_ATTR uint32_t lastDataTimestamp = 0;` to the RTC memory section, and set it when data arrives:

```cpp
        lastDataTimestamp = getEpochTime();
```

Pass `stale` to `renderFullDashboard`.

- [ ] **Step 4: Commit**

```bash
git add src/renderer.h src/renderer.cpp src/main.cpp
git commit -m "feat: stale data indicator with dashed borders"
```

---

### Task 6.3: Power Optimization

**Files:**
- Modify: `src/main.cpp`

- [ ] **Step 1: Add WiFi power optimizations**

At the top of `doDataWake()`, before WiFi connect:

```cpp
    WiFi.setSleep(true);
    btStop();
```

- [ ] **Step 2: Add ADC/peripheral shutdown before sleep**

In `goToSleep()`, before `esp_deep_sleep_start()`:

```cpp
    display.hibernate();
    WiFi.disconnect(true);
    WiFi.mode(WIFI_OFF);
    Serial.flush();
```

- [ ] **Step 3: Flash and verify power behavior**

```bash
pio run -e seeed_xiao_esp32s3 --target upload
pio device monitor --baud 115200
```

Verify the device still cycles correctly. If you have a USB power meter, check current draw:
- Deep sleep: should be < 1mA
- Clock wake: brief spike, no WiFi radio
- Data wake: WiFi radio spike, then back to sleep

- [ ] **Step 4: Commit**

```bash
git add src/main.cpp
git commit -m "feat: power optimization — disable BT, WiFi sleep, hibernate display"
```

---

## Final Verification

After all phases are complete, do a full end-to-end test:

1. Flash the final firmware
2. Let it run for 10+ minutes and verify:
   - Clock ticks every 60 seconds
   - Data refreshes every 5 minutes with live values
   - Full refresh occurs after ~1 hour (or press middle button)
   - All zones render correctly with your actual weather data
   - Error handling works when backend is unreachable
3. Walk away and come back — the display should still be showing current data
