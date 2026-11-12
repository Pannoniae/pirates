#include "render/CameraOrbit.h"

#include <limits.h>
#include <stdlib.h>

#include "game/ShipSpawn.h"
#include "render/SceneLighting.h"
#include "render/Sky.h"

static const int s_cameraQuarterTurn = 0x40000000;

void OrbitCamera(int targetX, int targetY, int targetZ, int heading, int pitch, int distance, int roll, int fov)
{
    int reach = SafeGetAxisAlignedDistance(pitch + s_cameraQuarterTurn, distance);
    int z = SafeGetAxisAlignedDistance(pitch, distance) + targetZ;
    int y = targetY - SafeGetAxisAlignedDistance(heading + s_cameraQuarterTurn, reach);
    int x = targetX - SafeGetAxisAlignedDistance(heading, reach);
    FUN_004ad0c0(x, y, z, heading, pitch, roll, fov);
}

void OrbitCameraAlt(int targetX, int targetY, int targetZ, int heading, int pitch, int distance, int roll, int fov)
{
    int reach = SafeGetAxisAlignedDistance(pitch + s_cameraQuarterTurn, distance);
    int z = SafeGetAxisAlignedDistance(pitch, distance) + targetZ;
    int y = targetY - SafeGetAxisAlignedDistance(heading + s_cameraQuarterTurn, reach);
    int x = targetX - SafeGetAxisAlignedDistance(heading, reach);
    FUN_004ad3d0(x, y, z, heading, pitch, roll, fov);
}

int StepTurnRate(int current, int target, int rate, int acceleration, int maxRate, int deadZone)
{
    int difference = target - current;
    int remaining = abs(difference);
    if (difference == INT_MIN) {
        remaining = INT_MAX;
    }
    if (remaining < deadZone) {
        remaining = 0;
    }
    int speed = abs(rate);
    int faster = speed + acceleration;
    // Speed up while the turn left is longer than it takes to slow down again.
    if (faster / acceleration * faster < remaining) {
        if (faster < 0) {
            faster = 0;
        }
        if (faster > maxRate) {
            faster = maxRate;
        }
        speed = faster;
    } else {
        speed -= acceleration;
        if (speed < 0) {
            speed = 0;
        }
        if (speed > maxRate) {
            speed = maxRate;
        }
    }
    return Sign(difference) * speed;
}
