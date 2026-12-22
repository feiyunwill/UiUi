//
//  Created by ktiays on 2026/10/6.
//  Copyright (c) 2026 ktiays. All rights reserved.
//

#pragma once

#include "UiUi/Feedback/FeedbackGenerator/FeedbackPerformer.h"
#include "UiUi/Interactions/Interaction.h"

namespace uiui {
class WindowScene;

// Abstract base class of the haptic feedback generators. A generator is an interaction of the view
// it plays for; the create functions of the concrete generators attach it to that view. A
// generator may also be constructed without a view. A platform-supplied FeedbackPerformer plays
// the feedback. The generator obtains its performer from the provider of its view's window scene
// (WindowScene::setFeedbackPerformerProvider), or from the application's provider
// (Application::setFeedbackPerformerProvider) when it has no view in a scene. The provider creates
// the performer from the generator's configuration, and the generator recreates its performer when
// that source changes. Generators and their performers are used on the owning UI thread.
class FeedbackGenerator : public Interaction {
    public:
    ~FeedbackGenerator() override;

    // The platform keeps the hardware ready for a few seconds, or until the generator plays, so the
    // feedback plays without latency.
    void prepare();

    void activate();

    // Ends one activation. Does nothing when the generator is not active.
    void deactivate();

    // Whether an activation has not ended. UiUi counts the activations made through activate; preparation
    // and the platform's own activations are not visible to it.
    bool isActive() const {
        return activationCount_ > 0;
    }

    // What the generator was made with. Providers make the generator's performer from it.
    virtual FeedbackGeneratorConfiguration configuration() const = 0;

    protected:
    FeedbackGenerator() = default;

    // Plays `occurrence` through the performer. `location` is in the coordinates of the generator's view.
    void play(decltype(Feedback::occurrence) occurrence, std::optional<ipr::Point> location);

    // Adds the new generator to `view` as an interaction. A null view adds it to none.
    static void
    addToView(const std::shared_ptr<FeedbackGenerator> &generator, const std::shared_ptr<View> &view);

    private:
    FeedbackPerformer *performer();

    std::unique_ptr<FeedbackPerformer> performer_;
    // The scene whose provider made the performer; empty when the application's made it.
    std::weak_ptr<WindowScene> performerScene_;
    bool performerFromScene_ = false;
    int activationCount_ = 0;
};
} // namespace uiui
