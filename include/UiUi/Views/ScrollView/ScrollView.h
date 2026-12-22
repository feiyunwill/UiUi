//
//  Created by ktiays on 2026/9/22.
//  Copyright (c) 2026 ktiays. All rights reserved.
//

#pragma once

#include "UiUi/Views/View/Axis.h"
#include "UiUi/Views/ScrollView/ScrollEdgeEffect.h"
#include <functional>
#include <optional>
#include "UiUi/Views/View/View.h"
#include "UiUi/Gestures/PanGestureRecognizer/PanGestureRecognizer.h"
#include "UiUi/Animation/ViewAnimation/ViewAnimation.h"

namespace uiui {
class ScrollView;
class NavigationContentPopGestureRecognizer;

namespace detail {
class ScrollViewPanGestureRecognizer;
class ScrollViewDelayedTouchesBeganGestureRecognizer;
class ScrollViewKnobLongPressGestureRecognizer;
} // namespace detail

// Visual color style for scroll indicators. Default is black at 0.35 opacity in light appearance
// and white at 0.5 in dark appearance; Black and White use those colors at 0.5 in both.
enum class ScrollViewIndicatorStyle { Default, Black, White };

// Controls how the safe area adds to the content inset. ScrollableAxes adjusts the axes the
// content scrolls along (or always bounces along); Automatic also adjusts the top and bottom of a
// navigation controller child's content scroll view whose content does not scroll vertically;
// Always adjusts every edge; Never adjusts none.
enum class ScrollViewContentInsetAdjustmentBehavior { Automatic, ScrollableAxes, Never, Always };

struct ScrollViewInsets {
    double top_ = 0;
    double left_ = 0;
    double bottom_ = 0;
    double right_ = 0;

    bool operator==(const ScrollViewInsets &) const = default;
};

class ScrollViewDelegate {
    public:
    virtual ~ScrollViewDelegate() = default;

    virtual void scrollViewDidScroll(ScrollView &) {}

    virtual void scrollViewWillBeginDragging(ScrollView &) {}

    // Velocity is in points per second. The delegate may replace the proposed target.
    virtual void
    scrollViewWillEndDragging(ScrollView &, ipr::Point velocity, ipr::Point &targetContentOffset) {}

    virtual void scrollViewDidEndDragging(ScrollView &, bool willDecelerate) {}

    virtual void scrollViewWillBeginDecelerating(ScrollView &) {}

    virtual void scrollViewDidEndDecelerating(ScrollView &) {}

    virtual void scrollViewDidEndScrollingAnimation(ScrollView &) {}

    virtual void scrollViewDidChangeAdjustedContentInset(ScrollView &) {}

    // Queried on scroll observers only: extra padding above the top inset where a release may settle
    // so a collapsed bar can be revealed again, and the extra range short content may scroll so an
    // expanded bar can collapse.
    virtual EdgeInsets
    revealableContentPaddingForObservedScrollView(ScrollView &, bool includeContentWithCollapsedAffinity) {
        return {};
    }

    virtual EdgeInsets collapsableContentPaddingForObservedScrollView(ScrollView &) {
        return {};
    }

    // Asked before a status bar tap scrolls the view to its top; return false to block scrolling.
    virtual bool scrollViewShouldScrollToTop(ScrollView &) {
        return true;
    }

    // Told when that animated scroll to the top ends.
    virtual void scrollViewDidScrollToTop(ScrollView &) {}
};

// Scroll children in content coordinates by changing the backing layer bounds origin.
class ScrollView : public View {
    public:
    static constexpr double DecelerationRateNormal = 0.998;
    static constexpr double DecelerationRateFast = 0.99;

    ScrollView();

    ~ScrollView() override;

    ipr::Point contentOffset() const;

    void setContentOffset(ipr::Point offset, bool animated = false);

    ipr::Size contentSize() const;

    void setContentSize(ipr::Size size);

    ScrollViewInsets contentInset() const;

    void setContentInset(ScrollViewInsets inset);

    // The content inset plus the safe area contribution determined by the inset adjustment behavior.
    // Scrolling limits, indicators, and layouts use this value.
    ScrollViewInsets adjustedContentInset() const;

    ScrollViewContentInsetAdjustmentBehavior contentInsetAdjustmentBehavior() const;

    void setContentInsetAdjustmentBehavior(ScrollViewContentInsetAdjustmentBehavior behavior);

    ipr::Point minimumContentOffset() const;

    ipr::Point maximumContentOffset() const;

    void scrollRectToVisible(ipr::Rect rect, bool animated = false);

    bool isScrollEnabled() const;

    void setScrollEnabled(bool enabled);

