#include "render_helpers.h"
#include "display.h"

void drawCenteredText(const char* text, int16_t x, int16_t y, int16_t w) {
    int16_t x1, y1;
    uint16_t tw, th;
    display.getTextBounds(text, 0, 0, &x1, &y1, &tw, &th);
    display.setCursor(x + (w - tw) / 2, y);
    display.print(text);
}

void drawDegree(int16_t x, int16_t y, int16_t r) {
    display.drawCircle(x, y, r, GxEPD_BLACK);
    display.drawCircle(x, y, r - 1, GxEPD_BLACK);
}

void drawRenderSymbol(RenderSymbol symbol, int16_t cx, int16_t cy, uint8_t halfSize) {
    RenderSymbolGeometry geometry = renderSymbolGeometry(symbol, cx, cy, halfSize);
    if (geometry.geometry == RENDER_SYMBOL_GEOMETRY_RECT) {
        display.fillRect(geometry.rect.x, geometry.rect.y,
                         geometry.rect.w, geometry.rect.h,
                         GxEPD_BLACK);
        return;
    }

    display.fillTriangle(geometry.triangle.x0, geometry.triangle.y0,
                         geometry.triangle.x1, geometry.triangle.y1,
                         geometry.triangle.x2, geometry.triangle.y2,
                         GxEPD_BLACK);
}
