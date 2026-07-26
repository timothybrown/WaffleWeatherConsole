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
#include "renderer_clock.h"
#include "units.h"
#include "power.h"
#include "weather_values.h"

// --- RTC Memory (survives deep sleep) ---
RTC_DATA_ATTR uint32_t bootCount = 0;
RTC_DATA_ATTR uint8_t clockHour = 0;
RTC_DATA_ATTR uint8_t clockMin = 0;
RTC_DATA_ATTR uint32_t lastNtpSync = 0;
RTC_DATA_ATTR uint32_t lastHourlyFetch = 0;
RTC_DATA_ATTR uint8_t apiFailCount = 0;
RTC_DATA_ATTR uint8_t wifiBSSID[6] = {0};
RTC_DATA_ATTR int32_t wifiChannel = 0;
RTC_DATA_ATTR float lastPrevPressure = WEATHER_INVALID;
RTC_DATA_ATTR uint32_t lastDataEpoch = 0;
RTC_DATA_ATTR bool displayBaselineSet = false;

// Cached display data — used to redraw full screen on every wake
RTC_DATA_ATTR WeatherObservation cachedObs = {};
RTC_DATA_ATTR PressureHistory cachedHistory = {};
RTC_DATA_ATTR bool hasData = false;
RTC_DATA_ATTR uint8_t currentPage = PAGE_DASHBOARD;
RTC_DATA_ATTR bool onUSBPower = false;
RTC_DATA_ATTR uint16_t lastBatteryRaw = 0;
RTC_DATA_ATTR int8_t trendOutdoor = 0;
RTC_DATA_ATTR int8_t trendIndoor = 0;
RTC_DATA_ATTR uint32_t lastFullRefresh = 0;
RTC_DATA_ATTR uint8_t clockWday = 0;
RTC_DATA_ATTR uint8_t clockMonth = 0;
RTC_DATA_ATTR uint8_t clockMday = 0;
RTC_DATA_ATTR float prevTempOutdoorC = WEATHER_INVALID;
RTC_DATA_ATTR float prevTempIndoorC = WEATHER_INVALID;

static void fetchData();
static void renderAndRefresh(bool fullRefresh);
static void renderDashboardPage(bool stale, bool hasTime);
static void renderClockPageDispatch(bool stale, bool hasTime);

typedef void (*PageRenderFn)(bool stale, bool hasTime);

static const PageRenderFn pageRenderers[NUM_PAGES] = {
    renderDashboardPage,       // PAGE_DASHBOARD
    renderClockPageDispatch,   // PAGE_CLOCK
};

static uint8_t pressedButton = 0;

static bool isButtonWake() {
    return esp_sleep_get_wakeup_cause() == ESP_SLEEP_WAKEUP_EXT1;
}

static uint8_t getPressedButton() {
    if (!isButtonWake()) return 0;
    if (digitalRead(PIN_BTN_LEFT) == LOW) return PIN_BTN_LEFT;
    if (digitalRead(PIN_BTN_RIGHT) == LOW) return PIN_BTN_RIGHT;
    if (digitalRead(PIN_BTN_SELECT) == LOW) return PIN_BTN_SELECT;
    return 0;
}

static void computeTrends(const WeatherObservation& newObs) {
    if (isValidWeatherValue(prevTempOutdoorC) && isValidWeatherValue(newObs.temp_outdoor)) {
        float diff = newObs.temp_outdoor - prevTempOutdoorC;
        if (diff > TREND_THRESHOLD_C) trendOutdoor = 1;
        else if (diff < -TREND_THRESHOLD_C) trendOutdoor = -1;
        else trendOutdoor = 0;
    } else {
        trendOutdoor = 0;
    }

    if (isValidWeatherValue(prevTempIndoorC) && isValidWeatherValue(newObs.temp_indoor)) {
        float diff = newObs.temp_indoor - prevTempIndoorC;
        if (diff > TREND_THRESHOLD_C) trendIndoor = 1;
        else if (diff < -TREND_THRESHOLD_C) trendIndoor = -1;
        else trendIndoor = 0;
    } else {
        trendIndoor = 0;
    }

    prevTempOutdoorC = newObs.temp_outdoor;
    prevTempIndoorC = newObs.temp_indoor;
}

static bool isDataWake() {
    if (isButtonWake()) return true;
    uint32_t now = getEpochTime();
    if (now < VALID_EPOCH_THRESHOLD) return true;
    return (now - lastDataEpoch) >= DATA_WAKE_INTERVAL_S;
}

static void goToSleep() {
    WiFi.disconnect(true);
    WiFi.mode(WIFI_OFF);
    btStop();
    Serial1.flush();

    esp_sleep_enable_timer_wakeup(CLOCK_WAKE_INTERVAL_US);

    uint64_t buttonMask = (1ULL << PIN_BTN_LEFT) | (1ULL << PIN_BTN_RIGHT) | (1ULL << PIN_BTN_SELECT);
    esp_sleep_enable_ext1_wakeup(buttonMask, ESP_EXT1_WAKEUP_ANY_LOW);

    Serial1.printf("Sleep: 60s (page=%d usb=%d)\n", currentPage, onUSBPower);
    esp_deep_sleep_start();
}

