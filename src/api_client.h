#ifndef API_CLIENT_H
#define API_CLIENT_H

#include <Arduino.h>

bool apiGetLatest(String& response);
bool apiGetHourly(String& response, uint8_t hours);
bool apiGetDaily(String& response);

#endif
