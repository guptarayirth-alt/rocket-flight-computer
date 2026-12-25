// Part of Astro Avionics Flight Computer. Copyright (c) 2024, MIT License with Attribution (see LICENSE).
#include "bmp.h"
#include "config.h"
#include <math.h>

BMPSensor::BMPSensor(int sda, int scl) : sdaPin(sda), sclPin(scl) {}

bool BMPSensor::begin()
{
    pinMode(BMP_POWER, OUTPUT);
    digitalWrite(BMP_POWER, HIGH);
    delay(10); // let the sensor power up
    Wire.begin(sdaPin, sclPin);

    started = bmp.begin_I2C(0x77);
    if (!started)
    {
        Serial.println("Could not find a valid BMP390 sensor, check wiring!");
        return false;
    }
    // oversampling reduces noise. Do not combine with the IIR filter.
    bmp.setTemperatureOversampling(BMP3_OVERSAMPLING_4X);
    bmp.setPressureOversampling(BMP3_OVERSAMPLING_8X);
    return true;
}

bool BMPSensor::update()
{
    if (!started) return false;
    if (!bmp.performReading() || bmp.pressure <= 0)
    {
        failures++; // keep the last good values instead of inventing one
        return false;
    }
    failures = 0;

    unsigned long now = millis();
    pressure = bmp.pressure;
    // standard barometric formula
    float newAltitude = 44330 * (1.0 - pow(pressure / SEA_LEVEL_PRESSURE, 0.1903));
    float dt = (now - prevTime) / 1000.0;

    if (havePrevious && dt < 0.04) { return true; } // too soon for a useful velocity
    if (havePrevious) velocity = (newAltitude - altitude) / dt;
    altitude = newAltitude;
    prevTime = now;
    havePrevious = true;
    return true;
}

bool BMPSensor::isAlive() { return started && failures < 10; }
