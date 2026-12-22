//
//  Created by ktiays on 2026/11/8.
//  Copyright (c) 2026 ktiays. All rights reserved.
//

#pragma once

#include "UiUi/Gestures/Internal/GestureNode/GestureNode.h"
#include <functional>
#include <map>
#include <tuple>

namespace uiui::detail {

// Coordinates attached gesture nodes: resolves failure dependencies, runs the exclusion pass, applies
// queued phases, and resets settled failure subgraphs. Its owner holds it in a shared_ptr because
// processing callbacks may destroy the owner mid-pass.
class GestureNodeCoordinator : public std::enable_shared_from_this<GestureNodeCoordinator> {
    public:
    using UpdateHandler = std::function<void()>;

    // Constructs a coordinator with optional pre-update and post-update callbacks.
    GestureNodeCoordinator(UpdateHandler willUpdate = {}, UpdateHandler didUpdate = {});

    // Registers a callback invoked when work remains outside an active update pass (a phase
    // enqueued, a node removed, or a relation removed). The owner uses this to request the host's
    // next display update, which processes the pending updates on the next display tick or input.
    void setUpdateRequestHandler(UpdateHandler handler) {
        updateRequested_ = std::move(handler);
    }

    GestureNodeCoordinator(const GestureNodeCoordinator &) = delete;

    GestureNodeCoordinator &operator=(const GestureNodeCoordinator &) = delete;

    ~GestureNodeCoordinator();

    // Enqueues updates for `nodes`, then runs processUpdates.
    void enqueueUpdates(
        const std::vector<std::shared_ptr<GestureNode>> &nodes,
        const std::function<void(GestureNode &)> &closure
    );

    // Attaches the nodes that are not attached and runs `closure` for each attached one, without
    // processing.
    void enqueueUpdatesForNodes(
        const std::vector<std::shared_ptr<GestureNode>> &nodes,
        const std::function<void(GestureNode &)> &closure
    );

    // Processes all pending node updates.
    void processUpdates();

    bool hasAttachedNodes() const {
        return !nodes_.empty();
    }

    const std::vector<std::shared_ptr<GestureNode>> &attachedNodes() const {
        return nodes_;
    }

    std::shared_ptr<GestureNode> blockingRequirement(const GestureNode &node) const;

    // The failure requirements of `node` in the failure graph (the nodes it waits for).
    std::vector<std::shared_ptr<GestureNode>> failureRequirements(const GestureNode &node) const;

    // The nodes in the failure graph that wait for `node` to fail.
    std::vector<std::shared_ptr<GestureNode>> failureDependents(const GestureNode &node) const;

    // Removes a node from the coordinator: from its queues, the exclusion context and the failure graph,
    // requeuing blocked dependents. The node keeps its phases.
    void removeNode(GestureNode &node);

    // Removes the node of a destroyed recognizer immediately. If the node had queued phases or was
    // in the finished set, marks a processing pass pending so the next pass's didUpdate handler
    // sends any delayed touches released during teardown.
    void removeNodeOfDestroyedRecognizer(GestureNode &node);

    private:
    friend class GestureNode;

    std::shared_ptr<GestureNode> nodeWithIdentifier(uint64_t identifier) const;

    void addNode(const std::shared_ptr<GestureNode> &node);

    void markNodeForUpdate(GestureNode &node);

    void nodeDidEnqueuePhase(GestureNode &node, bool immediate);

    void nodeDidProcessQueue(GestureNode &node);

    void nodeDidAddRelation(GestureNode &node, const GestureRelation &relation);

    void nodeDidRemoveRelation(GestureNode &node, const GestureRelation &relation);

    void processImmediately(GestureNode &node);

    // Calls the update request handler when work is left outside processing.
    void requestUpdateIfNeeded();

    void resolveJoiningNodes();

    void resolveFailureDependencies(GestureNode &first, GestureNode &second);

    void resolveFailureDependency(
        GestureNode &node,
        GestureNode &relatedNode,
        const std::function<bool(const GestureRelation &)> &matching
    );

    void addFailureDependency(GestureNode &dependent, GestureNode &requirement);

    void removeFailureDependency(uint64_t dependent, uint64_t requirement);

    bool isFailureRequirement(const GestureNode &dependent, const GestureNode &requirement) const;

    bool relationMatches(
        const GestureNode &node, const GestureRelation &relation, const GestureNode &relatedNode
    ) const;

    bool isSameBranch(const GestureNode &first, const GestureNode &second) const;

    // The combined role of `node`'s relations of (type, direction) toward `relatedNode`: a stored role,
    // else the delegate's answer; any blocking answer wins over regular ones.
    std::optional<GestureRelationRole> roleForRelations(
        GestureNode &node,
        GestureRelationType type,
        GestureRelationDirection direction,
        GestureNode &relatedNode
    ) const;

    void updateExclusionContext(GestureNode &node);

    bool canExclude(GestureNode &excluder, GestureNode &target);

    static bool sharesTrackedEvents(const GestureNode &first, const GestureNode &second);

    bool exclusionAllowed(GestureNode &excluder, GestureNode &target, GestureRelationType type);

    void excludeNodes(const std::vector<std::shared_ptr<GestureNode>> &nodes);

    void propagateFailure(GestureNode &requirement);

    // The same propagation for one pair.
    void propagateFailure(GestureNode &requirement, GestureNode &dependent);

    bool resetFinishedNodes(const std::vector<std::shared_ptr<GestureNode>> &finished);

    UpdateHandler willUpdate_;
    UpdateHandler didUpdate_;
    UpdateHandler updateRequested_;
    bool enqueueing_ = false;
    std::vector<std::shared_ptr<GestureNode>> nodes_;
    std::vector<std::shared_ptr<GestureNode>> queue_;
    std::vector<std::shared_ptr<GestureNode>> finished_;
    std::vector<std::weak_ptr<GestureNode>> waiting_;
    std::vector<std::weak_ptr<GestureNode>> exclusionNodes_;
    bool exclusionDirty_ = false;
    // Failure graph: dependent → its requirements, in the order they were added.
    std::map<uint64_t, std::vector<uint64_t>> requirements_;
    std::map<std::tuple<uint64_t, uint64_t, GestureRelationType>, bool> exclusionCache_;
    bool processing_ = false;
    // A processing pass is owed to a destroyed recognizer's node (removeNodeOfDestroyedRecognizer).
    bool passPending_ = false;
    int immediateDepth_ = 0;
};

// Orders two gesture nodes by their container hierarchy and index.
bool gestureNodePrecedes(const GestureNode &first, const GestureNode &second);

} // namespace uiui::detail
