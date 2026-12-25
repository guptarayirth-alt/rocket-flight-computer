
#include <Arduino.h>

#define GPS_Serial Serial0 // the board has UARTs 0 to 2 only

struct GPSData {
    double latitude;
    char latDir;
    double longitude;
    char lonDir;
};

// Initialize GPS
void initGPS() {
    GPS_Serial.begin(9600, SERIAL_8N1, D0, D1);
}

// Convert NMEA format to decimal degrees
double convertToDecimalDegrees(const char *nmea, char direction) {
    double raw = atof(nmea);
    int degrees = (int)(raw / 100);
    double minutes = raw - (degrees * 100);
    double decimalDegrees = degrees + (minutes / 60.0);
    if (direction == 'S' || direction == 'W') decimalDegrees *= -1;
    return decimalDegrees;
}

// Sentences arrive in pieces, so the buffer is kept between calls
bool readGPS(GPSData &data) {
    static char buffer[100];
    static int index = 0;
    while (GPS_Serial.available()) {
        char c = GPS_Serial.read();
        if (c == '$') index = 0;
        if (c != '\n') { if (index < 99) buffer[index++] = c; continue; }
        buffer[index] = '\0';
        index = 0;
        if (!strstr(buffer, "GGA,")) continue;

        // split by hand, because strtok skips empty fields
        char *field[20];
        int n = 0;
        field[n++] = buffer;
        for (char *p = buffer; *p && n < 20; p++)
            if (*p == ',') { *p = '\0'; field[n++] = p + 1; }
        if (n < 7 || atoi(field[6]) == 0) continue; // no fix yet
        data.latDir = field[3][0];
        data.lonDir = field[5][0];
        data.latitude = convertToDecimalDegrees(field[2], data.latDir);
        data.longitude = convertToDecimalDegrees(field[4], data.lonDir);
        return true;
    }
    return false;
}

void setup() {
    Serial.begin(115200);
    initGPS();
    Serial.println("L86 GPS Module Initialized...");
}

void loop() {
    static unsigned long last = 0;
    GPSData reading;
    if (readGPS(reading)) {
        last = millis();
        Serial.print("Latitude: ");
        Serial.println(reading.latitude, 6);
        Serial.print("Longitude: ");
        Serial.println(reading.longitude, 6);
    } else if (millis() - last > 5000) {
        last = millis();
        Serial.println("Waiting for GPS fix...");
    }
}
