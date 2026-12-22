//
//  Created by ktiays on 2026/10/6.
//  Copyright (c) 2026 ktiays. All rights reserved.
//

#pragma once

#include "Scene/Layer.h"
#include <functional>
#include <memory>
#include <optional>
#include <variant>

namespace uiui {
// The mass of the colliding objects simulated by an impact feedback event.
enum class ImpactFeedbackStyle { Light, Medium, Heavy, Soft, Rigid };

// The outcome reported by a notification feedback event.
enum class NotificationFeedbackType { Success, Warning, Error };

// One feedback occurrence played by a generator, together with its payload and optional location.
struct Feedback {
    struct Impact {
        double intensity = 1;
    };

    struct SelectionChange {};

    struct Notification {
        NotificationFeedbackType type = NotificationFeedbackType::Success;
    };

    struct Alignment {};

    struct PathCompletion {};

    // The click of a press going down.
    struct PressedDown {};

    // The click of a press going up.
    struct PressedUp {};

    std::variant<Impact, SelectionChange, Notification, Alignment, PathCompletion, PressedDown, PressedUp>
        occurrence;
    // Where the feedback occurred, in the coordinates of the host surface (the window scene).
    // Empty when the caller gave no location, when the generator's view is in no scene, or when
    // the view's transform cannot map it.
    std::optional<ipr::Point> location;
};

// Platform backend that plays the feedback of one generator. The platform owns everything below
// the generator API: pacing, activation and preparation timeouts, and the haptic patterns
// themselves. A host supplies a native performer matching the generator's configuration. A
// performer belongs to one generator and is used on the owning UI thread.
class FeedbackPerformer {
    public:
    virtual ~FeedbackPerformer() = default;

    // The generator expects to play soon; warm the hardware for a while.
    virtual void prepare() = 0;

    // Keep the hardware ready until deactivate, as a control does for the length of an interaction.
    // Activations nest.
    virtual void activate() = 0;

    virtual void deactivate() = 0;

    virtual void perform(const Feedback &feedback) = 0;
};

// The generator class it configures, with that class's fixed parameters.
struct FeedbackGeneratorConfiguration {
    struct Impact {
        ImpactFeedbackStyle style = ImpactFeedbackStyle::Medium;
    };

    struct Selection {};

    struct Notification {};

    struct Canvas {};

    struct Click {};

    std::variant<Impact, Selection, Notification, Canvas, Click> generator;
};

// Makes the performer of a generator from its configuration. A generator plays only the occurrences of its
// own class, so a performer made for a configuration receives only those. Returns null when the platform
// plays no feedback for it; the generator then plays nothing.
using FeedbackPerformerProvider =
    std::function<std::unique_ptr<FeedbackPerformer>(const FeedbackGeneratorConfiguration &)>;
} // namespace uiui
