// Part of Astro Avionics Flight Computer. Copyright (c) 2024, MIT License with Attribution (see LICENSE).
#include "gps.h"
#include "config.h"
#include <stdlib.h>
#include <string.h>

#define SerialGPS Serial0

static GPSData latest;
static unsigned long lastSentence = 0;
static bool heard = false;

void setupGPS()
{
    static bool setup_done = false;
    if (setup_done) return;
    SerialGPS.begin(GPS_BAUD, SERIAL_8N1, GPS_RX_PIN, GPS_TX_PIN);
    setup_done = true;
}

// NMEA gives ddmm.mmmm, we want decimal degrees
static double toDegrees(const char *value, const char *hemisphere)
{
    double raw = atof(value);
    int degrees = (int)(raw / 100);
    double result = degrees + (raw - degrees * 100) / 60.0;
    return (hemisphere[0] == 'S' || hemisphere[0] == 'W') ? -result : result;
}

static bool checksumOK(char *line)
{
    char *star = strchr(line, '*');
    if (line[0] != '$' || !star) return false;
    unsigned char sum = 0;
    for (char *p = line + 1; p < star; p++) sum ^= *p;
    if (strtol(star + 1, NULL, 16) != sum) return false;
    *star = 0;
    return true;
}

bool parseNMEA(char *line)
{
    if (!checksumOK(line)) return false;

    // split by hand: strtok skips empty fields, and they are common before the GPS has a fix
    char *field[20];
    int n = 0;
    field[n++] = line;
    for (char *p = line; *p && n < 20; p++)
        if (*p == ',') { *p = 0; field[n++] = p + 1; }

    if (strlen(field[0]) < 6) return false;
    const char *type = field[0] + 3; // skip $GP, $GN, ...
    if (!strcmp(type, "GGA") && n > 9)
    {
        latest.fix = atoi(field[6]) > 0;
        if (latest.fix)
        {
            latest.lat = toDegrees(field[2], field[3]);
            latest.lng = toDegrees(field[4], field[5]);
            latest.alt = atof(field[9]);
        }
        return true;
    }
    if (!strcmp(type, "RMC") && n > 8)
    {
        latest.fix = field[2][0] == 'A';
        if (latest.fix)
        {
            latest.lat = toDegrees(field[3], field[4]);
            latest.lng = toDegrees(field[5], field[6]);
            latest.vel = atof(field[7]) * 0.514444; // knots to m/s
            latest.dir = atof(field[8]);
        }
        return true;
    }
    return false;
}

void updateGPS()
{
    static char line[100];
    static unsigned int length = 0;
    while (SerialGPS.available())
    {
        char c = SerialGPS.read();
        if (c == '$') length = 0;
        if (c == '\n')
        {
            line[length] = 0;
            if (parseNMEA(line)) { lastSentence = millis(); heard = true; }
            length = 0;
        }
        else if (length < sizeof(line) - 1) line[length++] = c;
    }
}

bool checkAlive() { return heard && millis() - lastSentence < 3000; }
GPSData readGPSData() { return latest; }
String getCoordinates() { return String(latest.lat, 6) + "," + String(latest.lng, 6); }

String packGPSDATA(GPSData data)
{
    return String(data.lat, 6) + "," + String(data.lng, 6) + "," + String(data.alt, 1) + "," +
           String(data.vel, 1) + "," + String(data.dir, 0);
}
