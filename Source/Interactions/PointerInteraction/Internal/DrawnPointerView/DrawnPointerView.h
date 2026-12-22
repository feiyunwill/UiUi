//
//  Created by ktiays on 2026/11/14.
//  Copyright (c) 2026 ktiays. All rights reserved.
//

#pragma once

#include "UiUi/Animation/SpringState.h"
#include "UiUi/Colors/Color.h"
#include "UiUi/Views/View/View.h"
#include <optional>

namespace uiui::detail {

class DrawnPointerView final : public View {
    public:
    enum class Mode { Hidden, Circle, Shape, Lens };

    struct Target {
        Mode mode = Mode::Hidden;
        ipr::Point center;
        ipr::Size size;
        double cornerRadius = 0;
        double scale = 1;
        double alpha = 0;
        Color fill;
        // Whether the center follows the pointer without a spring.
        bool followsPointer = true;
        // The geometry spring; zero response places it at once.
        double geometryDampingRatio = 0.85;
        double geometryResponse = 0.22;
        double alphaDampingRatio = 1;
        double alphaResponse = 0.2;
    };

    // The circle's diameter.
    static constexpr double circleDiameter = 19;

    DrawnPointerView();

    // Retargets the pointer. A hidden pointer keeps its geometry and fades out.
    void setTarget(const Target &target);

    const Target &target() const {
        return target_;
    }

    // The presented values, for inspection: center, size, corner radius, scale and alpha.
    ipr::Point presentedCenter() const {
        return {centerX_.value(), centerY_.value()};
    }

    ipr::Size presentedSize() const {
        return {width_.value(), height_.value()};
    }

    double presentedCornerRadius() const {
        return cornerRadius_.value();
    }

    double presentedAlpha() const {
        return alpha_.value();
    }

    double presentedScale() const {
        return scale_.value();
    }

    // Whether a frame has presented the current mode since it was set.
    bool hasPresentedCurrentMode() const {
        return framesInMode_ > 0;
    }

    std::shared_ptr<View> hitTest(ipr::Point point) override {
        return nullptr;
    }

    protected:
    bool advanceAnimations(double timestamp) override;

    private:
    void apply();

    Target target_;
    SpringState centerX_;
    SpringState centerY_;
    SpringState width_;
    SpringState height_;
    SpringState cornerRadius_;
    SpringState scale_;
    SpringState alpha_;
    std::optional<double> lastTimestamp_;
    unsigned framesInMode_ = 0;
    bool placed_ = false;
};

} // namespace uiui::detail
