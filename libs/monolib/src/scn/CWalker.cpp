// CWalker follows a route through the walk graph (sWalkGraph); CWalkerNode is a walker of the
// pool (sWalkerPool).

#include <types.h>
#include <revolution/MTX.h>
#include <revolution/OS.h>
#include <monolib/scn/CWalkerSet.hpp>

#include <monolib/coli/ColiQueryState.hpp> // OSSetGQR5
#include <monolib/scn/CWalker.hpp>
#include <monolib/scn/CWalkGraph.hpp>

// Finds the direction to walk in from `pos` to `target`; steps up to `rise` and
// down to `drop` are allowed. Keeps the path of the last update while it still
// fits and searches a new one otherwise. Returns 0 when it found the direction, 1
// when that leads down from a step (getStepDir), 2 when there is no way.
s32 CWalker::updateRoute(ml::CVec3* outDir, const ml::CVec3* pos, f32 rise,
                                     f32 drop, const ml::CVec3* target) {
    if ((mFlags & FLAG_IN_USE) && (mFlags & FLAG_HAS_ROUTE)) {
        CWalkGraph* graph = &sWalkGraph;
        graph->setStepLimits(rise, drop, *pos, mHeightMargin);
        OSSetGQR5(OS_GQR_TYPE_S16, 3);

        s32 goalRegion;
        s32 region;
        s32 goalNode;
        s32 node;
        s32 found = 0;
        if (mFlags & FLAG_PATH) {
            if (graph->resolveNodeAtPos(&region, &node, mCurRegion, mCurNode, pos, 0.5f) &&
                graph->resolveNodeAtPos(&goalRegion, &goalNode, mGoalRegion, mGoalNode, target, 0.5f)) {
                found = 1;
            }
        }
        if (!found) {
            if (graph->findNode(&region, &node, pos, 1.0f) &&
                graph->findNode(&goalRegion, &goalNode, target, 1.0f)) {
                found = 1;
            }
        }
        OSSetGQR5(OS_GQR_TYPE_S16, 0);

        if (found) {
            mCurNode = node;
            mGoalNode = goalNode;
            mCurRegion = region;
            mGoalRegion = goalRegion;

            if (node == goalNode) {
                *outDir = *target - *pos;
                if (outDir->x || outDir->y || outDir->z) {
                    outDir->normalizeSub();
                }
                if (mPathCount != 0) {
                    mPathPos = mPathCount - 1;
                }
                mStuck = 0;
                return 0;
            }

            if (mFlags & FLAG_PATH) {
                s32 valid = 1;
                if (mFlags & FLAG_LONG_PATH) {
                    if (mLinkCount - mLinkIdx >= mLimit) {
                        if (graph->areLinksAtSameNode(region, mRoute[mLinkIdx], mRoute[mLinkIdx + 1])) {
                            mLinkIdx++;
                            mFlags &= ~(FLAG_PATH | FLAG_LONG_PATH);
                            mPathCount = 0;
                            mPathPos = 0;
                            mPathGoalNode = goalNode;
                            if (graph->findPathToLink(&mPathCount, &mRoute[mLinkCount],
                                                     sWalkerPool.mStride - mLinkCount, region,
                                                     node, mRoute[mLinkIdx])) {
                                graph->computeWalkDirection(outDir, pos, node, mRoute[mLinkCount]);
                                mStuck = 0;
                                mFlags |= FLAG_PATH | FLAG_LONG_PATH;
                                return 0;
                            }
                            return 2;
                        }
                    } else {
                        mLinkCount = 0;
                        mFlags &= ~(FLAG_PATH | FLAG_LONG_PATH);
                        mLinkIdx = 0;
                        mPathCount = 0;
                        mPathPos = 0;
                        mPathGoalNode = goalNode;
                        if (graph->findPathBidirectional(&mPathCount, mRoute, sWalkerPool.mStride,
                                                           node, goalNode)) {
                            graph->computeWalkDirection(outDir, pos, node, mRoute[0]);
                            mStuck = 0;
                            mFlags |= FLAG_PATH;
                            return 0;
                        }
                        return 2;
                    }
                }

                if (goalNode != mPathGoalNode) {
                    if (!graph->isWayStraight(target, goalNode, mPathGoalNode, 0.0f)) {
                        valid = 0;
                    }
                }
                if (valid) {
                    s32 step = mStep;
                    s32 ahead = mPathPos + step;
                    if (ahead < mPathCount) {
                        // Look mStep nodes ahead and skip there when it is in reach.
                        if (node != mRoute[mLinkCount + ahead]) {
                            if (graph->isWayStraight(pos, node, mRoute[mLinkCount + ahead],
                                                            0.01f * mShortcutSlack)) {
                                mPathPos += mStep;
                                graph->computeWalkDirection(outDir, pos, node,
                                                              mRoute[mLinkCount + mPathPos]);
                                mStuck = 0;
                                return 0;
                            }
                        }
                        mStep++;
                        if (mStep >= mPathCount - mStep) {
                            mStep = 1;
                        }
                    } else {
                        mStep = 1;
                        if (!(mFlags & FLAG_LONG_PATH)) {
                            if (graph->isWayStraight(pos, node, goalNode, 0.0f)) {
                                if (mPathCount != 0) {
                                    mPathPos = mPathCount - 1;
                                }
                                if (graph->isWayStraight(target, goalNode, node, 0.0f)) {
                                    *outDir = *target - *pos;
                                    if (outDir->x || outDir->y || outDir->z) {
                                        outDir->normalizeSub();
                                    }
                                } else {
                                    graph->computeWalkDirection(outDir, pos, node, goalNode);
                                }
                                mStuck = 0;
                                return 0;
                            }
                        }
                    }

                    if (mPathPos + 1 < mPathCount && node == mRoute[mLinkCount + mPathPos]) {
                        mPathPos = mPathPos + 1;
                    }
                    if (node != mRoute[mLinkCount + mPathPos]) {
                        if (graph->getStepDir(outDir, node, mRoute[mLinkCount + mPathPos])) {
                            mStuck = 0;
                            return 1;
                        }
                        if (graph->hasNeighbor(node, mRoute[mLinkCount + mPathPos])) {
                            mStuck = 0;
                            graph->computeWalkDirection(outDir, pos, node, mRoute[mLinkCount + mPathPos]);
                            return 0;
                        }
                        if (graph->isWayStraight(pos, node, mRoute[mLinkCount + mPathPos], 0.0f)) {
                            mStuck = 0;
                            graph->computeWalkDirection(outDir, pos, node, mRoute[mLinkCount + mPathPos]);
                            return 0;
                        }
                        if (mStuck++ <= 30) {
                            graph->computeWalkDirection(outDir, pos, node, mRoute[mLinkCount + mPathPos]);
                            return 0;
                        }
                    }
                }
            }

            // No usable path: search a new one.
            mLinkCount = 0;
            mLinkIdx = 0;
            mPathCount = 0;
            mPathPos = 0;
            mStep = 1;
            mStuck = 0;
            mFlags &= ~FLAG_ROUTE_STATE;
            mPathGoalNode = goalNode;
            if (region == goalRegion) {
                if (graph->findPathBidirectional(&mPathCount, mRoute, sWalkerPool.mStride, node,
                                                   goalNode)) {
                    graph->computeWalkDirection(outDir, pos, node, mRoute[0]);
                    mFlags |= FLAG_PATH;
                    return 0;
                }
            }
            if (graph->findRegionPath(&mLinkCount, mRoute, region, node, goalRegion, goalNode)) {
                if (mLinkCount < mLimit) {
                    mLinkCount = 0;
                    if (graph->findPathBidirectional(&mPathCount, mRoute, sWalkerPool.mStride, node,
                                                       goalNode)) {
                        graph->computeWalkDirection(outDir, pos, node, mRoute[0]);
                        mFlags |= FLAG_PATH;
                        return 0;
                    }
                } else if (graph->findPathToLink(&mPathCount, &mRoute[mLinkCount],
                                                sWalkerPool.mStride - mLinkCount, region, node,
                                                mRoute[0])) {
                    graph->computeWalkDirection(outDir, pos, node, mRoute[mLinkCount]);
                    mFlags |= FLAG_PATH | FLAG_LONG_PATH;
                    return 0;
                }
            }
        } else {
            mFlags &= ~(FLAG_PATH | FLAG_LONG_PATH);
        }
    }
    outDir->x = 0.0f;
    outDir->y = 0.0f;
    outDir->z = 0.0f;
    return 2;
}