static void renderDashboardPage(bool stale, bool hasTime) {
    PressureHistory displayHistory = cachedHistory;
    convertPressureHistory(displayHistory);

    if (apiFailCount >= 3 && !hasData) {
        renderPlaceholderDashboard(clockHour, clockMin, hasTime, "(offline)");
    } else {
        renderHeader(clockHour, clockMin, hasTime, stale,
                     onUSBPower, lastBatteryRaw, apiFailCount);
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
}

static void renderClockPageDispatch(bool stale, bool hasTime) {
    renderClockPage(clockHour, clockMin,
                    clockWday, clockMonth, clockMday,
                    onUSBPower, hasTime, cachedObs,
                    trendIndoor, trendOutdoor,
                    currentPage, NUM_PAGES,
                    stale, apiFailCount, lastBatteryRaw);
}

static void renderAndRefresh(bool fullRefresh) {
    uint32_t now = getEpochTime();

    bool needsBaseline = !displayBaselineSet || fullRefresh;

    displayInit(needsBaseline);
    display.setFullWindow();
    display.fillScreen(GxEPD_WHITE);

    if (currentPage >= NUM_PAGES) currentPage = 0;

    bool stale = (lastDataEpoch > 0 && now > 0 &&
                 (now - lastDataEpoch) > STALE_DATA_THRESHOLD_S);
    bool hasTime = lastNtpSync > 0;

    pageRenderers[currentPage](stale, hasTime);

    if (needsBaseline) {
        display.display(false);
        displayBaselineSet = true;
        lastFullRefresh = now;
    } else {
        display.display(true);
    }

    display.powerOff();
}

static void fetchData() {
    onUSBPower = powerDetectUSB();
    lastBatteryRaw = powerReadBatteryMv();
    Serial1.printf("Power: USB=%s bat=%dmV\n",
                   onUSBPower ? "yes" : "no", lastBatteryRaw);
    WiFi.setSleep(true);
    if (!wifiConnect(wifiBSSID, &wifiChannel)) {
        apiFailCount = incrementApiFailCount(apiFailCount);
        Serial1.printf("WiFi failed (fail count: %d)\n", apiFailCount);
        return;
    }

    MDNS.begin(MDNS_HOSTNAME);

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

        Serial1.printf("Latest: temp=%.1fC rel=%.1fhPa\n",
                       obs.temp_outdoor, obs.pressure_rel);

        String dailyResp;
        float high = WEATHER_INVALID, low = WEATHER_INVALID;
        if (apiGetDaily(dailyResp) && parseDailyHighLow(dailyResp, high, low)) {
            obs.temp_high = high;
            obs.temp_low = low;
            Serial1.printf("Daily: hi=%.1f lo=%.1f\n", high, low);
        } else {
            obs.temp_high = WEATHER_INVALID;
            obs.temp_low = WEATHER_INVALID;
        }

        uint32_t now = getEpochTime();
        bool hasValidTime = now > VALID_EPOCH_THRESHOLD;
        if (hasValidTime && (now - lastHourlyFetch > HOURLY_FETCH_INTERVAL_S || lastHourlyFetch == 0 || !hasData)) {
            String hourlyResp;
            if (apiGetHourly(hourlyResp, 12) && parseHourlyAggregates(hourlyResp, cachedHistory)) {
                Serial1.printf("Hourly: %d points fetched\n", cachedHistory.count);
                lastHourlyFetch = now;
            }
        }

        lastPrevPressure = previousDisplayPressure(hasData, cachedObs);

        computeTrends(obs);
        convertObservation(obs);
        cachedObs = obs;
        hasData = true;

    } else {
        apiFailCount = incrementApiFailCount(apiFailCount);
        Serial1.printf("API failed (fail count: %d)\n", apiFailCount);
    }

    wifiDisconnect();
}

void setup() {
    Serial1.begin(115200, SERIAL_8N1, SERIAL_RX_PIN, SERIAL_TX_PIN);
    delay(50);

    pinMode(PIN_BTN_LEFT, INPUT_PULLUP);
    pinMode(PIN_BTN_RIGHT, INPUT_PULLUP);
    pinMode(PIN_BTN_SELECT, INPUT_PULLUP);

    powerInit();
    tzInit();

    bootCount++;
    pressedButton = getPressedButton();
    Serial1.printf("\n=== Boot #%u | page %d | btn %d | baseline %d ===\n",
                   bootCount, currentPage, pressedButton, displayBaselineSet);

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
        if (now > VALID_EPOCH_THRESHOLD && lastFullRefresh > 0 &&
            (now - lastFullRefresh) >= FULL_REFRESH_INTERVAL_S) {
            fullRefresh = true;
        }
    } else {
        Serial1.println("Timer: clock wake");
    }

    if (needsFetch) {
        fetchData();
    }

    clockInit(&clockHour, &clockMin, &clockWday, &clockMonth, &clockMday);

    renderAndRefresh(fullRefresh);

    goToSleep();
}

void loop() {}
