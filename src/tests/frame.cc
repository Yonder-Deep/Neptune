#include <gtest/gtest.h>
#include "../control/local_frame.hpp"
#include <cmath>
#include <stdexcept>

namespace
{
    /** Vincenty direct formula on WGS84, used only as ground truth for frame tests */
    GPSCoordinate wgs84Direct(double lat_deg, double lon_deg, double bearing_deg, double distance_m)
    {
        constexpr double a = 6378137.0;
        constexpr double f = 1.0 / 298.257223563;
        constexpr double b = a * (1.0 - f);

        const double phi1 = lat_deg * kPi / 180.0;
        const double lambda1 = lon_deg * kPi / 180.0;
        const double alpha1 = bearing_deg * kPi / 180.0;

        const double sin_alpha1 = std::sin(alpha1);
        const double cos_alpha1 = std::cos(alpha1);
        const double tan_u1 = (1.0 - f) * std::tan(phi1);
        const double cos_u1 = 1.0 / std::sqrt(1.0 + tan_u1 * tan_u1);
        const double sin_u1 = tan_u1 * cos_u1;

        const double sigma1 = std::atan2(tan_u1, cos_alpha1);
        const double sin_alpha = cos_u1 * sin_alpha1;
        const double cos2_alpha = 1.0 - sin_alpha * sin_alpha;
        const double u2 = cos2_alpha * (a * a - b * b) / (b * b);
        const double A = 1.0 + u2 / 16384.0 * (4096.0 + u2 * (-768.0 + u2 * (320.0 - 175.0 * u2)));
        const double B = u2 / 1024.0 * (256.0 + u2 * (-128.0 + u2 * (74.0 - 47.0 * u2)));

        double sigma = distance_m / (b * A);
        double sin_sigma = 0.0;
        double cos_sigma = 0.0;
        double cos_2sigma_m = 0.0;
        for (int i = 0; i < 100; ++i)
        {
            cos_2sigma_m = std::cos(2.0 * sigma1 + sigma);
            sin_sigma = std::sin(sigma);
            cos_sigma = std::cos(sigma);
            const double delta_sigma = B * sin_sigma *
                (cos_2sigma_m + B / 4.0 * (cos_sigma * (-1.0 + 2.0 * cos_2sigma_m * cos_2sigma_m) -
                B / 6.0 * cos_2sigma_m * (-3.0 + 4.0 * sin_sigma * sin_sigma) * (-3.0 + 4.0 * cos_2sigma_m * cos_2sigma_m)));
            const double next = distance_m / (b * A) + delta_sigma;
            if (std::fabs(next - sigma) < 1e-12)
            {
                sigma = next;
                break;
            }
            sigma = next;
        }

        const double tmp = sin_u1 * sin_sigma - cos_u1 * cos_sigma * cos_alpha1;
        const double phi2 = std::atan2(sin_u1 * cos_sigma + cos_u1 * sin_sigma * cos_alpha1,
                                       (1.0 - f) * std::sqrt(sin_alpha * sin_alpha + tmp * tmp));
        const double lambda = std::atan2(sin_sigma * sin_alpha1,
                                         cos_u1 * cos_sigma - sin_u1 * sin_sigma * cos_alpha1);
        const double C = f / 16.0 * cos2_alpha * (4.0 + f * (4.0 - 3.0 * cos2_alpha));
        const double L = lambda - (1.0 - C) * f * sin_alpha *
            (sigma + C * sin_sigma * (cos_2sigma_m + C * cos_sigma * (-1.0 + 2.0 * cos_2sigma_m * cos_2sigma_m)));

        double lon2_deg = (lambda1 + L) * 180.0 / kPi;
        lon2_deg = wrapToPi(lon2_deg * kPi / 180.0) * 180.0 / kPi;
        return {phi2 * 180.0 / kPi, lon2_deg};
    }

    /** Flat-plane error grows with distance squared and tan(latitude), about 0.5 m at 1 km and 80 N */
    double allowedError(double origin_lat, double distance_m)
    {
        const double scale = distance_m / 1000.0;
        const double tan_lat = std::fabs(std::tan(origin_lat * kPi / 180.0));
        return 0.01 + 0.15 * scale * scale * (1.0 + tan_lat);
    }
}

TEST(LocalFrame, OriginMapsToZero)
{
    LocalFrame frame({70.0, 25.0});
    Point2D p = frame.toLocal({70.0, 25.0});
    EXPECT_DOUBLE_EQ(p.x, 0.0);
    EXPECT_DOUBLE_EQ(p.y, 0.0);
}

TEST(LocalFrame, AxesPointEastAndNorth)
{
    LocalFrame frame({60.0, 10.0});
    Point2D north = frame.toLocal({60.001, 10.0});
    Point2D east = frame.toLocal({60.0, 10.001});
    EXPECT_GT(north.y, 0.0);
    EXPECT_NEAR(north.x, 0.0, 1e-9);
    EXPECT_GT(east.x, 0.0);
    EXPECT_NEAR(east.y, 0.0, 1e-9);
}

