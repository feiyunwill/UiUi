//
//  Created by ktiays on 2026/9/20.
//  Copyright (c) 2026 ktiays. All rights reserved.
//

#pragma once

#include "UiUi/Animation/VectorArithmetic.h"
#include <algorithm>
#include <cmath>
#include <functional>
#include <limits>
#include <stdexcept>

namespace uiui {
// Value-type damped harmonic oscillator parameters.
class Spring {
    public:
    explicit Spring(double duration = 0.5, double bounce = 0);

    // Raw signed frequency: positive for underdamping, zero for critical damping,
    // negative for overdamping.
    Spring(double angularFrequency, double decayConstant, double mass);

    static Spring fromResponse(double response, double dampingRatio);

    static Spring fromPhysical(double mass, double stiffness, double damping, bool allowOverdamping = false);

    static Spring fromPhysical(double stiffness, double damping) {
        return fromPhysical(1, stiffness, damping);
    }

    static Spring fromSettlingDuration(double settlingDuration, double dampingRatio, double epsilon = 0.001);

    static Spring fromSettlingDuration(
        double settlingDuration, double dampingRatio, double initialVelocity, double epsilon
    );

    static Spring smooth(double duration = 0.5, double extraBounce = 0);

    static Spring snappy(double duration = 0.5, double extraBounce = 0);

    static Spring bouncy(double duration = 0.5, double extraBounce = 0);

    double angularFrequency() const;

    double decayConstant() const;

    double mass() const;

    double stiffness() const;

    double damping() const;

    double response() const;

    double duration() const;

    double dampingRatio() const;

    double bounce() const;

    bool operator==(const Spring &) const = default;

    double settlingDuration() const;

    double settlingDuration(double target, double initialVelocity, double epsilon) const {
        return settlingDuration<double>(target, initialVelocity, epsilon);
    }

    double settlingDuration(double target, double epsilon = 0.001) const {
        return settlingDuration<double>(target, 0, epsilon);
    }

    double value(double target, double initialVelocity, double time) const {
        return value<double>(target, initialVelocity, time);
    }

    double value(double target, double time) const {
        return value<double>(target, 0, time);
    }

    double velocity(double target, double initialVelocity, double time) const {
        return velocity<double>(target, initialVelocity, time);
    }

    double velocity(double target, double time) const {
        return velocity<double>(target, 0, time);
    }

    double force(double target, double position, double velocity) const {
        return force<double>(target, position, velocity);
    }

