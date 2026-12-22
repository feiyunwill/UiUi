//
//  Created by ktiays on 2026/11/14.
//  Copyright (c) 2026 ktiays. All rights reserved.
//

#pragma once

#include "UiUi/Interactions/PointerInteraction/PointerEffect.h"

namespace uiui::detail::segmentedControl {

// Pointer lift effect for the selected segment, opting out of automatic size-based resolution.
class SegmentedControlPointerLiftEffect final : public PointerLiftEffect {
    public:
    using PointerLiftEffect::PointerLiftEffect;

    uint64_t options() const override {
        return PointerLiftEffect::options() & ~pointerStyleOption::ResolvesBySize;
    }

    std::shared_ptr<PointerEffect> copy() const override {
        return std::make_shared<SegmentedControlPointerLiftEffect>(preview_);
    }
};

// Pointer highlight effect for unselected segments.
class SegmentedControlPointerHighlightEffect final : public PointerHighlightEffect {
    public:
    using PointerHighlightEffect::PointerHighlightEffect;

    uint64_t options() const override {
        return PointerHighlightEffect::options() & ~pointerStyleOption::ResolvesBySize;
    }

    std::shared_ptr<PointerEffect> copy() const override {
        return std::make_shared<SegmentedControlPointerHighlightEffect>(preview_);
    }
};

} // namespace uiui::detail::segmentedControl
