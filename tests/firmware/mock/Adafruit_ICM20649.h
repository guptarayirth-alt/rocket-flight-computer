#pragma once
#define ICM20649_ACCEL_RANGE_30_G 3
#define ICM20649_GYRO_RANGE_4000_DPS 3
struct sensors_event_t { struct { float x, y, z; } acceleration, gyro; float temperature; };
class Adafruit_ICM20649 {
public:
  bool begin_I2C();
  bool getEvent(sensors_event_t *a, sensors_event_t *g, sensors_event_t *t);
  void setAccelRange(int) {}
  void setGyroRange(int) {}
};
