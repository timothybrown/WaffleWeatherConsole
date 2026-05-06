#include "wifi_manager.h"
#include "config.h"
#include "weather_values.h"
#include <WiFi.h>

bool wifiConnect(uint8_t* bssid, int32_t* channel) {
    bool hasCached = false;
    for (int i = 0; i < 6; i++) {
        if (bssid[i] != 0) { hasCached = true; break; }
    }

    uint8_t attempts = wifiAttemptLimit(WIFI_ATTEMPTS);
    for (uint8_t attempt = 1; attempt <= attempts; attempt++) {
        WiFi.mode(WIFI_STA);
        WiFi.setHostname(MDNS_HOSTNAME);

        bool useCached = (attempt == 1 && hasCached && *channel > 0);
        if (useCached) {
            WiFi.begin(WIFI_SSID, WIFI_PASSWORD, *channel, bssid, true);
        } else {
            WiFi.begin(WIFI_SSID, WIFI_PASSWORD);
        }

        unsigned long start = millis();
        while (WiFi.status() != WL_CONNECTED) {
            if (millis() - start > WIFI_TIMEOUT_MS) {
                Serial1.printf("WiFi: timeout on attempt %u/%u\n", attempt, attempts);
                WiFi.disconnect(true);
                break;
            }
            delay(100);
        }

        if (WiFi.status() == WL_CONNECTED) {
            memcpy(bssid, WiFi.BSSID(), 6);
            *channel = WiFi.channel();
            Serial1.printf("WiFi: connected (ch %ld, attempt %u/%u)\n",
                           *channel, attempt, attempts);
            return true;
        }

        if (attempt < attempts) {
            WiFi.disconnect(true);
        }
    }

    return false;
}

void wifiDisconnect() {
    WiFi.disconnect(true);
    WiFi.mode(WIFI_OFF);
}
