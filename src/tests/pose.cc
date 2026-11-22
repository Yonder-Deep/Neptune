#include <gtest/gtest.h>
#include "../control/angle.hpp"
#include "../types/Pose2D.hpp"
#include <cmath>

namespace
{
    constexpr double kQuarter = kPi / 2.0;
}

TEST(Pose2D, BearingIsClockwiseFromNorth)
{
    Pose2D boat{0.0, 0.0, 0.0};
    EXPECT_NEAR(boat.bearingTo({0.0, 10.0}), 0.0, 1e-12);
    EXPECT_NEAR(boat.bearingTo({10.0, 0.0}), kQuarter, 1e-12);
    EXPECT_NEAR(boat.bearingTo({0.0, -10.0}), kPi, 1e-12);
    EXPECT_NEAR(boat.bearingTo({-10.0, 0.0}), -kQuarter, 1e-12);
}

TEST(Pose2D, DistanceIsEuclidean)
{
    Pose2D boat{1.0, 2.0, 0.0};
    EXPECT_NEAR(boat.distanceTo({4.0, 6.0}), 5.0, 1e-12);
}

TEST(Pose2D, TargetNorthWhileFacingNorthIsAhead)
{
    Pose2D boat{0.0, 0.0, 0.0};
    BodyOffset o = boat.toBody({0.0, 10.0});
    EXPECT_NEAR(o.forward, 10.0, 1e-12);
    EXPECT_NEAR(o.starboard, 0.0, 1e-12);
}

TEST(Pose2D, TargetEastWhileFacingNorthIsToStarboard)
{
    Pose2D boat{0.0, 0.0, 0.0};
    BodyOffset o = boat.toBody({10.0, 0.0});
    EXPECT_NEAR(o.forward, 0.0, 1e-12);
    EXPECT_NEAR(o.starboard, 10.0, 1e-12);
}

TEST(Pose2D, FacingEastPutsNorthToPort)
{
    Pose2D boat{0.0, 0.0, kQuarter};
    BodyOffset o = boat.toBody({0.0, 10.0});
    EXPECT_NEAR(o.forward, 0.0, 1e-12);
    EXPECT_NEAR(o.starboard, -10.0, 1e-12);
}

TEST(Pose2D, FacingSouthPutsNorthBehind)
{
    Pose2D boat{0.0, 0.0, kPi};
    BodyOffset o = boat.toBody({0.0, 10.0});
    EXPECT_NEAR(o.forward, -10.0, 1e-12);
    EXPECT_NEAR(o.starboard, 0.0, 1e-9);
}

TEST(Pose2D, FacingWestPutsEastBehind)
{
    Pose2D boat{0.0, 0.0, -kQuarter};
    BodyOffset o = boat.toBody({10.0, 0.0});
    EXPECT_NEAR(o.forward, -10.0, 1e-12);
    EXPECT_NEAR(o.starboard, 0.0, 1e-9);
}

TEST(Pose2D, FacingWestPutsNorthToStarboard)
{
    Pose2D boat{0.0, 0.0, -kQuarter};
    BodyOffset o = boat.toBody({0.0, 10.0});
    EXPECT_NEAR(o.forward, 0.0, 1e-9);
    EXPECT_NEAR(o.starboard, 10.0, 1e-12);
}

TEST(Pose2D, OffsetIsRelativeToTheBoatNotTheOrigin)
{
    Pose2D boat{5.0, -3.0, 0.0};
    BodyOffset o = boat.toBody({5.0, 7.0});
    EXPECT_NEAR(o.forward, 10.0, 1e-12);
    EXPECT_NEAR(o.starboard, 0.0, 1e-12);
}

TEST(Pose2D, TargetOnBearingIsDirectlyAheadAtAnyHeading)
{
    for (double heading = -3.0; heading <= 3.0; heading += 0.5)
    {
        Pose2D boat{2.0, 3.0, heading};
        Point2D target{boat.x + 20.0 * std::sin(heading), boat.y + 20.0 * std::cos(heading)};
        BodyOffset o = boat.toBody(target);
        EXPECT_NEAR(o.forward, 20.0, 1e-9);
        EXPECT_NEAR(o.starboard, 0.0, 1e-9);
        EXPECT_NEAR(angleDiff(boat.bearingTo(target), heading), 0.0, 1e-9);
    }
}

TEST(Pose2D, PositiveHeadingErrorMeansTargetIsToStarboard)
{
    Pose2D boat{0.0, 0.0, 0.0};
    Point2D target{10.0, 10.0};
    EXPECT_GT(angleDiff(boat.bearingTo(target), boat.heading), 0.0);
    EXPECT_GT(boat.toBody(target).starboard, 0.0);
}
