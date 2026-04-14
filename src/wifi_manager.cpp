#include "wifi_manager.h"
#include "config.h"
#include <WiFi.h>

bool wifiConnect(uint8_t* bssid, int32_t* channel) {
    WiFi.mode(WIFI_STA);

    bool hasCached = false;
    for (int i = 0; i < 6; i++) {
        if (bssid[i] != 0) { hasCached = true; break; }
    }

    if (hasCached && *channel > 0) {
        Serial1.println("WiFi: fast reconnect with cached BSSID");
        WiFi.begin(WIFI_SSID, WIFI_PASSWORD, *channel, bssid, true);
    } else {
        Serial1.println("WiFi: full scan connect");
        WiFi.begin(WIFI_SSID, WIFI_PASSWORD);
    }

    unsigned long start = millis();
    while (WiFi.status() != WL_CONNECTED) {
        if (millis() - start > WIFI_TIMEOUT_MS) {
            Serial1.println("WiFi: timeout on attempt");
            WiFi.disconnect(true);
            return false;
        }
        delay(100);
    }

    memcpy(bssid, WiFi.BSSID(), 6);
    *channel = WiFi.channel();
    Serial1.printf("WiFi: connected to %s (ch %ld, RSSI %d)\n",
                  WiFi.localIP().toString().c_str(), *channel, WiFi.RSSI());
    return true;
}

void wifiDisconnect() {
    WiFi.disconnect(true);
    WiFi.mode(WIFI_OFF);
}
