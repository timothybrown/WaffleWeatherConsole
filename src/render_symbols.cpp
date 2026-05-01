#include "render_symbols.h"

RenderSymbol trendSymbolForTrend(int8_t trend) {
    if (trend > 0) return RENDER_SYMBOL_UP;
    if (trend < 0) return RENDER_SYMBOL_DOWN;
    return RENDER_SYMBOL_STEADY;
}

RenderSymbol trendSymbolForDelta(float diff, float threshold) {
    if (diff > threshold) return RENDER_SYMBOL_UP;
    if (diff < -threshold) return RENDER_SYMBOL_DOWN;
    return RENDER_SYMBOL_STEADY;
}

RenderSymbolGeometry renderSymbolGeometry(RenderSymbol symbol,
                                          int16_t cx, int16_t cy,
                                          uint8_t halfSize) {
    RenderSymbolGeometry geometry = {};
    if (symbol == RENDER_SYMBOL_STEADY) {
        int16_t width = (int16_t)(halfSize + halfSize - 1);
        int16_t height = (int16_t)(halfSize + 1);
        geometry.geometry = RENDER_SYMBOL_GEOMETRY_RECT;
        geometry.rect = {
            (int16_t)(cx - width / 2),
            (int16_t)(cy - height / 2),
            width,
            height
        };
        return geometry;
    }

    geometry.geometry = RENDER_SYMBOL_GEOMETRY_TRIANGLE;
    if (symbol == RENDER_SYMBOL_UP) {
        geometry.triangle = {
            cx,
            (int16_t)(cy - halfSize),
            (int16_t)(cx - halfSize),
            (int16_t)(cy + halfSize),
            (int16_t)(cx + halfSize),
            (int16_t)(cy + halfSize)
        };
    } else {
        geometry.triangle = {
            cx,
            (int16_t)(cy + halfSize),
            (int16_t)(cx - halfSize),
            (int16_t)(cy - halfSize),
            (int16_t)(cx + halfSize),
            (int16_t)(cy - halfSize)
        };
    }
    return geometry;
}

int16_t highLowTemperatureRowWidth(uint16_t highTextWidth,
                                   uint16_t lowTextWidth,
                                   uint16_t unitTextWidth,
                                   uint8_t symbolWidth,
                                   uint8_t symbolTextGap,
                                   uint8_t textDegreeGap,
                                   uint8_t degreeWidth,
                                   uint8_t degreeUnitGap,
                                   uint8_t itemGap) {
    int16_t highItemW = (int16_t)(symbolWidth + symbolTextGap + highTextWidth +
                                 textDegreeGap + degreeWidth + degreeUnitGap +
                                 unitTextWidth);
    int16_t lowItemW = (int16_t)(symbolWidth + symbolTextGap + lowTextWidth +
                                textDegreeGap + degreeWidth + degreeUnitGap +
                                unitTextWidth);
    return (int16_t)(highItemW + itemGap + lowItemW);
}
