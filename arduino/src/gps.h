// Part of Astro Avionics Flight Computer. Copyright (c) 2024, MIT License with Attribution (see LICENSE).
#ifndef GPS_H
#define GPS_H
#include <Arduino.h>

struct GPSData
{
    double lat = 0, lng = 0;       // degrees, south and west are negative
    float alt = 0, vel = 0, dir = 0; // m above sea level, m/s, degrees
    bool fix = false;
};

void setupGPS();
void updateGPS();        // read whatever the GPS has sent. Never waits.
bool checkAlive();       // true if a valid sentence arrived in the last 3 seconds
GPSData readGPSData();   // latest known position
String getCoordinates(); // "lat,lng"
String packGPSDATA(GPSData data); // "lat,lng,alt,vel,dir"
bool parseNMEA(char *line);       // returns false if the sentence is damaged or not used
#endif
