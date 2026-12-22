//
//  Created by ktiays on 2026/9/25.
//  Copyright (c) 2026 ktiays. All rights reserved.
//

#pragma once

#include "UiUi/Traits/TraitCollection.h"
#include "UiUi/VisualEffects/VibrancyEffect.h"
#include "Scene/Color.h"
#include <functional>
#include <memory>
#include <optional>

namespace uiui {
namespace detail {
class DynamicColor;
} // namespace detail

// Either fixed extended sRGB components, or a dynamic color whose components depend on a
// trait collection. Views store the colors they are given and resolve them against their own
// trait collection whenever it changes. Colors are immutable values; copies of a dynamic color
// share its provider and can be used from any thread.
class Color {
    public:
    using Provider = std::function<Color(const TraitCollection &traits)>;

    // Transparent black, as clear().
    Color() = default;

    // Creates a color from extended sRGB components.
    Color(float red, float green, float blue, float alpha = 1) : components_{red, green, blue, alpha} {}

    explicit Color(ipr::Color components) : components_(components) {}

    static Color withWhite(float white, float alpha = 1) {
        return {white, white, white, alpha};
    }

    // Creates a dynamic color that resolves by calling `provider` with the traits. The provider
    // may return another dynamic color, which is resolved with the same traits; it must not
    // return a color that resolves through itself. Copies share the provider: equal colors are
    // copies of one dynamic color.
    static Color dynamic(Provider provider);

    // Standard fixed colors.
    static Color black();
    static Color darkGray();
    static Color lightGray();
    static Color white();
    static Color gray();
    static Color red();
    static Color green();
    static Color blue();
    static Color cyan();
    static Color yellow();
    static Color magenta();
    static Color orange();
    static Color purple();
    static Color brown();
    static Color clear();
    static Color lightText();
    static Color darkText();

    // Dynamic system colors whose values resolve for each combination of user interface style,
    // accessibility contrast, and user interface level; see Colors.md.
    static Color systemRed();
    static Color systemOrange();
    static Color systemYellow();
    static Color systemGreen();
    static Color systemMint();
    static Color systemTeal();
    static Color systemCyan();
    static Color systemBlue();
    static Color systemIndigo();
    static Color systemPurple();
    static Color systemPink();
    static Color systemBrown();
    static Color systemGray();
    static Color systemGray2();
    static Color systemGray3();
    static Color systemGray4();
    static Color systemGray5();
    static Color systemGray6();

    static Color label();
    static Color secondaryLabel();
    static Color tertiaryLabel();
    static Color quaternaryLabel();
    static Color link();
    static Color placeholderText();
    static Color separator();
    static Color opaqueSeparator();

    static Color systemBackground();
    static Color secondarySystemBackground();
    static Color tertiarySystemBackground();
    static Color systemGroupedBackground();
    static Color secondarySystemGroupedBackground();
    static Color tertiarySystemGroupedBackground();

    static Color systemFill();
    static Color secondarySystemFill();
    static Color tertiarySystemFill();
    static Color quaternarySystemFill();

    // Dynamic tint placeholder color. Because UiUi's traits carry no tint, it resolves to the
    // default tint (systemBlue), and a view reads its own effective tint with View::tintColor().
    // View::setTintColor stores it as an inherited tint.
    static Color tintColor();

    // Legacy background colors kept for compatibility: groupTableViewBackground resolves to
    // systemGroupedBackground; the others are fixed.
    static Color groupTableViewBackground();
    static Color scrollViewTexturedBackground();
    static Color underPageBackground();
    static Color viewFlipsideBackground();

    bool isDynamic() const {
        return static_cast<bool>(dynamic_);
    }

    // Returns the fixed color resolved for `traits`. A fixed color returns itself.
    Color resolvedColor(const TraitCollection &traits) const;

    // The components for `traits`. Unspecified traits resolve as Light, Normal contrast and Base
    // level, so a dynamic color resolved without traits yields its light appearance.
    ipr::Color components(const TraitCollection &traits = {}) const;

    // Returns a copy of this color with its alpha replaced. A dynamic color stays dynamic: each
    // resolution applies the new alpha.
    Color withAlphaComponent(float alpha) const;

    // The material the color draws as in `traits`. UiUi models only vibrant materials, so the result is
    // the vibrancy effect that is the material's content effect, or nullopt. A material needs the
    // Materials rendering mode, and a vibrant one the Vibrant vibrancy; a color with a modified alpha has
    // none.
    std::optional<VibrancyEffect> resolvedMaterial(const TraitCollection &traits) const;

    // Fixed colors compare components. Dynamic colors are equal when they share a provider, or
    // replace the alpha of equal colors with the same value; a fixed color never equals a
    // dynamic one.
    bool operator==(const Color &other) const;

    private:
    explicit Color(std::shared_ptr<const detail::DynamicColor> dynamic) : dynamic_(std::move(dynamic)) {}

    friend class detail::DynamicColor;

    ipr::Color components_{0, 0, 0, 0};
    std::shared_ptr<const detail::DynamicColor> dynamic_;
};
} // namespace uiui
