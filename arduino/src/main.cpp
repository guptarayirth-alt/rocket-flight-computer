// Part of Astro Avionics Flight Computer. Copyright (c) 2024, MIT License with Attribution (see LICENSE).
// Flight computer state machine. The design is in plan.md and state_table.md.
#include <Arduino.h>
#include "config.h"
#include "E32.h"
#include "triggerEjectionCharges.h"
#include "checkEjectionCharges.h"
#include "bmp.h"
#include "gps.h"
#include "imu.h"
#include "buzzer.h"
#include "flight_logic.h"

#define SerialRaspi Serial2
#define SerialE32 Serial1

BMPSensor bmpSensor(BMP_SDA, BMP_SCL);
E32Module e32(SerialE32);
FlightLogic logic;

// ---- Status register, one bit each (see plan.md) ----
#define RPI_h  (1 << 0) // is the Raspberry Pi alive
#define GPS_h  (1 << 1)
#define LORA_h (1 << 2)
#define BMP_h  (1 << 3)
#define IMU_h  (1 << 4)
#define ECd_h  (1 << 5) // charge connected: drogue, main, backup
#define ECm_h  (1 << 6)
#define ECb_h  (1 << 7)
#define ECrd_h (1 << 8) // charge fired: drogue, main, backup
#define ECrm_h (1 << 9)
#define ECrb_h (1 << 10)
#define S10_h  (1 << 11) // flight state, S10 is the highest digit: 000 BOOT ... 111 RECOVERY
#define S11h   (1 << 12)
#define S12_h  (1 << 13)
#define TIP_OVER (1 << 14)
#define DROGUE_DEPLOYED (1 << 15)
uint16_t status = 0;

enum State { BOOT, CONN, CALIB, IDLE, FLIGHT, DROGUE, PARACHUTE, RECOVERY };
State state = BOOT;

float groundAltitude = 0;
unsigned long apogeeTime = 0;
bool backupFired = false;

struct Data {
  unsigned long time;
  float bmpAltitude, imuAltitude, pressure;
  float accel_x, accel_y, accel_z;
  float vel_bmp, vel_imu;
  uint16_t statusReg;
};

void setBit(uint16_t bit, bool on) {
  if (on) status |= bit;
  else status &= ~bit;
}

void setState(State s) {
  setBit(S10_h, s & 4);
  setBit(S11h, s & 2);
  setBit(S12_h, s & 1);
  state = s;
}

// ---- Sending data ----

// full record for the Raspberry Pi log
String packDATA(const Data &data) {
  String binaryStatus = "";
  for (int i = 15; i >= 0; i--) binaryStatus += String((data.statusReg >> i) & 1);
  return String(data.bmpAltitude) + "," + String(data.imuAltitude) + "," + String(data.pressure) + "," +
         String(data.accel_x) + "," + String(data.accel_y) + "," + String(data.accel_z) + "," +
         String(data.vel_bmp) + "," + String(data.vel_imu) + "," + binaryStatus;
}

// same values rounded to fit one radio packet
String packTelemetry(const Data &data) {
  return String(data.bmpAltitude, 0) + "," + String(data.imuAltitude, 0) + "," + String(data.pressure, 0) + "," +
         String(data.accel_x, 0) + "," + String(data.accel_y, 0) + "," + String(data.accel_z, 0) + "," +
         String(data.vel_bmp, 0) + "," + String(data.vel_imu, 0) + "," + String((int)data.statusReg);
}

void sendLog(String line) {
  Serial.println(line);
  SerialRaspi.println(line);
}

void sendEvent(String message) {
  sendLog(message);
  e32.sendMessage(message);
}

void sendTelemetry(const Data &data, bool withGPS) {
  static unsigned long last = 0;
  static bool gpsTurn = false;
  if (millis() - last < TELEMETRY_TIME) return;
  last = millis();
  if (withGPS && gpsTurn) e32.sendMessage("G," + packGPSDATA(readGPSData()));
  else e32.sendMessage(packTelemetry(data));
  gpsTurn = !gpsTurn;
}

