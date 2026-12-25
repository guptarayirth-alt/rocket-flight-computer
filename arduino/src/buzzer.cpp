// Part of Astro Avionics Flight Computer. Copyright (c) 2024, MIT License with Attribution (see LICENSE).
#include "buzzer.h"
#include "config.h"

void setupBuzzer()
{
    pinMode(BUZZER_PIN, OUTPUT);
    digitalWrite(BUZZER_PIN, LOW);
}

void beep(int onTime, int offTime)
{
    digitalWrite(BUZZER_PIN, HIGH);
    delay(onTime);
    digitalWrite(BUZZER_PIN, LOW);
    delay(offTime);
}

void playCalibrationStartTone()
{
    for (int i = 0; i < 3; i++) beep(100, 100);
    beep(200, 200);
}

void playCalibrationEndTone()
{
    beep(200, 200);
    for (int i = 0; i < 3; i++) beep(100, 100);
}
