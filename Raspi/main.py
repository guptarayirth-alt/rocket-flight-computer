# Part of Astro Avionics Flight Computer. Copyright (c) 2024, MIT License with Attribution (see LICENSE).
"""Raspberry Pi side: logs everything, records video, and fires the parachutes if the Arduino fails.

pip install aioserial RPi.GPIO adafruit-circuitpython-bmp3xx adafruit-blinka
Enable I2C and serial in raspi-config first.
"""
import asyncio
import os
import subprocess
import time

import adafruit_bmp3xx
import aioserial
import board
import busio
import RPi.GPIO as GPIO

from backup_logic import BackupFlight

SEA_LEVEL_PRESSURE = 1015.2  # hPa. Set this before flight!
SERIAL_PORT = "/dev/ttyS0"
BAUD_RATE = 115200
CHARGE_PINS = {"drogue": 27, "main": 17, "backup": 22}
STATUS_LED = 25
TEL_LED = 24
CHARGE_TIME = 2         # seconds a relay stays on
RECORDING_TIME = 2400   # seconds
SAMPLE_TIME = 0.05      # seconds
FLUSH_LINES = 25

HERE = os.path.dirname(os.path.abspath(__file__))
LOG_DIR = os.path.expanduser("~/flightlogs")


class Log:
    """Saves lines in small batches so a crash loses about one second of data at most."""

    def __init__(self, name):
        os.makedirs(LOG_DIR, exist_ok=True)
        self.path = os.path.join(LOG_DIR, time.strftime(f"{name}_%Y%m%d_%H%M%S.log"))
        self.lines = []

    def write(self, text, now=False):
        self.lines.append(f"{time.strftime('%H:%M:%S')} - {text}")
        if now or len(self.lines) >= FLUSH_LINES:
            self.flush()

    def flush(self):
        if self.lines:
            with open(self.path, "a") as file:
                file.write("\n".join(self.lines) + "\n")
                file.flush()
                os.fsync(file.fileno())
            self.lines = []


class FlightController:
    def __init__(self):
        self.log = Log("flight")
        self.bmp_log = Log("bmp")
        self.stop = asyncio.Event()
        self.flight = BackupFlight(time.monotonic())
        self.serial = None
        self.bmp = None
        self.ground = 0.0

    def setup(self):
        GPIO.setmode(GPIO.BCM)
        for pin in CHARGE_PINS.values():  # charges first, all OFF
            GPIO.setup(pin, GPIO.OUT, initial=GPIO.LOW)
        for pin in (STATUS_LED, TEL_LED):
            GPIO.setup(pin, GPIO.OUT, initial=GPIO.HIGH)

        self.bmp = adafruit_bmp3xx.BMP3XX_I2C(busio.I2C(board.SCL, board.SDA), address=0x77)
        self.bmp.pressure_oversampling = 8
        self.bmp.temperature_oversampling = 4
        self.bmp.sea_level_pressure = SEA_LEVEL_PRESSURE
        self.ground = sum(self.bmp.altitude for _ in range(20)) / 20
        self.log.write(f"Ground altitude: {self.ground:.2f}", now=True)
        self.serial = aioserial.AioSerial(port=SERIAL_PORT, baudrate=BAUD_RATE, timeout=1)

    def run_script(self, name):
        try:
            subprocess.run(["bash", os.path.join(HERE, name)], check=True, timeout=10)
        except (OSError, subprocess.SubprocessError) as error:
            self.log.write(f"ERROR: {name}: {error}", now=True)

    async def fire(self, charge):
        pin = CHARGE_PINS[charge]
        self.log.write(f"Firing {charge}", now=True)
        try:
            GPIO.output(pin, GPIO.HIGH)
            await asyncio.sleep(CHARGE_TIME)
        finally:
            GPIO.output(pin, GPIO.LOW)

    async def read_serial(self):
        while not self.stop.is_set():
            try:
                raw = await self.serial.readline_async()
                line = raw.decode(errors="replace").strip()
                if not line:
                    continue
                self.flight.packet(time.monotonic(), line)
                self.log.write(line)
                if line == "PING":
                    await self.serial.write_async(b"PONG\n")
                elif line == "EXIT":
                    self.stop.set()
            except Exception as error:  # a bad cable must not stop the backup system
                self.log.write(f"Serial error: {error}", now=True)
                await asyncio.sleep(0.5)

    async def watch_flight(self):
        previous_altitude, previous_time = self.ground, time.monotonic()
        announced = set()
        while not self.stop.is_set():
            await asyncio.sleep(SAMPLE_TIME)
            try:
                altitude = await asyncio.to_thread(lambda: self.bmp.altitude)
            except Exception as error:  # skip a bad reading and try again
                self.bmp_log.write(f"BMP error: {error}")
                continue
            now = time.monotonic()
            height = altitude - self.ground
            velocity = (altitude - previous_altitude) / max(now - previous_time, 1e-3)
            previous_altitude, previous_time = altitude, now
            self.bmp_log.write(f"Altitude= {altitude:.2f}  Height= {height:.2f}  Velocity= {velocity:.2f}")

            charge = self.flight.step(now, height, velocity)
            for name in ("launched", "in_control", "landed"):
                if getattr(self.flight, name) and name not in announced:
                    announced.add(name)
                    self.log.write(f"EVENT: {name}", now=True)
            if self.flight.in_control:
                GPIO.output(TEL_LED, GPIO.LOW)
            if charge:
                await self.fire(charge)

    async def limit_recording(self):
        await asyncio.sleep(RECORDING_TIME)
        self.run_script("stop_recording.sh")

    async def run(self):
        self.setup()
        self.run_script("start_recording.sh")
        tasks = [asyncio.create_task(job()) for job in
                 (self.read_serial, self.watch_flight, self.limit_recording)]
        try:
            await self.stop.wait()
        finally:
            for task in tasks:
                task.cancel()
            await asyncio.gather(*tasks, return_exceptions=True)
            self.cleanup()

    def cleanup(self):
        self.run_script("stop_recording.sh")
        for pin in CHARGE_PINS.values():
            GPIO.output(pin, GPIO.LOW)
        self.serial.close()
        self.log.write("Clean up completed. Exiting")
        self.log.flush()
        self.bmp_log.flush()
        GPIO.cleanup()


async def main():
    await FlightController().run()


if __name__ == "__main__":
    asyncio.run(main())
