#ifndef POWER_H
#define POWER_H

#include <stdint.h>

// One-time pin + ADC attenuation setup. Call from setup().
void powerInit();

// Reads SY6974B charger IC at 0x6B (I2C1 on GPIO39/40) register 0x08.
// Returns true when VBUS status bits indicate USB is attached.
// On I2C error, logs "Power: I2C error, USB=no" and returns false.
bool powerDetectUSB();

// Enables VBAT load switch, samples ADC with calibrated mV readings,
// disables the switch, and returns battery millivolts (after 2.203x divider).
// Requires powerInit() to have run.
uint16_t powerReadBatteryMv();

#endif
