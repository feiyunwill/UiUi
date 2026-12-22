//
//  Created by ktiays on 2026/9/23.
//  Copyright (c) 2026 ktiays. All rights reserved.
//

#pragma once

namespace uiui {
struct EdgeInsets {
    double top = 0;
    double left = 0;
    double bottom = 0;
    double right = 0;

    bool operator==(const EdgeInsets &) const = default;
};

// Edge insets specified relative to leading and trailing edges. UiUi lays out left to right by
// default, so leading corresponds to left and trailing to right.
struct DirectionalEdgeInsets {
    double top = 0;
    double leading = 0;
    double bottom = 0;
    double trailing = 0;

    bool operator==(const DirectionalEdgeInsets &) const = default;
};
} // namespace uiui
