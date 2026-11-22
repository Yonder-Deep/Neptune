#include <gtest/gtest.h>
#include "../control/pid.hpp"
#include <cmath>
#include <limits>
#include <stdexcept>

namespace
{
    PidGains gains(double kp, double ki = 0.0, double kd = 0.0)
    {
        PidGains g;
        g.kp = kp;
        g.ki = ki;
        g.kd = kd;
        g.output_min = -10.0;
        g.output_max = 10.0;
        g.integral_limit = 10.0;
        return g;
    }
}

TEST(Pid, ProportionalOnly)
{
    Pid pid(gains(2.0));
    EXPECT_DOUBLE_EQ(pid.update(0.5, 0.1), 1.0);
    EXPECT_DOUBLE_EQ(pid.update(-0.25, 0.1), -0.5);
}

TEST(Pid, OutputIsClamped)
{
    PidGains g = gains(100.0);
    g.output_min = -1.0;
    g.output_max = 1.0;
    Pid pid(g);
    EXPECT_DOUBLE_EQ(pid.update(5.0, 0.1), 1.0);
    EXPECT_DOUBLE_EQ(pid.update(-5.0, 0.1), -1.0);
}

TEST(Pid, IntegralAccumulatesOverTime)
{
    Pid pid(gains(0.0, 2.0));
    double out = 0.0;
    for (int i = 0; i < 10; ++i)
    {
        out = pid.update(1.0, 0.1);
    }
    EXPECT_NEAR(out, 2.0, 1e-12);
}

TEST(Pid, IntegralContributionIsBounded)
{
    PidGains g = gains(0.0, 1.0);
    g.integral_limit = 0.3;
    Pid pid(g);
    double out = 0.0;
    for (int i = 0; i < 1000; ++i)
    {
        out = pid.update(1.0, 0.1);
    }
    EXPECT_NEAR(out, 0.3, 1e-12);
    EXPECT_NEAR(pid.integralTerm(), 0.3, 1e-12);
}

TEST(Pid, DoesNotWindUpWhileSaturated)
{
    PidGains g = gains(1.0, 1.0);
    g.output_min = -1.0;
    g.output_max = 1.0;
    Pid pid(g);

    for (int i = 0; i < 1000; ++i)
    {
        EXPECT_DOUBLE_EQ(pid.update(10.0, 0.1), 1.0);
    }
    EXPECT_NEAR(pid.integralTerm(), 0.0, 1e-12);
    EXPECT_NEAR(pid.update(0.0, 0.1), 0.0, 1e-12);
}

TEST(Pid, IntegratesAgainWhenErrorOpposesSaturation)
{
    PidGains g = gains(1.0, 1.0);
    g.output_min = -1.0;
    g.output_max = 1.0;
    Pid pid(g);
    for (int i = 0; i < 20; ++i)
    {
        pid.update(10.0, 0.1);
    }
    pid.update(-0.5, 0.1);
    EXPECT_LT(pid.integralTerm(), 0.0);
}

TEST(Pid, FirstUpdateHasNoDerivativeKick)
{
    Pid pid(gains(0.0, 0.0, 1.0));
    EXPECT_DOUBLE_EQ(pid.update(5.0, 0.1), 0.0);
}

TEST(Pid, UnfilteredDerivativeIsTheErrorSlope)
{
    Pid pid(gains(0.0, 0.0, 2.0));
    pid.update(0.0, 0.1);
    EXPECT_NEAR(pid.update(0.5, 0.1), 2.0 * 5.0, 1e-12);
}

TEST(Pid, DerivativeFilterSoftensAStepAndThenDecays)
{
    PidGains g = gains(0.0, 0.0, 1.0);
    g.derivative_tau = 0.1;
    Pid pid(g);
    pid.update(0.0, 0.01);

    double first = pid.update(1.0, 0.01);
    EXPECT_NEAR(first, 100.0 * 0.01 / 0.11, 1e-9);

    double previous = first;
    for (int i = 0; i < 50; ++i)
    {
        double now = pid.update(1.0, 0.01);
        EXPECT_LT(now, previous);
        EXPECT_GT(now, 0.0);
        previous = now;
    }
}

TEST(Pid, SuppliedRateReplacesDifferentiatedError)
{
    Pid pid(gains(2.0, 0.0, 3.0));
    EXPECT_DOUBLE_EQ(pid.update(1.0, -0.5, 0.1), 2.0 * 1.0 + 3.0 * -0.5);
}

