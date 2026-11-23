#include <gtest/gtest.h>
#include "../control/angle.hpp"
#include <cmath>
#include <limits>

TEST(WrapToPi, InRangeValuesAreUntouched)
{
    for (double a : {0.0, 0.5, -0.5, 3.0, -3.0, kPi})
    {
        EXPECT_EQ(wrapToPi(a), a);
    }
}

TEST(WrapToPi, PositivePiIsKeptAndNegativePiMapsToIt)
{
    EXPECT_DOUBLE_EQ(wrapToPi(kPi), kPi);
    EXPECT_DOUBLE_EQ(wrapToPi(-kPi), kPi);
}

TEST(WrapToPi, WrapsMultiplesOfTwoPi)
{
    EXPECT_NEAR(wrapToPi(kTwoPi), 0.0, 1e-12);
    EXPECT_NEAR(wrapToPi(-kTwoPi), 0.0, 1e-12);
    EXPECT_NEAR(wrapToPi(7.0 * kTwoPi + 0.3), 0.3, 1e-9);
    EXPECT_NEAR(wrapToPi(-7.0 * kTwoPi - 0.3), -0.3, 1e-9);
}

TEST(WrapToPi, ResultIsAlwaysInRange)
{
    for (double a = -100.0; a <= 100.0; a += 0.37)
    {
        double w = wrapToPi(a);
        EXPECT_GT(w, -kPi);
        EXPECT_LE(w, kPi);
        EXPECT_NEAR(std::sin(w), std::sin(a), 1e-9);
        EXPECT_NEAR(std::cos(w), std::cos(a), 1e-9);
    }
}

TEST(WrapToPi, JustPastPiWrapsToJustPastMinusPi)
{
    double w = wrapToPi(kPi + 0.1);
    EXPECT_NEAR(w, -kPi + 0.1, 1e-12);
}

TEST(WrapToPi, IsIdempotent)
{
    for (double a = -50.0; a <= 50.0; a += 1.3)
    {
        double once = wrapToPi(a);
        EXPECT_EQ(wrapToPi(once), once);
    }
}

TEST(WrapToPi, NonFiniteInputGivesNaN)
{
    EXPECT_TRUE(std::isnan(wrapToPi(std::numeric_limits<double>::quiet_NaN())));
    EXPECT_TRUE(std::isnan(wrapToPi(std::numeric_limits<double>::infinity())));
    EXPECT_TRUE(std::isnan(wrapToPi(-std::numeric_limits<double>::infinity())));
}

TEST(AngleDiff, TakesTheShortWayAcrossNorth)
{
    double target = 10.0 * kPi / 180.0;
    double current = -10.0 * kPi / 180.0;
    EXPECT_NEAR(angleDiff(target, current), 20.0 * kPi / 180.0, 1e-12);
    EXPECT_NEAR(angleDiff(current, target), -20.0 * kPi / 180.0, 1e-12);
}

TEST(AngleDiff, SignMatchesYawConvention)
{
    EXPECT_GT(angleDiff(0.5, 0.0), 0.0);
    EXPECT_LT(angleDiff(-0.5, 0.0), 0.0);
}

TEST(AngleDiff, OppositeHeadingsAreHalfATurn)
{
    EXPECT_NEAR(std::fabs(angleDiff(kPi, 0.0)), kPi, 1e-12);
}
