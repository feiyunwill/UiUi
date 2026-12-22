//
//  Created by ktiays on 2026/11/11.
//  Copyright (c) 2026 ktiays. All rights reserved.
//

#pragma once

#include "UiUi/Controllers/Presentation/SheetPresentationController.h"
#include "UiUi/Views/View/EdgeInsets.h"
#include "Scene/CornerRadii.h"
#include "Scene/Layer.h"
#include <optional>
#include <string>
#include <vector>

namespace uiui::detail::sheet {
// Layout inputs for a sheet presented from the window's root. The parent surface is treated as
// functionally full screen without scale-down and dims via the sheet's confined dimming view.
struct SheetLayoutInput {
    ipr::Rect containerBounds;
    EdgeInsets safeArea;
    TraitCollection traits;
    // Whether the device uses a physical home button layout (compact phone idiom only).
    bool hasHomeButton = false;
    // The container's concentric radius at each corner, the display's corner radius for a full-screen
    // container.
    double displayCornerRadius = 0;
    // 0 for page sheet sizing, 1 for form sheet sizing.
    int mode = 1;
    // The sheet's preferred size: form sheet size, or page sheet readable width and container height,
    // computed by the presentation controller.
    ipr::Size preferredSize;
    std::vector<SheetPresentationController::Detent> detents;
    std::optional<std::string> selectedDetentIdentifier;
    std::optional<std::string> largestUndimmedDetentIdentifier;
    // The offset (the sheet's top edge) a drag last settled at, for a sheet without a selection.
    std::optional<double> latestUserChosenOffset;
    bool presented = true;
    bool dismissible = true;
    bool wantsGrabber = false;
    bool wantsEdgeAttachedInCompactHeight = false;
    bool widthFollowsPreferredContentSizeWhenEdgeAttached = false;
    std::optional<double> preferredCornerRadius;
    // The sheet's top edge as an animation or a drag moves it; nothing rests it at its detent (the dismiss
    // offset while not presented).
    std::optional<double> currentOffset;
    bool floatingChrome = true;
};

struct SheetActiveDetent {
    std::string identifier;
    double offset = 0;
};

// The computed sheet layout geometry and presentation state applied by the presentation controller.
class SheetLayout {
    public:
    explicit SheetLayout(SheetLayoutInput input);

    bool isEdgeAttached() const {
        return edgeAttached_;
    }

    bool isFunctionallyFullScreen() const {
        return functionallyFullScreen_;
    }

    // Presented view frame at full height.
    const ipr::Rect &fullHeightFrame() const {
        return fullFrame_;
    }

    // Alignment frame used to position the sheet stack.
    const ipr::Rect &stackAlignmentFrame() const {
        return stackFrame_;
    }

    double maximumDetentValue() const {
        return maximumDetentValue_;
    }

    // The active detents, largest first, without the dismiss detent.
    const std::vector<SheetActiveDetent> &activeDetents() const {
        return activeDetents_;
    }

    size_t indexOfCurrentActiveDetent() const {
        return currentIndex_;
    }

    double offsetForCurrentActiveDetent() const;

    double dismissOffset() const {
        return dismissOffset_;
    }

    double currentOffset() const {
        return currentOffset_;
    }

    // Sheet frame at the current drag/animation offset before floating-chrome transform.
    ipr::Rect untransformedFrame() const;

    // Sheet frame at the currently selected detent.
    ipr::Rect frameOfPresentedViewInContainerView() const;

    // The height the sheet has with its top edge at `offset`.
    double heightAtOffset(double offset) const;

    double percentPresented() const;

    double percentCapsular() const;

    double percentMaximum() const;

    // Progress toward full height (p0, p1).
    std::pair<double, double> percentFullHeight() const;

    // Dimming fraction derived from the sheet offset, shown by the confined dimming view over the
    // presenting view; the sheet's own dimming view shows 0.
    double percentDimmed() const;

    // The transform of the drop shadow view: the floating-chrome inset, as a scale about the centre
    // followed by a vertical translation.
    double transformScale() const;

    double transformTranslationY() const;

    ipr::CornerRadii cornerRadii() const;

    // Whether the background uses the opaque full-height surface (systemBackground) rather than sheet glass.
    bool usesLargeBackground() const;

    double grabberAlpha() const;

    ipr::Size grabberSize() const;

    // Whether the dimming view should pass touches through to underlying content.
    bool dimmingIgnoresTouches(bool dragging) const;

    // Grows as a drag passes the largest detent and the dismiss offset.
    double rubberBandExtentBeyondMinimumOffset() const;

    double rubberBandExtentBeyondMaximumOffset() const;

    const SheetLayoutInput &input() const {
        return input_;
    }

    private:
    struct Insets {
        double top = 0;
        double left = 0;
        double bottom = 0;
        double right = 0;
    };

    double topOffset() const;

    Insets containerMargins() const;

    Insets containerMarginsWhenFloating() const;

    Insets additionalMargins(bool includeTopOffset) const;

    Insets additionalMarginsWhenFloating() const;

    bool computeEdgeAttached() const;

    ipr::Rect computeStackAlignmentFrame() const;

    void resolveDetents();

    // The bracketing pair of offsets (detents and the dismiss offset) around `offset` and the fraction
    // between them, as percentCapsular and the corner radii interpolate.
    struct Bracket {
        double from = 0;
        double to = 0;
        double fraction = 0;
    };

    Bracket bracket(double offset) const;

    ipr::CornerRadii cornerRadiiAtOffset(double offset, double percentMaximum) const;

    struct InsetTransform {
        double scale = 1;
        double translationY = 0;
        double sideGap = 0;
        double bottomGap = 0;
    };

    InsetTransform insetTransform() const;

    double roundToScale(double value) const;

    SheetLayoutInput input_;
    bool vC_ = false;
    bool hC_ = false;
    bool edgeAttached_ = false;
    bool functionallyFullScreen_ = false;
    bool effectiveFloatingChrome_ = false;
    ipr::Rect stackFrame_;
    ipr::Rect fullFrame_;
    double maximumDetentValue_ = 0;
    double fullDetentValue_ = 0;
    std::vector<SheetActiveDetent> activeDetents_;
    size_t currentIndex_ = 0;
    std::optional<size_t> dimmingIndex_;
    bool hasActiveFullDetent_ = false;
    double dismissOffset_ = 0;
    double currentOffset_ = 0;
};
} // namespace uiui::detail::sheet