TEST(LocalFrame, OneDegreeOfLatitudeIsAbout111Km)
{
    LocalFrame equator({0.0, 0.0});
    LocalFrame pole_ish({80.0, 0.0});
    EXPECT_NEAR(equator.toLocal({1.0, 0.0}).y, 110574.0, 5.0);
    EXPECT_NEAR(pole_ish.toLocal({81.0, 0.0}).y, 111661.0, 20.0);
}

TEST(LocalFrame, LongitudeShrinksWithLatitude)
{
    EXPECT_NEAR(LocalFrame({0.0, 0.0}).toLocal({0.0, 1.0}).x, 111319.0, 5.0);
    EXPECT_NEAR(LocalFrame({60.0, 0.0}).toLocal({60.0, 1.0}).x, 55800.0, 20.0);
    EXPECT_NEAR(LocalFrame({80.0, 0.0}).toLocal({80.0, 1.0}).x, 19393.0, 20.0);
}

TEST(LocalFrame, SouthernHemisphereWorks)
{
    LocalFrame frame({-60.0, 10.0});
    Point2D south = frame.toLocal({-60.001, 10.0});
    EXPECT_LT(south.y, 0.0);
    EXPECT_NEAR(frame.toLocal({-60.0, 10.001}).x, 55.7, 0.2);
}

TEST(LocalFrame, RoundTripReturnsTheSameCoordinate)
{
    for (double lat0 : {-60.0, 0.0, 45.0, 80.0, 85.0})
    {
        LocalFrame frame({lat0, 33.3});
        GPSCoordinate original{lat0 + 0.004, 33.3 - 0.007};
        GPSCoordinate back = frame.toGeodetic(frame.toLocal(original));
        EXPECT_NEAR(back.latitude, original.latitude, 1e-9);
        EXPECT_NEAR(back.longitude, original.longitude, 1e-9);
    }
}

TEST(LocalFrame, MatchesExactGeodesicsWithinTheExpectedError)
{
    for (double lat0 : {0.0, 45.0, 70.0, 80.0, 85.0, -60.0})
    {
        LocalFrame frame({lat0, 10.0});
        for (double brg : {0.0, 90.0, 200.0, 315.0})
        {
            for (double dist : {100.0, 1000.0})
            {
                const GPSCoordinate dest = wgs84Direct(lat0, 10.0, brg, dist);
                const Point2D p = frame.toLocal(dest);
                const double rad = brg * kPi / 180.0;
                const double tol = allowedError(lat0, dist);
                EXPECT_NEAR(p.x, dist * std::sin(rad), tol)
                    << "lat " << lat0 << " bearing " << brg << " dist " << dist;
                EXPECT_NEAR(p.y, dist * std::cos(rad), tol)
                    << "lat " << lat0 << " bearing " << brg << " dist " << dist;
            }
        }
    }
}

TEST(LocalFrame, ShortRangeIsAccurateToCentimetersAtHighLatitude)
{
    for (double lat0 : {70.0, 80.0, 85.0})
    {
        LocalFrame frame({lat0, 10.0});
        for (double brg : {0.0, 90.0, 200.0, 315.0})
        {
            const GPSCoordinate dest = wgs84Direct(lat0, 10.0, brg, 100.0);
            const Point2D p = frame.toLocal(dest);
            const double rad = brg * kPi / 180.0;
            EXPECT_NEAR(p.x, 100.0 * std::sin(rad), 0.02);
            EXPECT_NEAR(p.y, 100.0 * std::cos(rad), 0.02);
        }
    }
}

TEST(LocalFrame, PositionsAcrossTheAntimeridianStayClose)
{
    LocalFrame frame({70.0, 179.9995});
    Point2D east = frame.toLocal({70.0, -179.9995});
    EXPECT_NEAR(east.x, 38.2, 0.5);
    EXPECT_NEAR(east.y, 0.0, 1e-9);

    GPSCoordinate back = frame.toGeodetic(east);
    EXPECT_NEAR(back.longitude, -179.9995, 1e-9);
}

TEST(LocalFrame, GeodeticOutputStaysInLongitudeRange)
{
    LocalFrame frame({10.0, 179.9999});
    GPSCoordinate c = frame.toGeodetic({5000.0, 0.0});
    EXPECT_LE(c.longitude, 180.0);
    EXPECT_GT(c.longitude, -180.0);
}

TEST(LocalFrame, RejectsOriginsTheFlatPlaneCannotHandle)
{
    EXPECT_NO_THROW(LocalFrame({85.0, 0.0}));
    EXPECT_NO_THROW(LocalFrame({-85.0, 0.0}));
    EXPECT_THROW(LocalFrame({85.5, 0.0}), std::invalid_argument);
    EXPECT_THROW(LocalFrame({90.0, 0.0}), std::invalid_argument);
    EXPECT_THROW(LocalFrame({NAN, 0.0}), std::invalid_argument);
    EXPECT_THROW(LocalFrame({10.0, INFINITY}), std::invalid_argument);
}

TEST(LocalFrame, CombinesWithPoseForGoToTarget)
{
    LocalFrame frame({75.0, -40.0});
    Point2D target = frame.toLocal(frame.toGeodetic({141.4, 141.4}));
    Pose2D boat{0.0, 0.0, 0.0};
    EXPECT_NEAR(boat.bearingTo(target), kPi / 4.0, 1e-6);
    EXPECT_NEAR(boat.distanceTo(target), 200.0, 0.1);
}