    bool bounces() const;

    void setBounces(bool bounces);

    bool alwaysBounceHorizontal() const;

    virtual void setAlwaysBounceHorizontal(bool enabled);

    bool alwaysBounceVertical() const;

    virtual void setAlwaysBounceVertical(bool enabled);

    bool isDirectionalLockEnabled() const;

    void setDirectionalLockEnabled(bool enabled);

    bool isPagingEnabled() const;

    void setPagingEnabled(bool enabled);

    bool showsHorizontalScrollIndicator() const;

    void setShowsHorizontalScrollIndicator(bool visible);

    bool showsVerticalScrollIndicator() const;

    void setShowsVerticalScrollIndicator(bool visible);

    // Shows the indicators for about a second: they fade in over 0.5 seconds, stay until 1 second and
    // fade out over 0.5 seconds. A programmatic content offset change does not show them.
    void flashScrollIndicators();

    ScrollViewIndicatorStyle indicatorStyle() const;

    void setIndicatorStyle(ScrollViewIndicatorStyle style);

    // Edge effect covering content scrolled under top bars or the status bar.
    ScrollEdgeEffect &topEdgeEffect();

    // Insets of each indicator's track. Setting scrollIndicatorInsets sets both axes.
    EdgeInsets verticalScrollIndicatorInsets() const;

    void setVerticalScrollIndicatorInsets(EdgeInsets insets);

    EdgeInsets horizontalScrollIndicatorInsets() const;

    void setHorizontalScrollIndicatorInsets(EdgeInsets insets);

    void setScrollIndicatorInsets(EdgeInsets insets);

    // Whether the safe area insets the indicators' tracks in addition to their own insets (true by
    // default).
    bool automaticallyAdjustsScrollIndicatorInsets() const;

    void setAutomaticallyAdjustsScrollIndicatorInsets(bool adjusts);

    // Whether the content receives a touch's began phase only after 0.15 seconds without scrolling, or
    // when the touch ends first (true by default).
    bool delaysContentTouches() const;

    void setDelaysContentTouches(bool delays);

    double decelerationRate() const;

    void setDecelerationRate(double rate);

    bool isTracking() const;

    // Set once the pan moves the content; it stays set through the deceleration a release starts and
    // clears when the scroll stops, or at the release when no deceleration follows, the release lies
    // outside the range or is slower than 250 points per second.
    bool isDragging() const;

    bool isDecelerating() const;

    std::shared_ptr<PanGestureRecognizer> panGestureRecognizer();

    // Whether a tap on the status bar scrolls this view to its top (true by default). The window picks
    // one eligible view via Window::scrollToTopViewsUnderScreenPoint.
    bool scrollsToTop() const;

    void setScrollsToTop(bool scrollsToTop);

    // The status bar's tap reaching this view. Returns whether it scrolls.
    bool scrollToTopFromTouchAtScreenLocation(ipr::Point location) override;

    void setDelegate(const std::shared_ptr<ScrollViewDelegate> &delegate);

    std::shared_ptr<ScrollViewDelegate> delegate() const;

    std::shared_ptr<View> hitTest(ipr::Point point) override;

    // A bounds origin set from outside the drag or the deceleration while the view is dragging,
    // decelerating or animating a scroll carries them along.
    void setBounds(ipr::Rect bounds) override;

    // Whether a navigation controller whose bar height follows this view's offset asks its layout to
    // collapse the top spacing of its first section.
    bool shouldAdjustLayoutToCollapseTopSpacing() const;

    // A change also mirrors the donated title view with the scroll view.
    void setFlipsHorizontalAxis(bool flips) override;

    protected:
    // Called when a layout adjustment read by subclasses changes; base ScrollView does nothing.
    virtual void layoutAdjustmentsDidChange();

    void layoutSubviews() override;

    void didMoveToWindow() override;

    void safeAreaInsetsDidChange() override;

    // Subviews see the safe area only on the edges the scroll view does not add to its content
    // inset, or on every edge while scrolling is disabled.
    ScreenEdge edgesPropagatingSafeAreaInsetsToSubviews() const override;

    // Called whenever adjustedContentInset changes, before the delegate is told.
    virtual void adjustedContentInsetDidChange();

    // Whether the content counts as scrolling along an axis for inset adjustment even when it fits:
    // true when always-bounce is enabled on that axis by default; collection views override to report
    // their layout axis.
    virtual bool contentScrollsAlongXAxis() const;

    virtual bool contentScrollsAlongYAxis() const;

    bool advanceAnimations(double timestamp) override;

    // Clamps the content offset to the scroll range unless the view is tracking, dragging,
    // decelerating, or animating a scroll.
    void adjustContentOffsetIfNecessary();

