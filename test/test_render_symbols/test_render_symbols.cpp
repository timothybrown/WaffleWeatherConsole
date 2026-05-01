#include <unity.h>
#include "render_symbols.h"

void test_trend_symbol_for_signed_trend() {
    TEST_ASSERT_EQUAL(RENDER_SYMBOL_UP, trendSymbolForTrend(1));
    TEST_ASSERT_EQUAL(RENDER_SYMBOL_DOWN, trendSymbolForTrend(-1));
    TEST_ASSERT_EQUAL(RENDER_SYMBOL_STEADY, trendSymbolForTrend(0));
}

void test_trend_symbol_for_delta_respects_threshold() {
    TEST_ASSERT_EQUAL(RENDER_SYMBOL_UP, trendSymbolForDelta(0.04f, 0.03f));
    TEST_ASSERT_EQUAL(RENDER_SYMBOL_DOWN, trendSymbolForDelta(-0.04f, 0.03f));
    TEST_ASSERT_EQUAL(RENDER_SYMBOL_STEADY, trendSymbolForDelta(0.03f, 0.03f));
    TEST_ASSERT_EQUAL(RENDER_SYMBOL_STEADY, trendSymbolForDelta(-0.03f, 0.03f));
}

void test_steady_symbol_uses_filled_rectangle_geometry() {
    RenderSymbolGeometry geometry = renderSymbolGeometry(RENDER_SYMBOL_STEADY, 20, 30, 5);
    TEST_ASSERT_EQUAL(RENDER_SYMBOL_GEOMETRY_RECT, geometry.geometry);
    TEST_ASSERT_EQUAL(16, geometry.rect.x);
    TEST_ASSERT_EQUAL(27, geometry.rect.y);
    TEST_ASSERT_EQUAL(9, geometry.rect.w);
    TEST_ASSERT_EQUAL(6, geometry.rect.h);
}

void test_directional_symbols_use_triangle_geometry() {
    RenderSymbolGeometry up = renderSymbolGeometry(RENDER_SYMBOL_UP, 20, 30, 5);
    TEST_ASSERT_EQUAL(RENDER_SYMBOL_GEOMETRY_TRIANGLE, up.geometry);
    TEST_ASSERT_EQUAL(20, up.triangle.x0);
    TEST_ASSERT_EQUAL(25, up.triangle.y0);
    TEST_ASSERT_EQUAL(15, up.triangle.x1);
    TEST_ASSERT_EQUAL(35, up.triangle.y1);
    TEST_ASSERT_EQUAL(25, up.triangle.x2);
    TEST_ASSERT_EQUAL(35, up.triangle.y2);

    RenderSymbolGeometry down = renderSymbolGeometry(RENDER_SYMBOL_DOWN, 20, 30, 5);
    TEST_ASSERT_EQUAL(RENDER_SYMBOL_GEOMETRY_TRIANGLE, down.geometry);
    TEST_ASSERT_EQUAL(20, down.triangle.x0);
    TEST_ASSERT_EQUAL(35, down.triangle.y0);
    TEST_ASSERT_EQUAL(15, down.triangle.x1);
    TEST_ASSERT_EQUAL(25, down.triangle.y1);
    TEST_ASSERT_EQUAL(25, down.triangle.x2);
    TEST_ASSERT_EQUAL(25, down.triangle.y2);
}

void test_high_low_temperature_row_width_includes_degree_and_unit() {
    TEST_ASSERT_EQUAL(104, highLowTemperatureRowWidth(12, 14, 7, 9, 6, 1, 5, 2, 18));
}

int main() {
    UNITY_BEGIN();
    RUN_TEST(test_trend_symbol_for_signed_trend);
    RUN_TEST(test_trend_symbol_for_delta_respects_threshold);
    RUN_TEST(test_steady_symbol_uses_filled_rectangle_geometry);
    RUN_TEST(test_directional_symbols_use_triangle_geometry);
    RUN_TEST(test_high_low_temperature_row_width_includes_degree_and_unit);
    return UNITY_END();
}
