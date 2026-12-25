import pathlib
import random
import sys
import unittest

sys.path.insert(0, str(pathlib.Path(__file__).parents[2] / "Raspi"))
from backup_logic import BackupFlight


def fly(arduino_dies_at=None, already_fired=(), pad_silence=False, dud=()):
    """Simple flight: launch at t=100 s. Returns what was fired and when."""
    rng = random.Random(3)
    flight, t, h, v, prev = BackupFlight(0), 0.0, 0.0, 0.0, 0.0
    shots, down = [], False
    opened = set(already_fired)
    while t < 1200:
        t += 0.05
        if t > 100 and not down:
            fired = {n for n, _, _ in shots} | (opened if t > 122 else set())
            fired -= set(dud)
            k = 9.81 / 25 if fired & {"main", "backup"} else 9.81 / 144 if "drogue" in fired else 0.0004
            drag = max(-80, min(80, -k * v * abs(v)))
            v += ((150 if t < 102.5 else 0) - 9.81 + drag) * 0.05
            h += v * 0.05
            if h <= 0 and t > 101:
                h, v, down = 0.0, 0.0, True
        if not pad_silence and (arduino_dies_at is None or t < arduino_dies_at):
            bits = sum(1 << b for b, n in ((8, "drogue"), (9, "main"), (10, "backup")) if n in opened and t > 122)
            flight.packet(t, "0,0,0,0,0,0,0,0," + format(bits, "016b"))
        reading = h + rng.gauss(0, 0.05)
        charge = flight.step(t, reading, (reading - prev) / 0.05)
        prev = reading
        if charge:
            shots.append((charge, t - 100, h))
    return shots, flight


class BackupTest(unittest.TestCase):
    def names(self, shots):
        return [s[0] for s in shots]

    def test_healthy_arduino_means_the_pi_never_fires(self):
        self.assertEqual(fly(already_fired=("drogue", "main"))[0], [])

    def test_arduino_dies_in_flight(self):
        shots, flight = fly(arduino_dies_at=105)
        self.assertEqual(self.names(shots), ["drogue", "main"])
        self.assertGreater(shots[0][2], 2000)            # near the top
        self.assertTrue(400 < shots[1][2] <= 510, shots)  # near 500 m, not at the top
        self.assertTrue(flight.landed)

    def test_arduino_dies_after_firing_drogue(self):
        self.assertEqual(self.names(fly(arduino_dies_at=130, already_fired=("drogue",))[0]), ["main"])

    def test_arduino_silent_from_the_start(self):
        self.assertEqual(self.names(fly(pad_silence=True)[0]), ["drogue", "main"])

    def test_failed_drogue_opens_main_early(self):
        shots = fly(arduino_dies_at=105, dud=("drogue",))[0]
        self.assertEqual(self.names(shots), ["drogue", "main"])
        self.assertGreater(shots[1][2], 1500)

    def test_failed_drogue_and_main_uses_backup(self):
        self.assertEqual(self.names(fly(arduino_dies_at=105, dud=("drogue", "main"))[0]), ["drogue", "main", "backup"])

    def test_never_fires_on_the_pad(self):
        flight = BackupFlight(0)
        for i in range(20000):
            self.assertIsNone(flight.step(i * 0.05, random.gauss(0, 1), random.gauss(-3, 5)))

    def test_never_fires_after_landing_when_arduino_is_switched_off(self):
        self.assertEqual(fly(arduino_dies_at=1000, already_fired=("drogue",))[0], [])


if __name__ == "__main__":
    unittest.main()
