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

RTC_DATA_ATTR uint32_t bootCount = 0;
RTC_DATA_ATTR uint8_t wifiBSSID[6] = {0};
RTC_DATA_ATTR int32_t wifiChannel = 0;

void setup() {
    Serial1.begin(115200, SERIAL_8N1, SERIAL_RX_PIN, SERIAL_TX_PIN);
    delay(100);
    bootCount++;

    Serial1.printf("\n=== WaffleWeather Console - Boot #%u ===\n", bootCount);

    if (!wifiConnect(wifiBSSID, &wifiChannel)) {
        Serial1.println("WiFi failed. Sleeping 10s...");
        esp_sleep_enable_timer_wakeup(10 * 1000000ULL);
        esp_deep_sleep_start();
    }

    MDNS.begin("waffleweather");
    ntpSync();

    uint8_t clockHour = 0, clockMin = 0;
    clockInit(&clockHour, &clockMin);

    WeatherObservation obs = {};
    PressureHistory hist = {};

    String response;
    if (apiGetLatest(response)) {
        if (parseLatestObservation(response, obs)) {
            Serial1.printf("Outdoor: %.1f C / %.1f F\n", obs.temp_outdoor, celsiusToFahrenheit(obs.temp_outdoor));
            Serial1.printf("Zambretti: %s\n", obs.zambretti_forecast);
        }
    }

    if (apiGetHourly(response, 6)) {
        parseHourlyAggregates(response, hist);
        Serial1.printf("Hourly points: %d\n", hist.count);
    }

    convertObservation(obs);
    PressureHistory displayHistory = hist;
    convertPressureHistory(displayHistory);

    wifiDisconnect();

    Serial1.println("Rendering dashboard...");
    displayInit();
    renderFullDashboard(obs, displayHistory, 0, clockHour, clockMin);
    Serial1.println("Dashboard rendered!");

    Serial1.println("Sleeping 30s...");
    esp_sleep_enable_timer_wakeup(30 * 1000000ULL);
    esp_deep_sleep_start();
}

void loop() {}
