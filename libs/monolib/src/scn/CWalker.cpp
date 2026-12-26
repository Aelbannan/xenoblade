// Translation unit: monolib/src/scn/CWalker
//
// Two related scene classes sharing an identical 0x28-byte state block:
//   CWalker -- route/path follower state machine ("walker")
//   CWalkerNode -- setup/init wrapper
//
// All methods call the global scene manager at sWalkGraph
// (CWalkGraph) and the node-pool manager at sWalkerPool
// (CWalkerPool).

#include <harness_catalog.h>
#include <types.h>
#include <revolution/MTX.h>
#include <revolution/OS.h>
#include <monolib/scn/CWalkerSet.hpp>

#include <monolib/coli/ColiQueryState.hpp> // OSSetGQR5
#include <monolib/scn/CWalker.hpp>
#include <monolib/scn/CWalkGraph.hpp>

// ------------------------------------------------------------------
// CWalker walker methods
// ------------------------------------------------------------------

// runWalkerTick -- one tick of the route follower: locate the graph nodes under
// `pos` and `target`, then write the direction to travel to `outDir`. Reuses the
// stored node path while it is still valid (FLAG_PATH; FLAG_LONG_PATH = path through
// several regions) and searches a new one otherwise. Returns 0 when a direction
// was found, 1 when fetchWalkTarget supplied it, 2 when there is no route.
s32 CWalker::runWalkerTick(ml::CVec3* outDir, const ml::CVec3* pos, f32 clearanceA,
                                     f32 clearanceB, const ml::CVec3* target) {
    if ((mFlags & FLAG_READY) && (mFlags & FLAG_HAS_NODES)) {
        CWalkGraph* manager = &sWalkGraph;
        manager->setWalkBox(clearanceA, clearanceB, *pos, mSpeed);
        OSSetGQR5(OS_GQR_TYPE_S16, 3);

        s32 goalRegion;
        s32 region;
        s32 goalNode;
        s32 node;
        s32 found = 0;
        if (mFlags & FLAG_PATH) {
            if (manager->resolveNodeAtPos(&region, &node, mCurRegion, mCurNode, pos, 0.5f) &&
                manager->resolveNodeAtPos(&goalRegion, &goalNode, mGoalRegion, mGoalNode, target, 0.5f)) {
                found = 1;
            }
        }
        if (!found) {
            if (manager->findNode(&region, &node, pos, 1.0f) &&
                manager->findNode(&goalRegion, &goalNode, target, 1.0f)) {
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
                if (mSegCount != 0) {
                    mSegPos = mSegCount - 1;
                }
                mStuck = 0;
                return 0;
            }

            if (mFlags & FLAG_PATH) {
                s32 valid = 1;
                if (mFlags & FLAG_LONG_PATH) {
                    if (mNodeIdx - mSegIdx >= mLimit) {
                        if (manager->compareRecords(region, mNodes[mSegIdx], mNodes[mSegIdx + 1])) {
                            mSegIdx++;
                            mFlags &= ~(FLAG_PATH | FLAG_LONG_PATH);
                            mSegCount = 0;
                            mSegPos = 0;
                            mPathGoalNode = goalNode;
                            if (manager->findPathBfs(&mSegCount, &mNodes[mNodeIdx],
                                                     sWalkerPool.mStride - mNodeIdx, region,
                                                     node, mNodes[mSegIdx])) {
                                manager->computeWalkDirection(outDir, pos, node, mNodes[mNodeIdx]);
                                mStuck = 0;
                                mFlags |= FLAG_PATH | FLAG_LONG_PATH;
                                return 0;
                            }
                            return 2;
                        }
                    } else {
                        mNodeIdx = 0;
                        mFlags &= ~(FLAG_PATH | FLAG_LONG_PATH);
                        mSegIdx = 0;
                        mSegCount = 0;
                        mSegPos = 0;
                        mPathGoalNode = goalNode;
                        if (manager->findPathBidirectional(&mSegCount, mNodes, sWalkerPool.mStride,
                                                           node, goalNode)) {
                            manager->computeWalkDirection(outDir, pos, node, mNodes[0]);
                            mStuck = 0;
                            mFlags |= FLAG_PATH;
                            return 0;
                        }
                        return 2;
                    }
                }

                if (goalNode != mPathGoalNode) {
                    if (!manager->testPortalCrossing(target, goalNode, mPathGoalNode, 0.0f)) {
                        valid = 0;
                    }
                }
                if (valid) {
                    s32 step = mStep;
                    s32 ahead = mSegPos + step;
                    if (ahead < mSegCount) {
                        // Look mStep nodes ahead and skip there when it is in reach.
                        if (node != mNodes[mNodeIdx + ahead]) {
                            if (manager->testPortalCrossing(pos, node, mNodes[mNodeIdx + ahead],
                                                            0.01f * mShortcutSlack)) {
                                mSegPos += mStep;
                                manager->computeWalkDirection(outDir, pos, node,
                                                              mNodes[mNodeIdx + mSegPos]);
                                mStuck = 0;
                                return 0;
                            }
                        }
                        mStep++;
                        if (mStep >= mSegCount - mStep) {
                            mStep = 1;
                        }
                    } else {
                        mStep = 1;
                        if (!(mFlags & FLAG_LONG_PATH)) {
                            if (manager->testPortalCrossing(pos, node, goalNode, 0.0f)) {
                                if (mSegCount != 0) {
                                    mSegPos = mSegCount - 1;
                                }
                                if (manager->testPortalCrossing(target, goalNode, node, 0.0f)) {
                                    *outDir = *target - *pos;
                                    if (outDir->x || outDir->y || outDir->z) {
                                        outDir->normalizeSub();
                                    }
                                } else {
                                    manager->computeWalkDirection(outDir, pos, node, goalNode);
                                }
                                mStuck = 0;
                                return 0;
                            }
                        }
                    }

                    if (mSegPos + 1 < mSegCount && node == mNodes[mNodeIdx + mSegPos]) {
                        mSegPos = mSegPos + 1;
                    }
                    if (node != mNodes[mNodeIdx + mSegPos]) {
                        if (manager->fetchWalkTarget(outDir, node, mNodes[mNodeIdx + mSegPos])) {
                            mStuck = 0;
                            return 1;
                        }
                        if (manager->hasNeighbor(node, mNodes[mNodeIdx + mSegPos])) {
                            mStuck = 0;
                            manager->computeWalkDirection(outDir, pos, node, mNodes[mNodeIdx + mSegPos]);
                            return 0;
                        }
                        if (manager->testPortalCrossing(pos, node, mNodes[mNodeIdx + mSegPos], 0.0f)) {
                            mStuck = 0;
                            manager->computeWalkDirection(outDir, pos, node, mNodes[mNodeIdx + mSegPos]);
                            return 0;
                        }
                        if (mStuck++ <= 30) {
                            manager->computeWalkDirection(outDir, pos, node, mNodes[mNodeIdx + mSegPos]);
                            return 0;
                        }
                    }
                }
            }

            // No usable path: search a new one.
            mNodeIdx = 0;
            mSegIdx = 0;
            mSegCount = 0;
            mSegPos = 0;
            mStep = 1;
            mStuck = 0;
            mFlags &= ~0x7C;
            mPathGoalNode = goalNode;
            if (region == goalRegion) {
                if (manager->findPathBidirectional(&mSegCount, mNodes, sWalkerPool.mStride, node,
                                                   goalNode)) {
                    manager->computeWalkDirection(outDir, pos, node, mNodes[0]);
                    mFlags |= FLAG_PATH;
                    return 0;
                }
            }
            if (manager->queryWalkTable(&mNodeIdx, mNodes, region, node, goalRegion, goalNode)) {
                if (mNodeIdx < mLimit) {
                    mNodeIdx = 0;
                    if (manager->findPathBidirectional(&mSegCount, mNodes, sWalkerPool.mStride, node,
                                                       goalNode)) {
                        manager->computeWalkDirection(outDir, pos, node, mNodes[0]);
                        mFlags |= FLAG_PATH;
                        return 0;
                    }
                } else if (manager->findPathBfs(&mSegCount, &mNodes[mNodeIdx],
                                                sWalkerPool.mStride - mNodeIdx, region, node,
                                                mNodes[0])) {
                    manager->computeWalkDirection(outDir, pos, node, mNodes[mNodeIdx]);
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

// findWalkRoute -- locate the node, search the walk graph and return the contact position
bool CWalker::findWalkRoute(ml::CVec3* out, const ml::CVec3* pos, const ml::CVec3* target,
                                      f32 range, f32 clearanceA, f32 clearanceB) {
    s32 local;
    if (solveWalkStep(&local, pos, clearanceA, clearanceB)) {
        CWalkGraph* manager = &sWalkGraph;
        manager->rebuildWalkBox(pos, target, range);
        if (manager->searchWalkGraph(local)) {
            *out = manager->contactPos;
            return true;
        }
    }
    return false;
}

// updateWalker -- locate the node, then step (stepMode) or search the walk graph
bool CWalker::updateWalker(const ml::CVec3* pos, const ml::CVec3* target, f32 clearanceA,
                                     f32 clearanceB, u32 stepMode) {
    s32 local;
    if (solveWalkStep(&local, pos, clearanceA, clearanceB)) {
        CWalkGraph* manager = &sWalkGraph;
        if (manager->isNodeBlocked(local)) {
            return false;
        }
        if (stepMode) {
            manager->setWalkBoxBounds(pos, target);
            return manager->stepWalker(local);
        }
        manager->setWalkBoxCenter(target);
        return manager->searchWalkGraph(local);
    }
    return false;
}

// findNodeAt -- whether there is a node under `pos` (solveWalkStep without the node result). name-guess
bool CWalker::findNodeAt(const ml::CVec3* pos, f32 clearanceA, f32 clearanceB) {
    s32 local;
    return solveWalkStep(&local, pos, clearanceA, clearanceB);
}

// solveWalkPair -- locate the node under `pos` and store it as the goal node (mGoalNode/mGoalRegion)
bool CWalker::solveWalkPair(const ml::CVec3* pos, f32 clearanceA, f32 clearanceB) {
    if ((mFlags & FLAG_READY) && (mFlags & FLAG_HAS_NODES)) {
        CWalkGraph* manager = &sWalkGraph;
        manager->setWalkBox(clearanceA, clearanceB, *pos, mSpeed);
        OSSetGQR5(OS_GQR_TYPE_S16, 3);

        bool result = false;
        s32 region;
        s32 node;
        if (mFlags & FLAG_PATH) {
            if (manager->resolveNodeAtPos(&region, &node, mCurRegion, mCurNode, pos, 0.0f)) {
                result = true;
                mGoalRegion = region;
                mGoalNode = node;
            }
        }
        if (!result) {
            if (manager->findNode(&region, &node, pos, 0.0f)) {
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

// solveWalkStep -- locate the node under `pos` and store it as the current node (mCurNode/mCurRegion)
bool CWalker::solveWalkStep(s32* outSeg, const ml::CVec3* pos, f32 clearanceA, f32 clearanceB) {
    if ((mFlags & FLAG_READY) && (mFlags & FLAG_HAS_NODES)) {
        CWalkGraph* manager = &sWalkGraph;
        manager->setWalkBox(clearanceA, clearanceB, *pos, mSpeed);
        OSSetGQR5(OS_GQR_TYPE_S16, 3);

        bool result = false;
        s32 region;
        if (mFlags & FLAG_PATH) {
            if (manager->resolveNodeAtPos(&region, outSeg,
                                          mCurRegion, mCurNode,
                                          pos, 0.5f)) {
                result = true;
                mCurRegion = region;
                mCurNode = *outSeg;
            }
        }
        if (!result) {
            if (manager->findNode(&region, outSeg, pos, 1.0f)) {
                result = true;
                mCurRegion = region;
                mCurNode = *outSeg;
            }
        }
        OSSetGQR5(OS_GQR_TYPE_S16, 0);
        return result;
    }
    return false;
}

// ------------------------------------------------------------------
// CWalkerNode methods
// ------------------------------------------------------------------

// attachScnNode -- attach to node pool
void CWalkerNode::attachScnNode(u32 index) {
    mNodes = sWalkerPool.getNodeBlock(index);
    mFlags |= FLAG_HAS_NODES;
    mNodeBlock = index;
}

// initScnDefaults -- initialize defaults
void CWalkerNode::initScnDefaults() {
    mFlags |= FLAG_READY;
    mNodeIdx = 0;
    mSegIdx = 0;
    mSegCount = 0;
    mSegPos = 0;
    mStep = 1;
    mShortcutSlack = 0x50;
    mSpeed = 0.0f;
    mLimit = 4;
    mStuck = 0;
}

// resetScnState -- clear/reset
void CWalkerNode::resetScnState() {
    mNodes = nullptr;
    mFlags = 0;
}
