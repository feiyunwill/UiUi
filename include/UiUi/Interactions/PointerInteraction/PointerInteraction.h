//
//  Created by ktiays on 2026/11/14.
//  Copyright (c) 2026 ktiays. All rights reserved.
//

#pragma once

#include "UiUi/Events/Touch.h"
#include "UiUi/Interactions/Interaction.h"
#include "UiUi/Interactions/PointerInteraction/PointerRegion.h"
#include "UiUi/Interactions/PointerInteraction/PointerStyle.h"
#include <functional>
#include <memory>
#include <optional>
#include <vector>

namespace uiui {

class PointerInteraction;

namespace detail::pointerInteraction {
class HoverDriver;
struct PointerUpdate;
} // namespace detail::pointerInteraction

// Pointer location in the interaction's view's coordinates together with active modifier keys.
struct PointerRegionRequest {
    ipr::Point location;
    KeyModifierFlags modifiers = KeyModifierFlags::None;
};

// Animations and completions added by a delegate when the pointer enters or leaves a region. They
// run alongside the pointer's effect: with the content effect's springs for an effect style, or
// with a spring of damping ratio 1 and response 0.4 otherwise.
class PointerInteractionAnimator {
    public:
    void addAnimations(std::function<void()> animations);

    void addCompletion(std::function<void(bool finished)> completion);

    // Each animation once, then the list is emptied.
    void performAllAnimations();

    // Each completion once, then the list is emptied.
    void performAllCompletions(bool finished);

    private:
    std::vector<std::function<void()>> animations_;
    std::vector<std::function<void(bool)>> completions_;
};

// Delegate providing pointer regions, styles, and transition callbacks. Held weakly.
class PointerInteractionDelegate {
    public:
    virtual ~PointerInteractionDelegate() = default;

    // Returns the region under the pointer, or null for none. The default region covers the
    // interaction's view; a delegate that does not provide regions returns it.
    virtual std::shared_ptr<PointerRegion> regionForRequest(
        PointerInteraction &interaction,
        const PointerRegionRequest &request,
        const std::shared_ptr<PointerRegion> &defaultRegion
    ) {
        return defaultRegion;
    }

    // Returns the region's pointer style, or nullopt for the default system pointer without an
    // effect.
    virtual std::optional<PointerStyle>
    styleForRegion(PointerInteraction &interaction, const std::shared_ptr<PointerRegion> &region) {
        return std::nullopt;
    }

    // Called when the pointer is about to enter `region`.
    virtual void willEnterRegion(
        PointerInteraction &interaction,
        const std::shared_ptr<PointerRegion> &region,
        PointerInteractionAnimator &animator
    ) {}

    // Called when the pointer is about to exit `region`.
    virtual void willExitRegion(
        PointerInteraction &interaction,
        const std::shared_ptr<PointerRegion> &region,
        PointerInteractionAnimator &animator
    ) {}
};

// Manages pointer effects over its view. Its driver attaches a hover gesture recognizer and a
// press gesture recognizer to the view; each hover or press update queries the delegate for the
// region under the pointer, and entering a region queries its style, which the interaction
// applies: an effect style becomes a content effect on its preview's view (the platter that scales
// it, and the lens of the highlight effect), while any other style goes to the window's pointer
// arbiter. Leaving the region ends the effect. Nested interactions do not stack: the innermost
// view's hover recognizer prevents its ancestors'. Asynchronous region lookup and stylus hover
// drivers are not built.
class PointerInteraction : public Interaction {
    public:
    // Creates an enabled pointer interaction that pauses pointer updates while panning, using the
    // hover driver.
    explicit PointerInteraction(const std::shared_ptr<PointerInteractionDelegate> &delegate = nullptr);

    ~PointerInteraction() override;

    std::shared_ptr<PointerInteractionDelegate> delegate() const {
        return delegate_.lock();
    }

    bool isEnabled() const {
        return enabled_;
    }

    // A change updates whether the driver is attached.
    void setEnabled(bool enabled);

    void invalidate();

    const std::shared_ptr<PointerRegion> &currentRegion() const {
        return currentRegion_;
    }

    // True by default.
    bool pausesPointerUpdatesWhilePanning() const {
        return pausesPointerUpdatesWhilePanning_;
    }

