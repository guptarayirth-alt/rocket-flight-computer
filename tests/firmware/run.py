"""Flies the real firmware source through simulated flights and checks the parachutes. Needs g++ and Python 3."""
import pathlib
import re
import subprocess
import sys
import tempfile

HERE = pathlib.Path(__file__).parent
ROOT = HERE.parents[1]
SRC = ROOT / "arduino" / "src"
FLAGS = ["g++", "-std=gnu++17", "-O2", "-Wall", "-Wno-misleading-indentation", f"-I{HERE / 'mock'}", f"-I{SRC}", "-include", "array"]

# scenario: (relays that must fire once, in order; what it simulates)
SCENARIOS = {
    "normal": (("DROGUE", "MAIN"), "everything works"),
    "replay": (("DROGUE", "MAIN"), "the team's OpenRocket flight file"),
    "imu_dead": (("DROGUE", "MAIN"), "IMU not found"),
    "bmp_dead": (("DROGUE", "MAIN"), "altimeter not found"),
    "bmp_dies": (("DROGUE", "MAIN"), "altimeter fails while climbing"),
    "bmp_glitch": (("DROGUE", "MAIN"), "1 in 50 altimeter readings fails"),
    "no_pi": (("DROGUE", "MAIN"), "Raspberry Pi not answering"),
    "drogue_dud": (("DROGUE", "MAIN"), "drogue charge does not fire"),
    "main_dud": (("DROGUE", "MAIN", "BACKUP"), "main charge does not fire"),
    "main_unplugged": (("DROGUE", "MAIN", "BACKUP"), "main charge not connected"),
}
EARLY_MAIN = {"bmp_dead", "bmp_dies", "drogue_dud"}


def check(name, out, expected):
    problems = []
    head = dict(re.findall(r"(\w+)=(\S+)", out.splitlines()[0]))
    shots = {m[0]: (int(m[1]), float(m[2]), float(m[3])) for m in
             re.findall(r"^(\w+) shots=(\d+) t=(\S+) h=(\S+)", out, re.M)}
    fired = tuple(sorted((c for c in shots if shots[c][0]), key=lambda c: shots[c][1]))
    if fired != expected: problems.append(f"fired {fired}, expected {expected}")
    if any(s[0] > 1 for s in shots.values()): problems.append("a charge fired twice")
    if head["pad_or_ground_fires"] != "0": problems.append("fired on the ground")
    if shots["DROGUE"][2] < float(head["peak"]) - 60: problems.append("drogue too far from the top")
    if name not in EARLY_MAIN and not 440 < shots["MAIN"][2] < 510: problems.append("main not near 500 m")
    if int(head["beeps_after_landing"]) < 20: problems.append("no recovery beeps")
    if int(head["max_lora"]) > 56: problems.append("radio message too long")
    return problems, shots, head


def main():
    failed = False
    with tempfile.TemporaryDirectory() as tmp:
        sim, gps = f"{tmp}/sim", f"{tmp}/gps"
        subprocess.run(FLAGS + [*map(str, SRC.glob("*.cpp")), str(HERE / "sim.cpp"), "-o", sim], check=True)
        subprocess.run(FLAGS + [str(SRC / "gps.cpp"), str(HERE / "test_gps.cpp"), "-o", gps], check=True)
        for sketch in [*(ROOT / "ComponentTests").glob("*.ino"), ROOT / "RR" / "main.ino"]:
            r = subprocess.run(FLAGS + ["-w", "-fsyntax-only", "-include", "Arduino.h", "-x", "c++", str(sketch)])
            print(f"{'PASS' if r.returncode == 0 else 'FAIL'} compiles: {sketch.relative_to(ROOT)}")
            failed |= r.returncode != 0
        failed |= subprocess.run([gps]).returncode != 0
        for name, (expected, meaning) in SCENARIOS.items():
            args = [sim, name] + ([str(HERE / "data" / "openrocket_flight.csv")] if name == "replay" else [])
            out = subprocess.run(args, capture_output=True, text=True, timeout=120, check=True).stdout
            problems, shots, head = check(name, out, expected)
            fired = ", ".join(f"{c.lower()} at {shots[c][2]:.0f} m" for c in expected)
            print(f"{'FAIL' if problems else 'PASS'} {name}: {meaning} -> {fired} (peak {head['peak']} m) {'; '.join(problems)}")
            failed |= bool(problems)
    sys.exit(failed)


if __name__ == "__main__":
    main()
