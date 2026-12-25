// Checks the GPS sentence reader with good, damaged and empty sentences.
#include "gps.h"
#include <Adafruit_BMP3XX.h>
HardwareSerial Serial(9), Serial0(0), Serial1(1), Serial2(2);
static unsigned long t = 0;
unsigned long millis() { return t; }
size_t HardwareSerial::write(const uint8_t *, size_t n) { return n; }
static int bad = 0;
static void check(const char *name, bool ok) { printf("%s %s\n", ok ? "PASS" : "FAIL", name); bad += !ok; }
static bool feed(std::string body, bool damage = false) {
  int c = 0; for (char x : body) c ^= x;
  char line[128]; snprintf(line, 128, "$%s*%02X", body.c_str(), damage ? c ^ 1 : c);
  return parseNMEA(line);
}
int main() {
  check("GGA accepted", feed("GNGGA,101010.000,1732.6952,N,07834.3101,E,1,09,0.9,545.0,M,-70.0,M,,"));
  GPSData d = readGPSData();
  check("north and east", d.fix && std::fabs(d.lat - 17.544920) < 1e-5 && std::fabs(d.lng - 78.571835) < 1e-5 && d.alt == 545);
  feed("GPRMC,101010.000,A,1732.6952,S,07834.3101,W,10.00,90.00,240325,,,A");
  d = readGPSData();
  check("south and west are negative", d.lat < 0 && d.lng < 0);
  check("speed in m/s", std::fabs(d.vel - 5.144) < 0.01 && d.dir == 90);
  check("damaged sentence refused", !feed("GNGGA,101010.000,0000.0000,N,00000.0000,E,1,09,0.9,1.0,M,0,M,,", true) && readGPSData().lat == d.lat);
  feed("GNGGA,101010.000,,,,,0,00,,,M,,M,,");
  check("no fix keeps last position", !readGPSData().fix && readGPSData().lat == d.lat);
  Serial0.in = "GNGGA,junk\n$GNG"; updateGPS();
  check("half a sentence is not enough", !checkAlive());
  return bad != 0;
}
