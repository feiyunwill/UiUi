//
//  Created by ktiays on 2026/9/27.
//  Copyright (c) 2026 ktiays. All rights reserved.
//

#include "Source/Traits/Internal/FallbackEnvironment.h"
#include "UiUi/Application/Application.h"
#include "UiUi/Views/View/View.h"
#include <utility>

namespace uiui::detail {
namespace {
const View *currentEnvironment = nullptr;
} // namespace

const View *setCurrentFallbackEnvironment(const View *environment) {
    return std::exchange(currentEnvironment, environment);
}

void restorePreviousFallbackEnvironment(const View *previous) {
    currentEnvironment = previous;
}

TraitCollection currentFallbackTraitCollection() {
    // Return the active scoped fallback environment's traits, or the application's base fallback traits.
    return currentEnvironment ? currentEnvironment->traitCollection()
                              : Application::baseFallbackTraitCollection();
}

} // namespace uiui::detail
