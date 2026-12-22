//
//  Created by ktiays on 2026/11/14.
//  Copyright (c) 2026 ktiays. All rights reserved.
//

#pragma once

#include "UiUi/Events/Touch.h"
#include "Scene/Layer.h"
#include <memory>
#include <optional>

namespace uiui {
class GestureRecognizer;
class HoverGestureRecognizer;
class LongPressGestureRecognizer;
class PointerInteraction;
class View;
} // namespace uiui

namespace uiui::detail::pointerInteraction {

// Pointer update emitted by a driver to its interaction: 3D location in the driver's view,
// maximum altitude, modifier flags, button mask, forced flag, system-effect support, touch force,
// and trackpad finger-down count.
struct PointerUpdate {
    ipr::Point location;
    double z = 0;
    double maximumAltitude = 0;
    KeyModifierFlags modifiers = KeyModifierFlags::None;
    EventButtonMask buttonMask = EventButtonMask::None;
    bool forced = false;
    bool supportsSystemEffects = true;
    double force = 0;
    long trackpadFingerDownCount = 0;
};

// Drives a pointer interaction from a hover recognizer and a press recognizer it attaches to the
// interaction's view. Its sink is the interaction.
class HoverDriver : public std::enable_shared_from_this<HoverDriver> {
    public:
    explicit HoverDriver(PointerInteraction &sink);

    ~HoverDriver();

    // The hover recognizer's location.
    std::optional<ipr::Point> locationInView(const std::shared_ptr<View> &view) const;

    // The hover recognizer is Began or Changed.
    bool isActive() const;

    // Marks the driver invalid; performPendingInvalidation runs on the next animation update and
    // re-emits a forced hover update if the hover recognizer is still Began or Changed.
    void invalidate();

    // Executes a deferred invalidation pass.
    void performPendingInvalidation();

    bool hasPendingInvalidation() const {
        return invalid_;
    }

    long type() const {
        return 0;
    }

    bool allowsUpdatesWhilePrimaryButtonIsPressed() const {
        return false;
    }

    // The recognizers leave the previous view and join the new one.
    void setView(const std::shared_ptr<View> &view);

    std::shared_ptr<View> view() const {
        return view_.lock();
    }

    // The interaction is destroyed: the driver stops issuing updates.
    void detachSink() {
        sink_ = nullptr;
    }

    const std::shared_ptr<HoverGestureRecognizer> &hoverGestureRecognizer() const {
        return hoverGestureRecognizer_;
    }

    const std::shared_ptr<LongPressGestureRecognizer> &pressGestureRecognizer() const {
        return pressGestureRecognizer_;
    }

    // The hover recognizer's action; the driver is valid again and updates the hover.
    void handleHoverGesture(GestureRecognizer &recognizer);

    // The press recognizer's action; an update at the press location, at zero altitude, not forced.
    void handlePressGesture(GestureRecognizer &recognizer);

    private:
    void updateHover(GestureRecognizer &recognizer, bool forced);

    // The press recognizer's button mask while it is Changed or earlier, else none.
    EventButtonMask currentButtonMask() const;

    // The force of the hover recognizer's active touch.
    double currentTouchForce() const;

    long trackpadFingerDownCount() const;

    void uninstallFromView(const std::shared_ptr<View> &view);

    // Lazily creates hover and press recognizers, lets the sink configure the hover recognizer,
    // and attaches both to the view.
    void installToView(const std::shared_ptr<View> &view);

    PointerInteraction *sink_ = nullptr;
    std::weak_ptr<View> view_;
    std::shared_ptr<HoverGestureRecognizer> hoverGestureRecognizer_;
    std::shared_ptr<LongPressGestureRecognizer> pressGestureRecognizer_;
    bool invalid_ = false;
    bool receivedUpdateWhilePointerDisabled_ = false;
};

} // namespace uiui::detail::pointerInteraction
