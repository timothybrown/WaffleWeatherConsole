#ifndef RENDER_SYMBOLS_H
#define RENDER_SYMBOLS_H

#include <stdint.h>

enum RenderSymbol {
    RENDER_SYMBOL_UP,
    RENDER_SYMBOL_DOWN,
    RENDER_SYMBOL_STEADY
};

enum RenderSymbolGeometryType {
    RENDER_SYMBOL_GEOMETRY_TRIANGLE,
    RENDER_SYMBOL_GEOMETRY_RECT
};

struct RenderSymbolTriangle {
    int16_t x0;
    int16_t y0;
    int16_t x1;
    int16_t y1;
    int16_t x2;
    int16_t y2;
};

struct RenderSymbolRect {
    int16_t x;
    int16_t y;
    int16_t w;
    int16_t h;
};

struct RenderSymbolGeometry {
    RenderSymbolGeometryType geometry;
    RenderSymbolTriangle triangle;
    RenderSymbolRect rect;
};

RenderSymbol trendSymbolForTrend(int8_t trend);
RenderSymbol trendSymbolForDelta(float diff, float threshold);
RenderSymbolGeometry renderSymbolGeometry(RenderSymbol symbol,
                                          int16_t cx, int16_t cy,
                                          uint8_t halfSize);
int16_t highLowTemperatureRowWidth(uint16_t highTextWidth,
                                   uint16_t lowTextWidth,
                                   uint16_t unitTextWidth,
                                   uint8_t symbolWidth,
                                   uint8_t symbolTextGap,
                                   uint8_t textDegreeGap,
                                   uint8_t degreeWidth,
                                   uint8_t degreeUnitGap,
                                   uint8_t itemGap);

#endif
