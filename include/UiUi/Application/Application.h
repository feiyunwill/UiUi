//
//  Created by ktiays on 2026/9/20.
//  Copyright (c) 2026 ktiays. All rights reserved.
//

#pragma once

#include "UiUi/Application/WindowScene.h"
#include "UiUi/Feedback/FeedbackGenerator/FeedbackPerformer.h"

namespace uiui {
// Platform run loops feed scene coordinates; the library does not own an OS run loop.
class Application : public Responder {
    public:
    void addScene(std::shared_ptr<WindowScene> scene);

    void removeScene(const std::shared_ptr<WindowScene> &scene);

    std::vector<std::shared_ptr<WindowScene>> connectedScenes() const {
        return scenes_;
    }

    // Host touch input for one of the application's scenes: one digitizer frame in scene coordinates.
    virtual void sendEvent(const TouchesFrame &frame, const std::shared_ptr<WindowScene> &scene);

    // The layout direction of the process's interface. Computed on first use from the process's
    // default writing direction so views created before any host exists inherit it; hosts set it
    // from the platform application. An unspecified layout direction trait resolves to this value,
    // and a new view's reversed layout direction starts from it. Process-wide state of the owning
    // thread.
    static UserInterfaceLayoutDirection userInterfaceLayoutDirection();

    static void setUserInterfaceLayoutDirection(UserInterfaceLayoutDirection direction);

    // The traits of the base fallback environment used by views created outside a window. Hosts
    // set them to the traits of the active scene they present; until then every trait is
    // unspecified. Process-wide state of the owning thread.
    static const TraitCollection &baseFallbackTraitCollection();

    static void setBaseFallbackTraitCollection(TraitCollection traits);

    // Creates performers for feedback generators that have no view in a window scene (generators
    // created without a view or whose view is not in a window). Hosts set this from the platform;
    // until then such generators play nothing. Process-wide state of the owning thread.
    static const FeedbackPerformerProvider &feedbackPerformerProvider();

    static void setFeedbackPerformerProvider(FeedbackPerformerProvider provider);

    private:
    std::vector<std::shared_ptr<WindowScene>> scenes_;
};
} // namespace uiui
