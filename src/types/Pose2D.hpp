#pragma once
#include <cmath>

/** A point in the local frame, meters. x is east, y is north */
struct Point2D
{
    double x = 0.0;
    double y = 0.0;
};

/** A point as seen from the boat: meters ahead of the bow and meters toward starboard */
struct BodyOffset
{
    double forward = 0.0;
    double starboard = 0.0;
};

/**
 * Where the boat is in the local frame. Heading is radians clockwise from north,
 * so a positive yaw command (clockwise) increases it.
 */
struct Pose2D
{
    double x = 0.0;
    double y = 0.0;
    double heading = 0.0;

    double distanceTo(const Point2D &target) const
    {
        return std::hypot(target.x - x, target.y - y);
    }

    /** Clockwise from north, in (-pi, pi]. Zero when the target is at the boat's position */
    double bearingTo(const Point2D &target) const
    {
        return std::atan2(target.x - x, target.y - y);
    }

    /** The world-frame offset to the target, rotated into the boat's frame */
    BodyOffset toBody(const Point2D &target) const
    {
        const double dx = target.x - x;
        const double dy = target.y - y;
        const double s = std::sin(heading);
        const double c = std::cos(heading);
        return {dx * s + dy * c, dx * c - dy * s};
    }
};