// ---- Reading sensors ----

// takes about 30 ms, so it only runs every 200th call unless forced
void checkAllEjectionChargeContinuity(bool force = false) {
  static int count = 0;
  if (!force && ++count < 200) return;
  count = 0;
  setBit(ECm_h, checkMainEjectionCharges());
  setBit(ECd_h, checkDrogueEjectionCharges());
  setBit(ECb_h, checkBackupEjectionCharges());
}

Data updateData() {
  bmpSensor.update();
  updateIMU();
  updateGPS();
  setBit(BMP_h, bmpSensor.isAlive());
  setBit(IMU_h, isIMUAlive());
  setBit(GPS_h, checkAlive());

  Data data;
  data.time = millis();
  data.bmpAltitude = bmpSensor.getAltitude();
  data.pressure = bmpSensor.getPressure();
  data.vel_bmp = bmpSensor.getVelocity();
  IMUReading imu = readIMU();
  data.accel_x = imu.accel_x;
  data.accel_y = imu.accel_y;
  data.accel_z = imu.accel_z;
  data.imuAltitude = getHeightIMU();
  data.vel_imu = getVelocityIMU();
  data.statusReg = status;
  return data;
}

FlightInput flightInput(const Data &data) {
  FlightInput in;
  in.now = data.time;
  in.bmpAlive = status & BMP_h;
  in.imuAlive = status & IMU_h;
  in.height = data.bmpAltitude - groundAltitude;
  in.velBmp = data.vel_bmp;
  in.heightImu = data.imuAltitude;
  in.velImu = data.vel_imu;
  in.tipOver = isRocketTippingOver();
  return in;
}

// ---- One function per state. Each runs once per loop. ----

void bootState() {
  for (unsigned long t = 0; t < BOOT_TIME; t += 1000) beep(200, 800);
  setState(CONN);
}

void connState() {
  SerialRaspi.begin(RASPI_BAUD, SERIAL_8N1, RASPI_RX_PIN, RASPI_TX_PIN);
  SerialRaspi.setTimeout(50);
  e32.setup();
  setupGPS();
  setBit(LORA_h, e32.checkAlive());

  unsigned long start = millis();
  while (millis() - start < CONNECT_TIME && !(status & RPI_h)) {
    SerialRaspi.println("PING");
    beep(200, 800);
    while (SerialRaspi.available()) {
      String response = SerialRaspi.readStringUntil('\n');
      response.trim();
      if (response == "PONG") setBit(RPI_h, true);
    }
  }
  beep(2000, 0);
  setState(CALIB);
  sendEvent(status & RPI_h ? "Raspi connected" : "Raspi NOT connected");
  sendEvent(status & LORA_h ? "LoRa connected" : "LoRa NOT connected");
}

void calibState() {
  sendEvent("Starting Calibration");
  if (!bmpSensor.begin()) sendEvent("BMP Sensor not working");
  if (!setupIMU()) sendEvent("IMU not working");
  playCalibrationStartTone();
  if (isIMUAlive()) calibrateIMU(500);

  checkAllEjectionChargeContinuity(true);
  bool allConnected = (status & ECd_h) && (status & ECm_h) && (status & ECb_h);
  sendEvent(allConnected ? "Ejection Charge Continuity OK" : "Ejection Charge Continuity FAIL");

  // ground height is the average of 20 good readings
  float sum = 0;
  int good = 0;
  for (int i = 0; i < 40 && good < 20; i++) {
    if (bmpSensor.update()) { sum += bmpSensor.getAltitude(); good++; }
    delay(LOOP_TIME);
  }
  if (good > 0) groundAltitude = sum / good;
  sendEvent("GROUND_ALTITUDE:" + String(groundAltitude));
  playCalibrationEndTone();
  setState(IDLE);
}

