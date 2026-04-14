#include "display.h"
#include <SPI.h>

static SPIClass hspi(HSPI);

Display_t display(GxEPD2_750_GDEY075T7(PIN_CS, PIN_DC, PIN_RST, PIN_BUSY));

void displayInit(bool initial) {
    hspi.begin(PIN_SCK, -1, PIN_MOSI, -1);
    display.epd2.selectSPI(hspi, SPISettings(2000000, MSBFIRST, SPI_MODE0));
    display.init(0, initial, 50, false);
    display.setRotation(0);
    display.setTextColor(GxEPD_BLACK);
    display.setTextWrap(false);
}

void displayFullRefresh() {
    display.display(false);
    display.hibernate();
}

void displayPartialZone(int16_t x, int16_t y, int16_t w, int16_t h) {
    display.displayWindow(x, y, w, h);
}
