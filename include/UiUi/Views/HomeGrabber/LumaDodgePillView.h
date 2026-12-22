//
//  Created by ktiays on 2026/11/15.
//  Copyright (c) 2026 ktiays. All rights reserved.
//

#pragma once

#include "Scene/BackdropLayer.h"
#include "Scene/ImageContent.h"
#include "UiUi/Animation/SpringState.h"
#include "UiUi/Animation/ViewAnimation/ViewAnimation.h"
#include "UiUi/Views/HomeGrabber/LumaDodgePillSettings.h"
#include "UiUi/Views/View/View.h"
#include <functional>
#include <memory>
#include <optional>

namespace uiui {

// Luminance-dodging pill view that renders the bottom edge indicator through a continuous-corner
// backdrop layer with luminanceColorMap, gaussianBlur, colorBrightness, and colorSaturate filters
// and live GPU backdrop luminance tracking.
class LumaDodgePillView : public View {
    public:
    explicit LumaDodgePillView(LumaDodgePillSettings settings = {});

    LumaDodgePillView(ipr::Rect frame, LumaDodgePillSettings settings, ipr::Size referenceBounds = {});

    ~LumaDodgePillView() override;

    // Active visual style applied to the backdrop pill.
    LumaDodgePillStyle style() const {
        return style_;
    }

    void setStyle(LumaDodgePillStyle style);

    // Transitions the backdrop layer's filter parameters in-process over `duration` seconds using `curve`.
    void setStyle(LumaDodgePillStyle style, double duration, AnimationCurve curve = AnimationCurve::Linear);

    // Current hysteresis-classified luminance of the sampled backdrop.
    LumaDodgePillBackgroundLuminance backgroundLuminance() const {
        return backgroundLuminance_;
    }

    // Optional luminance bias overriding initial classification before a backdrop sample arrives.
    LumaDodgePillBackgroundLuminance backgroundLuminanceBias() const {
        return backgroundLuminanceBias_;
    }

    void setBackgroundLuminanceBias(LumaDodgePillBackgroundLuminance bias);

    const LumaDodgePillSettings &settings() const {
        return settings_;
    }

    void setSettings(const LumaDodgePillSettings &settings);

    ipr::Size referenceBounds() const {
        return referenceBounds_;
    }

    void setReferenceBounds(ipr::Size referenceBounds);

    // Clears the cached luminance classification so the next sample evaluates against initialLumaThreshold.
    void resetBackgroundLuminanceHysteresis();

    // Evaluates the [darkLumaThreshold, brightLumaThreshold] hysteresis band ([0.37, 0.70]) and notifies
    // the observer when backgroundLuminance changes.
    void updateBackgroundLuminance(double luminance);

    // Sets the callback invoked whenever backgroundLuminance changes.
    void setBackgroundLuminanceChangedHandler(std::function<void(LumaDodgePillView &)> handler);

    // Computes the recommended pill dimensions for the given container width and settings.
    ipr::Size suggestedSizeForContentWidth(double contentWidth) const;

    // Recommended spacing between the pill and the bottom edge of its container.
    double suggestedEdgeSpacing() const {
        return settings_.edgeSpacing;
    }

    // Returns the suggested pill size clamped to availableSize.
    ipr::Size sizeThatFits(ipr::Size availableSize) const override;

    // Plays a vertical spring bounce impulse on the backdrop layer without mutating the view's model
    // geometry.
    void bounce();

    double presentedBounceOffsetY() const {
        return bounceOffsetY_.value();
    }

    const LumaDodgePillStyleSettings &presentedStyleSettings() const {
        return presentedStyle_;
    }

    const std::shared_ptr<ipr::BackdropLayer> &backdropLayer() const {
        return backdropLayer_;
    }

    static std::shared_ptr<const ipr::ImageSource> lumaDodgePillMapImageSource();

    protected:
    void layoutSubviews() override;

    bool advanceAnimations(double timestamp) override;

    private:
    struct StyleAnimation {
        LumaDodgePillStyleSettings fromStyle;
        LumaDodgePillStyleSettings toStyle;
        double fromOpacity = 0.0;
        double toOpacity = 0.0;
        double duration = 0.0;
        AnimationCurve curve = AnimationCurve::Linear;
        std::optional<double> startTimestamp;
    };

    void initializeBackdrop();

    void updateLumaTracking();

    void applyPresentedStyle();

    void updateBackdropGeometry();

    std::optional<double> currentDispatcherTimestamp() const;

    LumaDodgePillSettings settings_;
    ipr::Size referenceBounds_;
    LumaDodgePillStyle style_ = LumaDodgePillStyle::None;
    LumaDodgePillBackgroundLuminance backgroundLuminance_ = LumaDodgePillBackgroundLuminance::Unknown;
    LumaDodgePillBackgroundLuminance backgroundLuminanceBias_ = LumaDodgePillBackgroundLuminance::Unknown;
    double lastLuminance_ = 0.0;
    bool hasLastLuminance_ = false;
    LumaDodgePillStyleSettings presentedStyle_;
    double presentedOpacity_ = 0.0;
    std::optional<StyleAnimation> styleAnimation_;
    SpringState bounceOffsetY_{0.0, Spring::fromResponse(0.35, 0.4)};
    std::optional<double> bounceLastTimestamp_;
    std::function<void(LumaDodgePillView &)> backgroundLuminanceChangedHandler_;

    std::shared_ptr<ipr::BackdropLayer> backdropLayer_;
    struct Filters;
    std::unique_ptr<Filters> filters_;
};

} // namespace uiui
