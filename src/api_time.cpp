#include "api_time.h"

static void formatUtc(time_t epoch, char* buf, size_t len) {
    struct tm utc = {};
    gmtime_r(&epoch, &utc);
    strftime(buf, len, "%Y-%m-%dT%H:%M:%SZ", &utc);
}

void formatDailyUtcRangeForStationDay(time_t now,
                                      char* startBuf, size_t startLen,
                                      char* endBuf, size_t endLen) {
    struct tm local = {};
    localtime_r(&now, &local);

    struct tm startLocal = local;
    startLocal.tm_hour = 0;
    startLocal.tm_min = 0;
    startLocal.tm_sec = 0;
    startLocal.tm_isdst = -1;

    struct tm nextLocal = startLocal;
    nextLocal.tm_mday += 1;
    nextLocal.tm_isdst = -1;

    time_t start = mktime(&startLocal);
    time_t end = mktime(&nextLocal) - 1;

    formatUtc(start, startBuf, startLen);
    formatUtc(end, endBuf, endLen);
}