    // Whether a programmatic scroll animation is currently running.
    bool isScrollAnimating() const;

    // Added to the viewport size to give the step between pages; negative spacing pages by less than the
    // viewport.
    void setInterpageSpacing(ipr::Size spacing);

    // The content offset pages are counted from. A change selects the pages again as a release without
    // velocity would.
    void setPagingOrigin(ipr::Point origin);

    void applyContentOffset(ipr::Point offset);

    // Whether a pointer's press drags the content. Otherwise a pointer press scrolls only by scrubbing an
    // indicator, and a pointer drags nothing.
    bool supportsPointerDragScrolling() const;

    void setSupportsPointerDragScrolling(bool supports);

    private:
    friend class detail::ScrollViewPanGestureRecognizer;
    friend class detail::ScrollViewKnobLongPressGestureRecognizer;
    friend class ViewController;
    friend class ScrollEdgeEffect;
    friend class NavigationContentPopGestureRecognizer;

    // Edges whose safe area insets are folded into the system content inset.
    ScreenEdge edgesApplyingSafeAreaInsetsToContentInset() const;

    // Safe area contribution on the edges applying safe area to content inset.
    ScrollViewInsets computeSystemContentInset() const;

    // Recomputes the system inset after one of its inputs changed. When the safe area changed since
    // the last computation and the view is idle, the content keeps its distance from the safe area;
    // otherwise the offset is only clamped. Whichever input's update comes first applies a safe area
    // change: a frame change can move the view under a bar before safeAreaInsetsDidChange runs.
    // Notifies adjustedContentInsetDidChange when the adjusted inset changed.
    void updateSystemContentInset();

    // Set by a navigation controller on its child's content scroll view so non-scrolling content
    // still receives vertical safe area insets.
    void setAppliesVerticalSafeAreaToNonscrollingContent(bool applies);

    void notifyAdjustedContentInsetChange();

    // A navigation controller follows its content scroll view with them. They hear every delegate call
    // before the delegate.
    void addScrollObserver(const std::shared_ptr<ScrollViewDelegate> &observer);

    void removeScrollObserver(const std::shared_ptr<ScrollViewDelegate> &observer);

    void notifyObservers(const std::function<void(ScrollViewDelegate &)> &notification);

    // Extra padding supplied by scroll observers to widen the release and deceleration settle range
    // so a navigation bar's large title can fold and unfold over short content. Ignored during active
    // drags and for resting offsets.
    EdgeInsets revealableContentPaddingIncludingContentWithCollapsedAffinity(
        bool includeContentWithCollapsedAffinity
    ) const;

    EdgeInsets revealableContentPadding() const;

    EdgeInsets collapsableContentPadding() const;

    // The topmost offset a release settles at.
    double maxTopOffset() const;

    // The bottommost offset a release settles at relative to the ordinary maximum, adjusted for
    // revealable content padding.
    double maxTopOffsetAdjustedForRevealableContentPadding(double maximum) const;

    // Effective offset bounds used for clamping and deceleration: the content offset range widened by
    // observers' revealable and collapsable paddings.
    ipr::Point minimumScrollOffset() const;

    ipr::Point maximumScrollOffset() const;

    ipr::Point clampScrollOffsetToBounds(ipr::Point offset) const;

    // Controls whether programmatic setContentOffset calls move the content. A navigation controller
    // disables this while laying out bars during an interactive scroll so subsequent inset changes do
    // not clamp the offset being scrolled.
    void setProgrammaticScrollEnabled(bool enabled);

    // Set by a navigation controller whose bar height tracks this view's scroll offset.
    void setShouldAdjustLayoutToCollapseTopSpacing(bool collapses);

    // Large title view hosted inside this scroll view by a navigation controller. The scroll view lays
    // it out whenever it lays itself out.
    void setDonatedTitleView(const std::shared_ptr<View> &view);

    // The donated title view mirrors when the scroll view does. The navigation controller places the
    // view's frame (NavigationController::updateLargeTitle), so only the mirroring is applied here.
    void layoutDonatedTitleView();

    // The bar a navigation controller places over the top edge, as it reports itself to the edge
    // effect: where the status bar and the bar's row end in viewport coordinates and the bar's height;
    // whether the row is reported at all (while it shows items), and whether it holds floating elements
    // (the inline title). Without a bar the effect covers the top safe area.
    struct TopEdgeBar {
        double statusBarInset = 0;
        double barBottom = 0;
        double barHeight = 0;
        bool reportsRow = false;
        bool hasFloatingElements = false;

        bool operator==(const TopEdgeBar &) const = default;
    };

