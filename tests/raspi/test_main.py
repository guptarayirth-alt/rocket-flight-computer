"""Runs Raspi/main.py with stand-ins for the hardware libraries."""
import asyncio
import os
import pathlib
import sys
import tempfile
import types
import unittest
from unittest import mock

RASPI = pathlib.Path(__file__).parents[2] / "Raspi"
sys.path.insert(0, str(RASPI))


class FakeSerial:
    def __init__(self, **_):
        self.lines, self.sent, self.closed = [b"PING\r\n", b"hello\r\n", b"EXIT\r\n"], [], False

    async def readline_async(self):
        await asyncio.sleep(0.05)
        return self.lines.pop(0) if self.lines else b""

    async def write_async(self, data):
        self.sent.append(data)

    def close(self):
        self.closed = True


class MainTest(unittest.TestCase):
    def test_ping_log_exit_and_fire(self):
        pins = {}
        gpio = types.SimpleNamespace(BCM=1, OUT=1, HIGH=1, LOW=0, setmode=lambda m: None, cleanup=lambda: None,
                                     setup=lambda p, d, initial: pins.setdefault(p, [initial]),
                                     output=lambda p, v: pins[p].append(v))
        fakes = {"RPi": types.SimpleNamespace(GPIO=gpio), "RPi.GPIO": gpio,
                 "aioserial": types.SimpleNamespace(AioSerial=FakeSerial),
                 "board": types.SimpleNamespace(SCL=1, SDA=2), "busio": types.SimpleNamespace(I2C=lambda *a: None),
                 "adafruit_bmp3xx": types.SimpleNamespace(
                     BMP3XX_I2C=lambda *a, **k: types.SimpleNamespace(altitude=600.0))}
        with tempfile.TemporaryDirectory() as home, mock.patch.dict(sys.modules, fakes), \
                mock.patch.dict(os.environ, {"HOME": home}):
            sys.modules.pop("main", None)
            import main

            async def scenario():
                c = main.FlightController()
                scripts = []
                c.run_script = scripts.append
                await asyncio.wait_for(c.run(), 5)
                with mock.patch.object(main, "CHARGE_TIME", 0.01):
                    await c.fire("backup")
                return c, scripts
            c, scripts = asyncio.run(scenario())
            text = pathlib.Path(c.log.path).read_text()
        self.assertEqual(c.serial.sent, [b"PONG\n"])
        self.assertTrue(c.serial.closed)
        self.assertEqual(scripts, ["start_recording.sh", "stop_recording.sh"])
        self.assertIn("hello", text)
        self.assertIn("Clean up completed", text)
        self.assertEqual(pins[22][-2:], [1, 0])   # backup relay on, then off
        self.assertNotIn(1, pins[27] + pins[17])  # nothing else fired


if __name__ == "__main__":
    unittest.main()
