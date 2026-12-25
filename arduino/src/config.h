// Part of Astro Avionics Flight Computer. Copyright (c) 2024, MIT License with Attribution (see LICENSE).
// Every pin and flight threshold in one place. Check these against the real rocket before flying.
#ifndef CONFIG_H
#define CONFIG_H
#include <Arduino.h>

// ---- Pins (see Notes.md) ----
#define BUZZER_PIN A1
#define BMP_SDA A4
#define BMP_SCL A5
#define BMP_POWER D10
#define RELAY_MAIN D9
#define RELAY_DROGUE D8
#define RELAY_BACKUP D7
#define MAIN_POWER D5
#define MAIN_DETECT A0
#define DROGUE_POWER D4
#define DROGUE_DETECT D6
#define BACKUP_POWER D3
#define BACKUP_DETECT D2
#define E32_M0 D11
#define E32_M1 D12

// Notes.md names each wire after the OTHER device's pin, so the ESP32 listens on
// their TX and talks on their RX.
#define RASPI_RX_PIN A7 // ESP32 receives <- Raspi TX
#define RASPI_TX_PIN A6 // ESP32 sends    -> Raspi RX
#define E32_RX_PIN A2   // ESP32 receives <- E32 TX
#define E32_TX_PIN A3   // ESP32 sends    -> E32 RX
#define GPS_RX_PIN D0   // ESP32 receives <- GPS TX
#define GPS_TX_PIN D1   // ESP32 sends    -> GPS RX

// ---- Serial speeds ----
const long RASPI_BAUD = 115200;
const long E32_BAUD = 9600; // as in ComponentTests/E32.ino and Notes.md
const long GPS_BAUD = 9600;

// ---- Timing (ms) ----
const unsigned long BOOT_TIME = 15000;
const unsigned long CONNECT_TIME = 15000;
const unsigned long LOOP_TIME = 50;       // 20 Hz
const unsigned long TELEMETRY_TIME = 500; // the radio is far slower than the Raspi link
const unsigned long CHARGE_TIME = 2000;   // how long a relay stays on
const unsigned long DROGUE_DELAY = 500;   // wait after apogee
const unsigned long LANDED_TIME = 10000;

// ---- Flight thresholds, all heights above ground ----
const float LAUNCH_HEIGHT = 200;        // m
const float MAIN_HEIGHT = 500;          // m
const float LANDED_HEIGHT = 20;         // m
const float LANDED_VEL = 1;             // m/s
const float APOGEE_VEL = 1;             // m/s, BMP velocity below this means apogee
const float SMALL_VEL = 5;              // m/s, slow enough to trust tip-over
const float SAFE_PARACHUTE_VEL = -30;   // m/s, falling faster than this: deploy main now
const float BACKUP_VEL = -45;           // m/s, falling faster than this after main: deploy backup
const float TIP_ANGLE = 45;             // degrees
const float COAST_ACCEL = 3;            // m/s^2, below this the motor is not pushing
const float LIFTOFF_ACCEL = 10;         // m/s^2, below this on the pad the rocket is not moving

const float SEA_LEVEL_PRESSURE = 101520; // Pa. Set to the local value on launch day.
#endif
