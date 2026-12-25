# What was wrong and what was fixed

The target was the design in [plan.md](plan.md), with [state_table.md](state_table.md) for the
details. The original code was run on a simulated rocket first, to confirm the main faults.

**Before:** in the simulation, no parachute relay ever switched on and the rocket hit the ground
at full speed. With only the relay pins repaired, the drogue charge fired **on the launch pad**
after about three minutes of waiting.

## Faults that could lose the rocket or hurt someone

| # | Problem in the original code | Fix |
| --- | --- | --- |
| 1 | The relay and continuity pins were never set as outputs. `setupRelays()` was lost in a restructure, so no charge could fire. | Set up first thing at power-on, all OFF. |
| 2 | Height from the IMU drifts while waiting. It could reach 200 m on the pad, be taken for a launch, and fire the drogue. | IMU drift is cleared on the pad. The IMU only detects launch if the altimeter has failed. |
| 3 | The health checks for the altimeter and IMU were swapped, so a dead IMU looked like apogee and fired the drogue while climbing fast. | Each sensor is checked against its own health. |
| 4 | The main parachute used height above **sea level**, not above ground. At a site above 500 m it would wait until the ground. | All heights are above the launch site. |
| 5 | The Pi's main parachute test was reversed, so it opened at the top instead of at 500 m. | Opens below 500 m, or when falling faster than 30 m/s. |
| 6 | The backup charge could fire again and again, including after landing. | Fires once at most, and never after landing. |
| 7 | An unplugged charge was reported as "deployed". | It must be connected before firing and disconnected after. If the main is not confirmed, the backup fires. |
| 8 | A failed altimeter reading was treated as a height of -1 m. | Bad readings are skipped. After 10 in a row the sensor is marked dead. |
| 9 | If the Arduino booted slowly, the Pi gave up on it for good after 20 seconds. | The Pi allows 90 seconds for start-up. |

## Other faults

- The Raspberry Pi and radio serial pins were the wrong way round compared with `Notes.md`.
- The radio ran at 115200 baud instead of 9600, and messages of about 110 bytes were sent to a radio that takes 56.
- GPS was never written: it sent the text "TODO gps packing will be implemented".
- The state numbers sent for DROGUE and PARACHUTE were wrong (001 and 011 instead of 101 and 110).
- Boot and connection waits were 1.5 seconds instead of the planned 15.
- IMU speed and height shared one timer, so part of the movement was never counted.
- The recovery buzzer never sounded, because `pinMode` was used instead of `digitalWrite`.
- The Pi's clean-up crashed, the last log lines were lost, and its backup relay was not used.
- `start_recording.sh` had a typing mistake (`data` for `date`), so every video had a broken name.
- `RR/main.ino` could not compile, and its main charge would have fired repeatedly.
- The GPS and E32 test sketches used serial ports that the board does not have.
- `platformio.ini` listed a library called `lib`, which was not a real dependency.

## Choices to confirm with the team

These were not fully settled by the plan. All are named constants in `arduino/src/config.h` or
`Raspi/backup_logic.py`.

- **Serial pins** follow `Notes.md` and the team's later field version (commit `e786b40`). Check against the real wiring.
- **Tip-over** now adds up the gyro turn rate, and only counts below 5 m/s, so a parachute is not opened at high speed.
- **If the altimeter dies**, the main opens straight after the drogue. A long drift is safer than no parachute.
- **The Pi takes over** after 5 seconds of silence in flight, or 20 seconds on the pad.
- **The Pi opens the main** at -30 m/s to match the plan. It was -40.
