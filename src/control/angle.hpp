#pragma once
#include <cmath>
#include <limits>

constexpr double kPi = 3.14159265358979323846;
constexpr double kTwoPi = 2.0 * kPi;

/**
 * Wraps an angle to (-pi, pi]. Non-finite input gives NaN, so callers must check,
 * since looping until in range would never finish on NaN or infinity.
 */
inline double wrapToPi(double angle)
{
    if (!std::isfinite(angle))
    {
        return std::numeric_limits<double>::quiet_NaN();
    }
    if (angle > -kPi && angle <= kPi)
    {
        return angle;
    }
    double wrapped = std::fmod(angle + kPi, kTwoPi);
    if (wrapped <= 0.0)
    {
        wrapped += kTwoPi;
    }
    return wrapped - kPi;
}

/** Shortest signed rotation from current to target, in (-pi, pi] */
inline double angleDiff(double target, double current)
{
    return wrapToPi(target - current);
}
