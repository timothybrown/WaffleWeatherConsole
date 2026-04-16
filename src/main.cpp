#include <Arduino.h>
#include <WiFi.h>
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
RTC_DATA_ATTR float lastPrevPressure = -999;
RTC_DATA_ATTR uint32_t lastDataEpoch = 0;
RTC_DATA_ATTR bool displayBaselineSet = false;

// Cached display data — used to redraw full screen on every wake
RTC_DATA_ATTR WeatherObservation cachedObs = {};
RTC_DATA_ATTR PressureHistory cachedHistory = {};
RTC_DATA_ATTR bool hasData = false;

static uint8_t pressedButton = 0;

static bool isButtonWake() {
    return esp_sleep_get_wakeup_cause() == ESP_SLEEP_WAKEUP_EXT1;
}

static uint8_t getPressedButton() {
    if (!isButtonWake()) return 0;
    if (digitalRead(PIN_BTN_LEFT) == LOW) return PIN_BTN_LEFT;
    if (digitalRead(PIN_BTN_MIDDLE) == LOW) return PIN_BTN_MIDDLE;
    if (digitalRead(PIN_BTN_RIGHT) == LOW) return PIN_BTN_RIGHT;
    return 0;
}

static bool isDataWake() {
    return isButtonWake() || (wakeCounter == 0);
}

static void goToSleep() {
    WiFi.disconnect(true);
    WiFi.mode(WIFI_OFF);
    btStop();
    Serial1.flush();

    esp_sleep_enable_timer_wakeup(CLOCK_WAKE_INTERVAL_US);

    uint64_t buttonMask = (1ULL << PIN_BTN_LEFT) | (1ULL << PIN_BTN_MIDDLE) | (1ULL << PIN_BTN_RIGHT);
    esp_sleep_enable_ext1_wakeup(buttonMask, ESP_EXT1_WAKEUP_ANY_LOW);

    esp_deep_sleep_start();
}

static void renderAndRefresh(bool fullRefresh) {
    uint32_t now = getEpochTime();
    char updatedAgo[32];
    formatUpdatedAgo(lastDataEpoch, now, updatedAgo, sizeof(updatedAgo));

    PressureHistory displayHistory = cachedHistory;
    convertPressureHistory(displayHistory);

    // First boot or forced full: init(true) establishes both controller buffers
    // Subsequent boots: init(false) preserves controller SRAM (using powerOff, not hibernate)
    bool needsBaseline = !displayBaselineSet || fullRefresh;

    displayInit(needsBaseline);
    display.setFullWindow();

    display.fillScreen(GxEPD_WHITE);

    bool hasTime = lastNtpSync > 0;

    if (apiFailCount >= 3 && !hasData) {
        renderPlaceholderDashboard(clockHour, clockMin, hasTime,
            apiFailCount >= 3 ? "(offline)" : "Updated --");
    } else {
        renderHeader(clockHour, clockMin, hasTime, updatedAgo);
        renderAllZoneBorders();
        if (hasData) {
            renderHero(cachedObs);
            renderWindCompass(cachedObs.wind_dir, cachedObs.wind_speed, cachedObs.wind_gust);
            renderBarometer(cachedObs.pressure_rel, displayHistory, lastPrevPressure);
            renderRain(cachedObs.rain_rate, cachedObs.rain_daily, cachedObs.rain_monthly);

            // Stale data overlay if last fetch was >10 minutes ago
            bool stale = (lastDataEpoch > 0 && now > 0 &&
                         (now - lastDataEpoch) > STALE_DATA_THRESHOLD_S);
            if (stale) {
                renderStaleOverlay();
            }
        }
    }

    if (needsBaseline) {
        // display(false) with init(true): fills both controller buffers + one full refresh
        // After this, N2OCP copies new→old, so partial diffs will be correct
        Serial1.println("Display: full refresh (establishing baseline)");
        display.display(false);
        displayBaselineSet = true;
    } else {
        // display(true): partial differential refresh against preserved old buffer
        Serial1.println("Display: partial refresh");
        display.display(true);
    }

    // powerOff instead of hibernate — preserves controller SRAM for partial refresh
    display.powerOff();
}

