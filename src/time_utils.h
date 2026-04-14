#ifndef TIME_UTILS_H
#define TIME_UTILS_H

#include <cstdint>
#include <cstddef>

bool ntpSync();
uint32_t getEpochTime();

void clockInit(uint8_t* hour, uint8_t* minute);
void clockIncrement(uint8_t* hour, uint8_t* minute);

void formatTime(uint8_t hour, uint8_t minute, char* buf, size_t bufLen);
void formatUpdatedAgo(uint32_t observationEpoch, uint32_t nowEpoch, char* buf, size_t bufLen);

#endif
