#include "power.h"
#include "config.h"
#include <Arduino.h>
#include <Wire.h>

static uint8_t readI2CReg(uint8_t addr, uint8_t reg) {
    Wire.beginTransmission(addr);
    Wire.write(reg);
    if (Wire.endTransmission() != 0) return 0xFF;
    Wire.requestFrom(addr, (uint8_t)1);
    return Wire.available() ? Wire.read() : 0xFF;
}

void powerInit() {
    pinMode(PIN_VBAT_EN, OUTPUT);
    pinMode(PIN_VBAT_ADC, INPUT);
    analogReadResolution(12);
    analogSetPinAttenuation(PIN_VBAT_ADC, ADC_11db);
}

bool powerDetectUSB() {
    Wire.begin(39, 40);
    uint8_t sysStatus = readI2CReg(0x6B, 0x08);
    Wire.end();

    if (sysStatus == 0xFF) {
        Serial1.println("Power: I2C error, USB=no");
        return false;
    }

    uint8_t vbusStat = (sysStatus >> 5) & 0x07;
    return vbusStat != 0;
}

uint16_t powerReadBatteryMv() {
    digitalWrite(PIN_VBAT_EN, HIGH);
    delayMicroseconds(500);

    uint32_t sumMv = 0;
    for (int i = 0; i < 8; i++) {
        sumMv += analogReadMilliVolts(PIN_VBAT_ADC);
        delayMicroseconds(100);
    }
    uint16_t mvAvg = sumMv / 8;
    digitalWrite(PIN_VBAT_EN, LOW);

    // Divider ratio calibrated: 4175mV actual / 1895mV at ADC = 2.203
    return (uint16_t)(mvAvg * 2.203f);
}
