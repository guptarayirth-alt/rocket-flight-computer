# Astro Avionics: rocket flight computer

**The electronics and code that track a student rocket, open its parachutes and help find it after landing**

**Project lead:** Rayirth Rajeev Gupta ([guptarayirth-alt](https://github.com/guptarayirth-alt))

[What it does](#what-it-can-do) · [How a flight works](#how-a-flight-works) · [Timeline](#project-timeline) · [Fixes](#what-was-corrected) · [Tests](#test-results) · [Set up](#set-it-up)

> **Not flight-ready yet.** The corrected code has passed simulated flights only. It has not been
> built for the real board or tested on real hardware. See [before you fly](#before-you-fly).

## The problem

A rocket that comes down without a parachute is destroyed and can hurt people. The parachutes must
open at the right moment, on their own, even if a sensor or a computer fails.

- **Too early:** the rocket is still moving fast and the parachute tears off.
- **Too late, or never:** the rocket crashes.
- **On the launch pad:** the charge that pushes the parachute out could injure someone.

## What it can do

- **Know where the rocket is**, using an air-pressure altimeter, a motion sensor and GPS
- **Detect launch and the highest point** by comparing the sensors
- **Open two parachutes:** a small one (the *drogue*) at the top and the *main* near 500 m
- **Use a backup charge** if the main does not fire
- **Keep working if a part fails**, with a Raspberry Pi ready to take over from the main computer
- **Send live data** to the ground by radio
- **Record** flight data and video
- **Help the team find it**, with GPS position and a buzzer

## How a flight works

```mermaid
flowchart LR
    A[Boot<br/>15 s] --> B[Connect<br/>Pi and radio]
    B --> C[Calibrate<br/>sensors]
    C --> D[Idle<br/>on the pad]
    D -->|above 200 m| E[Flight]
    E -->|highest point| F[Open<br/>drogue]
    F --> G[Descend]
    G -->|below 500 m, or<br/>falling too fast| H[Open<br/>main]
    H --> I[Recovery<br/>GPS and buzzer]
```

There are two computers:

| Computer | Job |
| --- | --- |
| **Arduino Nano ESP32** | Main flight computer: reads the sensors, decides, fires the charges, sends radio data |
| **Raspberry Pi** | Records data and video. If the Arduino goes silent, it opens the parachutes itself |

## Project timeline

| When | What happened |
| --- | --- |
| **10 to 18 March 2025** | The team wrote starter code for each part and joined it into one flight program |
| **19 to 23 March 2025** | Rapid changes to the flight logic, tip-over detection, backup board and recording |
| **February 2026** | Code and documents were tidied and a licence was added. A new version for the Raspberry Pi Pico was started on the `dev` branch |
| **December 2026** | The 2025 flight code was corrected to match [plan.md](plan.md), and automatic tests were added, with help from Claude |

## What was corrected

The original code did not do what the plan described. The most serious problems were:

1. **No parachute could open**, because the pins that fire the charges were never switched on.
2. **A charge could fire on the launch pad**, because small motion-sensor errors added up until the code thought the rocket had launched.
3. **A failed motion sensor looked like the highest point**, so the drogue would open while climbing at high speed.
4. **The main parachute measured height from sea level**, not from the ground.
5. **GPS was never written**, so the rocket could not report its position.

The full list, and the choices the team should confirm, are in [FIXES.md](FIXES.md).

## Test results

The tests run the real flight code on a PC against a simulated rocket.

| Simulated flight | Drogue opened | Main opened |
| --- | --- | --- |
| Everything works (peak 2,435 m) | 2,433 m | 498 m |
| The team's OpenRocket flight file (peak 3,438 m) | 3,436 m | 499 m |
| Motion sensor missing | 2,428 m | 499 m |
| Altimeter fails while climbing | 2,433 m | 2,410 m, early on purpose |
| Drogue charge does not fire | not opened | 2,384 m, early on purpose |
| Main charge does not fire | 2,433 m | backup opened at 473 m |

No charge fired on the ground in any test. Ten flights, nine Raspberry Pi tests and the GPS checks pass.

Run them yourself with `g++` and Python 3. No rocket hardware is needed:

```bash
./tests/run_all.sh
```

A simulation is simpler than a real flight. It does not cover vibration, supersonic pressure
effects, real wiring or real charges.

## Set it up

**Arduino**
1. Install the PlatformIO extension in VS Code and open the `arduino` folder.
2. Check the pins and set `SEA_LEVEL_PRESSURE` in `src/config.h`.
3. Build and upload.

**Raspberry Pi**
1. Turn on I2C and Serial in `sudo raspi-config`.
2. Run `pip install aioserial RPi.GPIO adafruit-circuitpython-bmp3xx adafruit-blinka`.
3. Set `SEA_LEVEL_PRESSURE` in `Raspi/main.py`.
4. Run `python3 Raspi/main.py`. Logs are saved in `~/flightlogs`.

More detail is in [plan.md](plan.md#how-to-run).

## Before you fly

Do the first four with **no charges connected**. Use a small bulb or LED in their place.

1. Build the code in PlatformIO and upload it.
2. Check every pin in `config.h` against the wiring, above all the four serial wires.
3. Leave it powered for at least an hour and confirm nothing fires.
4. Test the full sequence, for example in a vacuum chamber. Then repeat it with each sensor unplugged.
5. Test real charges only with your club's safety officer, following the range rules.

## What is in the repo

| Path | Contents |
| --- | --- |
| [`arduino/src/main.cpp`](arduino/src/main.cpp) | The flight states |
| [`arduino/src/flight_logic.cpp`](arduino/src/flight_logic.cpp) | The decisions that open the parachutes |
| [`arduino/src/config.h`](arduino/src/config.h) | All pins and limits |
| [`Raspi/`](Raspi/) | Recording and backup |
| [`RR/`](RR/) | A stand-alone backup board. Checked for compile errors only |
| [`ComponentTests/`](ComponentTests/) | Small sketches that test one part at a time |
| [`tests/`](tests/) | Simulated flights and automatic checks |
| [`plan.md`](plan.md), [`state_table.md`](state_table.md), [`Notes.md`](Notes.md) | Design, mission rules and wiring |

Other branches keep the team's earlier work. The Pico version on `dev` still uses made-up sensor values.

## Credits and licence

This project uses code from Astro Avionics Flight Computer. The full commit history is kept.
The project was led by Rayirth Rajeev Gupta.
The code was written by the contributors in that history: [YogPanjarale](https://github.com/YogPanjarale),
[MythicalNewt](https://github.com/MythicalNewt) (Shreyas Cheruku),
[electroNBS](https://github.com/electroNBS) (Sreekar) and
[wolfsbane05](https://github.com/wolfsbane05).

MIT License with Attribution Requirement, Copyright (c) 2024. See [LICENSE](LICENSE).
