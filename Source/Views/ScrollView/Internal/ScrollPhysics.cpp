//
//  Created by ktiays on 2026/9/22.
//  Copyright (c) 2026 ktiays. All rights reserved.
//

#include "Source/Views/ScrollView/Internal/ScrollPhysics.h"
#include "UiUi/Animation/Spring.h"
#include <algorithm>
#include <cmath>
#include <limits>

namespace uiui::detail {
namespace {

double decay(double exponent) {
    return std::exp(exponent);
}

constexpr double rubberBandCoefficient = 0.55;
constexpr double bounceSpringResponse = 0.575;
constexpr double bounceValueThreshold = 0.5;
constexpr double pagingSpringResponse = 0.35;

} // namespace

double roundToPixel(double value, double scale) {
    if (scale <= 0) {
        return value;
    }
    if (scale == 1) {
        return std::round(value);
    }
    const double whole = std::floor(value);
    return whole + std::round((value - whole) * scale) / scale;
}

double rubberBandOffsetWithoutDecorationForOffset(
    double offset, double maxOffset, double minOffset, double range, bool &outside
) {
    maxOffset = std::max(minOffset, maxOffset);
    if (std::abs(range) < std::numeric_limits<double>::epsilon()) {
        return offset;
    }
    if (offset > maxOffset || offset < minOffset) {
        outside = true;
    }
    const double edge = std::clamp(offset, minOffset, maxOffset);
    const double distance = offset - edge;
    return edge + std::copysign(
                      range * (1 - 1 / (1 + std::abs(distance) * rubberBandCoefficient / range)), distance
                  );
}

double
offsetWithoutDecorationForRubberBandOffset(double offset, double maxOffset, double minOffset, double range) {
    maxOffset = std::max(minOffset, maxOffset);
    if (std::abs(range) < std::numeric_limits<double>::epsilon()) {
        return offset;
    }
    const double edge = std::clamp(offset, minOffset, maxOffset);
    const double distance = offset - edge;
    // Programmatic offsets can exceed the asymptote, unlike a rubber-banded drag.
    const double bounded = std::min(std::abs(distance), range * (1 - 1e-9));
    return edge + std::copysign(range * bounded / (range - bounded) / rubberBandCoefficient, distance);
}

double bounceReleaseVelocityForOffset(double offset, double velocity, double minOffset, double maxOffset) {
    maxOffset = std::max(minOffset, maxOffset);
    double overflow = 0.0;
    if (offset < minOffset) {
        overflow = offset - minOffset;
    } else if (offset > maxOffset) {
        overflow = offset - maxOffset;
    } else {
        return velocity;
    }
    const double restoringVelocity = -overflow / 100.0;
    if (velocity * overflow > 0.0) {
        return velocity + restoringVelocity;
    }
    return restoringVelocity;
}

void getStandardDecelerationOffset(
    double &offset,
    double timeInterval,
    double min,
    double max,
    double decelerationFactor,
    double decelerationLnFactor,
    double &velocity,
    double fastScrollMultiplier
) {
    max = std::max(min, max);
    const double factor = decay(timeInterval * decelerationLnFactor);
    offset = offset + fastScrollMultiplier *
                          (velocity * (decelerationFactor * ((1 - factor) / (1 - decelerationFactor))));
    velocity = factor * velocity;
    if (offset < min || offset > max) {
        offset = offset < min ? min : max;
        velocity = 0;
    }
}

bool getBouncingDecelerationOffset(
    double &offset,
    double timeInterval,
    double lastUpdateOffset,
    double min,
    double max,
    double decelerationFactor,
    double decelerationLnFactor,
    double &velocity,
    unsigned &fastScrollCount,
    double &fastScrollMultiplier
) {
    max = std::max(min, max);
    const auto travel = [&](double factor) {
        return decelerationFactor * ((1 - factor) / (1 - decelerationFactor));
    };
    double remaining = timeInterval;
    if (lastUpdateOffset >= min && lastUpdateOffset <= max) {
        remaining = 0;
        if (velocity != 0) {
            double factor = decay(timeInterval * decelerationLnFactor);
            double distance = travel(factor);
            offset = offset + fastScrollMultiplier * (velocity * distance);
            double elapsed = timeInterval;
            if (offset < min || offset > max) {
                // The step crosses an end: the part before the crossing decelerates inside.
                elapsed = offset >= min
                              ? timeInterval * (max - lastUpdateOffset) / (offset - lastUpdateOffset)
                              : timeInterval * (lastUpdateOffset - min) / (lastUpdateOffset - offset);
                remaining = timeInterval - elapsed;
            }
            if (elapsed > 0) {
                if (elapsed != timeInterval) {
                    factor = decay(decelerationLnFactor * elapsed);
                    distance = travel(factor);
                }
                offset = lastUpdateOffset + distance * velocity * fastScrollMultiplier;
                velocity = factor * velocity;
            }
        }
    }
    if (remaining > 0) {
        static const Spring bounceSpring = Spring::fromResponse(bounceSpringResponse, 1.0);
        const double edge = (offset - min < max - offset) ? min : max;
        double velocityPerSecond = velocity * 1000.0;
        bounceSpring.update(offset, velocityPerSecond, edge, remaining * 0.001);
        velocity = velocityPerSecond * 0.001;
        fastScrollCount = 0;
        fastScrollMultiplier = 1;
    }
    if (offset <= min - bounceValueThreshold || offset >= max + bounceValueThreshold) {
        fastScrollCount = 0;
        fastScrollMultiplier = 1;
        return true;
    }
    return false;
}

bool getPagingDecelerationOffset(
    ipr::Point &offset,
    double timeInterval,
    ipr::Point &velocity,
    ipr::Point pageDecelerationTarget,
    PagingDirection &horizontalDirection,
    PagingDirection &verticalDirection,
    double accuracy
) {
    if (timeInterval <= 0) {
        return false;
    }
    static const Spring pagingSpring = Spring::fromResponse(pagingSpringResponse, 1.0);
    const double dt = std::min(timeInterval, 10000.0) * 0.001;
    const double pixelTolerance = 0.5 / std::max(1.0, accuracy);
    const auto axis = [&](double &position, double &speed, double target, PagingDirection &direction) {
        const auto passed = [&](double value) {
            switch (direction) {
                case PagingDirection::Decreasing:
                    return value < target;
                case PagingDirection::Increasing:
                    return value > target;
                case PagingDirection::None:
                    break;
            }
            return false;
        };
        const bool passedBefore = direction == PagingDirection::None || passed(position);
        double velocityPerSecond = speed * 1000.0;
        pagingSpring.update(position, velocityPerSecond, target, dt);
        speed = velocityPerSecond * 0.001;
        const bool settled = std::abs(position - target) <= pixelTolerance && std::abs(speed) < 0.01;
        const bool crossed = !passedBefore && passed(position) && std::abs(speed) < 0.1;
        if (settled || crossed) {
            position = target;
            speed = 0;
            direction = PagingDirection::None;
            return true;
        }
        return false;
    };
    const bool horizontal = axis(offset.x, velocity.x, pageDecelerationTarget.x, horizontalDirection);
    const bool vertical = axis(offset.y, velocity.y, pageDecelerationTarget.y, verticalDirection);
    return horizontal && vertical;
}

} // namespace uiui::detail
