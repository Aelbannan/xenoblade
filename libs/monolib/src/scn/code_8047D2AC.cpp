// Translation unit: monolib/src/scn/code_8047D2AC
//
// Two related scene classes sharing an identical 0x28-byte state block:
//   UnkClass_8047D2AC -- route/path follower state machine ("walker")
//   UnkClass_8047E064 -- setup/init wrapper
//
// All methods call the global scene manager at sUnkSceneMgrBlock
// (UnkClass_8047E110) and the node-pool manager at sWalkTableLocator
// (UnkClass_8047D02C).

#include <harness_catalog.h>
#include <types.h>
#include <revolution/MTX.h>
#include <revolution/OS.h>
#include <monolib/scn/UnkClass_8047CD0C.hpp>

#include <monolib/coli/code_804B59C8.hpp> // OSSetGQR5
#include <monolib/scn/UnkClass_8047D2AC.hpp>
#include <monolib/scn/UnkClass_8047E110.hpp>

// ------------------------------------------------------------------
// UnkClass_8047D2AC walker methods
// ------------------------------------------------------------------

// runWalkerTick -- one tick of the route follower: locate the graph nodes under
// `pos` and `target`, then write the direction to travel to `outDir`. Reuses the
// stored node path while it is still valid (mFlags bit 2; bit 3 = path through
// several regions) and searches a new one otherwise. Returns 0 when a direction
// was found, 1 when fetchWalkTarget supplied it, 2 when there is no route.
s32 UnkClass_8047D2AC::runWalkerTick(ml::CVec3* outDir, const ml::CVec3* pos, f32 clearanceA,
                                     f32 clearanceB, const ml::CVec3* target) {
    if ((mFlags & 1) && (mFlags & 2)) {
        UnkClass_8047E110* manager = &sUnkSceneMgrBlock;
        manager->setWalkBox(clearanceA, clearanceB, *pos, mSpeed);
        OSSetGQR5(OS_GQR_TYPE_S16, 3);

        s32 goalRegion;
        s32 region;
        s32 goalNode;
        s32 node;
        s32 found = 0;
        if (mFlags & 4) {
            if (manager->resolveNodeAtPos(&region, &node, mField18, mField14, pos, 0.5f) &&
                manager->resolveNodeAtPos(&goalRegion, &goalNode, mField1A, mField16, target, 0.5f)) {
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
            mField14 = node;
            mField16 = goalNode;
            mField18 = region;
            mField1A = goalRegion;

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

            if (mFlags & 4) {
                s32 valid = 1;
                if (mFlags & 8) {
                    if (mNodeIdx - mSegIdx >= mLimit) {
                        if (manager->compareRecords(region, mNodes[mSegIdx], mNodes[mSegIdx + 1])) {
                            mSegIdx++;
                            mFlags &= ~0xC;
                            mSegCount = 0;
                            mSegPos = 0;
                            mField1C = goalNode;
                            if (manager->findPathBfs(&mSegCount, &mNodes[mNodeIdx],
                                                     sWalkTableLocator.mStride - mNodeIdx, region,
                                                     node, mNodes[mSegIdx])) {
                                manager->computeWalkDirection(outDir, pos, node, mNodes[mNodeIdx]);
                                mStuck = 0;
                                mFlags |= 0xC;
                                return 0;
                            }
                            return 2;
                        }
                    } else {
                        mNodeIdx = 0;
                        mFlags &= ~0xC;
                        mSegIdx = 0;
                        mSegCount = 0;
                        mSegPos = 0;
                        mField1C = goalNode;
                        if (manager->findPathBidirectional(&mSegCount, mNodes, sWalkTableLocator.mStride,
                                                           node, goalNode)) {
                            manager->computeWalkDirection(outDir, pos, node, mNodes[0]);
                            mStuck = 0;
                            mFlags |= 4;
                            return 0;
                        }
                        return 2;
                    }
                }

                if (goalNode != mField1C) {
                    if (!manager->testPortalCrossing(target, goalNode, mField1C, 0.0f)) {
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
                                                            0.01f * mField12)) {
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
                        if (!(mFlags & 8)) {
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
            mField1C = goalNode;
            if (region == goalRegion) {
                if (manager->findPathBidirectional(&mSegCount, mNodes, sWalkTableLocator.mStride, node,
                                                   goalNode)) {
                    manager->computeWalkDirection(outDir, pos, node, mNodes[0]);
                    mFlags |= 4;
                    return 0;
                }
            }
            if (manager->queryWalkTable(&mNodeIdx, mNodes, region, node, goalRegion, goalNode)) {
                if (mNodeIdx < mLimit) {
                    mNodeIdx = 0;
                    if (manager->findPathBidirectional(&mSegCount, mNodes, sWalkTableLocator.mStride, node,
                                                       goalNode)) {
                        manager->computeWalkDirection(outDir, pos, node, mNodes[0]);
                        mFlags |= 4;
                        return 0;
                    }
                } else if (manager->findPathBfs(&mSegCount, &mNodes[mNodeIdx],
                                                sWalkTableLocator.mStride - mNodeIdx, region, node,
                                                mNodes[0])) {
                    manager->computeWalkDirection(outDir, pos, node, mNodes[mNodeIdx]);
                    mFlags |= 0xC;
                    return 0;
                }
            }
        } else {
            mFlags &= ~0xC;
        }
    }
    outDir->x = 0.0f;
    outDir->y = 0.0f;
    outDir->z = 0.0f;
    return 2;
}

// findWalkRoute -- locate the node, search the walk graph and return the contact position
s32 UnkClass_8047D2AC::findWalkRoute(ml::CVec3* out, const ml::CVec3* pos, const void* target,
                                      f32 range, f32 clearanceA, f32 clearanceB) {
    s32 local;
    if (solveWalkStep(&local, pos, clearanceA, clearanceB)) {
        UnkClass_8047E110* manager = &sUnkSceneMgrBlock;
        manager->rebuildWalkBox(pos, (const ml::CVec3*)target, range);
        if (manager->searchWalkGraph(local)) {
            *out = manager->contactPos;
            return 1;
        }
    }
    return 0;
}

// updateWalker -- locate the node, then step (stepMode) or search the walk graph
s32 UnkClass_8047D2AC::updateWalker(const ml::CVec3* pos, const ml::CVec3* target, f32 clearanceA,
                                     f32 clearanceB, u32 stepMode) {
    s32 local;
    if (solveWalkStep(&local, pos, clearanceA, clearanceB)) {
        UnkClass_8047E110* manager = &sUnkSceneMgrBlock;
        if (manager->isNodeBlocked(local)) {
            return 0;
        }
        if (stepMode) {
            manager->setWalkBoxBounds(pos, target);
            return manager->stepWalker(local);
        }
        manager->setWalkBoxCenter(target);
        return manager->searchWalkGraph(local);
    }
    return 0;
}

// dispatchScnCommand -- solveWalkStep without the node result
s32 UnkClass_8047D2AC::dispatchScnCommand(const ml::CVec3* pos, f32 clearanceA, f32 clearanceB) {
    s32 local;
    return solveWalkStep(&local, pos, clearanceA, clearanceB);
}

// solveWalkPair -- locate the node under `pos` and store it as the goal node (mField16/mField1A)
s32 UnkClass_8047D2AC::solveWalkPair(const ml::CVec3* pos, f32 clearanceA, f32 clearanceB) {
    if ((mFlags & 1) && (mFlags & 2)) {
        UnkClass_8047E110* manager = &sUnkSceneMgrBlock;
        manager->setWalkBox(clearanceA, clearanceB, *pos, mSpeed);
        OSSetGQR5(OS_GQR_TYPE_S16, 3);

        s32 result = 0;
        s32 region;
        s32 node;
        if (mFlags & 4) {
            if (manager->resolveNodeAtPos(&region, &node, mField18, mField14, pos, 0.0f)) {
                result = 1;
                mField1A = region;
                mField16 = node;
            }
        }
        if (!result) {
            if (manager->findNode(&region, &node, pos, 0.0f)) {
                result = 1;
                mField1A = region;
                mField16 = node;
            }
        }
        OSSetGQR5(OS_GQR_TYPE_S16, 0);
        return result;
    }
    return 0;
}

// solveWalkStep -- locate the node under `pos` and store it as the current node (mField14/mField18)
s32 UnkClass_8047D2AC::solveWalkStep(s32* outSeg, const ml::CVec3* pos, f32 clearanceA, f32 clearanceB) {
    if ((mFlags & 1) && (mFlags & 2)) {
        UnkClass_8047E110* manager = &sUnkSceneMgrBlock;
        manager->setWalkBox(clearanceA, clearanceB, *pos, mSpeed);
        OSSetGQR5(OS_GQR_TYPE_S16, 3);

        s32 result = 0;
        s32 localA;
        if (mFlags & 4) {
            if (manager->resolveNodeAtPos(&localA, outSeg,
                                          mField18, mField14,
                                          pos, 0.5f)) {
                result = 1;
                mField18 = localA;
                mField14 = *outSeg;
            }
        }
        if (!result) {
            if (manager->findNode(&localA, outSeg, pos, 1.0f)) {
                result = 1;
                mField18 = localA;
                mField14 = *outSeg;
            }
        }
        OSSetGQR5(OS_GQR_TYPE_S16, 0);
        return result;
    }
    return 0;
}

// ------------------------------------------------------------------
// UnkClass_8047E064 methods
// ------------------------------------------------------------------

// attachScnNode -- attach to node pool
void UnkClass_8047E064::attachScnNode(u32 index) {
    mNodes = sWalkTableLocator.getNodeBlock(index);
    mFlags |= 2;
    mField1E = index;
}

// initScnDefaults -- initialize defaults
void UnkClass_8047E064::initScnDefaults() {
    mFlags |= 1;
    mNodeIdx = 0;
    mSegIdx = 0;
    mSegCount = 0;
    mSegPos = 0;
    mStep = 1;
    mField12 = 0x50;
    mSpeed = 0.0f;
    mLimit = 4;
    mStuck = 0;
}

// resetScnState -- clear/reset
void UnkClass_8047E064::resetScnState() {
    mNodes = 0;
    mFlags = 0;
}
