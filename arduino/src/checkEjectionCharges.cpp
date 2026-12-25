// Part of Astro Avionics Flight Computer. Copyright (c) 2024, MIT License with Attribution (see LICENSE).
#include "checkEjectionCharges.h"
#include "config.h"

void setupContinuityCheck()
{
    const int power[3] = {MAIN_POWER, DROGUE_POWER, BACKUP_POWER};
    const int detect[3] = {MAIN_DETECT, DROGUE_DETECT, BACKUP_DETECT};
    for (int i = 0; i < 3; i++)
    {
        pinMode(power[i], OUTPUT);
        digitalWrite(power[i], LOW);
        pinMode(detect[i], INPUT);
    }
}

// the detect pin reads LOW when a charge is connected
static int getContinuityStatus(int detectPin, int powerPin)
{
    digitalWrite(powerPin, HIGH);
    delay(10);
    int connected = digitalRead(detectPin) == LOW ? 1 : 0;
    digitalWrite(powerPin, LOW);
    return connected;
}

int checkMainEjectionCharges() { return getContinuityStatus(MAIN_DETECT, MAIN_POWER); }
int checkDrogueEjectionCharges() { return getContinuityStatus(DROGUE_DETECT, DROGUE_POWER); }
int checkBackupEjectionCharges() { return getContinuityStatus(BACKUP_DETECT, BACKUP_POWER); }
