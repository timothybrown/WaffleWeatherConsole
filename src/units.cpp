#include "units.h"
#include "config.h"
#include "weather_values.h"

float celsiusToFahrenheit(float c) { return c * 9.0f / 5.0f + 32.0f; }
float kmhToMph(float kmh) { return kmh * 0.621371f; }
float hpaToInhg(float hpa) { return hpa * 0.02953f; }
float mmToInches(float mm) { return mm * 0.03937f; }

void convertObservation(WeatherObservation& obs) {
#if DEFAULT_IMPERIAL
    if (isValidWeatherValue(obs.temp_outdoor)) obs.temp_outdoor = celsiusToFahrenheit(obs.temp_outdoor);
    if (isValidWeatherValue(obs.temp_indoor))  obs.temp_indoor = celsiusToFahrenheit(obs.temp_indoor);
    if (isValidWeatherValue(obs.feels_like))   obs.feels_like = celsiusToFahrenheit(obs.feels_like);
    if (isValidWeatherValue(obs.dewpoint))     obs.dewpoint = celsiusToFahrenheit(obs.dewpoint);
    if (isValidWeatherValue(obs.wind_speed))   obs.wind_speed = kmhToMph(obs.wind_speed);
    if (isValidWeatherValue(obs.wind_gust))    obs.wind_gust = kmhToMph(obs.wind_gust);
    if (isValidWeatherValue(obs.pressure_rel)) obs.pressure_rel = hpaToInhg(obs.pressure_rel);
    if (isValidWeatherValue(obs.rain_rate))    obs.rain_rate = mmToInches(obs.rain_rate);
    if (isValidWeatherValue(obs.rain_daily))   obs.rain_daily = mmToInches(obs.rain_daily);
    if (isValidWeatherValue(obs.rain_monthly)) obs.rain_monthly = mmToInches(obs.rain_monthly);
    if (isValidWeatherValue(obs.temp_high))    obs.temp_high = celsiusToFahrenheit(obs.temp_high);
    if (isValidWeatherValue(obs.temp_low))     obs.temp_low = celsiusToFahrenheit(obs.temp_low);
#endif
}

void convertPressureHistory(PressureHistory& history) {
#if DEFAULT_IMPERIAL
    for (uint8_t i = 0; i < history.count; i++) {
        if (isValidWeatherValue(history.points[i].pressure_rel_avg)) {
            history.points[i].pressure_rel_avg = hpaToInhg(history.points[i].pressure_rel_avg);
        }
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