    void setPausesPointerUpdatesWhilePanning(bool pauses) {
        pausesPointerUpdatesWhilePanning_ = pauses;
    }

    // A region of the view's bounds without an identifier, made on first use.
    const std::shared_ptr<PointerRegion> &defaultRegion();

    // The delegate's region at `point` (view coordinates), asked synchronously and without requiring the
    // hover location inside it.
    std::shared_ptr<PointerRegion> pointerRegionAtPoint(ipr::Point point, KeyModifierFlags modifiers);

    // Without a delegate, the automatic effect on the view when the view is in a window, else none; with
    // one, its style for the region.
    std::optional<PointerStyle> pointerStyleForRegion(const std::shared_ptr<PointerRegion> &region);

    // The hover driver's gesture recognizers, for inspection: the hover recognizer and the press recognizer.
    std::vector<std::shared_ptr<GestureRecognizer>> driverGestureRecognizers() const;

    void willMoveToView(const std::shared_ptr<View> &view) override;

    void didMoveToView(const std::shared_ptr<View> &view) override;

    protected:
    // Runs any pending driver invalidations on the next animation frame.
    bool advanceAnimations(double timestamp) override;

    private:
    friend class detail::pointerInteraction::HoverDriver;

    // Enabled and with a view, the drivers attach to the view; otherwise they detach.
    void updateInteractionIsEnabled();

    void driverDidIssueUpdate(
        detail::pointerInteraction::HoverDriver &driver,
        const detail::pointerInteraction::PointerUpdate &update
    );

    // The hover recognizer pauses while panning as the interaction does.
    void driverWillAttachHoverGestureRecognizer(GestureRecognizer &recognizer);

    void driverDidExit();

    // The current region becomes null.
    void pointerDidExit();

    void updateCurrentRegionIfNecessary(
        const std::shared_ptr<PointerRegion> &region, const detail::pointerInteraction::PointerUpdate &update
    );

    void pointerDidEnterRegion(
        const std::shared_ptr<PointerRegion> &region, const detail::pointerInteraction::PointerUpdate &update
    );

    void pointerDidExitRegion(const std::shared_ptr<PointerRegion> &region, bool willEnterNewRegion);

    void runAlongsideAnimator(const std::shared_ptr<PointerInteractionAnimator> &animator);

    void modifiersDidChangeInRegion(
        const std::shared_ptr<PointerRegion> &region, const detail::pointerInteraction::PointerUpdate &update
    );

    std::shared_ptr<PointerInteractionAnimator>
    notifyDelegateWillEnterRegion(const std::shared_ptr<PointerRegion> &region);

    std::shared_ptr<PointerInteractionAnimator>
    notifyDelegateWillExitRegion(const std::shared_ptr<PointerRegion> &region);

    void updatePointerStyleForRegion(
        const std::shared_ptr<PointerRegion> &region,
        const detail::pointerInteraction::PointerUpdate &update,
        const std::shared_ptr<PointerInteractionAnimator> &animator
    );

    void applyPointerStyle(
        const std::optional<PointerStyle> &style,
        const std::shared_ptr<PointerRegion> &region,
        const std::shared_ptr<PointerInteractionAnimator> &animator
    );

    bool regionContainsCurrentHoverLocation(const std::shared_ptr<PointerRegion> &region) const;

    void queryDelegateForRegionWithRequest(
        const PointerRegionRequest &request,
        const std::function<void(const std::shared_ptr<PointerRegion> &)> &completion,
        bool forceSynchronous
    );

    std::weak_ptr<PointerInteractionDelegate> delegate_;
    bool hasDelegate_ = false;
    bool enabled_ = true;
    bool pausesPointerUpdatesWhilePanning_ = true;
    uint64_t generationID_ = 0;
    std::shared_ptr<PointerRegion> defaultRegion_;
    std::shared_ptr<PointerRegion> currentRegion_;
    std::shared_ptr<PointerRegion> mostRecentRegion_;
    KeyModifierFlags currentModifiers_ = KeyModifierFlags::None;
    std::vector<std::shared_ptr<detail::pointerInteraction::HoverDriver>> drivers_;
};

} // namespace uiui
