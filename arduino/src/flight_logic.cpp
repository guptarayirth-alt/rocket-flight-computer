// Part of Astro Avionics Flight Computer. Copyright (c) 2024, MIT License with Attribution (see LICENSE).
#include "flight_logic.h"
#include "config.h"

bool Consecutive::check(bool condition, int needed)
{
    count = condition ? count + 1 : 0;
    if (count > needed) count = needed;
    return count >= needed;
}

// The IMU height comes from adding up acceleration, which drifts while waiting on the pad.
// It is therefore only used if the BMP has failed.
bool FlightLogic::launched(const FlightInput &in)
{
    float height = in.bmpAlive ? in.height : in.heightImu;
    return launchCount.check((in.bmpAlive || in.imuAlive) && height > LAUNCH_HEIGHT, 3);
}

bool FlightLogic::apogee(const FlightInput &in)
{
    // 1. BMP says the rocket has stopped climbing
    bool s1 = bmpApogee.check(in.bmpAlive && in.velBmp < APOGEE_VEL, 10);

    // 2. IMU says the rocket has tipped over, and it is slow enough to open a parachute
    float vel = in.bmpAlive ? in.velBmp : in.velImu;
    bool s2 = tipApogee.check(in.imuAlive && in.tipOver && vel < SMALL_VEL, 3);

    // 3. BMP and IMU agree that the speed is small. If the BMP has failed, use the IMU alone.
    bool s3;
    if (in.bmpAlive)
        s3 = in.imuAlive && in.velBmp < SMALL_VEL && in.velImu < SMALL_VEL &&
             in.velBmp - in.velImu < SMALL_VEL && in.velImu - in.velBmp < SMALL_VEL;
    else
        s3 = in.imuAlive && in.velImu < APOGEE_VEL;
    s3 = agreeApogee.check(s3, 10);

    return s1 || s2 || s3;
}

bool FlightLogic::mainNeeded(const FlightInput &in)
{
    // With no altitude, opening the main early is safer than never opening it
    return mainCount.check(!in.bmpAlive || in.height < MAIN_HEIGHT || in.velBmp < SAFE_PARACHUTE_VEL, 3);
}

bool FlightLogic::backupNeeded(const FlightInput &in)
{
    // Never on the ground, where people may be next to the rocket
    return backupCount.check(!isLanded && in.bmpAlive && in.velBmp < BACKUP_VEL, 3);
}

bool FlightLogic::landed(const FlightInput &in)
{
    bool nowStill = in.bmpAlive && (in.height < LANDED_HEIGHT ||
                                    (in.velBmp < LANDED_VEL && in.velBmp > -LANDED_VEL));
    if (nowStill && !still) stillSince = in.now;
    still = nowStill;
    if (still && in.now - stillSince >= LANDED_TIME) isLanded = true;
    return isLanded;
}
