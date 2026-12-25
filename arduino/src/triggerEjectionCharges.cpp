// Part of Astro Avionics Flight Computer. Copyright (c) 2024, MIT License with Attribution (see LICENSE).
#include "triggerEjectionCharges.h"
#include "config.h"

void setupRelays()
{
    const int relays[3] = {RELAY_MAIN, RELAY_DROGUE, RELAY_BACKUP};
    for (int relay : relays)
    {
        digitalWrite(relay, LOW); // set the level first so the pin never pulses HIGH
        pinMode(relay, OUTPUT);
        digitalWrite(relay, LOW);
    }
}

static void triggerRelay(int relayPin, int time)
{
    digitalWrite(relayPin, HIGH);
    delay(time);
    digitalWrite(relayPin, LOW);
}

void triggerMainEjectionCharges(int time) { triggerRelay(RELAY_MAIN, time); }
void triggerDrogueEjectionCharges(int time) { triggerRelay(RELAY_DROGUE, time); }
void triggerBackupEjectionCharges(int time) { triggerRelay(RELAY_BACKUP, time); }
