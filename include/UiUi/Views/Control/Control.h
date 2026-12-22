//
//  Created by ktiays on 2026/9/19.
//  Copyright (c) 2026 ktiays. All rights reserved.
//

#pragma once

#include "UiUi/Views/View/View.h"
#include "UiUi/Views/Control/ControlState.h"
#include "UiUi/Interactions/PointerInteraction/PointerStyle.h"
#include <functional>
#include <optional>
#include <utility>

namespace uiui {

class Timer;
class PointerInteraction;
class PointerInteractionAnimator;
class PointerInteractionDelegate;
class PointerRegion;
struct PointerRegionRequest;

// Bitmask of touch, value, and action events emitted by controls.
enum class ControlEvent : uint32_t {
    None = 0,
    TouchDown = 1 << 0,
    // A touch down whose tapCount is 2 or more.
    TouchDownRepeat = 1 << 1,
    TouchDragInside = 1 << 2,
    TouchDragOutside = 1 << 3,
    TouchDragEnter = 1 << 4,
    TouchDragExit = 1 << 5,
    TouchUpInside = 1 << 6,
    TouchUpOutside = 1 << 7,
    TouchCancel = 1 << 8,
    ValueChanged = 1 << 9,
    PrimaryActionTriggered = 1 << 10
};

constexpr ControlEvent operator|(ControlEvent a, ControlEvent b) {
    return static_cast<ControlEvent>(static_cast<uint32_t>(a) | static_cast<uint32_t>(b));
}

constexpr ControlEvent operator&(ControlEvent a, ControlEvent b) {
    return static_cast<ControlEvent>(static_cast<uint32_t>(a) & static_cast<uint32_t>(b));
}

// Base class for interactive controls: tracks the first touch on its view, updates highlight state
// while the touch remains inside, and dispatches control events to registered actions and targets.
class Control : public View {
    public:
    using Action = std::function<void(std::shared_ptr<Control>)>;

    Control() = default;

    ~Control() override;

    bool isEnabled() const {
        return enabled_;
    }

    // Does not end tracking (see Control.cpp).
    void setEnabled(bool enabled);

    ControlState state() const;

    // Every call cancels a pending delayed unhighlight; a disabled control is not highlighted.
    void setHighlighted(bool highlighted);

    bool isHighlighted() const {
        return highlighted_;
    }

    void setAction(Action action);

    uint64_t addAction(Action action, ControlEvent events);

    uint64_t addTarget(const std::shared_ptr<Responder> &target, std::string action, ControlEvent events);

    void removeAction(uint64_t identifier);

    // SendActionsForEvents without an event.
    void sendActionsForControlEvents(ControlEvent events);

    bool isTracking() const {
        return tracking_;
    }

    // Whether the tracked touch was inside at its last move, until it ends.
    bool isTouchInside() const {
        return touchInside_;
    }

    bool isSelected() const {
        return selected_;
    }

    void setSelected(bool selected);

    void touchesBegan(const Touches &touches, const Event &event) override;

    void touchesMoved(const Touches &touches, const Event &event) override;

    void touchesEnded(const Touches &touches, const Event &event) override;

    void touchesCancelled(const Touches &touches, const Event &event) override;

    // A tracking control cancels its tracking.
    void cancelTouchTracking();

    // A control that leaves its window while tracking cancels its tracking.
    void didMoveFromWindow(
        const std::shared_ptr<View> &fromWindow, const std::shared_ptr<View> &toWindow
    ) override;

    // A disabled control, with its subviews, is not hit; an enabled one hit-tests as a view.
    std::shared_ptr<View> hitTest(ipr::Point point) override;

    // Enabled and user interaction enabled.
    virtual bool shouldTrack() const;

    // The control events after which PrimaryActionTriggered is sent; none for a plain control.
    virtual ControlEvent controlEventsForActionTriggered() const {
        return ControlEvent::None;
    }

    // A touch whose event holds pointer buttons begins tracking only when one of them is in this mask. The
    // primary button.
    EventButtonMask requiredButtonMask() const {
        return requiredButtonMask_;
    }

    void setRequiredButtonMask(EventButtonMask mask) {
        requiredButtonMask_ = mask;
    }

    // The point is within 70 points of the bounds on every side, or inside the control. `point` is in the
    // control's coordinates.
    virtual bool pointMostlyInside(ipr::Point point, const Event *event) const;

