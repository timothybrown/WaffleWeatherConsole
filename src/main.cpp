#include <Arduino.h>
#include "config.h"
#include "weather_data.h"

RTC_DATA_ATTR uint32_t bootCount = 0;

void setup() {
    Serial1.begin(115200, SERIAL_8N1, SERIAL_RX_PIN, SERIAL_TX_PIN);
    delay(100);
    bootCount++;

    Serial1.printf("WaffleWeather Console - Boot #%u\n", bootCount);
    Serial1.printf("Wake reason: %d\n", esp_sleep_get_wakeup_cause());
    Serial1.println("Going to sleep for 10 seconds...");

    esp_sleep_enable_timer_wakeup(10 * 1000000ULL);
    esp_deep_sleep_start();
}

void loop() {
    // Never reached — deep sleep restarts from setup()
}
