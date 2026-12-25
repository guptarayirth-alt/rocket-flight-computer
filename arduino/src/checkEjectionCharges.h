// Part of Astro Avionics Flight Computer. Copyright (c) 2024, MIT License with Attribution (see LICENSE).
#ifndef CHECK_EJECTION_CHARGES_H
#define CHECK_EJECTION_CHARGES_H

void setupContinuityCheck(); // must run before any check
// each returns 1 if the charge is connected, 0 if not
int checkMainEjectionCharges();
int checkDrogueEjectionCharges();
int checkBackupEjectionCharges();
#endif
