#ifndef UNITS_H
#define UNITS_H

#include "weather_data.h"

float celsiusToFahrenheit(float c);
float kmhToMph(float kmh);
float hpaToInhg(float hpa);
float mmToInches(float mm);

void convertObservation(WeatherObservation& obs);
void convertPressureHistory(PressureHistory& history);

const char* tempUnit();
const char* speedUnit();
const char* pressureUnit();
const char* rainUnit();
const char* rainRateUnit();

#endif
