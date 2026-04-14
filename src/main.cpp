#include <Arduino.h>
#include "config.h"
#include "weather_data.h"
#include "wifi_manager.h"

RTC_DATA_ATTR uint32_t bootCount = 0;
RTC_DATA_ATTR uint8_t wifiBSSID[6] = {0};
RTC_DATA_ATTR int32_t wifiChannel = 0;

void setup() {
    Serial1.begin(115200, SERIAL_8N1, SERIAL_RX_PIN, SERIAL_TX_PIN);
    delay(100);
    bootCount++;

    Serial1.printf("WaffleWeather Console - Boot #%u\n", bootCount);

    if (wifiConnect(wifiBSSID, &wifiChannel)) {
        Serial1.println("WiFi connected successfully");
        wifiDisconnect();
    } else {
        Serial1.println("WiFi connection failed");
    }

    Serial1.println("Sleeping 10s...");
    esp_sleep_enable_timer_wakeup(10 * 1000000ULL);
    esp_deep_sleep_start();
}

void loop() {}
