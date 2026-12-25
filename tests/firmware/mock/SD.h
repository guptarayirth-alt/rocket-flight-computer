#pragma once
#include <Arduino.h>
#define FILE_WRITE 1
struct File { void println(const String &) {} void flush() {} void close() {} };
struct SDClass { bool begin(int) { return true; } bool exists(const char *) { return true; } bool mkdir(const char *) { return true; } File open(const char *, int) { return File(); } };
extern SDClass SD;
