//
//  Created by ktiays on 2026/9/22.
//  Copyright (c) 2026 ktiays. All rights reserved.
//

#pragma once

#include "Scene/Layer.h"

namespace uiui::detail {

// Scalar scrolling physics helpers for ScrollView. Internal computations use points for offsets,
// milliseconds for time intervals, and points per millisecond for velocities; public ScrollView APIs
// expose points per second and seconds.

enum class PagingDirection { None, Decreasing, Increasing };

// Rounds a coordinate to the display pixel grid; a scale of zero leaves the value unrounded.
double roundToPixel(double value, double scale);

double rubberBandOffsetWithoutDecorationForOffset(
    double offset, double maxOffset, double minOffset, double range, bool &outside
);

// The offset a resisted offset came from.
double
offsetWithoutDecorationForRubberBandOffset(double offset, double maxOffset, double minOffset, double range);

// One deceleration step without bounces, the travel scaled by the fast-scroll multiplier; the offset stops
// at the ends.
void getStandardDecelerationOffset(
    double &offset,
    double timeInterval,
    double min,
    double max,
    double decelerationFactor,
    double decelerationLnFactor,
    double &velocity,
    double fastScrollMultiplier
);

// One deceleration step with bounces. Inside the range the travel is scaled by the fast-scroll multiplier;
// a step that crosses an end is split at the crossing and the rest resisted outside. Running outside, or
// ending at least half a point outside, ends the fast-scroll acceleration. Returns whether the offset ends
// at least half a point outside the range.
bool getBouncingDecelerationOffset(
    double &offset,
    double timeInterval,
    double lastUpdateOffset,
    double min,
    double max,
    double decelerationFactor,
    double decelerationLnFactor,
    double &velocity,
    unsigned &fastScrollCount,
    double &fastScrollMultiplier
);

// Each axis springs toward its page once per whole millisecond, quantized to `accuracy` (the screen
// scale), a stalled offset moving one pixel. An axis finishes on its page when it settles near it, or when
// it crosses the page in its direction slower than 0.1 points per millisecond; finishing clears the
// direction. Returns whether both axes finished.
bool getPagingDecelerationOffset(
    ipr::Point &offset,
    double timeInterval,
    ipr::Point &velocity,
    ipr::Point pageDecelerationTarget,
    PagingDirection &horizontalDirection,
    PagingDirection &verticalDirection,
    double pagingSpringPull,
    double pagingFriction,
    double accuracy
);

} // namespace uiui::detail
