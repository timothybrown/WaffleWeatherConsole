#include <Arduino.h>
#include <Wire.h>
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

// --- RTC Memory (survives deep sleep) ---
RTC_DATA_ATTR uint32_t bootCount = 0;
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

static void fetchData();
static void renderAndRefresh(bool fullRefresh);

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

static uint8_t readI2CReg(uint8_t addr, uint8_t reg) {
    Wire.beginTransmission(addr);
    Wire.write(reg);
    if (Wire.endTransmission() != 0) return 0xFF;
    Wire.requestFrom(addr, (uint8_t)1);
    return Wire.available() ? Wire.read() : 0xFF;
}

static void writeI2CReg(uint8_t addr, uint8_t reg, uint8_t val) {
    Wire.beginTransmission(addr);
    Wire.write(reg);
    Wire.write(val);
    Wire.endTransmission();
}

static void readBattery() {
    Wire.begin(39, 40);

    uint8_t sysStatus = readI2CReg(0x6B, 0x08);

    if (sysStatus == 0xFF) {
        Serial1.println("Battery: SY6974B I2C error — defaulting USB=no");
        onUSBPower = false;
        Wire.end();
        return;
    }

    uint8_t vbusStat = (sysStatus >> 5) & 0x07;
    uint8_t chrgStat = (sysStatus >> 3) & 0x03;
    bool pgStat = (sysStatus >> 2) & 0x01;
    bool vsysStat = sysStatus & 0x01;

    onUSBPower = (vbusStat != 0);

    // Encode charge state into lastBatteryRaw for the icon renderer:
    // 0 = no USB, unknown battery (use VSYS_STAT as low battery hint)
    // 1 = charging (pre-charge or fast charge)
    // 2 = charge done (full)
    // 3 = on battery, VSYS okay
    // 4 = on battery, VSYS low (VBAT < VSYSMIN)
    if (onUSBPower) {
        if (chrgStat == 3) lastBatteryRaw = 2;       // charge done = full
        else if (chrgStat > 0) lastBatteryRaw = 1;   // charging
        else lastBatteryRaw = 2;                       // USB but not charging = full
    } else {
        lastBatteryRaw = vsysStat ? 4 : 3;            // VSYS_STAT: 1 = low battery
    }

    static const char* vbusNames[] = {"none", "USB SDP", "USB CDP", "DCP", "HVDCP", "unknown adapter", "non-std", "OTG"};
    static const char* chrgNames[] = {"not charging", "pre-charge", "fast charge", "done"};

    Serial1.printf("Battery: VBUS=%s(%d) charge=%s(%d) PG=%d VSYS=%d USB=%s [reg=0x%02X]\n",
                   vbusNames[vbusStat], vbusStat,
                   chrgNames[chrgStat], chrgStat,
                   pgStat, vsysStat,
                   onUSBPower ? "yes" : "no", sysStatus);

    // Read battery voltage via ESP32 ADC (divider, GPIO1 via TPS22916 load switch)
    pinMode(PIN_VBAT_EN, OUTPUT);
    pinMode(PIN_VBAT_ADC, INPUT);
    analogReadResolution(12);
    analogSetPinAttenuation(PIN_VBAT_ADC, ADC_11db);
    digitalWrite(PIN_VBAT_EN, HIGH);
    delayMicroseconds(500);
    // Use calibrated millivolt reading
    uint32_t sumMv = 0;
    uint32_t sumRaw = 0;
    for (int i = 0; i < 8; i++) {
        sumRaw += analogRead(PIN_VBAT_ADC);
        sumMv += analogReadMilliVolts(PIN_VBAT_ADC);
        delayMicroseconds(100);
    }
    uint16_t rawAvg = sumRaw / 8;
    uint16_t mvAvg = sumMv / 8;
    digitalWrite(PIN_VBAT_EN, LOW);
    // Divider ratio calibrated: 4175mV actual / 1895mV at ADC = 2.203
    lastBatteryRaw = (uint16_t)(mvAvg * 2.203f);
    Serial1.printf("Battery: raw=%d cal=%dmV bat=~%dmV\n", rawAvg, mvAvg, lastBatteryRaw);

    Wire.end();
}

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

    prevTempOutdoorC = newObs.temp_outdoor;
    prevTempIndoorC = newObs.temp_indoor;
}

