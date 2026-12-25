// Minimal stand-in for the Arduino core, so the firmware can run on a PC against a simulated rocket.
#pragma once
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <string>
#define PI 3.14159265358979
#define HIGH 1
#define LOW 0
#define INPUT 1
#define OUTPUT 3
#define SERIAL_8N1 0x800001c
typedef uint8_t byte;
enum { D0, D1, D2, D3, D4, D5, D6, D7, D8, D9, D10, D11, D12, D13, A0, A1, A2, A3, A4, A5, A6, A7 };

unsigned long millis();
void delay(unsigned long ms);
void pinMode(int pin, int mode);
void digitalWrite(int pin, int value);
int digitalRead(int pin);

class String {
  std::string s;
public:
  String() {}
  String(const char *c) : s(c) {}
  String(const std::string &c) : s(c) {}
  String(char c) : s(1, c) {}
  String(int v) : s(std::to_string(v)) {}
  String(unsigned v) : s(std::to_string(v)) {}
  String(long v) : s(std::to_string(v)) {}
  String(unsigned long v) : s(std::to_string(v)) {}
  String(double v, int d = 2) { char b[64]; snprintf(b, sizeof b, "%.*f", d, v); s = b; }
  String(float v, int d = 2) : String((double)v, d) {}
  int length() const { return (int)s.size(); }
  const char *c_str() const { return s.c_str(); }
  void trim() { size_t a = s.find_first_not_of(" \r\n\t"), b = s.find_last_not_of(" \r\n\t"); s = a == std::string::npos ? "" : s.substr(a, b - a + 1); }
  void getBytes(byte *b, unsigned n) const { strncpy((char *)b, s.c_str(), n); }
  String substring(int a, int b) const { return String(s.substr(a, b - a)); }
  String &operator+=(const String &o) { s += o.s; return *this; }
  friend String operator+(const String &a, const String &b) { return String(a.s + b.s); }
  bool operator==(const char *c) const { return s == c; }
};

class HardwareSerial {
public:
  int id; std::string in; int rx = -1, tx = -1; long baud = 0;
  HardwareSerial(int i) : id(i) {}
  void begin(long b, int = 0, int r = -1, int t = -1) { baud = b; rx = r; tx = t; }
  void setTimeout(int) {}
  size_t setTxBufferSize(size_t n) { return n; }
  int availableForWrite() { return 256; }
  int available() { return (int)in.size(); }
  int read() { if (in.empty()) return -1; int c = (unsigned char)in[0]; in.erase(0, 1); return c; }
  void flush() {}
  String readStringUntil(char e) { std::string o; while (!in.empty()) { char c = in[0]; in.erase(0, 1); if (c == e) break; o += c; } return String(o); }
  size_t write(const uint8_t *d, size_t n);
  size_t write(uint8_t b) { return write(&b, 1); }
  template <class T> void print(const T &v, int d) { String x((double)v, d); write((const uint8_t *)x.c_str(), x.length()); }
  template <class T> void println(const T &v, int d) { print(v, d); print("\r\n"); }
  template <class T> void print(const T &v) { String x(v); write((const uint8_t *)x.c_str(), x.length()); }
  template <class T> void println(const T &v) { print(v); print("\r\n"); }
};
extern HardwareSerial Serial, Serial0, Serial1, Serial2;
