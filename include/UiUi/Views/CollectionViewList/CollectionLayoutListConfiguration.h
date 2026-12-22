//
//  Created by ktiays on 2026/9/25.
//  Copyright (c) 2026 ktiays. All rights reserved.
//

#pragma once

#include "UiUi/Views/CollectionViewList/ListLayoutAttributes.h"
#include "UiUi/Menus/SwipeActionsConfiguration/SwipeActionsConfiguration.h"
#include "UiUi/Views/CollectionView/IndexPath.h"
#include <optional>

namespace uiui {
// Controls whether a list separator is shown.
enum class ListSeparatorVisibility { Automatic, Visible, Hidden };

// Appearance and inset configuration for separators in a list section. Automatic visibility and
// unset insets follow the list's appearance and each cell's text.
struct ListSeparatorConfiguration {
    ListSeparatorVisibility topSeparatorVisibility = ListSeparatorVisibility::Automatic;
    ListSeparatorVisibility bottomSeparatorVisibility = ListSeparatorVisibility::Automatic;
    std::optional<DirectionalEdgeInsets> topSeparatorInsets;
    std::optional<DirectionalEdgeInsets> bottomSeparatorInsets;
    Color color = Color::separator();
};

// Determines how a list section provides its header.
enum class CollectionLayoutListHeaderMode { None, Supplementary, FirstItemInSection };

enum class CollectionLayoutListFooterMode { None, Supplementary };

// Configuration options for list sections. Content hugging and the item
// separator handler are not provided.
struct CollectionLayoutListConfiguration {
    explicit CollectionLayoutListConfiguration(
        CollectionLayoutListAppearance listAppearance = CollectionLayoutListAppearance::Plain
    );

    using SwipeActionsConfigurationProvider =
        std::function<std::optional<SwipeActionsConfiguration>(const IndexPath &)>;
    SwipeActionsConfigurationProvider leadingSwipeActionsConfigurationProvider;
    SwipeActionsConfigurationProvider trailingSwipeActionsConfigurationProvider;
    CollectionLayoutListAppearance appearance;
    // Sidebars show none by default.
    bool showsSeparators;
    ListSeparatorConfiguration separatorConfiguration;
    // Unset uses the appearance's: systemBackground for plain lists, systemGroupedBackground for
    // grouped ones and secondarySystemBackground for sidebars.
    std::optional<Color> backgroundColor;
    CollectionLayoutListHeaderMode headerMode = CollectionLayoutListHeaderMode::None;
    CollectionLayoutListFooterMode footerMode = CollectionLayoutListFooterMode::None;
    // The space above a supplementary header; unset uses the appearance's.
    std::optional<double> headerTopPadding;
};
} // namespace uiui
