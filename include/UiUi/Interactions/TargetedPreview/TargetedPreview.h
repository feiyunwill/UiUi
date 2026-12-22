//
//  Created by ktiays on 2026/11/14.
//  Copyright (c) 2026 ktiays. All rights reserved.
//

#pragma once

#include "UiUi/Colors/Color.h"
#include "Path/Path.h"
#include "Scene/Layer.h"
#include <memory>
#include <optional>

namespace uiui {
class View;

// Parameters controlling how a targeted preview renders its view: the visible path (the region of
// the view shown by the preview, in the view's coordinates), the shadow path, and the background
// color.
struct PreviewParameters {
    std::optional<ipr::Path> visiblePath;
    std::optional<ipr::Path> shadowPath;
    std::optional<Color> backgroundColor;
};

// Target placement for a preview. `center` is in the container's coordinates; `a`, `b`, `c`, `d`
// form the preview's 2D linear transform about its center.
struct PreviewTarget {
    std::weak_ptr<View> container;
    ipr::Point center;
    double a = 1;
    double b = 0;
    double c = 0;
    double d = 1;
};

// Pairs a view with its preview parameters and target placement. The two-argument constructor
// targets the view's superview at the view's center; the three-argument constructor accepts an
// explicit target.
class TargetedPreview {
    public:
    explicit TargetedPreview(const std::shared_ptr<View> &view, PreviewParameters parameters = {});

    TargetedPreview(const std::shared_ptr<View> &view, PreviewParameters parameters, PreviewTarget target);

    std::shared_ptr<View> view() const {
        return view_.lock();
    }

    const PreviewParameters &parameters() const {
        return parameters_;
    }

    PreviewParameters &parameters() {
        return parameters_;
    }

    const PreviewTarget &target() const {
        return target_;
    }

    std::shared_ptr<View> container() const {
        return target_.container.lock();
    }

    bool hasCustomTarget() const {
        return hasCustomTarget_;
    }

    // The visible path's bounds size, else the view's bounds size.
    ipr::Size size() const;

    ipr::Size sizeRespectingTransforms(ipr::Size size) const;

    bool sourceViewIsInViewHierarchy() const;

    bool operator==(const TargetedPreview &other) const;

    private:
    std::weak_ptr<View> view_;
    PreviewParameters parameters_;
    PreviewTarget target_;
    bool hasCustomTarget_ = false;
};
} // namespace uiui
