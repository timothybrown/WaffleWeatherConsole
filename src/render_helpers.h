#ifndef RENDER_HELPERS_H
#define RENDER_HELPERS_H

#include "render_symbols.h"

#include <stdint.h>

void drawCenteredText(const char* text, int16_t x, int16_t y, int16_t w);
void drawDegree(int16_t x, int16_t y, int16_t r);
void drawRenderSymbol(RenderSymbol symbol, int16_t cx, int16_t cy, uint8_t halfSize);

#endif
