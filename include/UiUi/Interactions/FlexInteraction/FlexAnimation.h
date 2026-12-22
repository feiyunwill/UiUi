//
//  Created by ktiays on 2026/9/21.
//  Copyright (c) 2026 ktiays. All rights reserved.
//

#pragma once
#include "UiUi/Interactions/FlexInteraction/FlexUpdate.h"
#include "UiUi/Animation/SpringState.h"
#include <array>

namespace uiui {
// Explicit scale/drift springs shared by interactions and externally driven components. A retarget
// takes effect from the current instant: the value at that moment continues from the previous
// trajectory, and the new target and spring shape the motion thereafter.
class FlexAnimation {
    public:
    void reset();

    // Sets the targets the springs move toward from now on, with `spring`. When `retargetImpulse`
    // is nonzero and a target changes, that component's velocity increases by the target delta
    // times the impulse times the spring's stiffness. Returns whether any target changed.
    bool retarget(const FlexUpdate &target, const Spring &spring, double retargetImpulse = 0);

    // Moves the springs `interval` seconds toward the current targets. Returns whether every
    // component rests on its target.
    bool advance(double interval);

    FlexUpdate output() const;

    bool isSettled() const;

    private:
    std::array<SpringState, 4> channels_{
        SpringState{1.0, Spring::fromResponse(0.4, 1.0)},
        SpringState{1.0, Spring::fromResponse(0.4, 1.0)},
        SpringState{0.0, Spring::fromResponse(0.4, 1.0)},
        SpringState{0.0, Spring::fromResponse(0.4, 1.0)},
    };
};
} // namespace uiui
