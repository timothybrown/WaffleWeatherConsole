#ifndef DISPLAY_H
#define DISPLAY_H

#include <GxEPD2_BW.h>
#include <gdey/GxEPD2_750_GDEY075T7.h>
#include "config.h"
#include "layout.h"

typedef GxEPD2_BW<GxEPD2_750_GDEY075T7, GxEPD2_750_GDEY075T7::HEIGHT> Display_t;

extern Display_t display;

void displayInit(bool initial = false);
void displayFullRefresh();
void displayPartialZone(int16_t x, int16_t y, int16_t w, int16_t h);

#endif