// A place at least `distance` away from `target` that can be reached from `pos`, on the walker's
// side of the target if possible.
bool CWalker::findPosAwayFrom(ml::CVec3* out, const ml::CVec3* pos, const ml::CVec3* target,
                                      f32 distance, f32 rise, f32 drop) {
    s32 node;
    if (findCurrentNode(&node, pos, rise, drop)) {
        CWalkGraph* graph = &sWalkGraph;
        graph->setKeepAwayTest(pos, target, distance);
        if (graph->searchWalkGraph(node)) {
            *out = graph->foundPos;
            return true;
        }
    }
    return false;
}

// Whether the walker can get from `pos` to `target`: on a straight line (`straight`), or on any way.
// Never from a step.
bool CWalker::canReach(const ml::CVec3* pos, const ml::CVec3* target, f32 rise,
                                     f32 drop, u32 straight) {
    s32 node;
    if (findCurrentNode(&node, pos, rise, drop)) {
        CWalkGraph* graph = &sWalkGraph;
        if (graph->isStepNode(node)) {
            return false;
        }
        if (straight) {
            graph->setLineTest(pos, target);
            return graph->walkLine(node);
        }
        graph->setReachTest(target);
        return graph->searchWalkGraph(node);
    }
    return false;
}

// Whether there is a node under `pos` (findCurrentNode without its result). name-guess
bool CWalker::findNodeAt(const ml::CVec3* pos, f32 rise, f32 drop) {
    s32 node;
    return findCurrentNode(&node, pos, rise, drop);
}

