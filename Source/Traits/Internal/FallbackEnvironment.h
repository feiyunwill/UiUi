//
//  Created by ktiays on 2026/9/27.
//  Copyright (c) 2026 ktiays. All rights reserved.
//

#pragma once

#include "UiUi/Traits/TraitCollection.h"

namespace uiui {
class View;
}

namespace uiui::detail {

// Fallback trait environment: the environment whose traits a view created outside a view hierarchy
// starts with. A view makes itself the current environment while reacting to a trait change or
// rebuilding its content so newly created subviews inherit its traits; otherwise the base traits
// from Application::baseFallbackTraitCollection apply. Stored per owning thread.

const View *setCurrentFallbackEnvironment(const View *environment);

void restorePreviousFallbackEnvironment(const View *previous);

// The current environment's traits.
TraitCollection currentFallbackTraitCollection();

class FallbackEnvironmentScope {
    public:
    explicit FallbackEnvironmentScope(const View *environment)
        : previous_(setCurrentFallbackEnvironment(environment)) {}

    ~FallbackEnvironmentScope() {
        restorePreviousFallbackEnvironment(previous_);
    }

    FallbackEnvironmentScope(const FallbackEnvironmentScope &) = delete;

    FallbackEnvironmentScope &operator=(const FallbackEnvironmentScope &) = delete;

    private:
    const View *previous_;
};

} // namespace uiui::detail
