// Part of Astro Avionics Flight Computer. Copyright (c) 2024, MIT License with Attribution (see LICENSE).
#ifndef TRIGGER_EJECTION_CHARGES_H
#define TRIGGER_EJECTION_CHARGES_H

void setupRelays(); // must run first thing at power-on, so every relay is held OFF
// each turns its relay on for the given time in ms, then off
void triggerMainEjectionCharges(int time);
void triggerDrogueEjectionCharges(int time);
void triggerBackupEjectionCharges(int time);
#endif
