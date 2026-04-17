#ifndef TIME_UTILS_H
#define TIME_UTILS_H

#include <cstdint>
#include <cstddef>

void tzInit();
bool ntpSync();
uint32_t getEpochTime();

bool clockInit(uint8_t* hour, uint8_t* minute);

void formatTime(uint8_t hour, uint8_t minute, char* buf, size_t bufLen);
void formatUpdatedAgo(uint32_t observationEpoch, uint32_t nowEpoch, char* buf, size_t bufLen);

void formatDate(uint8_t wday, uint8_t month, uint8_t day, char* buf, size_t bufLen);
bool clockInitWithSeconds(uint8_t* hour, uint8_t* minute, uint8_t* second);

#endif
