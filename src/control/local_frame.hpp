#pragma once
#include "../types/GPSCoordinate.hpp"
#include "../types/Pose2D.hpp"
#include "angle.hpp"

#include <cmath>
#include <stdexcept>

/**
 * Converts between GPS lat/lon (degrees) and a flat local plane in meters around an origin:
 * x east, y north. Both axes are scaled with the WGS84 ellipsoid at the origin's latitude.
 *
 * Checked against geodesics: about 1 cm of error at 100 m and about 0.5 m at 1 km at 80 N,
 * so re-anchor the frame if the boat gets more than roughly 1 km from the origin.
 */
class LocalFrame
{
public:
    /** Past this the longitude scale approaches zero and the flat plane stops being useful */
    static constexpr double kMaxLatitudeDeg = 85.0;

    /** @throws std::invalid_argument If the origin is not finite or is poleward of kMaxLatitudeDeg */
    explicit LocalFrame(const GPSCoordinate &origin) : origin_(origin)
    {
        if (!std::isfinite(origin.latitude) || !std::isfinite(origin.longitude) ||
            std::fabs(origin.latitude) > kMaxLatitudeDeg)
        {
            throw std::invalid_argument("frame origin must be finite and within 85 degrees of the equator");
        }

        constexpr double a = 6378137.0;
        constexpr double e2 = 6.69437999014e-3;
        const double phi = origin.latitude * kPi / 180.0;
        const double w = 1.0 - e2 * std::sin(phi) * std::sin(phi);

        meters_per_deg_lat_ = (a * (1.0 - e2) / (w * std::sqrt(w))) * kPi / 180.0;
        meters_per_deg_lon_ = (a / std::sqrt(w)) * std::cos(phi) * kPi / 180.0;
    }

    const GPSCoordinate &origin() const { return origin_; }

    Point2D toLocal(const GPSCoordinate &position) const
    {
        const double d_lon = wrapDegrees(position.longitude - origin_.longitude);
        return {d_lon * meters_per_deg_lon_, (position.latitude - origin_.latitude) * meters_per_deg_lat_};
    }

    GPSCoordinate toGeodetic(const Point2D &point) const
    {
        return {origin_.latitude + point.y / meters_per_deg_lat_,
                wrapDegrees(origin_.longitude + point.x / meters_per_deg_lon_)};
    }

private:
    /** To (-180, 180], so positions on either side of the antimeridian stay close together */
    static double wrapDegrees(double degrees)
    {
        if (degrees > -180.0 && degrees <= 180.0)
        {
            return degrees;
        }
        double wrapped = std::fmod(degrees + 180.0, 360.0);
        if (wrapped <= 0.0)
        {
            wrapped += 360.0;
        }
        return wrapped - 180.0;
    }

    GPSCoordinate origin_;
    double meters_per_deg_lat_;
    double meters_per_deg_lon_;
};