    // Subclasses create their pointer interaction lazily on first use; a plain Control has none.
    std::shared_ptr<PointerInteraction> pointerInteraction();

    // Whether the control's pointer interaction is enabled. Newly created interactions start disabled;
    // subclasses such as close buttons, buttons with a pointer style provider, and bar buttons enable it.
    bool isPointerInteractionEnabled();

    void setPointerInteractionEnabled(bool enabled);

    // None. The control is its pointer interaction's delegate.
    virtual std::shared_ptr<PointerRegion> pointerInteractionRegionForRequest(
        PointerInteraction &interaction,
        const PointerRegionRequest &request,
        const std::shared_ptr<PointerRegion> &defaultRegion
    );

    // Returns the pointer style for the entered region; base Control returns std::nullopt.
    virtual std::optional<PointerStyle> pointerInteractionStyleForRegion(
        PointerInteraction &interaction, const std::shared_ptr<PointerRegion> &region
    );

    // Lifecycle hooks invoked when the pointer enters or exits one of the control's pointer regions.
    virtual void pointerInteractionWillEnterRegion(
        PointerInteraction &interaction,
        const std::shared_ptr<PointerRegion> &region,
        PointerInteractionAnimator &animator
    ) {}

    virtual void pointerInteractionWillExitRegion(
        PointerInteraction &interaction,
        const std::shared_ptr<PointerRegion> &region,
        PointerInteractionAnimator &animator
    ) {}

    protected:
    virtual bool beginTracking(const std::shared_ptr<Touch> &touch, const Event &event);

    virtual bool continueTracking(const std::shared_ptr<Touch> &touch, const Event &event);

    virtual void endTracking(const std::shared_ptr<Touch> &touch, const Event &event);

    // Tracking stops, a highlighted control unhighlights, and TouchCancel is sent. Overrides call it.
    virtual void cancelTracking(const Event *event);

    virtual void sendActionsForEvents(ControlEvent events, const Event *event);

    virtual void stateDidChange();

    // The pointer interaction once made, without making it.
    const std::shared_ptr<PointerInteraction> &existingPointerInteraction() const {
        return pointerInteraction_;
    }

    // The pointer interaction asks for its region and style again. UiUi has no proxy pointer interactions.
    void invalidatePointerInteraction();

    // Returns true for subclasses that provide custom pointer interaction behavior (false for base Control).
    virtual bool providesCustomPointerInteraction() const;

    // Records a request from a subclass constructor to enable the pointer interaction once shared
    // ownership is established; the interaction is created and enabled when joining a window or on first access.
    void enablePointerInteractionWhenCreated() {
        enablesPointerInteractionWhenCreated_ = true;
    }

    private:
    // A disabled interaction whose delegate is the control, added to the control.
    std::shared_ptr<PointerInteraction> createPointerInteraction();

    void setTracking(bool tracking) {
        tracking_ = tracking;
    }

    // The event's first touch for the control. UiUi controls have no additional tracking views.
    std::shared_ptr<Touch> firstTouchForEvent(const Event &event) const;

    // SetHighlighted(false), the delayed unhighlight.
    void unhighlight();

    struct ActionEntry {
        uint64_t identifier;
        ControlEvent events;
        Action callback;
        std::weak_ptr<Responder> target;
        std::string action;
        bool usesResponderChain = false;
    };

    std::vector<ActionEntry> actions_;
    uint64_t nextActionIdentifier_ = 1;
    // The entry setAction registered.
    std::optional<uint64_t> primaryAction_;
    bool tracking_ = false;
    bool touchInside_ = false;
    bool touchDragged_ = false;
    bool highlighted_ = false;
    bool selected_ = false;
    bool enabled_ = true;
    // Timer for the delayed unhighlight scheduled by touchesEnded.
    std::shared_ptr<Timer> unhighlightTimer_;
    EventButtonMask requiredButtonMask_ = EventButtonMask::Primary;
    // Lazily created pointer interaction and the delegate that forwards its callbacks to this control.
    std::shared_ptr<PointerInteraction> pointerInteraction_;
    std::shared_ptr<PointerInteractionDelegate> pointerInteractionDelegate_;
    bool enablesPointerInteractionWhenCreated_ = false;
};

} // namespace uiui
