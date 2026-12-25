// Part of Astro Avionics Flight Computer. Copyright (c) 2024, MIT License with Attribution (see LICENSE).
// Stand-alone backup board: does the same job as Raspi/main.py, but logs to an SD card.
#include <Wire.h>
#include <Adafruit_BMP3XX.h>
#include <bmp3.h>
#include <bmp3_defs.h>
#include <SD.h>
#include <SPI.h>
#include <SoftwareSerial.h>

#define LOGDIR "/logs"
#define ALTLOG "/logs/altlog.txt"
#define LOGFILE "/logs/log.txt"
#define TIMEOUT 20000 // These are in millis
#define MAIN_VEL -30  // Negative velocity !!!
#define BACKUP_VEL -45
#define seaLevelPressure 101600
#define chipSelect 5
#define DROGUE A6
#define MAIN A7
#define BACKUP A3
#define STATUS 7
#define TEL 6
#define ARX A1
#define ATX A0

SoftwareSerial SerialArduino(ARX, ATX); // (RX, TX)
enum State {LOGGING, GROUND, FLIGHT, DESCENT, LANDING, SHUTDOWN};
State mode = LOGGING;
Adafruit_BMP3XX bmp;

float groundAltitude = 0;
float altitude = 0; // m above ground
float velocity = 0; // m/s, up is positive
unsigned long lastPacketTime = 0;
int counter = 0;

File logFile;
File alt;

// Take one BMP reading and update altitude and velocity. Returns false on a bad reading.
bool updateBMP(){
  static unsigned long prevTime = 0;
  static bool havePrevious = false;
  if (!bmp.performReading()) return false;
  float newAltitude = 44330 * (1.0 - pow(bmp.pressure / seaLevelPressure, 0.1903)) - groundAltitude;
  unsigned long now = millis();
  if (havePrevious && now > prevTime) velocity = (newAltitude - altitude) * 1000.0 / (now - prevTime);
  altitude = newAltitude;
  prevTime = now;
  havePrevious = true;
  return true;
}

// counts how many times in a row a condition was true
bool held(bool condition, int needed){
  counter = condition ? counter + 1 : 0;
  return counter >= needed;
}

void writeLog(String data){
  logFile.println(data);
  logFile.flush();
}

void altLog(){
  static int count = 0;
  alt.println(String(altitude, 3));
  if (++count >= 10){
    count = 0;
    alt.flush();
  }
}

void setMode(State next){
  mode = next;
  counter = 0;
  digitalWrite(STATUS, mode == SHUTDOWN ? LOW : HIGH);
  digitalWrite(TEL, mode == LOGGING ? HIGH : LOW);
}

void triggerCharge(int pin){
  digitalWrite(pin, HIGH);
  delay(2000);
  digitalWrite(pin, LOW);
}

void setup(){
  const int outputs[5] = {MAIN, DROGUE, BACKUP, STATUS, TEL};
  for (int pin : outputs){ // charges first, all OFF
    digitalWrite(pin, LOW);
    pinMode(pin, OUTPUT);
    digitalWrite(pin, LOW);
  }
  Serial.begin(115200);
  SerialArduino.begin(115200);

  Wire.begin();
  if (!bmp.begin_I2C(0x77)) Serial.println("Could not find a valid BMP390 sensor, check wiring!");
  bmp.setTemperatureOversampling(BMP3_OVERSAMPLING_4X);
  bmp.setPressureOversampling(BMP3_OVERSAMPLING_8X);

  if (!SD.begin(chipSelect)) Serial.println("SD initialization failed!");
  if (!SD.exists(LOGDIR)) SD.mkdir(LOGDIR);
  logFile = SD.open(LOGFILE, FILE_WRITE);
  alt = SD.open(ALTLOG, FILE_WRITE);

  // ground height is the average of the first readings
  float sum = 0;
  int good = 0;
  for (int i = 0; i < 20; i++){
    if (updateBMP()){ sum += altitude; good++; }
    delay(45);
  }
  if (good) groundAltitude = sum / good;
  writeLog("Ground altitude:" + String(groundAltitude, 2));
  lastPacketTime = millis();
  setMode(LOGGING);
}

// Normal running: record what the Arduino sends. If it goes silent, take over.
void logArduino(){
  if (SerialArduino.available()){
    String data = SerialArduino.readStringUntil('\n');
    data.trim();
    if (data.length() > 0){
      lastPacketTime = millis();
      writeLog(data);
      if (data == "PING") SerialArduino.println("PONG");
      if (data == "EXIT") setMode(SHUTDOWN);
    }
  }
  if (mode == LOGGING && millis() - lastPacketTime > TIMEOUT){
    writeLog("Arduino timed out, taking over!");
    setMode(GROUND);
  }
}

void loop(){
  if (mode == LOGGING){
    logArduino();
    return;
  }
  if (mode == SHUTDOWN){
    static bool closed = false;
    if (!closed){
      alt.close();
      logFile.close();
      closed = true;
    }
    delay(2000);
    return;
  }

  delay(45);
  if (!updateBMP()) return; // skip a bad reading
  altLog();
  switch (mode){
    case GROUND:
      if (held(altitude > 200, 3)){
        writeLog("Entering flight mode!");
        setMode(FLIGHT);
      }
      break;
    case FLIGHT:
      if (held(velocity < 0, 10)){
        writeLog("Apogee detected!");
        triggerCharge(DROGUE);
        setMode(DESCENT);
      }
      break;
    case DESCENT:
      if (held(altitude < 500 || velocity < MAIN_VEL, 3)){
        writeLog("Deploying main!");
        triggerCharge(MAIN);
        setMode(LANDING);
      }
      break;
    case LANDING: {
      static bool backupFired = false;
      static int fast = 0;
      fast = velocity < BACKUP_VEL ? fast + 1 : 0;
      if (fast >= 3 && !backupFired){
        backupFired = true;
        writeLog("Deploying backup!");
        triggerCharge(BACKUP);
      }
      if (held(altitude < 20, 200)){ // about 10 seconds
        writeLog("Detected landing!");
        setMode(SHUTDOWN);
      }
      break;
    }
    default:
      break;
  }
}
