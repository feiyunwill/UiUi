//
//  Created by ktiays on 2026/9/25.
//  Copyright (c) 2026 ktiays. All rights reserved.
//

#pragma once

#include "UiUi/Colors/Color.h"
#include "UiUi/Text/Font/Font.h"
#include "Typeset/AttributedString.h"
#include <optional>
#include <string>
#include <string_view>
#include <vector>

namespace uiui {
using TextAlignment = typeset::TextAlignment;
using LineBreakMode = typeset::LineBreakMode;
using WritingDirection = typeset::WritingDirection;
using ParagraphStyle = typeset::ParagraphStyle;

// Styling attributes of a text run. Any omitted attribute falls back to the defaults of the view
// drawing the string (such as a label's font, text color, and paragraph style).
struct TextAttributes {
    std::optional<Font> font;
    std::optional<Color> foregroundColor;
    std::optional<ParagraphStyle> paragraphStyle;
    double kern = 0;

    bool operator==(const TextAttributes &) const = default;
};

struct AttributedRun {
    std::string text; // UTF-8.
    TextAttributes attributes;
};

// Text with attributes represented as a sequence of runs. Colors stay dynamic until the string is
// laid out for a trait collection.
class AttributedString {
    public:
    AttributedString() = default;

    AttributedString(std::string text, TextAttributes attributes = {});

    void append(std::string_view text, const TextAttributes &attributes = {});

    const std::vector<AttributedRun> &runs() const {
        return runs_;
    }

    bool empty() const;

    // The concatenated UTF-8 text.
    std::string string() const;

    bool operator==(const AttributedString &other) const;

    private:
    std::vector<AttributedRun> runs_;
};
} // namespace uiui
