#include "api_client.h"
#include "config.h"
#include <HTTPClient.h>
#include <ESPmDNS.h>

static String cachedBaseUrl;

static const String& resolveBaseUrl() {
    if (cachedBaseUrl.length() > 0) return cachedBaseUrl;

    cachedBaseUrl = API_BASE_URL;
    if (cachedBaseUrl.indexOf(".local") > 0) {
        IPAddress ip = MDNS.queryHost("waffleweather");
        if (ip != IPAddress(0, 0, 0, 0)) {
            cachedBaseUrl = "http://" + ip.toString();
            Serial1.printf("API: mDNS resolved to %s\n", ip.toString().c_str());
        } else {
            cachedBaseUrl = "http://" + String(API_FALLBACK_IP);
            Serial1.println("API: mDNS failed, using fallback IP");
        }
    }
    return cachedBaseUrl;
}

static bool httpGet(const String& url, String& response) {
    HTTPClient http;
    http.setTimeout(API_TIMEOUT_MS);
    http.begin(url);

#ifdef API_KEY
    http.addHeader("X-API-Key", API_KEY);
#endif

    int code = http.GET();
    if (code == HTTP_CODE_OK) {
        response = http.getString();
        http.end();
        return true;
    }

    Serial1.printf("API: HTTP %d from %s\n", code, url.c_str());
    http.end();
    return false;
}

bool apiGetLatest(String& response) {
    String base = resolveBaseUrl();
    String url = base + "/api/v1/observations/latest";
    Serial1.printf("API: GET %s\n", url.c_str());
    return httpGet(url, response);
}

bool apiGetHourly(String& response, uint8_t hours) {
    String base = resolveBaseUrl();

    time_t now;
    time(&now);
    time_t start = now - (hours * 3600);

    char startBuf[32], endBuf[32];
    struct tm tmStart, tmEnd;
    gmtime_r(&start, &tmStart);
    gmtime_r(&now, &tmEnd);
    strftime(startBuf, sizeof(startBuf), "%Y-%m-%dT%H:%M:%SZ", &tmStart);
    strftime(endBuf, sizeof(endBuf), "%Y-%m-%dT%H:%M:%SZ", &tmEnd);

    String url = base + "/api/v1/observations/hourly?start=" + startBuf + "&end=" + endBuf;
    Serial1.printf("API: GET %s\n", url.c_str());
    return httpGet(url, response);
}