    // Estimates the time in seconds at which the analytical displacement envelope stays within
    // `epsilon` of `target`.
    template <VectorArithmeticValue T>
    double
    settlingDuration(const T &target, const std::type_identity_t<T> &initialVelocity, double epsilon) const {
        using Arithmetic = VectorArithmetic<T>;
        const double targetMagnitude = std::sqrt(Arithmetic::magnitudeSquared(target));
        const double velocityMagnitude = std::sqrt(Arithmetic::magnitudeSquared(initialVelocity));
        if (!std::isfinite(targetMagnitude) || !std::isfinite(velocityMagnitude) || !std::isfinite(epsilon) ||
            epsilon <= 0.0) {
            return std::numeric_limits<double>::infinity();
        }
        if (targetMagnitude <= epsilon && velocityMagnitude == 0.0) {
            return 0.0;
        }
        if (!std::isfinite(decayConstant_) || decayConstant_ <= 0.0) {
            return std::numeric_limits<double>::infinity();
        }
        if (angularFrequency_ > 0.0) {
            const auto sinCoefficient = scaled(
                Arithmetic::subtract(scaled(target, decayConstant_), initialVelocity), 1.0 / angularFrequency_
            );
            const double amplitude = std::hypot(
                targetMagnitude, std::sqrt(Arithmetic::magnitudeSquared(sinCoefficient))
            );
            if (!std::isfinite(amplitude)) {
                return std::numeric_limits<double>::infinity();
            }
            if (amplitude <= epsilon) {
                return 0.0;
            }
            return std::max(0.0, std::log(amplitude / epsilon) / decayConstant_);
        }
        if (angularFrequency_ < 0.0) {
            const double omega = -angularFrequency_;
            if (decayConstant_ <= omega) {
                return std::numeric_limits<double>::infinity();
            }
            const double slowRate = omega - decayConstant_;
            const double fastRate = -omega - decayConstant_;
            const auto slowCoeff = scaled(
                Arithmetic::subtract(initialVelocity, scaled(target, decayConstant_ + omega)), 0.5 / omega
            );
            const auto fastCoeff = scaled(
                Arithmetic::subtract(scaled(target, decayConstant_ - omega), initialVelocity), 0.5 / omega
            );
            const double c1 = std::sqrt(Arithmetic::magnitudeSquared(slowCoeff));
            const double c2 = std::sqrt(Arithmetic::magnitudeSquared(fastCoeff));
            const auto envelope = [&](double t) {
                return c1 * std::exp(slowRate * t) + c2 * std::exp(fastRate * t);
            };
            if (!std::isfinite(c1) || !std::isfinite(c2)) {
                return std::numeric_limits<double>::infinity();
            }
            if (envelope(0.0) <= epsilon) {
                return 0.0;
            }
            double low = 0.0;
            double high = std::log((c1 + c2) / epsilon) / (-slowRate);
            if (!std::isfinite(high) || high <= 0.0) {
                return std::numeric_limits<double>::infinity();
            }
            for (int step = 0; step < 60; ++step) {
                const double mid = 0.5 * (low + high);
                if (envelope(mid) > epsilon) {
                    low = mid;
                } else {
                    high = mid;
                }
            }
            return high;
        }
        // Critically damped: ||d(t)|| <= (||A|| + ||B|| * t) * exp(-gamma * t).
        const auto linearCoeff = Arithmetic::subtract(scaled(target, decayConstant_), initialVelocity);
        const double bMag = std::sqrt(Arithmetic::magnitudeSquared(linearCoeff));
        const auto envelope = [&](double t) {
            return (targetMagnitude + bMag * t) * std::exp(-decayConstant_ * t);
        };
        const double peakTime =
            bMag > 0.0 ? std::max(0.0, 1.0 / decayConstant_ - targetMagnitude / bMag) : 0.0;
        if (envelope(peakTime) <= epsilon) {
            return 0.0;
        }
        double low = peakTime;
        double span = 1.0 / decayConstant_;
        double high = low + span;
        for (int step = 0; step < 128 && envelope(high) > epsilon; ++step) {
            span *= 2.0;
            high = low + span;
        }
        if (!std::isfinite(high)) {
            return std::numeric_limits<double>::infinity();
        }
        for (int step = 0; step < 60; ++step) {
            const double mid = 0.5 * (low + high);
            if (envelope(mid) > epsilon) {
                low = mid;
            } else {
                high = mid;
            }
        }
        return high;
    }

    template <VectorArithmeticValue T>
    double settlingDuration(const T &target, double epsilon = 0.001) const {
        return settlingDuration(target, VectorArithmetic<T>::zero(), epsilon);
    }

    // Starts at zero; target is an amount of change. Time is in seconds.
    template <VectorArithmeticValue T>
    T value(const T &target, const std::type_identity_t<T> &initialVelocity, double time) const {
        using Arithmetic = VectorArithmetic<T>;
        if (angularFrequency_ > 0) {
            const double angle = angularFrequency_ * time;
            const auto displacement = Arithmetic::add(
                scaled(
                    Arithmetic::subtract(scaled(target, decayConstant_), initialVelocity),
                    std::sin(angle) / angularFrequency_
                ),
                scaled(target, std::cos(angle))
            );
            return Arithmetic::subtract(target, scaled(displacement, std::exp(-decayConstant_ * time)));
        }
        if (angularFrequency_ < 0) {
            const double slow = -angularFrequency_ - decayConstant_;
            const double exp1 = std::exp(slow * time);
            const double exp2 = std::exp((angularFrequency_ - decayConstant_) * time);
            const double factor = (decayConstant_ - angularFrequency_) * exp1 + slow * exp2;
            return Arithmetic::subtract(
                scaled(target, factor / (angularFrequency_ * 2) + 1),
                scaled(initialVelocity, (exp1 - exp2) / (angularFrequency_ * 2))
            );
        }
        const auto displacement = Arithmetic::add(
            target, scaled(Arithmetic::subtract(scaled(target, decayConstant_), initialVelocity), time)
        );
        return Arithmetic::subtract(target, scaled(displacement, std::exp(-decayConstant_ * time)));
    }

