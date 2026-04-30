#ifndef API_TIME_H
#define API_TIME_H

#include <cstddef>
#include <ctime>

void formatDailyUtcRangeForStationDay(time_t now,
                                      char* startBuf, size_t startLen,
                                      char* endBuf, size_t endLen);

#endif
