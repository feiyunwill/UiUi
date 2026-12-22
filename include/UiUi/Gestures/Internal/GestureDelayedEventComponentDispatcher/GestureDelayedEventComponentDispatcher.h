//
//  Created by ktiays on 2026/11/8.
//  Copyright (c) 2026 ktiays. All rights reserved.
//

#pragma once

#include "UiUi/Events/Touch.h"
#include <algorithm>
#include <memory>
#include <vector>

namespace uiui::detail {

class TouchesEvent;

// A touch delayed by one or more gesture recognizers, tracking the number of delaying recognizers,
// the touch's state when it was first delayed, and the event it was delayed in. The dispatcher
// shares one instance per touch among the recognizers that delay it.
struct GestureDelayedTouch {
    // Number of recognizers currently delaying the touch.
    long delayCount = 0;
    // Set on the copy made by sendDelayedTouches to deliver the touch's current phase after its saved one.
    bool clonedForSecondDelivery = false;
    // The live touch.
    std::shared_ptr<Touch> touch;
    // The touch's state snapshot captured when first delayed.
    std::shared_ptr<Touch> stateWhenDelayed;
    // The touch's state snapshot when delivered.
    std::shared_ptr<Touch> stateWhenDelivered;
    // Clone of the event the touch was delayed in.
    std::shared_ptr<TouchesEvent> event;

    // The touch and event are shared, the saved state is copied, the stateWhenDelivered is not.
    std::shared_ptr<GestureDelayedTouch> copy() const;

    void saveCurrentTouchState();

    // The delivered state's phase for a copy, the saved state's otherwise.
    TouchPhase phaseForDelivery() const;

    double timestampForDelivery() const;
};

// Manages touches delayed by gesture recognizers and the queue of released touches waiting to be
// sent to their views. Each window's gesture environment owns one dispatcher.
class GestureDelayedEventComponentDispatcher {
    public:
    GestureDelayedEventComponentDispatcher() = default;

    GestureDelayedEventComponentDispatcher(const GestureDelayedEventComponentDispatcher &) = delete;

    GestureDelayedEventComponentDispatcher &
    operator=(const GestureDelayedEventComponentDispatcher &) = delete;

    // Finds or creates the delayed touch entry for `touch` (saving the touch's state and cloning
    // the event at creation), increments the delaying recognizer count, and marks the touch
    // delayed.
    std::shared_ptr<GestureDelayedTouch>
    delayedTouchForTouch(const std::shared_ptr<Touch> &touch, const TouchesEvent &event);

    // Decrements the delaying recognizer count; at zero, moves the delayed touch out of the
    // delayed list and, when its touch is still delayed and not yet queued, enqueues it to send.
    void enqueueDelayedTouchToSend(const std::shared_ptr<GestureDelayedTouch> &delayedTouch);

    // Decrements the delaying recognizer count; at zero, clears the delayed flag and drops the
    // delayed touch without sending it.
    void removeDelayedTouch(const std::shared_ptr<GestureDelayedTouch> &delayedTouch);

    // Clears the delayed flag on each touch and removes them from the send queue.
    void removeDelayedTouchesToSend(const std::vector<std::shared_ptr<GestureDelayedTouch>> &delayedTouches);

    // Run by the node coordinator's didUpdate handler: delivers each queued touch to its responder
    // in its saved phase and, if the touch changed since, in its current phase too (a Stationary
    // touch then reports Moved); a touch cancelled before its saved began was sent is dropped. The
    // queue is sorted by delivery timestamp and delivered in runs of one phase, one call per
    // responder and run, with the delayed touch's cloned event.
    void sendDelayedTouches();

    // Restores each delayed touch to its saved state, cancels view processing for touches with a
    // responder among `touches` and the delayed touches, and restores only the phases afterwards.
    void cancelDelayedTouches(
        const std::vector<std::shared_ptr<GestureDelayedTouch>> &delayedTouches,
        const Touches &touches,
        TouchesEvent &event
    );

    // Returns whether `touch` has a delayed entry (delayed or queued), is still delayed, and was
    // delayed in its Began phase.
    bool touchesBeganWasDelayedForTouch(const Touch &touch) const;

    // Removes any queued delayed entries belonging to `touch` from the send queue.
    void removeTouch(const Touch &touch);

    // The time of the input or display update being processed, which a delayed touch's event reports as
    // its delivery timestamp (Event::deliveryTimestamp, a UiUi value).
    void setCurrentTime(double time) {
        currentTime_ = std::max(currentTime_, time);
    }

    bool hasDelayedTouches() const {
        return !delayedTouches_.empty() || !delayedTouchesToSend_.empty();
    }

    private:
    static std::shared_ptr<GestureDelayedTouch>
    delayedTouchForTouch(const Touch &touch, const std::vector<std::shared_ptr<GestureDelayedTouch>> &list);

    std::vector<std::shared_ptr<GestureDelayedTouch>> delayedTouches_;
    std::vector<std::shared_ptr<GestureDelayedTouch>> delayedTouchesToSend_;
    double currentTime_ = 0;
};

} // namespace uiui::detail
