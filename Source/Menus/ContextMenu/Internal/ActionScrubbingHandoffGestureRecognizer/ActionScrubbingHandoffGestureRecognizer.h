//
//  Created by ktiays on 2026/11/8.
//  Copyright (c) 2026 ktiays. All rights reserved.
//

#pragma once

#include "UiUi/Gestures/GestureRecognizer.h"
#include <optional>

namespace uiui::detail::contextMenu {
// The menu container adds it when the menu presents. It receives the touch that presented the menu by
// touch continuation, records where the finger was, and begins once the finger has moved its hysteresis
// from there; its action then transfers the touch to the menu's selection recognizer. It fails or cancels
// when a second touch joins the event.
class ActionScrubbingHandoffGestureRecognizer final : public GestureRecognizer {
    public:
    // Initializes with cancelsTouchesInView disabled and a default 10 pt hysteresis.
    ActionScrubbingHandoffGestureRecognizer();

    // Distance in points the contact must move from its initial location before handoff begins.
    double hysteresis() const {
        return hysteresis_;
    }

    // Sets the movement hysteresis; 0 allows immediate selection handoff.
    void setHysteresis(double hysteresis);

    bool hasActiveEvents() const {
        return hasActiveTouchesEvent();
    }

    // Never prevents or is prevented by other gesture recognizers.
    bool canPrevent(const std::shared_ptr<GestureRecognizer> &) const override {
        return false;
    }

    bool canBePreventedBy(const std::shared_ptr<GestureRecognizer> &) const override {
        return false;
    }

    protected:
    // Records the initial touch location in root coordinates and attempts to begin recognition.
    void touchesBegan(const Touches &touches, const Event &event) override;

    // Attempts to begin while Possible; transitions to Changed while valid, or Cancelled otherwise.
    void touchesMoved(const Touches &touches, const Event &event) override;

    void touchesEnded(const Touches &touches, const Event &event) override;

    void touchesCancelled(const Touches &touches, const Event &event) override;

    private:
    // While Possible, fails if the gesture is no longer valid, or begins once hysteresis is satisfied.
    void beginGestureIfPossible();

    // True while the active touches event has fewer than two touches.
    bool gestureIsStillValid() const;

    // True once distance from initialLocation_ in root coordinates reaches hysteresis_.
    bool satisfiedHysteresis() const;

    double hysteresis_ = 10;
    // Initial contact location in root coordinates, preserved between touches.
    ipr::Point initialLocation_;
};
} // namespace uiui::detail::contextMenu
