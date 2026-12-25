#pragma once
#define BMP3_OVERSAMPLING_4X 2
#define BMP3_OVERSAMPLING_8X 3
class Adafruit_BMP3XX {
public:
  double pressure = 0, temperature = 25;
  bool begin_I2C(int);
  bool performReading();
  void setTemperatureOversampling(int) {}
  void setPressureOversampling(int) {}
};
