#include "Source/Application/Internal/GlobalState.h"
#include <stdexcept>

namespace uiui::detail {
GlobalState &GlobalState::shared() {
    static GlobalState state;
    return state;
}

void GlobalState::setGlassTintAmount(double amount) {
    // Written so that a NaN is rejected too.
    if (!(amount >= 0 && amount <= 1)) {
        throw std::invalid_argument("A glass tint amount must be between 0 and 1");
    }
    if (amount == glassTintAmount_) {
        return;
    }
    glassTintAmount_ = amount;
    // Observers may subscribe and unsubscribe while they run, so they run from a copy of the list.
    const auto observers = glassTintAmountObservers_;
    for (const auto &observer : observers) {
        if (auto registration = observer.lock()) {
            // Keep the callable alive without prolonging the subscription across a nested change.
            const auto callback = registration->callback;
            registration.reset();
            (*callback)();
        }
    }
}

Subscription GlobalState::observeGlassTintAmount(std::function<void()> callback) {
    std::erase_if(glassTintAmountObservers_, [](const auto &observer) { return observer.expired(); });
    auto registration = std::make_shared<Subscription::Registration>();
    registration->callback = std::make_shared<const std::function<void()>>(std::move(callback));
    glassTintAmountObservers_.push_back(registration);
    return Subscription(std::move(registration));
}
} // namespace uiui::detail
