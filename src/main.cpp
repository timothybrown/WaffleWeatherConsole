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
RTC_DATA_ATTR uint32_t lastDataEpoch = 0;
RTC_DATA_ATTR char lastUpdatedAgo[32] = "Updated --";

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
    Serial1.printf("Clock wake: %02d:%02d\n", clockHour, clockMin);

    displayInit();

    // Fill entire buffer with white first so un-drawn areas don't cause sparkle
    display.setFullWindow();
    display.firstPage();
    do {
        display.fillScreen(GxEPD_WHITE);
        renderHeader(clockHour, clockMin, lastUpdatedAgo);
    } while (display.nextPage());

    // Now do the partial refresh of just the header area
    display.displayWindow(ZONE_HEADER_X, ZONE_HEADER_Y, ZONE_HEADER_W, ZONE_HEADER_H);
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
    Serial1.println("Data wake: connecting WiFi...");

    if (!wifiConnect(wifiBSSID, &wifiChannel)) {
        apiFailCount++;
        Serial1.printf("WiFi failed (fail count: %d)\n", apiFailCount);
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
        lastDataEpoch = getEpochTime();

        if (getEpochTime() - lastHourlyFetch > HOURLY_FETCH_INTERVAL_S || lastHourlyFetch == 0) {
            String hourlyResp;
            if (apiGetHourly(hourlyResp, 6) && parseHourlyAggregates(hourlyResp, cachedHistory)) {
                lastHourlyFetch = getEpochTime();
            }
        }

        float prevP = lastPressure;
        lastPressure = obs.pressure_rel;

        convertObservation(obs);

        // Convert a local copy -- cachedHistory in RTC must stay metric to avoid double-conversion
        PressureHistory displayHistory = cachedHistory;
        convertPressureHistory(displayHistory);

        bool doFullRefresh = isButtonWake() || (dataWakeCounter % FULL_REFRESH_EVERY_N == 0);

        if (doFullRefresh) {
            Serial1.println("Full refresh");
            displayInit(true);
            renderFullDashboard(obs, displayHistory,
                                prevP > -998 ? hpaToInhg(prevP) : -999,
                                clockHour, clockMin);
        } else {
            DirtyFlags dirty = computeDirty(obs);
            displayInit();

            if (dirty.heroTemp || dirty.heroForecast) {
                Serial1.println("Partial: hero");
                display.setPartialWindow(ZONE_HERO_X, ZONE_HERO_Y, ZONE_HERO_W, ZONE_HERO_H);
                display.firstPage();
                do { renderHero(obs); } while (display.nextPage());
            }
            if (dirty.wind) {
                Serial1.println("Partial: wind");
                display.setPartialWindow(ZONE_WIND_X, ZONE_WIND_Y, ZONE_WIND_W, ZONE_WIND_H);
                display.firstPage();
                do { renderWindCompass(obs.wind_dir, obs.wind_speed, obs.wind_gust); } while (display.nextPage());
            }
            if (dirty.barometer) {
                Serial1.println("Partial: barometer");
                display.setPartialWindow(ZONE_BARO_X, ZONE_BARO_Y, ZONE_BARO_W, ZONE_BARO_H);
                display.firstPage();
                do {
                    renderBarometer(obs.pressure_rel, displayHistory,
                                    prevP > -998 ? hpaToInhg(prevP) : -999);
                } while (display.nextPage());
            }
            if (dirty.rain) {
                Serial1.println("Partial: rain");
                display.setPartialWindow(ZONE_RAIN_X, ZONE_RAIN_Y, ZONE_RAIN_W, ZONE_RAIN_H);
                display.firstPage();
                do { renderRain(obs.rain_rate, obs.rain_daily, obs.rain_monthly); } while (display.nextPage());
            }

            // Always update header (clock + updated ago)
            char updatedAgo[32];
            formatUpdatedAgo(lastDataEpoch, getEpochTime(), updatedAgo, sizeof(updatedAgo));
            strncpy(lastUpdatedAgo, updatedAgo, sizeof(lastUpdatedAgo) - 1);
            display.setPartialWindow(ZONE_HEADER_X, ZONE_HEADER_Y, ZONE_HEADER_W, ZONE_HEADER_H);
            display.firstPage();
            do { renderHeader(clockHour, clockMin, updatedAgo); } while (display.nextPage());

            display.hibernate();
        }

        dataWakeCounter++;
    } else {
        apiFailCount++;
        Serial1.printf("API failed (fail count: %d)\n", apiFailCount);
        doClockWake();
    }

    wifiDisconnect();
}

void setup() {
    Serial1.begin(115200, SERIAL_8N1, SERIAL_RX_PIN, SERIAL_TX_PIN);
    delay(50);
    bootCount++;
    Serial1.printf("\n=== Boot #%u | wake counter %d ===\n", bootCount, wakeCounter);

    if (isDataWake()) {
        doDataWake();
    } else {
        doClockWake();
    }

    wakeCounter = (wakeCounter + 1) % DATA_WAKE_EVERY_N;
    goToSleep();
}

void loop() {}
