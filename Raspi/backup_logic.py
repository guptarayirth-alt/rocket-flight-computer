# Part of Astro Avionics Flight Computer. Copyright (c) 2024, MIT License with Attribution (see LICENSE).
"""Decides when the Raspberry Pi must fire parachutes because the Arduino has gone silent.

No hardware code here, so it can be tested on any computer.
All heights are metres above the ground, speeds are m/s and up is positive.
"""

LAUNCH_HEIGHT = 200
MAIN_HEIGHT = 500
MAIN_VEL = -30      # falling faster than this: open the main now
BACKUP_VEL = -45    # falling faster than this after the main: open the backup
LANDED_HEIGHT = 20
LANDED_VEL = 1
LANDED_TIME = 10    # seconds
PAD_TIMEOUT = 20    # seconds of silence before the Arduino counts as lost
FLIGHT_TIMEOUT = 5  # shorter in flight, but longer than the Arduino's 2 s charge firings
BOOT_GRACE = 90     # the Arduino is silent while it boots


class Consecutive:
    """True only after a condition has held for several readings in a row."""

    def __init__(self, needed):
        self.needed = needed
        self.count = 0

    def check(self, condition):
        self.count = min(self.count + 1, self.needed) if condition else 0
        return self.count >= self.needed


class BackupFlight:
    def __init__(self, now):
        self.started = now
        self.last_packet = None
        self.launched = False
        self.landed = False
        self.in_control = False
        self.fired = set()
        self._launch = Consecutive(3)
        self._apogee = Consecutive(10)
        self._main = Consecutive(3)
        self._backup = Consecutive(3)
        self._still_since = None

    def packet(self, now, line):
        """Note a line from the Arduino, including which charges it has already fired."""
        self.last_packet = now
        fields = line.split(",")
        if len(fields) >= 9 and len(fields[8]) == 16 and set(fields[8]) <= {"0", "1"}:
            status = int(fields[8], 2)
            for bit, name in ((8, "drogue"), (9, "main"), (10, "backup")):
                if status & (1 << bit):
                    self.fired.add(name)

    def link_lost(self, now):
        if self.last_packet is None:
            return now - self.started > BOOT_GRACE
        return now - self.last_packet > (FLIGHT_TIMEOUT if self.launched else PAD_TIMEOUT)

    def step(self, now, height, velocity):
        """Give one BMP reading. Returns the charge to fire now, or None."""
        if self._launch.check(height > LAUNCH_HEIGHT):
            self.launched = True
        self._check_landed(now, height, velocity)
        past_apogee = self._apogee.check(velocity < 0)

        # Never fire before launch or after landing, when people may be next to the rocket
        if not self.launched or self.landed:
            return None
        if self.link_lost(now):
            self.in_control = True  # keep control: an Arduino that restarts in flight is not usable
        if not self.in_control:
            return None

        if "drogue" not in self.fired and "main" not in self.fired:
            return self._fire("drogue") if past_apogee else None
        if "main" not in self.fired:
            needed = self._main.check(height < MAIN_HEIGHT or velocity < MAIN_VEL)
            return self._fire("main") if needed else None
        if "backup" not in self.fired and self._backup.check(velocity < BACKUP_VEL):
            return self._fire("backup")
        return None

    def _fire(self, name):
        self.fired.add(name)
        return name

    def _check_landed(self, now, height, velocity):
        still = self.launched and (height < LANDED_HEIGHT or abs(velocity) < LANDED_VEL)
        if not still:
            self._still_since = None
        elif self._still_since is None:
            self._still_since = now
        elif now - self._still_since >= LANDED_TIME:
            self.landed = True
