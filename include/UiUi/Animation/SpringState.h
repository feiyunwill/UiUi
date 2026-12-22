//
//  Created by ktiays on 2026/12/23.
//  Copyright (c) 2026 ktiays. All rights reserved.
//

#pragma once

#include "UiUi/Animation/Spring.h"
#include <cmath>
#include <type_traits>
#include <utility>

namespace uiui {

// Stopping tolerances for spring convergence.
struct SpringTolerance {
    double position = 1e-4;
    double velocity = 1e-3;

    static constexpr SpringTolerance standard() {
        return {1e-3, 1e-2};
    }

    static constexpr SpringTolerance precise() {
        return {1e-4, 1e-3};
    }

    static constexpr SpringTolerance fine() {
        return {1e-5, 1e-4};
    }

    static constexpr SpringTolerance colorChannel() {
        return {1e-2, 1e-1};
    }

    static constexpr SpringTolerance pixel(double displayScale = 1.0) {
        const double scale = (displayScale > 0.0) ? displayScale : 1.0;
        const double step = 0.25 / scale;
        return {step, step * 10.0};
    }
};

// Mutable simulation state of a spring-driven value: presented value, velocity, target, active spring
// parameters, and running state. Retargeting retains value and velocity while updating the destination
// (and optionally spring parameters or velocity impulse).
template <VectorArithmeticValue T> class BasicSpringState {
    public:
    using Arithmetic = VectorArithmetic<T>;

    explicit BasicSpringState(T initial = Arithmetic::zero(), Spring spring = Spring::fromResponse(0.4, 1.0))
        : value_(initial), velocity_(Arithmetic::zero()), target_(std::move(initial)), spring_(spring) {}

    // Immediately snaps value and target to `next`, clearing velocity and stopping motion.
    void snap(const T &next) {
        value_ = next;
        target_ = next;
        velocity_ = Arithmetic::zero();
        running_ = false;
    }

    // Updates the target using the stored spring parameters while retaining value and velocity.
    void setTarget(const T &next) {
        target_ = next;
        running_ = Arithmetic::magnitudeSquared(Arithmetic::subtract(target_, value_)) > 0.0 ||
                   Arithmetic::magnitudeSquared(velocity_) > 0.0;
    }

    // Updates the target and spring parameters while retaining current value and velocity.
    // When `retargetImpulse` is positive, injects `delta * stiffness * impulse` into velocity.
    void retarget(const T &next, const Spring &spring, double retargetImpulse = 0.0) {
        if (retargetImpulse > 0.0) {
            const auto delta = Arithmetic::subtract(next, target_);
            Arithmetic::addAssign(velocity_, scaled(delta, retargetImpulse * spring.stiffness()));
        }
        target_ = next;
        spring_ = spring;
        running_ = Arithmetic::magnitudeSquared(Arithmetic::subtract(target_, value_)) > 0.0 ||
                   Arithmetic::magnitudeSquared(velocity_) > 0.0;
    }

    void retarget(const T &next, double response, double dampingRatio, double retargetImpulse = 0.0) {
        if (!(response > 0.0) || !std::isfinite(response)) {
            snap(next);
            return;
        }
        retarget(next, Spring::fromResponse(response, dampingRatio), retargetImpulse);
    }

    // Retargets without changing spring parameters when already running; snaps immediately when idle.
    void retargetKeepingSpring(const T &next) {
        if (running_) {
            target_ = next;
        } else {
            snap(next);
        }
    }

    // Shifts value and target together by `(next - target)` so a running spring continues around the
    // updated baseline.
    void shiftTarget(const T &next) {
        const auto delta = Arithmetic::subtract(next, target_);
        Arithmetic::addAssign(value_, delta);
        target_ = next;
    }

    void setSpring(const Spring &spring) {
        spring_ = spring;
    }

    void setValue(const T &value) {
        value_ = value;
    }

    void setVelocity(const T &velocity) {
        velocity_ = velocity;
        if (Arithmetic::magnitudeSquared(velocity_) > 0.0) {
            running_ = true;
        }
    }

    bool isSettled(SpringTolerance tolerance = SpringTolerance::precise()) const {
        const auto diff = Arithmetic::subtract(target_, value_);
        return Arithmetic::magnitudeSquared(diff) <= tolerance.position * tolerance.position &&
               Arithmetic::magnitudeSquared(velocity_) <= tolerance.velocity * tolerance.velocity;
    }

    // Advances using an explicit spring; returns true while motion continues.
    bool advance(double dt, const Spring &spring, SpringTolerance tolerance = SpringTolerance::precise()) {
        if (!running_ && isSettled(tolerance)) {
            value_ = target_;
            velocity_ = Arithmetic::zero();
            return false;
        }
        if (dt > 0.0) {
            spring.update(value_, velocity_, target_, dt);
        }
        if (isSettled(tolerance)) {
            value_ = target_;
            velocity_ = Arithmetic::zero();
            running_ = false;
            return false;
        }
        running_ = true;
        return true;
    }

    // Advances using the stored spring; returns true while motion continues.
    bool advance(double dt, SpringTolerance tolerance = SpringTolerance::precise()) {
        return advance(dt, spring_, tolerance);
    }

    const T &value() const {
        return value_;
    }

    const T &target() const {
        return target_;
    }

    const T &velocity() const {
        return velocity_;
    }

    const Spring &spring() const {
        return spring_;
    }

    bool isRunning() const {
        return running_;
    }

    // Scalar convenience: returns presented value clamped below by `floor` without mutating state.
    double clampedValue(double floor) const
        requires std::is_same_v<T, double>
    {
        return value_ <= floor ? floor : value_;
    }

    private:
    T value_;
    T velocity_;
    T target_;
    Spring spring_;
    bool running_ = false;
};

using SpringState = BasicSpringState<double>;

} // namespace uiui
