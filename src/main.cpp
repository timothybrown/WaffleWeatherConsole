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

    String response;
    if (apiGetLatest(response)) {
        WeatherObservation obs = {};
        if (parseLatestObservation(response, obs)) {
            Serial1.printf("Outdoor: %.1f C\n", obs.temp_outdoor);
            Serial1.printf("Indoor:  %.1f C\n", obs.temp_indoor);
            Serial1.printf("Feels:   %.1f C\n", obs.feels_like);
            Serial1.printf("Wind:    %.1f km/h dir %.0f\n", obs.wind_speed, obs.wind_dir);
            Serial1.printf("Pressure: %.1f hPa\n", obs.pressure_rel);
            Serial1.printf("Rain:    %.1f mm/h (today %.1f mm)\n", obs.rain_rate, obs.rain_daily);
            Serial1.printf("Zambretti: %s\n", obs.zambretti_forecast);
            Serial1.printf("Timestamp: %s\n", obs.timestamp);
        } else {
            Serial1.println("JSON parse failed for latest");
        }
    } else {
        Serial1.println("API request failed for latest");
    }

    if (apiGetHourly(response, 6)) {
        PressureHistory hist = {};
        if (parseHourlyAggregates(response, hist)) {
            Serial1.printf("Hourly pressure points: %d\n", hist.count);
            for (int i = 0; i < hist.count; i++) {
                Serial1.printf("  %s: %.1f hPa\n",
                              hist.points[i].bucket, hist.points[i].pressure_rel_avg);
            }
        }
    }

    wifiDisconnect();

    Serial1.println("Sleeping 30s...");
    esp_sleep_enable_timer_wakeup(30 * 1000000ULL);
    esp_deep_sleep_start();
}

void loop() {}