static bool isDataWake() {
    if (isButtonWake()) return true;
    uint32_t now = getEpochTime();
    if (now < 1000000000) return true;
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

static uint8_t pollButton() {
    if (digitalRead(PIN_BTN_LEFT) == LOW) return PIN_BTN_LEFT;
    if (digitalRead(PIN_BTN_RIGHT) == LOW) return PIN_BTN_RIGHT;
    if (digitalRead(PIN_BTN_SELECT) == LOW) return PIN_BTN_SELECT;
    return 0;
}

static bool checkUSBPower() {
    Wire.begin(39, 40);
    Wire.beginTransmission(0x6B);
    Wire.write(0x08);
    if (Wire.endTransmission() != 0) {
        Wire.end();
        return false;
    }
    Wire.requestFrom((uint8_t)0x6B, (uint8_t)1);
    bool usb = false;
    if (Wire.available()) {
        uint8_t reg = Wire.read();
        usb = ((reg >> 5) & 0x07) != 0;
    }
    Wire.end();
    return usb;
}

static void readClockFields() {
    clockInitWithSeconds(&clockHour, &clockMin, &clockSec);
    struct tm ti;
    if (getLocalTime(&ti, 100)) {
        clockWday = ti.tm_wday;
        clockMonth = ti.tm_mon;
        clockMday = ti.tm_mday;
    }
}

static void handleTickButton(uint8_t btn) {
    if (btn == PIN_BTN_LEFT) {
        currentPage = (currentPage == 0) ? (NUM_PAGES - 1) : (currentPage - 1);
        Serial1.printf("Left: page %d\n", currentPage);
    } else if (btn == PIN_BTN_RIGHT) {
        currentPage = (currentPage + 1) % NUM_PAGES;
        Serial1.printf("Right: page %d\n", currentPage);
    } else if (btn == PIN_BTN_SELECT) {
        Serial1.println("Select: data fetch + full refresh");
        lastHourlyFetch = 0;
        fetchData();
    }
    readClockFields();
    renderAndRefresh(btn == PIN_BTN_SELECT);
    while (pollButton() != 0) delay(10);
}

static void clockTickLoop() {
    Serial1.println("Entering clock tick loop (USB mode)");
    uint8_t lastSec = clockSec;
    uint32_t lastUSBCheckMs = millis();

    uint8_t lastMin = clockMin;

    while (true) {
        // Poll until minute changes or button pressed
        while (true) {
            uint8_t btn = pollButton();
            if (btn != 0) {
                delay(50);
                if (pollButton() == btn) {
                    handleTickButton(btn);
                    if (currentPage != PAGE_CLOCK) {
                        Serial1.println("Exiting tick loop: page changed");
                        return;
                    }
                    lastMin = clockMin;
                }
                continue;
            }

            clockInitWithSeconds(&clockHour, &clockMin, &clockSec);
            if (clockMin != lastMin) break;
            delay(100);  // 100ms poll is fine for minute-level updates
        }
        lastMin = clockMin;

        readClockFields();

        // Data fetch check
        uint32_t now = getEpochTime();
        if (now > 1000000000 && (now - lastDataEpoch) >= DATA_WAKE_INTERVAL_S) {
            Serial1.println("Tick loop: data fetch");
            fetchData();
        }

        // Full refresh check
        bool fullRefresh = false;
        if (now > 1000000000 && lastFullRefresh > 0 &&
            (now - lastFullRefresh) >= FULL_REFRESH_INTERVAL_S) {
            fullRefresh = true;
        }

        renderAndRefresh(fullRefresh);

        // USB check every 30 seconds
        if ((millis() - lastUSBCheckMs) >= 30000) {
            lastUSBCheckMs = millis();
            if (!checkUSBPower()) {
                Serial1.println("Exiting tick loop: USB disconnected");
                onUSBPower = false;
                return;
            }
        }
    }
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

    if (currentPage == PAGE_DASHBOARD) {
        PressureHistory displayHistory = cachedHistory;
        convertPressureHistory(displayHistory);

        bool hasTime = lastNtpSync > 0;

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
    } else if (currentPage == PAGE_CLOCK) {
        bool hasTime = lastNtpSync > 0;
        renderClockPage(clockHour, clockMin, clockSec,
                        clockWday, clockMonth, clockMday,
                        onUSBPower, hasTime, cachedObs,
                        trendIndoor, trendOutdoor,
                        currentPage, NUM_PAGES,
                        stale, apiFailCount, lastBatteryRaw);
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

static void fetchData() {
    readBattery();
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

        computeTrends(obs);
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
    pinMode(PIN_BTN_RIGHT, INPUT_PULLUP);
    pinMode(PIN_BTN_SELECT, INPUT_PULLUP);

    tzInit();

    bootCount++;
    pressedButton = getPressedButton();
    Serial1.printf("\n=== Boot #%u | page %d | btn %d | baseline %d | lastBat=%dmV usb=%d ===\n",
                   bootCount, currentPage, pressedButton, displayBaselineSet,
                   lastBatteryRaw, onUSBPower);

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

    if (clockInitWithSeconds(&clockHour, &clockMin, &clockSec)) {
        struct tm timeinfo;
        if (getLocalTime(&timeinfo, 100)) {
            clockWday = timeinfo.tm_wday;
            clockMonth = timeinfo.tm_mon;
            clockMday = timeinfo.tm_mday;
        }
    }

    renderAndRefresh(fullRefresh);

    if (currentPage == PAGE_CLOCK && onUSBPower) {
        clockTickLoop();
        // Fell through — page changed or USB disconnected
    }

    goToSleep();
}

void loop() {}
