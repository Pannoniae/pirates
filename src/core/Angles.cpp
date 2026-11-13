#include "core/Angles.h"

#include <math.h>
#include <stdlib.h>

#include "game/GameGlobals.h"

// g_sinTable's entries span a quarter turn: entry i is sin(i * SIN_TABLE_STEP).
#define SIN_TABLE_STEP (3.141592654 / 510.0)
#define SIN_TABLE_ONE 65535

void CreateSinTable() {
    for (int i = 0; i < SIN_TABLE_SIZE; i++) {
        g_sinTable[i] = (int)(sin(i * SIN_TABLE_STEP) * (double)SIN_TABLE_ONE);
    }
}

int GetAxisAlignedDistance(unsigned int heading, int distance) {
    if ((int)heading < 0) {
        distance = -distance;
    }
    unsigned int secondQuarter = heading & 0x40000000;
    int quarterAngle = heading & 0x3fffffff;
#ifdef PIRATES_MODERN
    // Gameplay fix: past the quarter turn the original's branches below give one minus the sine of the angle past
    // it, not its cosine; the fix folds the angle back into the first quarter, as SafeGetAxisAlignedDistance folds
    // the heading.
    if (secondQuarter && IsFixEnabled(FIX_AxisDistance)) {
        quarterAngle = 0x3fffffff - quarterAngle;
        secondQuarter = 0;
    }
#endif
    int index = quarterAngle >> 22;
    int fraction = quarterAngle & 0x3fffff;
#ifdef PIRATES_BUGFIX
    // The last step of the quarter turn interpolated towards the int after the table.
    int next = index + 1 < SIN_TABLE_SIZE ? g_sinTable[index + 1] : SIN_TABLE_ONE;
#else
    // The original reads one int past the table here, which in its image is the first count of the audio queue's
    // delay histogram (audio/AudioQueue.cpp's s_delayHistogram[0]): 0 while no sound has played, so the last step
    // of the quarter turn falls towards 0. Reading past our own table would read whatever the linker put there.
    int next = index + 1 < SIN_TABLE_SIZE ? g_sinTable[index + 1] : 0;
#endif
    if (distance < 0xffff) {
        if (secondQuarter) {
            return (((next - g_sinTable[index]) * fraction >> 22) - g_sinTable[index] + SIN_TABLE_ONE) * distance >> 16;
        }
        return (((next - g_sinTable[index]) * fraction >> 22) + g_sinTable[index]) * distance >> 16;
    }
    if (distance < 0xffffff) {
        distance >>= 8;
        if (secondQuarter) {
            return (((next - g_sinTable[index]) * fraction >> 22) - g_sinTable[index] + SIN_TABLE_ONE) * distance >> 8;
        }
        return (((next - g_sinTable[index]) * fraction >> 22) + g_sinTable[index]) * distance >> 8;
    }
    distance >>= 16;
    if (secondQuarter) {
        return (((next - g_sinTable[index]) * fraction >> 22) - g_sinTable[index] + SIN_TABLE_ONE) * distance;
    }
    return (((next - g_sinTable[index]) * fraction >> 22) + g_sinTable[index]) * distance;
}

int SafeGetAxisAlignedDistance(int heading, int distance) {
    if (heading < 0) {
        distance = -distance;
        heading &= 0x7fffffff;
    }
    if (heading & 0x40000000) {
        heading = 0x7fffffff - heading;
    }
    int scale = 1;
    while (abs(distance) > 32000) {
        distance /= 2;
        scale += scale;
    }
    return GetAxisAlignedDistance(heading, distance) * scale;
}

int GetHeadingFromVector(int x, int y) {
    if (x == 0) {
        return y > 0 ? 0 : 0x80000000;
    }
    if (y == 0) {
        return x > 0 ? 0x40000000 : 0xc0000000;
    }
    // The smaller component over the larger, both brought below 2^16 first, in 14-bit fixed point.
    int ratio;
    bool xLarger;
    if (abs(x) > abs(y)) {
        while (abs(y) > 0x10000) {
            y >>= 1;
            x >>= 1;
        }
        ratio = (abs(y) << 14) / abs(x);
        xLarger = true;
    } else {
        while (abs(x) > 0x10000) {
            x >>= 1;
            y >>= 1;
        }
        ratio = (abs(x) << 14) / abs(y);
        xLarger = false;
    }
    // atan(ratio) in 16-bit heading units (0x4000 a quarter turn), by a quadratic fit.
    int angle = (0x2800 - (abs(0x1333 - ratio) * 0xb00 >> 14)) * ratio >> 14;
    if (x > 0) {
        if (y > 0) {
            return (xLarger ? 0x4000 - angle : angle) << 16;
        }
        return (xLarger ? 0x4000 + angle : 0x8000 - angle) << 16;
    }
    if (y > 0) {
        return (xLarger ? 0xc000 + angle : -angle) << 16;
    }
    return (xLarger ? 0xc000 - angle : 0x8000 + angle) << 16;
}

int GetDirectionFromVector(int x, int y) {
    y = -y;
    int direction;
    if (x > 0) {
        if (y > 0) {
            int ax = abs(x);
            int ay = abs(y);
            direction = ax > ay * 2 ? 2 : 3;
            if (ay > ax * 2) {
                return 4;
            }
        } else {
            int ax = abs(x);
            int ay = abs(y);
            direction = ax > ay * 2 ? 2 : 1;
            if (ay > ax * 2) {
                return 0;
            }
        }
    } else {
        if (y > 0) {
            int ax = abs(x);
            int ay = abs(y);
            direction = ax > ay * 2 ? 6 : 5;
            if (ay > ax * 2) {
                return 4;
            }
        } else {
            int ax = abs(x);
            int ay = abs(y);
            direction = ax > ay * 2 ? 6 : 7;
            if (ay > ax * 2) {
                return 0;
            }
        }
    }
    return direction;
}

NiMatrix3 MakeEulerRotation(float angle0, float angle1, float angle2) {
    float cos0 = (float)cos(angle0);
    float sin0 = (float)sin(angle0);
    float cos1 = (float)cos(angle1);
    float sin1 = (float)sin(angle1);
    float cos2 = (float)cos(angle2);
    float sin2 = (float)sin(angle2);
    NiMatrix3 rotation;
    rotation.SetCol(0, cos0 * cos2 + sin0 * sin1 * sin2, cos0 * sin1 * sin2 - sin0 * cos2, cos1 * sin2);
    rotation.SetCol(1, sin0 * cos1, cos0 * cos1, -sin1);
    rotation.SetCol(2, sin0 * sin1 * cos2 - cos0 * sin2, cos0 * sin1 * cos2 + sin0 * sin2, cos1 * cos2);
    return rotation;
}