void idleState() {
  Data data = updateData();
  checkAllEjectionChargeContinuity();
  // not accelerating means still on the pad, so clear the drift that builds up in the IMU
  if (data.accel_y < LIFTOFF_ACCEL) resetIMUMotion();
  sendLog(packDATA(data));
  sendTelemetry(data, false);
  if (logic.launched(flightInput(data))) {
    setState(FLIGHT);
    sendEvent("Entering Flight Mode");
  }
}

void flightState() {
  Data data = updateData();
  sendLog(packDATA(data));
  sendTelemetry(data, false);
  FlightInput in = flightInput(data);
  if (logic.apogee(in)) {
    setBit(TIP_OVER, in.tipOver);
    apogeeTime = millis();
    sendEvent("APOGEE DETECTED h=" + String(in.height, 0));
    setState(DROGUE);
  }
}

void drogueState() {
  sendLog(packDATA(updateData()));
  if (millis() - apogeeTime < DROGUE_DELAY) return;

  // A fired charge burns through, so "connected before, not connected after" means it worked
  bool before = checkDrogueEjectionCharges();
  triggerDrogueEjectionCharges(CHARGE_TIME);
  delay(100);
  bool after = checkDrogueEjectionCharges();
  bool confirmed = before && !after;
  setBit(ECd_h, after);
  setBit(ECrd_h, confirmed);
  setBit(DROGUE_DEPLOYED, confirmed);
  sendEvent(confirmed ? "DROGUE deployed" : "DROGUE deploy NOT confirmed");
  setState(PARACHUTE);
}

void fireBackup() {
  if (backupFired) return;
  backupFired = true;
  bool before = checkBackupEjectionCharges();
  triggerBackupEjectionCharges(CHARGE_TIME);
  delay(100);
  bool after = checkBackupEjectionCharges();
  setBit(ECb_h, after);
  setBit(ECrb_h, before && !after);
  sendEvent(before && !after ? "BACKUP deployed" : "BACKUP deploy NOT confirmed");
}

void parachuteState() {
  Data data = updateData();
  sendLog(packDATA(data) + "," + packGPSDATA(readGPSData()));
  sendTelemetry(data, true);
  if (!logic.mainNeeded(flightInput(data))) return;

  bool before = checkMainEjectionCharges();
  triggerMainEjectionCharges(CHARGE_TIME);
  delay(100);
  bool after = checkMainEjectionCharges();
  bool confirmed = before && !after;
  setBit(ECm_h, after);
  setBit(ECrm_h, confirmed);
  sendEvent(confirmed ? "MAIN deployed" : "MAIN deploy NOT confirmed, using backup");
  if (!confirmed) fireBackup();
  setState(RECOVERY);
}

void recoveryState() {
  Data data = updateData();
  FlightInput in = flightInput(data);
  static bool announced = false;
  bool landed = logic.landed(in);
  if (landed && !announced) {
    announced = true;
    sendEvent("LANDED");
  }
  if (!landed && logic.backupNeeded(in)) fireBackup();

  sendLog(packDATA(data) + "," + packGPSDATA(readGPSData()));
  sendTelemetry(data, true);

  // beep to help find the rocket. Without a BMP we cannot tell if it has landed, so beep anyway.
  if (landed || !in.bmpAlive) digitalWrite(BUZZER_PIN, (millis() / 500) % 2 ? HIGH : LOW);
}

void setup() {
  setupRelays(); // first, so no charge can fire by accident
  setupContinuityCheck();
  setupBuzzer();
  Serial.begin(115200);
  Serial.println("BOOT start");
}

void loop() {
  unsigned long start = millis();
  switch (state) {
    case BOOT: bootState(); break;
    case CONN: connState(); break;
    case CALIB: calibState(); break;
    case IDLE: idleState(); break;
    case FLIGHT: flightState(); break;
    case DROGUE: drogueState(); break;
    case PARACHUTE: parachuteState(); break;
    case RECOVERY: recoveryState(); break;
  }
  unsigned long used = millis() - start;
  if (used < LOOP_TIME) delay(LOOP_TIME - used);
}