// Finds the node under `pos` and keeps it as the goal (mGoalNode, mGoalRegion). With a path the
// search begins at mCurNode, not at the old goal.
bool CWalker::findGoalNode(const ml::CVec3* pos, f32 rise, f32 drop) {
    if ((mFlags & FLAG_IN_USE) && (mFlags & FLAG_HAS_ROUTE)) {
        CWalkGraph* graph = &sWalkGraph;
        graph->setStepLimits(rise, drop, *pos, mHeightMargin);
        OSSetGQR5(OS_GQR_TYPE_S16, 3);

        bool result = false;
        s32 region;
        s32 node;
        if (mFlags & FLAG_PATH) {
            if (graph->resolveNodeAtPos(&region, &node, mCurRegion, mCurNode, pos, 0.0f)) {
                result = true;
                mGoalRegion = region;
                mGoalNode = node;
            }
        }
        if (!result) {
            if (graph->findNode(&region, &node, pos, 0.0f)) {
                result = true;
                mGoalRegion = region;
                mGoalNode = node;
            }
        }
        OSSetGQR5(OS_GQR_TYPE_S16, 0);
        return result;
    }
    return false;
}

// Finds the node under `pos` and keeps it as the current one (mCurNode, mCurRegion).
bool CWalker::findCurrentNode(s32* outNode, const ml::CVec3* pos, f32 rise, f32 drop) {
    if ((mFlags & FLAG_IN_USE) && (mFlags & FLAG_HAS_ROUTE)) {
        CWalkGraph* graph = &sWalkGraph;
        graph->setStepLimits(rise, drop, *pos, mHeightMargin);
        OSSetGQR5(OS_GQR_TYPE_S16, 3);

        bool result = false;
        s32 region;
        if (mFlags & FLAG_PATH) {
            if (graph->resolveNodeAtPos(&region, outNode,
                                          mCurRegion, mCurNode,
                                          pos, 0.5f)) {
                result = true;
                mCurRegion = region;
                mCurNode = *outNode;
            }
        }
        if (!result) {
            if (graph->findNode(&region, outNode, pos, 1.0f)) {
                result = true;
                mCurRegion = region;
                mCurNode = *outNode;
            }
        }
        OSSetGQR5(OS_GQR_TYPE_S16, 0);
        return result;
    }
    return false;
}

// Takes route `index` of the pool.
void CWalkerNode::attachRoute(u32 index) {
    mRoute = sWalkerPool.getRoute(index);
    mFlags |= FLAG_HAS_ROUTE;
    mRouteIndex = index;
}

// Makes the walker ready when it is handed out.
void CWalkerNode::setDefaults() {
    mFlags |= FLAG_IN_USE;
    mLinkCount = 0;
    mLinkIdx = 0;
    mPathCount = 0;
    mPathPos = 0;
    mStep = 1;
    mShortcutSlack = 80;
    mHeightMargin = 0.0f;
    mLimit = 4;
    mStuck = 0;
}

void CWalkerNode::reset() {
    mRoute = nullptr;
    mFlags = 0;
}
