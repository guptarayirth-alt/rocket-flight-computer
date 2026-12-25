// Runs the real firmware source against a simulated rocket and reports what the parachute relays did.
// usage: sim <scenario> [csv]
#include <Arduino.h>
#include <Wire.h>
#include <Adafruit_BMP3XX.h>
#include <Adafruit_ICM20649.h>
#include <fstream>
#include <random>
#include <sstream>
#include <vector>
void setup(); void loop();
HardwareSerial Serial(9), Serial0(0), Serial1(1), Serial2(2);
TwoWire Wire;

static std::string scen;
static bool is(const char *s) { return scen == s; }
static double T = 0;                       // seconds
static const double LAUNCH = 300, SITE = 620; // long pad wait, launch site above sea level
static double h = 0, v = 0, a = 0, tilt = 0, rate = 0, peak = 0;
static int mode_[32], val[32];
struct Charge { const char *name; int relay, power, detect; bool good, fired; int shots; double t, h, v; };
static Charge ch[3] = {{"DROGUE", D8, D4, D6, true, false, 0, 0, 0, 0}, {"MAIN", D9, D5, A0, true, false, 0, 0, 0, 0}, {"BACKUP", D7, D3, D2, true, false, 0, 0, 0, 0}};
static std::mt19937 rng(7);
static double noise(double s) { return std::normal_distribution<double>(0, s)(rng); }
static std::vector<std::array<double, 3>> rec;
static double landedAt = -1; static int beepsAfterLanding = 0, padFires = 0;
static std::string piLog, lora; static size_t maxLora = 0;
static void report();

