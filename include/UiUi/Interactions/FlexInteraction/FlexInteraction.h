//
//  Created by ktiays on 2026/9/21.
//  Copyright (c) 2026 ktiays. All rights reserved.
//

#pragma once
#include "UiUi/Interactions/Interaction.h"
#include "UiUi/Interactions/FlexInteraction/FlexAnimation.h"
#include "UiUi/Animation/VelocityIntegrator/VelocityIntegrator.h"
#include <array>

namespace uiui {
class GestureRecognizer;

namespace detail {
class FlexPanGestureRecognizer;
}
class FlexInteraction;

enum class FlexActivationMode { Automatic, Manual, OnContact, Always };
enum class FlexVariant { Automatic, Small, Large, Loupe, LiquidLens, Menu, UltraSmall, SmallLoupe };
enum class FlexSources : unsigned { None = 0, Interaction = 1, Movement = 2, All = 3 };

// Material inputs of the glow. The light or dark appearance comes from the view's trait
// collection when a glow begins; the material's glass and luminance are supplied here.
struct FlexGlowConfiguration {
    bool clearGlass = false;
    bool addsLuminance = false;
    std::optional<double> tintLuminance;
    std::optional<double> backdropLuminance;
};

class FlexInteractionDelegate {
    public:
    virtual ~FlexInteractionDelegate() = default;

    virtual bool shouldBeginAtPoint(const FlexInteraction &, ipr::Point) {
        return true;
    }

    virtual void didIssueUpdate(const FlexInteraction &, const FlexUpdate &) {}
};

// Owns explicit springs and private glow views. Time advances only through
// View::updateAnimations; there is no model/presentation split or implicit animation.
class FlexInteraction : public Interaction {
    public:
    FlexInteraction();

    ~FlexInteraction() override;

    void setDelegate(const std::shared_ptr<FlexInteractionDelegate> &delegate);

    std::shared_ptr<FlexInteractionDelegate> delegate() const {
        return delegate_.lock();
    }

    FlexActivationMode preferredActivationMode() const {
        return activationMode_;
    }

    FlexActivationMode resolvedActivationMode() const;

    void setPreferredActivationMode(FlexActivationMode mode);

    FlexVariant preferredVariant() const {
        return variant_;
    }

    void setPreferredVariant(FlexVariant variant);

    FlexSources preferredFlexSources() const {
        return sources_;
    }

    void setPreferredFlexSources(FlexSources sources);

    bool isActive() const {
        return active_;
    }

    void activateIfPermitted();

    void deactivate();

    // Ends the current contact as if its touch were cancelled: the view relaxes while the finger stays
    // down, and the contact's later movements are ignored.
    void cancelContact();

    void setTranslation(ipr::Point translation);

    ipr::Point translation() const {
        return translation_;
    }

    void setInternalTranslation(ipr::Point translation);

    ipr::Point internalTranslation() const {
        return internalTranslation_;
    }

    // Overrides the host's model size used to compute the variant, targets, and springs while the
    // host's owner animates the presented size separately. Empty (the default) uses the host's
    // bounds.
    void setModelSize(std::optional<ipr::Size> size) {
        modelSize_ = size;
    }

    void setLiftEnabled(bool enabled);

    void setFlexEnabled(bool enabled);

    void setGlowEnabled(bool enabled);

    void setGlowConfiguration(FlexGlowConfiguration configuration);

    FlexUpdate currentUpdate() const;

    static Spring springForVariant(ipr::Size size, FlexVariant variant, bool tracking);

    // Pure target evaluation for explicit drivers and deterministic verification.
    static VelocityIntegrator::Configuration movementIntegratorConfiguration();

    static FlexUpdate target(
        ipr::Size size,
        FlexVariant variant,
        FlexSources sources,
        ipr::Point translation,
        ipr::Point internalTranslation,
        VelocityIntegrator::Sample movement,
        bool active,
        bool liftEnabled = true,
        bool flexEnabled = true,
        double pulseVelocity = 0,
        double anchorY = 0.5
    );

    void willMoveToView(const std::shared_ptr<View> &view) override;

    void didMoveToView(const std::shared_ptr<View> &view) override;

    protected:
    bool advanceAnimations(double timestamp) override;

    void didMoveToWindow(
        const std::shared_ptr<Window> &oldWindow, const std::shared_ptr<Window> &newWindow
    ) override;

    private:
    // The host view must be in a window; with a delegate it queries delegate->shouldBeginAtPoint
    // with the recognizer's location in the host, and without one a hit test of the window at the
    // recognizer's location must land in the host.
    bool gestureRecognizerShouldBegin(const GestureRecognizer &recognizer);

    void handlePan(const detail::FlexPanGestureRecognizer &recognizer);

    void receiveContact(int phase, ipr::Point windowPoint, ipr::Point initialWindowPoint);

    void attachToWindow(const std::shared_ptr<Window> &window);

    void cleanup();

    void showGlow(ipr::Point location);

    void updateGlow(double dt);

    void removeGlow();

    void applyUpdate();

    struct GlowTail {
        std::shared_ptr<View> view;
        SpringState opacity{0.0, Spring::fromResponse(0.5, 1.0)};
        SpringState scale{1.0, Spring::fromResponse(0.5, 1.0)};
    };

    std::vector<GlowTail> glowTails_;
    std::weak_ptr<FlexInteractionDelegate> delegate_;
    // Internal pan gesture recognizer, created on first use, and the window it is attached to.
    std::shared_ptr<detail::FlexPanGestureRecognizer> panGesture_;
    std::weak_ptr<Window> panGestureWindow_;
    std::shared_ptr<View> glow_, bigGlow_, littleGlow_;
    FlexAnimation animation_;
    VelocityIntegrator integrator_{movementIntegratorConfiguration()};
    std::optional<double> movementSampleTime_;
    VelocityIntegrator::Sample lastMovement_{};
    std::optional<double> timestamp_;
    bool contactSampled_ = false;
    bool contactCancelled_ = false;
    bool releaseAfterSample_ = false;
    ipr::Point translation_, internalTranslation_, initialTouch_;
    SpringState glowOpacity_{0.0, Spring::fromResponse(0.1, 1.0)};
    SpringState littleOpacity_{0.0, Spring::fromResponse(0.1, 1.0)};
    SpringState glowScale_{1.0, Spring::fromResponse(0.1, 1.0)};
    SpringState glowLocationX_{0.0, Spring::fromResponse(0.15, 1.0)};
    SpringState glowLocationY_{0.0, Spring::fromResponse(0.15, 1.0)};
    SpringState pulsePosition_{0.0, Spring::fromResponse(0.574, 0.548)};
    bool active_ = false, contact_ = false, dissipated_ = false;
    bool liftEnabled_ = true, flexEnabled_ = true, glowEnabled_ = true;
    FlexActivationMode activationMode_ = FlexActivationMode::Automatic;
    FlexVariant variant_ = FlexVariant::Automatic;
    FlexGlowConfiguration glowConfiguration_;
    FlexSources sources_ = FlexSources::All;
    std::optional<ipr::Size> modelSize_;
};
} // namespace uiui
