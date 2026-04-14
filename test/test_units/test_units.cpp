#include <unity.h>
#include "units.h"

void test_celsius_to_fahrenheit_freezing() {
    TEST_ASSERT_FLOAT_WITHIN(0.01, 32.0, celsiusToFahrenheit(0.0));
}

void test_celsius_to_fahrenheit_boiling() {
    TEST_ASSERT_FLOAT_WITHIN(0.01, 212.0, celsiusToFahrenheit(100.0));
}

void test_celsius_to_fahrenheit_body_temp() {
    TEST_ASSERT_FLOAT_WITHIN(0.1, 98.6, celsiusToFahrenheit(37.0));
}

void test_kmh_to_mph() {
    TEST_ASSERT_FLOAT_WITHIN(0.01, 6.21, kmhToMph(10.0));
}

void test_hpa_to_inhg() {
    TEST_ASSERT_FLOAT_WITHIN(0.01, 29.92, hpaToInhg(1013.25));
}

void test_mm_to_inches() {
    TEST_ASSERT_FLOAT_WITHIN(0.001, 1.0, mmToInches(25.4));
}

int main() {
    UNITY_BEGIN();
    RUN_TEST(test_celsius_to_fahrenheit_freezing);
    RUN_TEST(test_celsius_to_fahrenheit_boiling);
    RUN_TEST(test_celsius_to_fahrenheit_body_temp);
    RUN_TEST(test_kmh_to_mph);
    RUN_TEST(test_hpa_to_inhg);
    RUN_TEST(test_mm_to_inches);
    return UNITY_END();
}