TEST(Pid, BadInputsReturnTheLastOutputAndChangeNothing)
{
    Pid pid(gains(1.0, 1.0));
    double good = pid.update(1.0, 0.1);
    double integral = pid.integralTerm();

    EXPECT_DOUBLE_EQ(pid.update(5.0, 0.0), good);
    EXPECT_DOUBLE_EQ(pid.update(5.0, -0.1), good);
    EXPECT_DOUBLE_EQ(pid.update(std::numeric_limits<double>::quiet_NaN(), 0.1), good);
    EXPECT_DOUBLE_EQ(pid.update(std::numeric_limits<double>::infinity(), 0.1), good);
    EXPECT_DOUBLE_EQ(pid.update(1.0, std::numeric_limits<double>::quiet_NaN(), 0.1), good);
    EXPECT_DOUBLE_EQ(pid.integralTerm(), integral);
}

TEST(Pid, ResetClearsAllState)
{
    PidGains g = gains(1.0, 1.0, 1.0);
    g.derivative_tau = 0.05;
    Pid pid(g);
    for (int i = 0; i < 10; ++i)
    {
        pid.update(1.0, 0.1);
    }
    pid.reset();
    EXPECT_DOUBLE_EQ(pid.integralTerm(), 0.0);
    EXPECT_DOUBLE_EQ(pid.lastOutput(), 0.0);
    EXPECT_NEAR(pid.update(2.0, 0.1), 2.0 + 0.2, 1e-12);
}

TEST(Pid, SetGainsKeepsTheIntegralWithinTheNewLimit)
{
    Pid pid(gains(0.0, 1.0));
    for (int i = 0; i < 100; ++i)
    {
        pid.update(1.0, 0.1);
    }
    PidGains tighter = gains(0.0, 1.0);
    tighter.integral_limit = 0.5;
    pid.setGains(tighter);
    EXPECT_NEAR(pid.integralTerm(), 0.5, 1e-12);
}

TEST(Pid, RejectsInvalidGains)
{
    PidGains negative = gains(-1.0);
    EXPECT_THROW(Pid{negative}, std::invalid_argument);

    PidGains empty_range = gains(1.0);
    empty_range.output_min = 1.0;
    empty_range.output_max = 1.0;
    EXPECT_THROW(Pid{empty_range}, std::invalid_argument);

    PidGains not_a_number = gains(1.0);
    not_a_number.ki = std::numeric_limits<double>::quiet_NaN();
    EXPECT_THROW(Pid{not_a_number}, std::invalid_argument);

    Pid pid(gains(1.0));
    EXPECT_THROW(pid.setGains(negative), std::invalid_argument);
}

TEST(Pid, HoldsASetpointOnAFirstOrderPlantDespiteADisturbance)
{
    PidGains g = gains(2.0, 1.5);
    Pid pid(g);
    const double dt = 0.02;
    double x = 0.0;
    for (int i = 0; i < 3000; ++i)
    {
        double u = pid.update(1.0 - x, dt);
        x += dt * (-0.5 * x + u + 0.3);
    }
    EXPECT_NEAR(x, 1.0, 0.005);
}

TEST(Pid, YawLoopWithGyroDampingSettlesWithoutBigOvershoot)
{
    PidGains g;
    g.kp = 1.2;
    g.kd = 1.0;
    Pid pid(g);

    const double dt = 0.02;
    const double target = 1.0;
    double heading = 0.0;
    double rate = 0.0;
    double peak = 0.0;
    for (int i = 0; i < 2000; ++i)
    {
        double cmd = pid.update(target - heading, -rate, dt);
        double accel = 2.0 * cmd - 0.2 * rate;
        rate += accel * dt;
        heading += rate * dt;
        peak = std::max(peak, heading);
    }
    EXPECT_NEAR(heading, target, 0.01);
    EXPECT_LT(peak, 1.1);
}

TEST(Pid, OutputNeverLeavesItsRangeEvenWithWildInputs)
{
    PidGains g = gains(5.0, 5.0, 5.0);
    g.output_min = -1.0;
    g.output_max = 1.0;
    g.derivative_tau = 0.02;
    Pid pid(g);
    double e = 1.0;
    for (int i = 0; i < 5000; ++i)
    {
        e = -e * 1.001 + std::sin(i * 0.1);
        double out = pid.update(e, 0.01);
        ASSERT_GE(out, -1.0);
        ASSERT_LE(out, 1.0);
    }
}
