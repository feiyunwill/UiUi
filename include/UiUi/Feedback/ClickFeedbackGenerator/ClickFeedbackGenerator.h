//
//  Created by ktiays on 2026/10/6.
//  Copyright (c) 2026 ktiays. All rights reserved.
//

#pragma once

#include "UiUi/Feedback/FeedbackGenerator/FeedbackGenerator.h"

namespace uiui {
// Feedback generator for the tactile click of a press, such as when a scroll indicator begins
// scrubbing. An interaction brackets the clicks: userInteractionStarted activates the generator,
// and userInteractionEnded or userInteractionCancelled deactivates it.
class ClickFeedbackGenerator : public FeedbackGenerator {
    public:
    // A generator that plays for `view` and is added to it as an interaction.
    static std::shared_ptr<ClickFeedbackGenerator> create(const std::shared_ptr<View> &view);

    // A generator with no view.
    ClickFeedbackGenerator() = default;

    FeedbackGeneratorConfiguration configuration() const override {
        return {FeedbackGeneratorConfiguration::Click{}};
    }

    void pressedDown();

    void pressedDown(ipr::Point location);

    void pressedUp();

    void pressedUp(ipr::Point location);

    void userInteractionStarted();

    void userInteractionStarted(ipr::Point location);

    void userInteractionEnded();

    void userInteractionEnded(ipr::Point location);

    void userInteractionCancelled();

    void userInteractionCancelled(ipr::Point location);
};
} // namespace uiui
