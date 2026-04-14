#ifndef WIFI_MANAGER_H
#define WIFI_MANAGER_H

#include <cstdint>

bool wifiConnect(uint8_t* bssid, int32_t* channel);
void wifiDisconnect();

#endif
