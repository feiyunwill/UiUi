//
//  Created by ktiays on 2026/11/10.
//  Copyright (c) 2026 ktiays. All rights reserved.
//

#pragma once

#include "Source/AnimationKit/LiquidMorphAnimation/MorphAnimationContext.h"
#include <memory>
#include <utility>
#include <vector>

namespace uiui {
class View;
}

namespace uiui::detail::contextMenu {
class MorphAnimationContainerView;
class ReparentingView;

// Coordinates the view a morph item displays and the container view it is placed into.
class MorphableCoordinator final : public animationKit::MorphItemCoordinator {
    public:
    MorphableCoordinator(
        std::weak_ptr<View> view,
        std::weak_ptr<View> targetContainer,
        std::weak_ptr<View> overrideReparentingContainer = {}
    );

    std::shared_ptr<View> view() const {
        return view_.lock();
    }

    std::shared_ptr<View> targetContainer() const {
        return targetContainer_.lock();
    }

    std::shared_ptr<View> overrideReparentingContainer() const {
        return overrideReparentingContainer_.lock();
    }

    private:
    std::weak_ptr<View> view_;
    std::weak_ptr<View> targetContainer_;
    std::weak_ptr<View> overrideReparentingContainer_;
};

class LiquidMorphAnimationContext final : public animationKit::MorphAnimationContext {
    public:
    // Optional host container; when null (the default for menus), the morph container attaches to the
    // item's window.
    explicit LiquidMorphAnimationContext(std::weak_ptr<View> clientContainerView = {});

    ~LiquidMorphAnimationContext() override;

    const std::shared_ptr<MorphAnimationContainerView> &sharedAnimationContainerView() const {
        return container_;
    }

    // When the container is not yet in a window, inserts it at index 0 sized to bounds without
    // animation in `clientContainerView_`, or else in the initial item's window.
    void
    configureMorphAnimationHierarchyIfNeeded(const animationKit::MorphItemCoordinator *initialItem) override;

    // Installs and cross-fades reparenting portal views for the active morph items' containers.
    void
    configureReparentingView(const std::vector<const animationKit::MorphItemCoordinator *> &items) override;

    // Removes the container and all reparenting views from their superviews and clears tracked state.
    void teardown() override;

    void removeFromHierarchyAtRest();

    void setReparentingViewsUserInteractionEnabled(bool enabled);

    // Active reparenting views indexed by their target container.
    std::vector<std::shared_ptr<ReparentingView>> reparentingViews() const;

    std::shared_ptr<ReparentingView> reparentingView(const std::shared_ptr<View> &container) const;

    private:
    std::weak_ptr<View> clientContainerView_;
    std::shared_ptr<MorphAnimationContainerView> container_;
    std::vector<std::pair<std::weak_ptr<View>, std::shared_ptr<ReparentingView>>> reparentingViews_;
    std::weak_ptr<View> previousReparentingReferenceView_;
};
} // namespace uiui::detail::contextMenu
