// Part of Astro Avionics Flight Computer. Copyright (c) 2024, MIT License with Attribution (see LICENSE).
#ifndef BUZZER_H
#define BUZZER_H

void setupBuzzer();
void beep(int onTime, int offTime); // ms

// plays _ _ _ . takes 1 second
void playCalibrationStartTone();

// plays . _ _ _ takes 1 second
void playCalibrationEndTone();
#endif