static void fetchData() {
    WiFi.setSleep(true);
    if (!wifiConnect(wifiBSSID, &wifiChannel)) {
        apiFailCount++;
        Serial1.printf("WiFi failed (fail count: %d)\n", apiFailCount);
        return;
    }

    MDNS.begin("waffleweather");

    uint32_t now = getEpochTime();
    if (now - lastNtpSync > NTP_SYNC_INTERVAL_S || lastNtpSync == 0) {
        if (ntpSync()) {
            lastNtpSync = getEpochTime();
        }
    }

    String response;
    WeatherObservation obs = {};

    if (apiGetLatest(response) && parseLatestObservation(response, obs)) {
        apiFailCount = 0;
        lastDataEpoch = getEpochTime();

        String dailyResp;
        float high = -999, low = -999;
        if (apiGetDaily(dailyResp) && parseDailyHighLow(dailyResp, high, low)) {
            obs.temp_high = high;
            obs.temp_low = low;
            Serial1.printf("Daily: hi=%.1f lo=%.1f\n", high, low);
        } else {
            obs.temp_high = -999;
            obs.temp_low = -999;
        }

        uint32_t now = getEpochTime();
        bool hasValidTime = now > 1000000000;
        if (hasValidTime && (now - lastHourlyFetch > HOURLY_FETCH_INTERVAL_S || lastHourlyFetch == 0 || !hasData)) {
            String hourlyResp;
            if (apiGetHourly(hourlyResp, 12) && parseHourlyAggregates(hourlyResp, cachedHistory)) {
                Serial1.printf("Hourly: %d points fetched\n", cachedHistory.count);
                lastHourlyFetch = now;
            }
        } else if (!hasValidTime) {
            Serial1.println("Skipping hourly fetch — no valid time yet");
        }

        lastPrevPressure = hasData ? cachedObs.pressure_rel : -999;

        convertObservation(obs);
        cachedObs = obs;
        hasData = true;

        if (lastPrevPressure > -998) {
            lastPrevPressure = hpaToInhg(lastPrevPressure);
        }
    } else {
        apiFailCount++;
        Serial1.printf("API failed (fail count: %d)\n", apiFailCount);
    }

    wifiDisconnect();
}

void setup() {
    Serial1.begin(115200, SERIAL_8N1, SERIAL_RX_PIN, SERIAL_TX_PIN);
    delay(50);

    pinMode(PIN_BTN_LEFT, INPUT_PULLUP);
    pinMode(PIN_BTN_MIDDLE, INPUT_PULLUP);
    pinMode(PIN_BTN_RIGHT, INPUT_PULLUP);

    tzInit();

    bootCount++;
    pressedButton = getPressedButton();
    Serial1.printf("\n=== Boot #%u | wake %d | btn %d | baseline %d ===\n",
                   bootCount, wakeCounter, pressedButton, displayBaselineSet);

    bool fullRefresh = false;

    if (pressedButton == PIN_BTN_LEFT) {
        Serial1.println("Left: refresh");
    } else if (pressedButton == PIN_BTN_MIDDLE) {
        Serial1.println("Middle: data fetch (5min)");
        fetchData();
    } else if (pressedButton == PIN_BTN_RIGHT) {
        Serial1.println("Right: full refresh + hourly fetch (1hr)");
        lastHourlyFetch = 0;
        fetchData();
        fullRefresh = true;
    } else if (isDataWake()) {
        Serial1.println("Timer: data wake");
        fetchData();
        fullRefresh = (dataWakeCounter % FULL_REFRESH_EVERY_N == 0);
        dataWakeCounter++;
    } else {
        Serial1.println("Timer: clock wake");
    }

    clockInit(&clockHour, &clockMin);

    renderAndRefresh(fullRefresh);

    wakeCounter = (wakeCounter + 1) % DATA_WAKE_EVERY_N;
    goToSleep();
}

void loop() {}