static void step(double dt) {
  T += dt;
  double t = T - LAUNCH;
  if (t < 0) return;
  double oldv = v;
  if (is("replay")) {
    static size_t i = 0;
    while (i + 1 < rec.size() && rec[i + 1][0] <= t) i++;
    if (i + 1 < rec.size()) {
      double f = (t - rec[i][0]) / (rec[i + 1][0] - rec[i][0]);
      double nh = rec[i][1] + f * (rec[i + 1][1] - rec[i][1]);
      v = (nh - h) / dt; h = nh; a = rec[i][2];
    } else { v = a = 0; h = 0; if (landedAt < 0) landedAt = T; }
  } else if (landedAt < 0) {
    double thrust = t < 2.5 ? 150 : 0;
    // drag as deceleration = k v^2, chosen for ~12 m/s under drogue and ~5 m/s under main
    double k = 0.0004;
    if (ch[0].fired) k = 9.81 / (12.0 * 12);
    if (ch[1].fired || ch[2].fired) k = 9.81 / (5.0 * 5);
    double drag = -k * v * std::fabs(v);
    if (drag > 80) drag = 80; if (drag < -80) drag = -80;
    a = thrust - 9.81 + drag;
    v += a * dt; h += v * dt;
    if (h <= 0 && t > 1) { h = v = a = 0; landedAt = T; }
  } else a = 0;
  (void)oldv;
  peak = std::max(peak, h);
  rate = (t > 5 && v < 3 && tilt < 120) ? 2.0 : 0;
  tilt += rate * dt * 180 / PI;
}
static void finishCheck() { if (T > LAUNCH + 1500 || (landedAt > 0 && T > landedAt + 60)) { report(); exit(0); } }
unsigned long millis() { step(0.00002); finishCheck(); return (unsigned long)(T * 1000); }
static void relays() {
  for (auto &c : ch) {
    bool on = mode_[c.relay] == OUTPUT && val[c.relay];
    static bool was[3]; bool &w = was[&c - ch];
    if (on && !w) {
      c.shots++;
      if (T < LAUNCH || landedAt > 0) padFires++;
      if (c.shots == 1) { c.t = T - LAUNCH; c.h = h; c.v = v; }
      if (c.good) c.fired = true;
    }
    w = on;
  }
}
void delay(unsigned long ms) {
  static double gpsNext = 0;
  finishCheck();
  for (unsigned long i = 0; i < ms; i++) step(0.001);
  if (T > gpsNext) { // L86 style output, once a second
    gpsNext = T + 1;
    auto add = [](std::string b) { int c = 0; for (char x : b) c ^= x; char e[8]; snprintf(e, 8, "*%02X\r\n", c); Serial0.in += "$" + b + e; };
    char b[128]; snprintf(b, 128, "GNGGA,101010.000,1732.6952,S,07834.3101,W,1,09,0.9,%.1f,M,-70.0,M,,", h + SITE); add(b);
    add("GNRMC,101010.000,A,1732.6952,S,07834.3101,W,10.00,90.00,240325,,,A");
  }
}
void pinMode(int p, int m) { mode_[p] = m; relays(); }
void digitalWrite(int p, int x) { if (p == A1 && x && !val[p] && landedAt > 0 && mode_[p] == OUTPUT && T > landedAt + 15) beepsAfterLanding++; val[p] = x; relays(); }
int digitalRead(int p) {
  for (auto &c : ch) if (c.detect == p) return (mode_[c.power] == OUTPUT && val[c.power] && !c.fired && !(is("main_unplugged") && &c == &ch[1])) ? LOW : HIGH;
  return LOW;
}
size_t HardwareSerial::write(const uint8_t *d, size_t n) {
  std::string s((const char *)d, n);
  if (id == 2) { piLog += s; if (s.find("PING") != std::string::npos && !is("no_pi")) in += "PONG\n"; }
  if (id == 1) {
    if (n == 3 && d[0] == 0xC1) in += std::string("\xC0\x00\x00\x1A\x06\x44", 6);
    else { lora += s; maxLora = std::max(maxLora, n); }
  }
  return n;
}
bool Adafruit_BMP3XX::begin_I2C(int) { return !is("bmp_dead"); }
bool Adafruit_BMP3XX::performReading() {
  delay(2); // a sensor read takes time
  if (is("bmp_dead") || (is("bmp_dies") && T > LAUNCH + 6)) return false;
  if (is("bmp_glitch") && std::uniform_int_distribution<int>(0, 49)(rng) == 0) return false;
  pressure = 101520 * std::pow(1 - (h + SITE + noise(0.12)) / 44330, 1 / 0.1903);
  return true;
}
bool Adafruit_ICM20649::begin_I2C() { return !is("imu_dead"); }
bool Adafruit_ICM20649::getEvent(sensors_event_t *A, sensors_event_t *G, sensors_event_t *t) {
  *A = {}; *G = {}; *t = {};
  if (is("imu_dead")) return false;
  double warm = T > 40 ? 0.03 : 0; // small bias drift after calibration, as real sensors have
  A->acceleration = {(float)noise(.05), (float)(a + 9.81 + warm + noise(.05)), (float)noise(.05)};
  G->gyro = {(float)(rate + noise(.005)), 0, 0};
  return true;
}
static void report() {
  printf("scenario=%s peak=%.0f landed=%.1f touchdown_ok=%d pad_or_ground_fires=%d beeps_after_landing=%d max_lora=%zu\n", scen.c_str(), peak, landedAt < 0 ? -1 : landedAt - LAUNCH, landedAt > 0, padFires, beepsAfterLanding, maxLora);
  for (auto &x : ch) printf("%s shots=%d t=%.2f h=%.0f v=%.1f\n", x.name, x.shots, x.t, x.h, x.v);
  printf("serial raspi rx=%d tx=%d baud=%ld lora rx=%d tx=%d baud=%ld gps rx=%d tx=%d baud=%ld\n", Serial2.rx, Serial2.tx, Serial2.baud, Serial1.rx, Serial1.tx, Serial1.baud, Serial0.rx, Serial0.tx, Serial0.baud);
  if (getenv("LOGS")) { std::ofstream("pi.log") << piLog; std::ofstream("lora.log") << lora; }
}
int main(int c, char **av) {
  scen = c > 1 ? av[1] : "normal";
  if (is("replay")) { std::ifstream f(av[2]); std::string l; getline(f, l); while (getline(f, l)) { std::array<double, 3> r; char x; std::stringstream s(l); s >> r[0] >> x >> r[1] >> x >> r[2]; r[0] /= 1000; rec.push_back(r); } }
  if (is("drogue_dud")) ch[0].good = false;
  if (is("main_dud") || is("main_unplugged")) ch[1].good = false;
  setup();
  for (;;) { double b = T; loop(); if (T == b) delay(1); }
}
