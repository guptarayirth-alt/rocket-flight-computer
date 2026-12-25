#pragma once
#include <Arduino.h>
struct SoftwareSerial : HardwareSerial { SoftwareSerial(int, int) : HardwareSerial(5) {} };
