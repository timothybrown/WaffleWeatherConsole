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
RTC_DATA_ATTR float lastPrevPressure = -999;
RTC_DATA_ATTR uint32_t lastDataEpoch = 0;

// Cached display data — used to redraw full screen on every wake
RTC_DATA_ATTR WeatherObservation cachedObs = {};
RTC_DATA_ATTR PressureHistory cachedHistory = {};
RTC_DATA_ATTR bool hasData = false;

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
    esp_sleep_enable_timer_wakeup(CLOCK_WAKE_INTERVAL_US);

    uint64_t buttonMask = (1ULL << PIN_BTN_LEFT) | (1ULL << PIN_BTN_MIDDLE) | (1ULL << PIN_BTN_RIGHT);
    esp_sleep_enable_ext1_wakeup(buttonMask, ESP_EXT1_WAKEUP_ANY_LOW);

    esp_deep_sleep_start();
}

static void renderFullScreen(bool useFullRefresh) {
    char updatedAgo[32];
    formatUpdatedAgo(lastDataEpoch, getEpochTime(), updatedAgo, sizeof(updatedAgo));

    PressureHistory displayHistory = cachedHistory;
    convertPressureHistory(displayHistory);

    displayInit(useFullRefresh);

    // setFullWindow = full refresh LUTs (double inversion, clears ghosting)
    // setPartialWindow = partial refresh LUTs (fast differential, ~450ms)
    // The paged loop (firstPage/nextPage) handles the refresh automatically — no display.display() needed
    if (useFullRefresh) {
        display.setFullWindow();
    } else {
        display.setPartialWindow(0, 0, SCREEN_W, SCREEN_H);
    }

    display.firstPage();
    do {
        display.fillScreen(GxEPD_WHITE);
        renderHeader(clockHour, clockMin, updatedAgo);
        renderAllZoneBorders();
        if (hasData) {
            renderHero(cachedObs);
            renderWindCompass(cachedObs.wind_dir, cachedObs.wind_speed, cachedObs.wind_gust);
            renderBarometer(cachedObs.pressure_rel, displayHistory, lastPrevPressure);
            renderRain(cachedObs.rain_rate, cachedObs.rain_daily, cachedObs.rain_monthly);
        }
    } while (display.nextPage());
    display.hibernate();
}

static void doClockWake() {
    clockIncrement(&clockHour, &clockMin);
    Serial1.printf("Clock wake: %02d:%02d\n", clockHour, clockMin);
    renderFullScreen(false);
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

        lastPrevPressure = hasData ? cachedObs.pressure_rel : -999;

        convertObservation(obs);
        cachedObs = obs;
        hasData = true;

        // Store prevPressure in display units for the barometer trend arrow
        if (lastPrevPressure > -998) {
            lastPrevPressure = hpaToInhg(lastPrevPressure);
        }
    } else {
        apiFailCount++;
        Serial1.printf("API failed (fail count: %d)\n", apiFailCount);
    }

    wifiDisconnect();

    uint8_t btn = getPressedButton();
    bool useFullRefresh = (btn == PIN_BTN_RIGHT) || (dataWakeCounter % FULL_REFRESH_EVERY_N == 0);
    Serial1.printf("%s refresh\n", useFullRefresh ? "Full" : "Partial");
    renderFullScreen(useFullRefresh);
    dataWakeCounter++;
}

void setup() {
    Serial1.begin(115200, SERIAL_8N1, SERIAL_RX_PIN, SERIAL_TX_PIN);
    delay(50);

    pinMode(PIN_BTN_LEFT, INPUT_PULLUP);
    pinMode(PIN_BTN_MIDDLE, INPUT_PULLUP);
    pinMode(PIN_BTN_RIGHT, INPUT_PULLUP);

    bootCount++;
    uint8_t btn = getPressedButton();
    Serial1.printf("\n=== Boot #%u | wake counter %d | btn %d ===\n", bootCount, wakeCounter, btn);

    if (btn == PIN_BTN_LEFT) {
        Serial1.println("Left button: partial refresh (no fetch)");
        clockIncrement(&clockHour, &clockMin);
        renderFullScreen(false);
    } else if (btn == PIN_BTN_MIDDLE) {
        Serial1.println("Middle button: data fetch + partial refresh");
        doDataWake();
    } else if (btn == PIN_BTN_RIGHT) {
        Serial1.println("Right button: data fetch + full refresh");
        doDataWake();
    } else if (isDataWake()) {
        doDataWake();
    } else {
        doClockWake();
    }

    wakeCounter = (wakeCounter + 1) % DATA_WAKE_EVERY_N;
    goToSleep();
}

void loop() {}
