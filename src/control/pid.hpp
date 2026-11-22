#pragma once
#include <algorithm>
#include <cmath>
#include <stdexcept>

struct PidGains
{
    double kp = 0.0;
    double ki = 0.0;
    double kd = 0.0;
    double output_min = -1.0;
    double output_max = 1.0;
    /** Bound on the integral term's contribution to the output, so it can't dominate */
    double integral_limit = 1.0;
    /** Time constant of the low-pass on the error derivative, seconds. 0 means no filtering */
    double derivative_tau = 0.0;
};

/**
 * PID with a clamped output, conditional-integration anti-windup and a filtered derivative.
 * Time is passed in, never read, so behavior is deterministic in tests.
 */
class Pid
{
public:
    /** @throws std::invalid_argument On non-finite or negative gains, or an empty output range */
    explicit Pid(const PidGains &gains) : gains_(gains)
    {
        validate(gains);
    }

    /**
     * D comes from the filtered change in error. The first update after a reset has no D term.
     * A non-positive or non-finite dt, or a non-finite error, returns the last output and changes nothing.
     */
    double update(double error, double dt)
    {
        if (!usable(error, dt))
        {
            return last_output_;
        }

        double derivative = 0.0;
        if (has_previous_)
        {
            const double raw = (error - previous_error_) / dt;
            const double alpha = dt / (gains_.derivative_tau + dt);
            filtered_derivative_ += alpha * (raw - filtered_derivative_);
            derivative = filtered_derivative_;
        }
        previous_error_ = error;
        has_previous_ = true;
        return compute(error, derivative, dt);
    }

    /**
     * Same, but D uses a rate the caller measured. For a heading loop pass minus the gyro rate,
     * which avoids differentiating a noisy heading.
     * @param error_rate d(error)/dt
     */
    double update(double error, double error_rate, double dt)
    {
        if (!usable(error, dt) || !std::isfinite(error_rate))
        {
            return last_output_;
        }
        previous_error_ = error;
        has_previous_ = true;
        return compute(error, error_rate, dt);
    }

    void reset()
    {
        integral_term_ = 0.0;
        previous_error_ = 0.0;
        filtered_derivative_ = 0.0;
        last_output_ = 0.0;
        has_previous_ = false;
    }

    /** Takes effect on the next update. The integral term is kept, so retuning doesn't jolt the output */
    void setGains(const PidGains &gains)
    {
        validate(gains);
        gains_ = gains;
        integral_term_ = std::clamp(integral_term_, -gains_.integral_limit, gains_.integral_limit);
    }

    double integralTerm() const { return integral_term_; }
    double lastOutput() const { return last_output_; }

private:
    static void validate(const PidGains &g)
    {
        const bool finite = std::isfinite(g.kp) && std::isfinite(g.ki) && std::isfinite(g.kd) &&
                            std::isfinite(g.output_min) && std::isfinite(g.output_max) &&
                            std::isfinite(g.integral_limit) && std::isfinite(g.derivative_tau);
        if (!finite || g.kp < 0.0 || g.ki < 0.0 || g.kd < 0.0 || g.integral_limit < 0.0 ||
            g.derivative_tau < 0.0 || !(g.output_min < g.output_max))
        {
            throw std::invalid_argument("invalid PID gains");
        }
    }

    static bool usable(double error, double dt)
    {
        return std::isfinite(error) && std::isfinite(dt) && dt > 0.0;
    }

    double compute(double error, double derivative, double dt)
    {
        const double p = gains_.kp * error;
        const double d = gains_.kd * derivative;

        const double candidate = std::clamp(integral_term_ + gains_.ki * error * dt,
                                            -gains_.integral_limit, gains_.integral_limit);
        const double unsaturated = p + candidate + d;

        // Skip integrating while the output is pinned and the error is still pushing it further
        const bool pushing_past_max = unsaturated > gains_.output_max && error > 0.0;
        const bool pushing_past_min = unsaturated < gains_.output_min && error < 0.0;
        if (!pushing_past_max && !pushing_past_min)
        {
            integral_term_ = candidate;
        }

        last_output_ = std::clamp(p + integral_term_ + d, gains_.output_min, gains_.output_max);
        return last_output_;
    }

    PidGains gains_;
    double integral_term_ = 0.0;
    double previous_error_ = 0.0;
    double filtered_derivative_ = 0.0;
    double last_output_ = 0.0;
    bool has_previous_ = false;
};
