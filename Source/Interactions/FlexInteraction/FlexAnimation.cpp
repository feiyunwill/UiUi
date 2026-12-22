//
//  Created by ktiays on 2026/9/21.
//  Copyright (c) 2026 ktiays. All rights reserved.
//

#include "UiUi/Interactions/FlexInteraction/FlexAnimation.h"
#include <cmath>

namespace uiui {
namespace {
constexpr std::array<double, 4> identityValues{1, 1, 0, 0};
} // namespace

void FlexAnimation::reset() {
    for (size_t i = 0; i < 4; ++i) {
        channels_[i].snap(identityValues[i]);
    }
}

// Retargets the running spring while preserving the current presented values and velocities.
bool FlexAnimation::retarget(const FlexUpdate &target, const Spring &spring, double retargetImpulse) {
    const std::array<double, 4> targets{
        target.scale.x, target.scale.y, target.translation.x, target.translation.y
    };
    bool changed = false;
    for (size_t i = 0; i < 4; ++i) {
        if (targets[i] != channels_[i].target()) {
            changed = true;
            channels_[i].retarget(targets[i], spring, retargetImpulse);
        } else {
            channels_[i].setSpring(spring);
        }
    }
    return changed;
}

bool FlexAnimation::advance(double interval) {
    bool settled = true;
    for (auto &channel : channels_) {
        settled &= !channel.advance(interval, SpringTolerance::fine());
    }
    return settled;
}

FlexUpdate FlexAnimation::output() const {
    return {{channels_[0].value(), channels_[1].value()}, {channels_[2].value(), channels_[3].value()}, false};
}

bool FlexAnimation::isSettled() const {
    for (size_t i = 0; i < 4; ++i) {
        if (std::abs(channels_[i].value() - identityValues[i]) >= 1e-4 ||
            std::abs(channels_[i].velocity()) >= 1e-3) {
            return false;
        }
    }
    return true;
}
} // namespace uiui
