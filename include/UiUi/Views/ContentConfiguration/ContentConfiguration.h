//
//  Created by ktiays on 2026/9/25.
//  Copyright (c) 2026 ktiays. All rights reserved.
//

#pragma once

#include "UiUi/Views/CollectionView/CellConfigurationState.h"
#include <memory>

namespace uiui {
class View;
class ContentView;

// Value description of a cell's content: creates the view that renders it and produces copies
// updated for a given cell configuration state.
class ContentConfiguration {
    public:
    virtual ~ContentConfiguration() = default;

    virtual std::shared_ptr<View> makeContentView() const = 0;

    virtual std::shared_ptr<const ContentConfiguration>
    updated(const CellConfigurationState &state) const = 0;
};

// Interface for views that render a ContentConfiguration. Views adopt it alongside View.
class ContentView {
    public:
    virtual ~ContentView() = default;

    virtual std::shared_ptr<const ContentConfiguration> configuration() const = 0;

    virtual void setConfiguration(std::shared_ptr<const ContentConfiguration> configuration) = 0;

    // Whether the view can show the configuration; one that cannot is replaced by a new view.
    virtual bool supportsConfiguration(const ContentConfiguration &configuration) const = 0;
};
} // namespace uiui