    // `animated`: the bar changed inside its 0.2 second animation (a large title unfolding during an
    // interactive scroll), so a new variant animates its pocket and tint.
    void setTopEdgeBar(std::optional<TopEdgeBar> bar, bool animated = false);

    // Places and configures the top edge effect.
    void updateTopEdgeEffect(bool variantAnimated = false);

    // Current content movement velocity in points per second: drag velocity while dragging, release
    // and deceleration velocity while decelerating, and zero otherwise. While bouncing, reports the
    // deceleration's internal velocity rather than the damped display rate.
    ipr::Point scrollingVelocity() const;

    friend class NavigationController;
    // Test harness (Tests/Reference/ScrollEdgeEffect) that configures top edge bar metrics directly
    // without drawing a NavigationBar.
    friend struct ScrollEdgeEffectReference;
    struct Storage;
    std::unique_ptr<Storage> storage_;

    // Whether scrolling is possible on each axis: the content plus insets exceeds the viewport, or
    // always-bounce is enabled on that axis.
    bool canScrollHorizontally() const;

    bool canScrollVertically() const;

    // Whether a contact landing now catches a moving view: it is decelerating or out of range.
    bool catchesScrollingAtTouchDown() const;

    // The axis of the indicator a press at `point` (bounds coordinates) would scrub, or Neither.
    Axis scrubbingAxisForPoint(ipr::Point point) const;

    void knobPressChanged();

    // A contact the knob press receives at `point` (bounds coordinates), near an indicator, makes the
    // knob's click generator on first use and starts its interaction.
    void knobPressWillReceiveContact(ipr::Point point);

    // The scroll offset while scrubbing.
    ipr::Point scrubbedContentOffset(ipr::Point translation) const;

    void registerAsScrollToTopViewIfPossible();

    bool scrollToTopIfPossible(bool animated);

    ipr::Point contentOffsetForScrollingToTop() const;

    void revealScrollIndicators();

    void scheduleScrollIndicatorHiding(double delay, double duration);

    void hideScrollIndicators(double duration);

    void advanceScrollIndicators(double timestamp);

    // The screen scale geometry rounds to, or 0 when the traits do not specify one.
    double pixelScale() const;

    void ensurePanGestureRecognizer();

    // A contact lands or a scroll begins. `category` is the scroll event's device category, or
    // Unknown for touches.
    void beginTrackingWithEvent(double timestamp, ScrollDeviceCategory category);

    void resetDiscreteFastScroll();

    // An axis ended its last deceleration step outside the range.
    bool isBouncing() const;

    // Whether the touch lies in an indicator scrubbing region and is either a pointer touch or part
    // of an active knob press.
    bool canScrubWithTouch(const Touch &touch) const;

    // A duration of zero or less sets the offset immediately without animation; otherwise the offset
    // animates over `duration` with `curve` (immediately if detached from a window). When
    // `forDiscreteScroll` is true, completion does not notify the delegate.
    void setContentOffset(ipr::Point offset, double duration, AnimationCurve curve, bool forDiscreteScroll);

    void pointerTrackingEnded();

    // The contacts were cancelled.
    void cancelTouchTracking();

    void handlePan();

    void updatePanGesture();

    void endPanNormal(double timestamp);

    // Proposes the release target, asks the delegate and adjusts the deceleration to its target. Returns
    // whether the view decelerates.
    bool scrollViewWillEndDragging(bool willDecelerate);

    // The host's media time while handling an event at `eventTime`, or `eventTime` without a host clock.
    double mediaTime(double eventTime) const;

    // The deceleration starts.
    void startTimer(bool beginsDeceleration);

    void smoothScrollSync(double updateTime);

    ipr::Point rubberBandContentOffsetForOffset(ipr::Point offset, bool &outsideX, bool &outsideY) const;

    double pagingSpringPull() const;

    double pagingFriction() const;

    // The pixel-rounded offset range pages are clamped to.
    struct PagingRange {
        ipr::Point minimum_;
        ipr::Point maximum_;
    };

    PagingRange pagingRange() const;

    // The step between pages, the viewport size plus the interpage spacing.
    ipr::Size effectivePageSize() const;

    // Selects each axis's page for a release at `velocity` (points per millisecond).
    void prepareToPage(ipr::Point velocity);

    bool contentOffsetIsAtPagingBoundary(ipr::Point offset) const;

    void stopScrollingNotify(bool notify, bool pin);

    // The drag's start offset for a contact that lands: the offset, taken back out of the rubber band when
    // it lies past an end.
    void rebaseDragging();

    void updateScrollIndicators();
};

} // namespace uiui
