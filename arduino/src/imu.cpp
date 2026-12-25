// Part of Astro Avionics Flight Computer. Copyright (c) 2024, MIT License with Attribution (see LICENSE).
#include "imu.h"
#include "config.h"

static Adafruit_ICM20649 icm;
static float accelBiasX = 0, accelBiasY = 0, accelBiasZ = 0;
static float gyroBiasX = 0, gyroBiasY = 0, gyroBiasZ = 0;
static float velocityY = 0, height = 0;
static float tiltX = 0, tiltZ = 0; // degrees turned away from vertical
static unsigned long prevUpdate = 0;
static bool started = false;
static int failures = 0;
static IMUReading latest;

int setupIMU()
{
    started = icm.begin_I2C();
    if (!started)
    {
        Serial.println("Failed to find ICM20649 chip");
        return 0;
    }
    icm.setAccelRange(ICM20649_ACCEL_RANGE_30_G);
    icm.setGyroRange(ICM20649_GYRO_RANGE_4000_DPS);
    return 1;
}

void calibrateIMU(int samples)
{
    Serial.println("Calibrating... Keep the IMU steady!");
    float ax = 0, ay = 0, az = 0, gx = 0, gy = 0, gz = 0;
    int good = 0;
    for (int i = 0; i < samples; i++)
    {
        sensors_event_t accel, gyro, temp;
        if (icm.getEvent(&accel, &gyro, &temp))
        {
            ax += accel.acceleration.x; ay += accel.acceleration.y; az += accel.acceleration.z;
            gx += gyro.gyro.x; gy += gyro.gyro.y; gz += gyro.gyro.z;
            good++;
        }
        delay(5);
    }
    if (good == 0) { started = false; return; }
    // gravity is part of the bias on purpose, so a rocket at rest reads zero
    accelBiasX = ax / good; accelBiasY = ay / good; accelBiasZ = az / good;
    gyroBiasX = gx / good; gyroBiasY = gy / good; gyroBiasZ = gz / good;
    resetIMUMotion();
    Serial.println("IMU Calibration Complete!");
}

void resetIMUMotion()
{
    velocityY = height = tiltX = tiltZ = 0;
    prevUpdate = millis();
}

bool updateIMU()
{
    sensors_event_t accel, gyro, temp;
    if (!started) return false;
    if (!icm.getEvent(&accel, &gyro, &temp)) { failures++; return false; }
    failures = 0;

    unsigned long now = millis();
    float dt = (now - prevUpdate) / 1000.0;
    prevUpdate = now;

    float x = accel.acceleration.x - accelBiasX;
    float y = accel.acceleration.y - accelBiasY;
    float z = accel.acceleration.z - accelBiasZ;
    latest.accel_x = x;
    latest.accel_y = y;
    latest.accel_z = z;
    latest.roll = atan2(y, z) * 180 / PI;
    latest.pitch = atan2(-x, sqrt(y * y + z * z)) * 180 / PI;
    latest.yaw = gyro.gyro.z - gyroBiasZ;

    // add up acceleration to get speed, and speed to get height
    velocityY += y * dt;
    height += velocityY * dt;
    // add up turn rate (rad/s) to get tilt
    tiltX += (gyro.gyro.x - gyroBiasX) * dt * 180 / PI;
    tiltZ += (gyro.gyro.z - gyroBiasZ) * dt * 180 / PI;
    return true;
}

bool isIMUAlive() { return started && failures < 10; }
IMUReading readIMU() { return latest; }
float getVelocityIMU() { return velocityY; }
float getHeightIMU() { return height; }

bool isRocketTippingOver()
{
    float tilt = sqrt(tiltX * tiltX + tiltZ * tiltZ);
    return isIMUAlive() && tilt > TIP_ANGLE && latest.accel_y < COAST_ACCEL;
}
