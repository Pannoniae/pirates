#ifndef CORE_MATHUTIL_H
#define CORE_MATHUTIL_H

#include <math.h>

#include <NiPoint2.h>

#include "core/Angles.h"

// A double operation's result as the original's game thread produced it: Direct3D sets the x87 to 24-bit precision
// at CreateDevice (no D3DCREATE_FPU_PRESERVE; the oracle reads fpcw 0x7F), so from then on every double add,
// multiply and divide there is rounded to a float's mantissa. Wrap each such operation whose result must match.
// Intrinsics, because /fp:fast may drop a (double)(float) round trip.
#ifdef PIRATES_MODERN
#include <emmintrin.h>
__forceinline double X87Single(double value) {
    __m128d d = _mm_set_sd(value);
    return _mm_cvtsd_f64(_mm_cvtss_sd(d, _mm_cvtsd_ss(_mm_setzero_ps(), d)));
}
#else
__forceinline double X87Single(double value) {
    return value;  // the x87 does it
}
#endif

// Rounds to the nearest integer, halves toward zero.
__forceinline int RoundHalfTowardZero(double value) {
    double whole;
    double fraction = modf(value, &whole);
    if (fraction < 0.0) {
        return (int)(whole - (fraction < -0.5 ? 1 : 0));
    }
    return (int)(whole + (fraction > 0.5 ? 1 : 0));
}

// base to the power exponent (exponent >= 0), by squaring.
__forceinline int IntPower(int base, int exponent) {
    int result = 1;
    for (;;) {
        if (exponent & 1) {
            result *= base;
        }
        exponent >>= 1;
        if (exponent == 0) {
            return result;
        }
        base *= base;
    }
}

// value cut to `places` decimal places, toward zero.
__forceinline float TruncateToPlaces(double value, int places) {
    double whole;
    double fraction = modf(value, &whole);
    return (float)((float)(int)(fraction * IntPower(10, places)) / IntPower(10, places) + whole);
}

// Steps the seed as RandomUnit does and returns a number in [0, n): the seed as a fraction of 2^32, times n.
// Inlined at some callers (SoundGroup::Start).
inline unsigned int RandomBelow(unsigned int* seed, unsigned int n) {
    *seed = *seed * 214013 + 2531011;
    return (unsigned int)((double)*seed * (double)n * (1.0 / 4294967296.0));
}

// Steps the seed (seed * 214013 + 2531011, the CRT rand's generator, all 32 bits) and returns it as a fraction of
// 2^32, in [0, 1). render/WaterSparkle's random numbers; inlined at most of its callers (its body is in
// audio/LandBattleSounds.cpp).
float RandomUnit(unsigned int* seed);

// ---- Segments in the plane (core/MathUtil.cpp)

// Whether segments aStart-aEnd and bStart-bEnd cross; where goes to *hit. Nearly parallel segments (within 0.005)
// count only when an end of the first lies on the second.
bool IntersectSegments2D(NiPoint2 aStart, NiPoint2 aEnd, NiPoint2 bStart, NiPoint2 bEnd, NiPoint2* hit);
// The distance from point to the nearest point of the segment start-end.
float DistanceToSegment2D(NiPoint2 point, NiPoint2 start, NiPoint2 end);

#endif
