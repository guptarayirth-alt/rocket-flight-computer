// Part of Astro Avionics Flight Computer. Copyright (c) 2024, MIT License with Attribution (see LICENSE).
// The decisions that fire parachutes. No hardware code here, so it can be tested on a PC.
#ifndef FLIGHT_LOGIC_H
#define FLIGHT_LOGIC_H

struct FlightInput {
    unsigned long now = 0; // ms
    bool bmpAlive = false;
    bool imuAlive = false;
    float height = 0;      // BMP height above ground (m)
    float velBmp = 0;      // m/s, up is positive
    float heightImu = 0;
    float velImu = 0;
    bool tipOver = false;
};

// True only after a condition has held for several readings in a row, so one bad reading cannot act.
class Consecutive {
public:
    bool check(bool condition, int needed);
    void reset() { count = 0; }
private:
    int count = 0;
};

class FlightLogic {
public:
    bool launched(const FlightInput &in);
    bool apogee(const FlightInput &in);
    bool mainNeeded(const FlightInput &in);
    bool backupNeeded(const FlightInput &in);
    bool landed(const FlightInput &in); // stays true once the rocket is down
private:
    Consecutive launchCount, bmpApogee, tipApogee, agreeApogee, mainCount, backupCount;
    unsigned long stillSince = 0;
    bool still = false;
    bool isLanded = false;
};
#endif
