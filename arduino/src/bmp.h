// Part of Astro Avionics Flight Computer. Copyright (c) 2024, MIT License with Attribution (see LICENSE).
#ifndef BMP_H
#define BMP_H
#include <Wire.h>
#include <Adafruit_BMP3XX.h>
#include "bmp3.h"

class BMPSensor
{
public:
    BMPSensor(int sdaPin, int sclPin);
    bool begin();
    bool update();      // take one reading. Call once per loop, then use the getters.
    bool isAlive();     // false after 10 failed readings in a row
    float getAltitude() { return altitude; } // m above sea level
    float getPressure() { return pressure; } // Pa
    float getVelocity() { return velocity; } // m/s, up is positive

private:
    Adafruit_BMP3XX bmp;
    int sdaPin, sclPin;
    float altitude = 0, pressure = 0, velocity = 0;
    unsigned long prevTime = 0;
    bool started = false, havePrevious = false;
    int failures = 0;
};
#endif
