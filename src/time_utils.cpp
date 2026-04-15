#include "time_utils.h"
#include "config.h"
#include <cstdio>

#ifndef NATIVE_TEST
#include <WiFi.h>
#include <time.h>
#endif

bool ntpSync() {
#ifndef NATIVE_TEST
    configTime(TZ_OFFSET_S, 0, NTP_SERVER);
    struct tm timeinfo;
    for (int attempt = 0; attempt < 3; attempt++) {
        if (getLocalTime(&timeinfo, 3000)) {
            Serial1.printf("NTP: synced to %02d:%02d:%02d\n",
                          timeinfo.tm_hour, timeinfo.tm_min, timeinfo.tm_sec);
            return true;
        }
        Serial1.printf("NTP: attempt %d failed, retrying...\n", attempt + 1);
    }
    Serial1.println("NTP: sync failed after 3 attempts");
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

void clockInit(uint8_t* hour, uint8_t* minute) {
#ifndef NATIVE_TEST
    struct tm timeinfo;
    if (getLocalTime(&timeinfo, 100)) {
        *hour = timeinfo.tm_hour;
        *minute = timeinfo.tm_min;
    }
#endif
}

void clockIncrement(uint8_t* hour, uint8_t* minute) {
    (*minute)++;
    if (*minute >= 60) {
        *minute = 0;
        (*hour)++;
        if (*hour >= 24) {
            *hour = 0;
        }
    }
}

void formatTime(uint8_t hour, uint8_t minute, char* buf, size_t bufLen) {
    bool pm = hour >= 12;
    uint8_t h12 = hour % 12;
    if (h12 == 0) h12 = 12;
    snprintf(buf, bufLen, "%d:%02d %s", h12, minute, pm ? "PM" : "AM");
}

void formatUpdatedAgo(uint32_t observationEpoch, uint32_t nowEpoch, char* buf, size_t bufLen) {
    if (observationEpoch == 0 || nowEpoch == 0) {
        snprintf(buf, bufLen, "Updated --");
        return;
    }
    int32_t diff = (int32_t)(nowEpoch - observationEpoch);
    if (diff < 0) diff = 0;
    if (diff < 60) {
        snprintf(buf, bufLen, "Updated <1m ago");
    } else if (diff < 3600) {
        snprintf(buf, bufLen, "Updated %dm ago", diff / 60);
    } else {
        snprintf(buf, bufLen, "Updated %dh ago", diff / 3600);
    }
}
