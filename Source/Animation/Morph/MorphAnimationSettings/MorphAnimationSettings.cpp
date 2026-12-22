//
//  Created by ktiays on 2026/9/24.
//  Copyright (c) 2026 ktiays. All rights reserved.
//

#include "Source/Animation/Morph/MorphAnimationSettings/MorphAnimationSettings.h"

namespace uiui::detail::morph {
const MorphAnimationSettings &MorphAnimationSettings::standard() {
    static const MorphAnimationSettings settings;
    return settings;
}

Spring MorphAnimationSettings::spring(const SpringParameters &parameters) const {
    return Spring::fromResponse(parameters.response * speed, parameters.dampingRatio);
}
} // namespace uiui::detail::morph