    template <VectorArithmeticValue T> T value(const T &target, double time) const {
        return value(target, VectorArithmetic<T>::zero(), time);
    }

    template <VectorArithmeticValue T>
    T velocity(const T &target, const std::type_identity_t<T> &initialVelocity, double time) const {
        using Arithmetic = VectorArithmetic<T>;
        if (angularFrequency_ > 0) {
            const double exponential = std::exp(-decayConstant_ * time);
            const double sine = std::sin(angularFrequency_ * time);
            const double cosine = std::cos(angularFrequency_ * time);
            const auto targetTerm =
                scaled(target, (angularFrequency_ * sine + decayConstant_ * cosine) * exponential);
            const double factor =
                (decayConstant_ * sine - angularFrequency_ * cosine) * exponential / angularFrequency_;
            return Arithmetic::add(
                scaled(Arithmetic::subtract(scaled(target, decayConstant_), initialVelocity), factor),
                targetTerm
            );
        }
        if (angularFrequency_ < 0) {
            const double slow = -angularFrequency_ - decayConstant_;
            const double fast = angularFrequency_ - decayConstant_;
            const double term1 = slow * std::exp(slow * time);
            const double term2 = fast * std::exp(fast * time);
            // The derivative of the constant target term is zero.
            const double factor =
                ((decayConstant_ - angularFrequency_) * term1 + slow * term2) / (angularFrequency_ * 2);
            return Arithmetic::subtract(
                scaled(target, factor), scaled(initialVelocity, (term1 - term2) / (angularFrequency_ * 2))
            );
        }
        const double exponential = std::exp(-decayConstant_ * time);
        return Arithmetic::add(
            scaled(
                Arithmetic::subtract(scaled(target, decayConstant_), initialVelocity),
                (decayConstant_ * time - 1) * exponential
            ),
            scaled(target, decayConstant_ * exponential)
        );
    }

    template <VectorArithmeticValue T> T velocity(const T &target, double time) const {
        return velocity(target, VectorArithmetic<T>::zero(), time);
    }

    // Physical force, including mass (divide by mass for acceleration).
    template <VectorArithmeticValue T>
    T force(
        const T &target, const std::type_identity_t<T> &position, const std::type_identity_t<T> &velocity
    ) const {
        using Arithmetic = VectorArithmetic<T>;
        return Arithmetic::add(
            scaled(Arithmetic::subtract(target, position), stiffness()), scaled(velocity, -damping())
        );
    }

    // Retains velocity across target changes. Output references must be distinct.
    template <VectorArithmeticValue T>
    void
    update(T &position, T &currentVelocity, const std::type_identity_t<T> &target, double deltaTime) const {
        if (&position == &currentVelocity) {
            throw std::invalid_argument("Spring position and velocity must be distinct values");
        }
        const auto delta = VectorArithmetic<T>::subtract(target, position);
        const auto nextVelocity = velocity(delta, currentVelocity, deltaTime);
        const auto deltaValue = value(delta, currentVelocity, deltaTime);
        VectorArithmetic<T>::addAssign(position, deltaValue);
        currentVelocity = nextVelocity;
    }

    private:
    double angularFrequency_;
    double decayConstant_;
    double mass_;
};
} // namespace uiui

template <> struct std::hash<uiui::Spring> {
    std::size_t operator()(const uiui::Spring &spring) const noexcept {
        const auto hash = std::hash<double>{};
        std::size_t result = hash(spring.angularFrequency());
        result ^= hash(spring.decayConstant()) + 0x9e3779b9 + (result << 6) + (result >> 2);
        result ^= hash(spring.mass()) + 0x9e3779b9 + (result << 6) + (result >> 2);
        return result;
    }
};
