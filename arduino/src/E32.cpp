// Part of Astro Avionics Flight Computer. Copyright (c) 2024, MIT License with Attribution (see LICENSE).
#include "E32.h"
#include "config.h"

E32Module::E32Module(HardwareSerial &serial) : e32Serial(serial) {}

void E32Module::setMode(int m0, int m1)
{
    digitalWrite(E32_M0, m0);
    digitalWrite(E32_M1, m1);
    delay(50); // the module needs a moment to change mode
}

void E32Module::setup()
{
    pinMode(E32_M0, OUTPUT);
    pinMode(E32_M1, OUTPUT);
    e32Serial.setTxBufferSize(256);
    e32Serial.begin(E32_BAUD, SERIAL_8N1, E32_RX_PIN, E32_TX_PIN);
    setMode(LOW, LOW); // normal transmission
}

bool E32Module::checkAlive()
{
    while (e32Serial.available()) e32Serial.read();
    setMode(HIGH, HIGH); // settings mode, always 9600 baud
    const uint8_t readSettings[3] = {0xC1, 0xC1, 0xC1};
    e32Serial.write(readSettings, 3);
    e32Serial.flush();
    delay(100);
    bool alive = e32Serial.available() >= 6 && e32Serial.read() == 0xC0;
    while (e32Serial.available()) e32Serial.read();
    setMode(LOW, LOW);
    return alive;
}

bool E32Module::sendMessage(String message)
{
    int length = message.length();
    if (length > MAX_MESSAGE) length = MAX_MESSAGE;
    if (e32Serial.availableForWrite() < length + 1) return false;
    e32Serial.write((const uint8_t *)message.c_str(), length);
    e32Serial.write((uint8_t)'\n');
    return true;
}
