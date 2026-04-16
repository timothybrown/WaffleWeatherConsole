#include "units.h"
#include "config.h"

float celsiusToFahrenheit(float c) { return c * 9.0f / 5.0f + 32.0f; }
float kmhToMph(float kmh) { return kmh * 0.621371f; }
float hpaToInhg(float hpa) { return hpa * 0.02953f; }
float mmToInches(float mm) { return mm * 0.03937f; }

static bool isValid(float v) { return v > -998.0f; }

void convertObservation(WeatherObservation& obs) {
#if DEFAULT_IMPERIAL
    if (isValid(obs.temp_outdoor)) obs.temp_outdoor = celsiusToFahrenheit(obs.temp_outdoor);
    if (isValid(obs.temp_indoor))  obs.temp_indoor = celsiusToFahrenheit(obs.temp_indoor);
    if (isValid(obs.feels_like))   obs.feels_like = celsiusToFahrenheit(obs.feels_like);
    if (isValid(obs.dewpoint))     obs.dewpoint = celsiusToFahrenheit(obs.dewpoint);
    if (isValid(obs.wind_speed))   obs.wind_speed = kmhToMph(obs.wind_speed);
    if (isValid(obs.wind_gust))    obs.wind_gust = kmhToMph(obs.wind_gust);
    if (isValid(obs.pressure_rel)) obs.pressure_rel = hpaToInhg(obs.pressure_rel);
    if (isValid(obs.rain_rate))    obs.rain_rate = mmToInches(obs.rain_rate);
    if (isValid(obs.rain_daily))   obs.rain_daily = mmToInches(obs.rain_daily);
    if (isValid(obs.rain_monthly)) obs.rain_monthly = mmToInches(obs.rain_monthly);
    if (isValid(obs.temp_high))    obs.temp_high = celsiusToFahrenheit(obs.temp_high);
    if (isValid(obs.temp_low))     obs.temp_low = celsiusToFahrenheit(obs.temp_low);
#endif
}

void convertPressureHistory(PressureHistory& history) {
#if DEFAULT_IMPERIAL
    for (uint8_t i = 0; i < history.count; i++) {
        history.points[i].pressure_rel_avg = hpaToInhg(history.points[i].pressure_rel_avg);
    }
#endif
}

const char* tempUnit() {
#if DEFAULT_IMPERIAL
    return "F";
#else
    return "C";
#endif
}

const char* speedUnit() {
#if DEFAULT_IMPERIAL
    return "mph";
#else
    return "km/h";
#endif
}

const char* pressureUnit() {
#if DEFAULT_IMPERIAL
    return "inHg";
#else
    return "hPa";
#endif
}

const char* rainUnit() {
#if DEFAULT_IMPERIAL
    return "in";
#else
    return "mm";
#endif
}

const char* rainRateUnit() {
#if DEFAULT_IMPERIAL
    return "in/h";
#else
    return "mm/h";
#endif
}
