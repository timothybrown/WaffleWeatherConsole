#ifndef LAYOUT_H
#define LAYOUT_H

#include <cstdint>

// Screen dimensions
#define SCREEN_W 800
#define SCREEN_H 480

// --- Header ---
#define ZONE_HEADER_X 0
#define ZONE_HEADER_Y 0
#define ZONE_HEADER_W 800
#define ZONE_HEADER_H 32

// --- Hero (temp + forecast) ---
#define ZONE_HERO_X 0
#define ZONE_HERO_Y 32
#define ZONE_HERO_W 800
#define ZONE_HERO_H 170

// --- Wind Compass ---
#define ZONE_WIND_X 0
#define ZONE_WIND_Y 202
#define ZONE_WIND_W 266
#define ZONE_WIND_H 278

// --- Barometer Chart ---
#define ZONE_BARO_X 266
#define ZONE_BARO_Y 202
#define ZONE_BARO_W 288
#define ZONE_BARO_H 278

// --- Rain ---
#define ZONE_RAIN_X 554
#define ZONE_RAIN_Y 202
#define ZONE_RAIN_W 246
#define ZONE_RAIN_H 278

// --- Clock Page ---
#define CLOCK_AREA_Y    0
#define CLOCK_AREA_H    278       // ~58% of 480
#define CLOCK_INFO_Y    278
#define CLOCK_INFO_H    202       // remaining 42%
#define CLOCK_COL_W     266       // 800 / 3 ≈ 266
#define CLOCK_COL1_X    0
#define CLOCK_COL2_X    266
#define CLOCK_COL3_X    532

#endif
