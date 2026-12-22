//
//  Created by ktiays on 2026/9/20.
//  Copyright (c) 2026 ktiays. All rights reserved.
//

#include "UiUi/Animation/Spring.h"
#include <algorithm>
#include <cmath>
#include <numbers>

namespace uiui {
namespace {
constexpr double tau = 2 * std::numbers::pi;

// Solves (1 + u) * exp(-u) = epsilon for u > 0 by bracketed bisection.
double solveCriticalDimensionlessRoot(double epsilon) {
    const auto residual = [&](double u) { return (1.0 + u) * std::exp(-u) - epsilon; };
    double low = 0.0;
    double high = 1.0;
    while (residual(high) > 0.0 && high < 1e6) {
        high *= 2.0;
    }
    for (int step = 0; step < 64; ++step) {
        const double mid = 0.5 * (low + high);
        if (residual(mid) > 0.0) {
            low = mid;
        } else {
            high = mid;
        }
    }
    return 0.5 * (low + high);
}
} // namespace

Spring::Spring(double duration, double bounce) {
    double factor = -tau;
    double ratio = std::numeric_limits<double>::infinity();
    if (bounce > -1) {
        ratio = 1;
        if (bounce < 0) {
            ratio = 1 / (bounce + 1);
        } else if (bounce != 0) {
            ratio = 0;
            if (bounce <= 1) {
                ratio = 1 - bounce;
            }
        }
        if (ratio <= 1) {
            factor = tau;
        }
    }
    angularFrequency_ = std::sqrt(std::abs(1 - ratio * ratio)) * factor / duration;
    decayConstant_ = ratio * tau / duration;
    mass_ = 1;
}

Spring::Spring(double angularFrequency, double decayConstant, double mass)
    : angularFrequency_(angularFrequency), decayConstant_(decayConstant), mass_(mass) {}

Spring Spring::fromResponse(double response, double dampingRatio) {
    const double factor = dampingRatio > 1 ? -tau : tau;
    return Spring(
        factor * std::sqrt(std::abs(1 - dampingRatio * dampingRatio)) / response,
        tau * dampingRatio / response,
        1
    );
}

Spring Spring::fromPhysical(double mass, double stiffness, double damping, bool allowOverdamping) {
    const double naturalFrequency = std::sqrt(stiffness / mass);
    const double decay = damping / (2 * mass);
    if (decay > naturalFrequency && !allowOverdamping) {
        return Spring(0, naturalFrequency, mass);
    }
    const double oscillation = std::sqrt(std::abs(stiffness / mass - decay * decay));
    return Spring(decay > naturalFrequency ? -oscillation : oscillation, decay, mass);
}

Spring Spring::fromSettlingDuration(double settlingDuration, double dampingRatio, double epsilon) {
    return fromSettlingDuration(settlingDuration, dampingRatio, 0.0, epsilon);
}

Spring Spring::fromSettlingDuration(
    double settlingDuration, double dampingRatio, double initialVelocity, double epsilon
) {
    const double duration = std::isnan(settlingDuration) ? 0.5 : std::clamp(settlingDuration, 1e-3, 60.0);
    const double ratio = std::isnan(dampingRatio) ? 1.0 : std::clamp(dampingRatio, 1e-6, 100.0);
    const double v0 = std::isfinite(initialVelocity) ? initialVelocity : 0.0;
    const double eps = std::isnan(epsilon) ? 0.001 : std::clamp(epsilon, 1e-9, 0.5);

    if (v0 == 0.0 && ratio < 1.0) {
        const double sine = std::sqrt(1.0 - ratio * ratio);
        const double omega =
            std::max(1e-6, -std::log(std::min(eps * sine, 1.0 - 1e-12)) / (ratio * duration));
        return Spring(omega * sine, omega * ratio, 1.0);
    }
    if (v0 == 0.0 && ratio == 1.0) {
        const double omega = solveCriticalDimensionlessRoot(eps) / duration;
        return Spring(0.0, omega, 1.0);
    }

    const auto makeSpring = [&](double omega) { return Spring::fromResponse(tau / omega, ratio); };
    const auto settling = [&](double omega) { return makeSpring(omega).settlingDuration(1.0, v0, eps); };

    double high = std::max(1.0 / duration, std::abs(v0) / std::max(ratio, 1e-3));
    for (int step = 0; step < 64 && settling(high) > duration; ++step) {
        high *= 2.0;
    }
    double low = high * 0.5;
    for (int step = 0; step < 64 && settling(low) < duration && low > 1e-9; ++step) {
        low *= 0.5;
    }
    for (int step = 0; step < 64; ++step) {
        const double mid = 0.5 * (low + high);
        if (settling(mid) > duration) {
            low = mid;
        } else {
            high = mid;
        }
    }
    return makeSpring(0.5 * (low + high));
}

Spring Spring::smooth(double duration, double extraBounce) {
    return Spring(duration, extraBounce);
}

Spring Spring::snappy(double duration, double extraBounce) {
    return Spring(duration, 0.15 + extraBounce);
}

Spring Spring::bouncy(double duration, double extraBounce) {
    return Spring(duration, 0.3 + extraBounce);
}

double Spring::angularFrequency() const {
    return angularFrequency_;
}

double Spring::decayConstant() const {
    return decayConstant_;
}

double Spring::mass() const {
    return mass_;
}

double Spring::stiffness() const {
    return mass_ * (angularFrequency_ * std::abs(angularFrequency_) + decayConstant_ * decayConstant_);
}

double Spring::damping() const {
    return decayConstant_ * 2 * mass_;
}

double Spring::response() const {
    return tau / std::sqrt(decayConstant_ * decayConstant_ + angularFrequency_ * std::abs(angularFrequency_));
}

double Spring::duration() const {
    return response();
}

double Spring::dampingRatio() const {
    return decayConstant_ * response() / tau;
}

double Spring::bounce() const {
    const double halfDecay = decayConstant_ / 2;
    const double decaySquared = decayConstant_ * decayConstant_;
    const double frequencySquared = angularFrequency_ * angularFrequency_;
    if (angularFrequency_ >= 0) {
        const double period = -tau / std::sqrt(frequencySquared + decaySquared);
        return period * halfDecay / std::numbers::pi + 1;
    }
    const double period = tau / std::sqrt(decaySquared - frequencySquared);
    return 1 / (period * halfDecay / std::numbers::pi) - 1;
}

double Spring::settlingDuration() const {
    return settlingDuration(1.0, 0.0, 0.001);
}
} // namespace uiui
