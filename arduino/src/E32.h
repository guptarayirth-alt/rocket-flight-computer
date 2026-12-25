// Part of Astro Avionics Flight Computer. Copyright (c) 2024, MIT License with Attribution (see LICENSE).
#ifndef E32_H
#define E32_H
#include <Arduino.h>

class E32Module
{
public:
    static const int MAX_MESSAGE = 56; // bytes that fit in one radio packet (Notes.md)
    E32Module(HardwareSerial &serial);
    void setup();
    bool checkAlive();                // asks the module for its settings, true if it answers
    bool sendMessage(String message); // false if the radio is still busy. Never blocks the flight loop.

private:
    void setMode(int m0, int m1);
    HardwareSerial &e32Serial;
};
#endif
