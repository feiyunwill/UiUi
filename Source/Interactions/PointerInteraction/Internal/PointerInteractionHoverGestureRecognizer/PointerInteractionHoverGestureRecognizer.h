//
//  Created by ktiays on 2026/11/14.
//  Copyright (c) 2026 ktiays. All rights reserved.
//

#pragma once

#include "UiUi/Gestures/HoverGestureRecognizer/HoverGestureRecognizer.h"

namespace uiui::detail::pointerInteraction {

// Hover recognizer attached by a pointer interaction's driver. Prevents and is prevented by other
// instances of this class so the innermost pointer interaction under the pointer wins.
class PointerInteractionHoverGestureRecognizer final : public HoverGestureRecognizer {
    public:
    // Another pointer interaction hover recognizer, while this one has not ended.
    bool canPrevent(const std::shared_ptr<GestureRecognizer> &other) const override;

    // Another pointer interaction hover recognizer.
    bool canBePreventedBy(const std::shared_ptr<GestureRecognizer> &other) const override;

    // Returns the hover location while Began or Changed; returns std::nullopt otherwise or for a null view.
    std::optional<ipr::Point> locationInView(const std::shared_ptr<View> &view = nullptr) const override;
};

} // namespace uiui::detail::pointerInteraction
