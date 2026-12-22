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

// Initial bounce-back velocity (points per millisecond) when a drag ends past an edge, following
// fluid-scroll's SpringBack release rule: adds `-overflow / 100` to outward velocity and replaces
// inward or zero velocity with `-overflow / 100`. Leaves velocity unchanged inside [minOffset, maxOffset].
double bounceReleaseVelocityForOffset(double offset, double velocity, double minOffset, double maxOffset);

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
// a step that crosses an end is split at the crossing and the rest advances under a critically damped
// boundary spring (response 0.575 s, matching fluid-scroll's SpringBack). Running outside, or ending
// at least half a point outside, ends the fast-scroll acceleration. Returns whether the offset ends at
// least half a point outside the range.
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

// Each axis advances toward its page under a critically damped spring over `timeInterval` milliseconds.
// An axis finishes on its page when it settles within half a pixel at `accuracy` (the display scale) with
// low residual speed, or when it crosses the page in its direction slower than 0.1 points per millisecond;
// finishing clears the direction. Returns whether both axes finished.
bool getPagingDecelerationOffset(
    ipr::Point &offset,
    double timeInterval,
    ipr::Point &velocity,
    ipr::Point pageDecelerationTarget,
    PagingDirection &horizontalDirection,
    PagingDirection &verticalDirection,
    double accuracy
);

} // namespace uiui::detail
