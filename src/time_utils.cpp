#include "time_utils.h"
#include "config.h"
#include <cstdio>

#ifndef NATIVE_TEST
#include <WiFi.h>
#include <time.h>
#include <esp_sntp.h>

static volatile bool sntpResponded = false;

static void onSntpSync(struct timeval*) {
    sntpResponded = true;
}
#endif

void tzInit() {
#ifndef NATIVE_TEST
    setenv("TZ", TZ_INFO, 1);
    tzset();
#endif
}

bool ntpSync() {
#ifndef NATIVE_TEST
    // getLocalTime() reports success as soon as the RTC holds a plausible year,
    // so it cannot tell us whether the server actually answered. Waiting on it
    // returns instantly on every boot after the first, leaving the SNTP request
    // to race deep sleep — a race it loses, so the RTC free-runs (~50 ppm fast)
    // and never gets corrected. Wait for the sync callback instead.
    sntp_set_sync_mode(SNTP_SYNC_MODE_IMMED);
    sntp_set_time_sync_notification_cb(onSntpSync);

    struct tm timeinfo;

    for (int attempt = 0; attempt < NTP_SYNC_ATTEMPTS; attempt++) {
        sntpResponded = false;
        uint32_t before = getEpochTime();
        uint32_t start = millis();
        configTzTime(TZ_INFO, NTP_SERVER);

        while (!sntpResponded && millis() - start < NTP_SYNC_TIMEOUT_MS) {
            delay(20);
        }

        uint32_t waited = millis() - start;
        if (sntpResponded) {
            getLocalTime(&timeinfo, 100);
            // A cold boot starts at the epoch, so drift is only meaningful
            // when the clock was already running. Discount the time spent
            // waiting for the response, which elapsed for real.
            if (before > VALID_EPOCH_THRESHOLD) {
                int32_t drift = (int32_t)(getEpochTime() - before) - (int32_t)(waited / 1000);
                Serial1.printf("NTP: synced to %02d:%02d:%02d in %lums (drift %+lds)\n",
                               timeinfo.tm_hour, timeinfo.tm_min, timeinfo.tm_sec,
                               (unsigned long)waited, (long)drift);
            } else {
                Serial1.printf("NTP: initial sync to %02d:%02d:%02d in %lums\n",
                               timeinfo.tm_hour, timeinfo.tm_min, timeinfo.tm_sec,
                               (unsigned long)waited);
            }
            return true;
        }
    }

    Serial1.printf("NTP: no server response after %d attempts\n", NTP_SYNC_ATTEMPTS);
    return false;
#else
    return false;
#endif
}

uint32_t getEpochTime() {
#ifndef NATIVE_TEST
    time_t now;
    time(&now);
    return (uint32_t)now;
#else
    return 0;
#endif
}

bool clockInit(uint8_t* hour, uint8_t* minute,
               uint8_t* wday, uint8_t* month, uint8_t* mday) {
#ifndef NATIVE_TEST
    struct tm timeinfo;
    if (getLocalTime(&timeinfo, 100)) {
        *hour = timeinfo.tm_hour;
        *minute = timeinfo.tm_min;
        *wday = timeinfo.tm_wday;
        *month = timeinfo.tm_mon;
        *mday = timeinfo.tm_mday;
        return true;
    }
#endif
    return false;
}

void formatTime(uint8_t hour, uint8_t minute, char* buf, size_t bufLen) {
    bool pm = hour >= 12;
    uint8_t h12 = hour % 12;
    if (h12 == 0) h12 = 12;
    snprintf(buf, bufLen, "%d:%02d %s", h12, minute, pm ? "PM" : "AM");
}

void formatDate(uint8_t wday, uint8_t month, uint8_t day, char* buf, size_t bufLen) {
    static const char* days[] = {"Sunday","Monday","Tuesday","Wednesday","Thursday","Friday","Saturday"};
    static const char* months[] = {"January","February","March","April","May","June",
                                   "July","August","September","October","November","December"};
    if (wday > 6) wday = 0;
    if (month > 11) month = 0;
    snprintf(buf, bufLen, "%s, %s %d", days[wday], months[month], day);
}

