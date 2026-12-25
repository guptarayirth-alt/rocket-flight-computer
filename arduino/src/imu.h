// Part of Astro Avionics Flight Computer. Copyright (c) 2024, MIT License with Attribution (see LICENSE).
// The rocket's long axis is the IMU's Y axis.
#ifndef IMU_H
#define IMU_H
#include <Wire.h>
#include <Adafruit_ICM20649.h>
#include <Arduino.h>
#include <math.h>

struct IMUReading {
    double roll = 0, yaw = 0, pitch = 0;          // degrees, yaw is the raw turn rate
    double accel_x = 0, accel_y = 0, accel_z = 0; // m/s^2, with the value at rest removed
};

int setupIMU();                       // 1 if the sensor was found, 0 otherwise
void calibrateIMU(int samples = 500); // rocket must be still
bool updateIMU();                     // take one reading. Call once per loop, then use the functions below.
void resetIMUMotion();                // clear speed, height and tilt. Used while still on the pad.
bool isIMUAlive();
IMUReading readIMU();
float getVelocityIMU();
float getHeightIMU();
bool isRocketTippingOver();
#endif
