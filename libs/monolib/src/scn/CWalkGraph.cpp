// The walk graph: regions of quantised nodes joined by links, the searches over
// them and the tests that let a walker cut straight across nodes.

#include <monolib/scn/CWalkGraph.hpp>
#include <monolib/math/CVec3.hpp>
#include <revolution/os/OSFastCast.h>
#include <math.h>
#include <string.h>
#include <monolib/scn/CScnItemCameraNw4r.hpp>
#include <monolib/scn/CWalkerSet.hpp>
#include <monolib/coli/ColiQueryState.hpp>

using ml::CVec3;

static inline void setWalkRect(CVec3& min, CVec3& max, const WalkNode& node) {
    min.x = 0.5f * (f32)(node.x);
    max.x = min.x + 0.5f * (f32)(node.width + 1);
    min.z = 0.5f * (f32)(node.z);
    max.z = min.z + 0.5f * (f32)(node.depth + 1);
}

CWalkGraph sWalkGraph;

// Takes over the graph data of a map: its offsets become pointers.
void CWalkGraph::init(WalkGraphHeader* desc) {
    mHeader = desc;
    mNodes = (WalkNode*)((u32)desc + desc->offNodes);
    mRegions = (WalkRegion*)((u32)desc + desc->offRegions);
    mLinks = (WalkLink*)((u32)desc + desc->offLinks);
    field_0x10 = (u32)desc + desc->offField24;
    mEdges = (u16*)((u32)desc + desc->offEdges);
    mRegionSize = desc->regionSize;
    mVertClearance = mBaseVertClearance = 1.0f + desc->vertClearanceMargin;
    const WalkRegionTree* ref = (const WalkRegionTree*)((u32)desc + desc->offRegionTree);
    mRegionTree = ref;
    mKdNodes = (const WalkKdNode*)((u32)desc + ref->offNodes);
    mKdSlots = (const WalkKdSlot*)((u32)desc + ref->offSlots);
    mCallback = nullptr;
}

// Index of the walk region under `pos`, or -1: check
// the area bounds, then walk the kd-tree of cell grids down to a leaf and
// search the region list of the cell for one whose square holds `pos`.
s32 CWalkGraph::findRegion(const ml::CVec3* pos)
{
    const WalkRegionTree& tree = *mRegionTree;
    if (tree.maxX >= pos->x && pos->x >= tree.minX && tree.maxZ >= pos->z && pos->z >= tree.minZ) {
        const WalkKdNode* node = mKdNodes;
        const u16* lists = &mEdges[tree.listBase];
        for (;;) {
            const WalkKdSlot& scale = mKdSlots[node->scaleSlot];
            const WalkKdSlot& origin = mKdSlots[node->originSlot];
            s32 ix = (pos->x - origin.getX()) * scale.getX();
            s32 iz = (pos->z - origin.getZ()) * scale.getZ();
            if (ix < 0 || ix >= node->cellsX)
                return -1;
            if (iz < 0 || iz >= node->cellsZ)
                return -1;
            s32 cell = ix * node->cellsZ + iz;
            u16 child = lists[node->edgeBase + cell];
            if (node->mask & (1 << cell)) {
                // leaf: a counted region list
                const u16* p = &lists[child + 1];
                s32 count = lists[child];
                for (s32 k = 0; k < count; k++, p++) {
                    const WalkRegion& region = mRegions[*p];
                    f32 x = __OSs16tof32((s16*)&region.x); // GQR5 dequantized
                    f32 z = __OSs16tof32((s16*)&region.z);
                    if (x + mRegionSize > pos->x && x <= pos->x
                        && z + mRegionSize > pos->z && z <= pos->z)
                        return *p;
                }
                return -1;
            }
            if (child == 0)
                break;
            node = &mKdNodes[child];
        }
        return -1;
    }
    return -1;
}

// The usable node of region `index` nearest in height to `pos`, or -1. Nodes under `pos` come before those
// only `clearance` away from it.
s32 CWalkGraph::findClosestNode(const ml::CVec3* pos,
    s32 index, f32 clearance) {
    f32 bestDist = 100000.0f;
    f32 loX = pos->x - clearance;
    f32 loZ = pos->z - clearance;
    f32 hiX = pos->x + clearance;
    f32 hiZ = pos->z + clearance;
    const WalkRegion& region = mRegions[index];
    s32 base = region.nodeBase;
    s32 count = region.nodeCount;
    const WalkNode* node = &mNodes[base];
    s32 best = -1;
    s32 noInside = 1;
    s32 noOutside = 1;
    s32 noPreferred = 1;
    for (s32 i = 0; i < count; i++, node++) {
        if (!isNodeUsable(node))
            continue;
        u32 flags = this->mFlags;
        f32 minX = 0.5f * node->x;
        f32 minZ = 0.5f * node->z;
        if (!(hiX >= minX && hiZ >= minZ))
            continue;
        f32 maxX = 0.5f * (node->x + node->width + 1);
        f32 maxZ = 0.5f * (node->z + node->depth + 1);
        if (!(loX < maxX && loZ < maxZ))
            continue;
        f32 dy = ml::math::abs(pos->y - node->y);
        if (!(dy < mVertClearance))
            continue;
        if (pos->x >= minX && pos->z >= minZ && pos->x < maxX && pos->z < maxZ) {
            // inside the node: beats every candidate found in the margin
            if (noInside) {
                bestDist = dy;
                best = i + base;
                noInside = 0;
                noOutside = 0;
                if ((flags & FLAG_PREFER_BIT2) && (node->flags & WalkNode::FLAG_BIT2))
                    noPreferred = 0;
                continue;
            }
            if (flags & FLAG_PREFER_BIT2) {
                if (node->flags & WalkNode::FLAG_BIT2) {
                    if (noPreferred) {
                        bestDist = dy;
                        best = i + base;
                        noPreferred = 0;
                        continue;
                    }
                } else if (!noPreferred) {
                    continue;
                }
            }
            if (dy < bestDist) {
                bestDist = dy;
                best = i + base;
            }
        } else if (noInside) {
            // only within the clearance margin
            if (noOutside) {
                bestDist = dy;
                best = i + base;
                noOutside = 0;
            } else if (dy < bestDist) {
                best = i + base;
                bestDist = dy;
            }
        }
    }
    return best;
}

// The region and the closest node at `pos`; true when both exist.
bool CWalkGraph::findNode(s32* outRegion, s32* outNode, const ml::CVec3* pos, f32 clearance) {
    s32 region = findRegion(pos);
    *outRegion = region;
    if (region != -1) {
        s32 node = findClosestNode(pos, region, clearance);
        *outNode = node;
        if (node != -1)
            return true;
    }
    return false;
}

// The node under `pos` for a walker who was in node `idx` of `region`. That node
// itself when `pos` lies in its cell, otherwise a usable neighbour whose cell
// holds `pos`: a step node only within the height limits, another one only when
// `pos` lies strictly inside. The cell tests of steps allow `clearance` of slack;
// the vertical gap may be up to vertClearance.
bool CWalkGraph::resolveNodeAtPos(s32* outRegion, s32* outNode, s32 region, s32 idx, const ml::CVec3* pos,
    f32 clearance) {
    const WalkNode& node = mNodes[idx];
    f32 x1 = pos->x + clearance;
    f32 z1 = pos->z + clearance;
    f32 x0 = pos->x - clearance;
    f32 z0 = pos->z - clearance;
    f32 minX = 0.5f * (f32)node.x;
    f32 minZ = 0.5f * (f32)node.z;
    f32 maxX = 0.5f * (f32)(node.x + node.width + 1);
    f32 maxZ = 0.5f * (f32)(node.z + node.depth + 1);
    bool nearby = false;
    if (x1 >= minX && z1 >= minZ && x0 <= maxX && z0 <= maxZ
        && (f32)ml::math::fabs(pos->y - node.y) <= mVertClearance) {
        if ((node.flags & WalkNode::FLAG_STEP) && (mFlags & FLAG_ALLOW_STEPS)) {
            *outRegion = region;
            *outNode = idx;
            return true;
        }
        nearby = true;
    }
    if (pos->x >= minX && pos->z >= minZ && pos->x <= maxX && pos->z <= maxZ
        && (f32)ml::math::fabs(pos->y - node.y) <= mVertClearance) {
        *outRegion = region;
        *outNode = idx;
        return true;
    }

    s32 found = -1;
    u16 count = getEdge(node.edgeOffset);
    const u16* p = &getEdge(node.edgeOffset + 1);
    for (s32 k = 0; k < count; k++, p++) {
        const WalkNode& next = mNodes[*p];
        if (!isNodeUsable(&next))
            continue;
        f32 nextMinX = 0.5f * (f32)next.x;
        f32 nextMinZ = 0.5f * (f32)next.z;
        if (x1 >= nextMinX && z1 >= nextMinZ) {
            f32 nextMaxX = 0.5f * (f32)(next.x + next.width + 1);
            f32 nextMaxZ = 0.5f * (f32)(next.z + next.depth + 1);
            if (x0 <= nextMaxX && z0 <= nextMaxZ) {
                f32 dy = ml::math::abs(pos->y - next.y);
                if (!(dy <= mVertClearance))
                    continue;
                if (next.flags & WalkNode::FLAG_STEP) {
                    // step node: only while steps are allowed, and within the
                    // height limits
                    if (mFlags & FLAG_ALLOW_STEPS) {
                        if (next.y < node.y) {
                            if (mHeightLimit[0] < node.y - next.y)
                                continue;
                        } else if (next.y > node.y) {
                            if (mHeightLimit[1] < next.y - node.y)
                                continue;
                        }
                        found = *p;
                        break;
                    }
                } else if (pos->x >= nextMinX && pos->z >= nextMinZ
                           && pos->x <= nextMaxX && pos->z <= nextMaxZ) {
                    found = *p;
                    break;
                }
            }
        }
    }
    if (found != -1) {
        s32 hit = findRegion(pos);
        *outRegion = hit;
        if (hit != -1) {
            *outNode = found;
            return true;
        }
    } else if (nearby) {
        *outRegion = region;
        *outNode = idx;
        return true;
    }
    return false;
}

// Writes the links out of a region that can be reached from `startNode` to `out`
// and returns their number. Links of the same side can be reached from each
// other, so the side of the first link found decides. When no link starts at
// `startNode` itself, a breadth-first search inside the region finds the nearest node
// with one. `backward`: the walker comes from the links to `startNode`.
s32 CWalkGraph::collectReachableLinks(u16* out, s32 regionIdx, s32 startNode, s32 backward)
{
    const u16* fr;
    u16* dst;
    u16 id;
    u16* frontier;
    u16* other;
    u32 bit;
    const WalkRegion& region = mRegions[regionIdx];
    const u16 count = getEdge(region.getLinkList());
    const u16* list = &getEdge(region.getLinkList()) + 1;
    if (mNodes[startNode].flags & WalkNode::FLAG_LINK) {
        // the side group of the link that reaches `startNode`
        s32 group;
        s32 found = 0;
        for (s32 i = 0; i < count; i++) {
            if (startNode == mLinks[list[i]].node[0]) {
                group = mLinks[list[i]].side[0];
                break;
            }
            if (startNode == mLinks[list[i]].node[1]) {
                group = mLinks[list[i]].side[1];
                break;
            }
        }
        // keep the links that leave the region on that side
        for (s32 i = 0; i < count; i++) {
            if (regionIdx == mLinks[list[i]].region[0]) {
                if (group == mLinks[list[i]].side[0])
                    out[found++] = list[i];
            } else if (group == mLinks[list[i]].side[1]) {
                out[found++] = list[i];
            }
        }
        return found;
    }
    // breadth-first from startNode, inside the region, to the first linked node
    other = out + region.nodeCount;
    u32* bits = Coli_GetWorkArea();
    memset(bits, 0, ((region.nodeCount >> 5) + 1) * 4);
    frontier = out;
    frontier[0] = startNode;
    s32 frontierCount = 1;
    bits[(startNode - region.nodeBase) >> 5] |= 1 << ((startNode - region.nodeBase) & 31);
    while (frontierCount != 0) {
        fr = frontier;
        dst = other;
        s32 n = frontierCount;
        frontierCount = 0;
        for (s32 i = 0; i < n; i++) {
            const WalkNode& from = mNodes[*fr];
            u16 ecnt = getEdge(from.edgeOffset);
            const u16* ep = &getEdge(from.edgeOffset + 1);
            for (s32 k = 0; k < ecnt; k++, ep++) {
                id = *ep;
                s32 c = id - region.nodeBase;
                if (c < 0 || c >= region.nodeCount)
                    continue;
                u32* word = &bits[c >> 5];
                bit = 1 << (c & 31);
                if (bit & *word)
                    continue;
                const WalkNode& next = mNodes[id];
                if (!canEnterNode(&next, *fr, backward))
                    continue;
                if (next.flags & WalkNode::FLAG_LINK) {
                    s32 node = id;
                    // the side group of the link that reaches `node`
                    s32 group;
                    s32 found = 0;
                    for (s32 i = 0; i < count; i++) {
                        if (node == mLinks[list[i]].node[0]) {
                            group = mLinks[list[i]].side[0];
                            break;
                        }
                        if (node == mLinks[list[i]].node[1]) {
                            group = mLinks[list[i]].side[1];
                            break;
                        }
                    }
                    // keep the links that leave the region on that side
                    for (s32 i = 0; i < count; i++) {
                        if (regionIdx == mLinks[list[i]].region[0]) {
                            if (group == mLinks[list[i]].side[0])
                                out[found++] = list[i];
                        } else if (group == mLinks[list[i]].side[1]) {
                            out[found++] = list[i];
                        }
                    }
                    return found;
                }
                *dst++ = id;
                frontierCount++;
                *word |= bit;
            }
            fr++;
        }
        u16* t = frontier;
        frontier = other;
        other = t;
    }
    return 0;
}

// A walker in node `from` may go on to `node`. For a step node its other neighbour
// decides: the climb or fall to it must be within the height limits. With `backward`
// the search runs from the goal, so the walker goes the other way and climbs where
// the search falls.
bool CWalkGraph::canEnterNode(const WalkNode* node,
    s32 from, s32 backward) {
    u32 flags = this->mFlags;
    u16 nodeFlags;
    if (flags & FLAG_ALLOW_STEPS) {
        nodeFlags = node->flags;
        if (nodeFlags & WalkNode::FLAG_STEP) {
            // a step: compare the height of its other neighbour
            u16 count = getEdge(node->edgeOffset);
            const u16* p = &getEdge(node->edgeOffset + 1);
            for (s32 k = 0; k < count; k++, p++) {
                u16 n = *p;
                if (n == from)
                    continue;
                if (mNodes[from].y < mNodes[n].y) {
                    if (mHeightLimit[backward == 0] >= mNodes[n].y - mNodes[from].y)
                        return true;
                } else if (mNodes[from].y > mNodes[n].y) {
                    if (mHeightLimit[backward] >= mNodes[from].y - mNodes[n].y)
                        return true;
                } else {
                    return true;
                }
                return false;
            }
            return false;
        }
    } else {
        nodeFlags = node->flags;
        if (nodeFlags & WalkNode::FLAG_STEP)
            return false;
    }
    if (!(flags & FLAG_USE_BIT2) && (nodeFlags & WalkNode::FLAG_BIT2))
        return false;
    return true;
}

// Writes the path through link `meetLink`, where the two fronts of findLinkPath
// met, to `out`: from there one link at a time towards each end, always to a
// link of the same front with a smaller distance. Returns the length, or 0 when
// the path would not fit into a route.
s32 CWalkGraph::writeLinkPath(u16* out, s32 meetLink, s32 depth)
{
    u16* dist = mLinkDist;
    u32* bits = Coli_GetWorkArea();
    s32 len[2];
    u16 limit[2];
    s32 mid;
    if (dist[meetLink] & FRONT_START) {
        len[0] = mid = depth - 1;
        len[1] = depth;
        limit[0] = dist[meetLink] & FRONT_DISTANCE;
        limit[1] = (dist[meetLink] & FRONT_DISTANCE) + 1;
    } else {
        len[0] = mid = depth + 1;
        len[1] = depth - 1;
        limit[1] = dist[meetLink] & FRONT_DISTANCE;
        limit[0] = limit[1] + 2;
    }
    if (len[0] + len[1] + 1 >= sWalkerPool.mStride)
        return 0;

    out[mid] = meetLink;
    for (s32 half = 0; half < 2; half++) {
        u16 phase;
        s32 link = meetLink;
        u16 best = limit[half];
        s32 step;
        if (half == 0) {
            phase = FRONT_START;
            step = -1;
        } else {
            step = 1;
            phase = FRONT_GOAL;
        }
        s32 count = len[half];
        s32 pos = mid + step;
        for (s32 i = 0; i < count; i++, pos += step) {
            const WalkLink& rec = mLinks[link];
            for (s32 axis = 0; axis < 2; axis++) {
                const WalkRegion& region = mRegions[rec.region[axis]];
                s32 grp = rec.side[axis];
                u16 linkCount = getEdge(region.getLinkList());
                const u16* p = &getEdge(region.getLinkList() + 1);
                for (s32 k = 0; k < linkCount; k++, p++) {
                    const u16& id = *p;
                    if (id == link)
                        continue;
                    // the side of the neighbour facing this region
                    if (grp != mLinks[id].side[mLinks[id].region[0] != rec.region[axis]])
                        continue;
                    if (!(bits[id >> 5] & (1 << (id & 31))))
                        continue;
                    u16 mark = dist[id];
                    if (!(phase & mark))
                        continue;
                    u16 d = mark & FRONT_DISTANCE;
                    if (d < best) {
                        out[pos] = id;
                        best = d;
                        axis = 10;
                        link = id;
                        break;
                    }
                }
            }
        }
    }
    return len[0] + len[1] + 1;
}

// The centre of a node's cell, at the node's height. Retail's linker dropped
// the out-of-line copy: it is why 0.25 comes before computeWalkDirection's 0.0 in .sdata2.
void CWalkGraph::getNodeCenter(ml::CVec3* out, const WalkNode* node) {
    out->x = 0.5f * (f32)node->x + 0.25f * (f32)(node->width + 1);
    out->z = 0.5f * (f32)node->z + 0.25f * (f32)(node->depth + 1);
    out->y = node->y;
}

// Unit direction (in the xz plane) from `pos` toward
// node `to`, coming from node `from`. When the two nodes are linked the
// target is the middle of the edge their cells share, moved to the far cell's
// side once `pos` already lies within that edge's span; otherwise it is the
// centre of `to`.
void CWalkGraph::computeWalkDirection(ml::CVec3* out,
    const ml::CVec3* pos, s32 from, s32 to) {
    CVec3 target;
    CVec3 fromMax;
    CVec3 toMax;
    CVec3 fromMin;
    CVec3 toMin;
    f32 hiX, loX; // the span both cells share, per axis
    f32 hiZ, loZ;
    const WalkNode& a = mNodes[from];
    const WalkNode& b = mNodes[to];
    setWalkRect(toMin, toMax, b);

    if (isLinked(a, to)) {
        setWalkRect(fromMin, fromMax, a);
        target.y = 0.5f * (a.y + b.y);
        if (fromMax.x == toMin.x) {
            if (fromMax.z < toMax.z)
                hiZ = fromMax.z;
            else
                hiZ = toMax.z;
            if (fromMin.z > toMin.z)
                loZ = fromMin.z;
            else
                loZ = toMin.z;
            target.z = 0.5f * (hiZ + loZ);
            if (loZ < pos->z && hiZ > pos->z)
                target.x = toMax.x;
            else
                target.x = fromMax.x;
        } else if (toMax.x == fromMin.x) {
            if (fromMax.z < toMax.z)
                hiZ = fromMax.z;
            else
                hiZ = toMax.z;
            if (fromMin.z > toMin.z)
                loZ = fromMin.z;
            else
                loZ = toMin.z;
            target.z = 0.5f * (hiZ + loZ);
            if (loZ < pos->z && hiZ > pos->z)
                target.x = toMin.x;
            else
                target.x = toMax.x;
        } else if (fromMax.z == toMin.z) {
            if (fromMax.x < toMax.x)
                hiX = fromMax.x;
            else
                hiX = toMax.x;
            if (fromMin.x > toMin.x)
                loX = fromMin.x;
            else
                loX = toMin.x;
            target.x = 0.5f * (hiX + loX);
            if (loX < pos->x && hiX > pos->x)
                target.z = toMax.z;
            else
                target.z = fromMax.z;
        } else if (toMax.z == fromMin.z) {
            if (fromMax.x < toMax.x)
                hiX = fromMax.x;
            else
                hiX = toMax.x;
            if (fromMin.x > toMin.x)
                loX = fromMin.x;
            else
                loX = toMin.x;
            target.x = 0.5f * (hiX + loX);
            if (loX < pos->x && hiX > pos->x)
                target.z = toMin.z;
            else
                target.z = toMax.z;
        } else {
            target.x = 0.5f * (toMax.x + toMin.x);
            target.z = 0.5f * (toMax.z + toMin.z);
        }
    } else {
        target.x = 0.5f * (toMax.x + toMin.x);
        target.z = 0.5f * (toMax.z + toMin.z);
    }

    out->set(target.x - pos->x, 0.0f, target.z - pos->z);
    if (out->x || out->z)
        out->normalizeSub();
    else
        out->set(0.0f, 0.0f, 0.0f);
}

// The direction down from step node `idx` when it lies at least 2.0 above node
// `idx2`; returns 0 when it does not.
s32 CWalkGraph::getStepDir(ml::CVec3* out, s32 idx, s32 idx2)
{
    const WalkNode& node = mNodes[idx];

    if ((mFlags & FLAG_ALLOW_STEPS) && (node.flags & WalkNode::FLAG_STEP) && node.y - mNodes[idx2].y >= 2.0f) {
        s32 sel = (node.flags >> 12) & 0xF;
        // name-guess: the four horizontal directions a step node can face
        static const CVec3 sWalkDirs[4] = {
            CVec3(0.0f, 0.0f, -1.0f),
            CVec3(0.0f, 0.0f, 1.0f),
            CVec3(-1.0f, 0.0f, 0.0f),
            CVec3(1.0f, 0.0f, 0.0f),
        };
        CVec3& result = *out;
        const CVec3& dir = sWalkDirs[sel];
        result = dir;
        return 1;
    }
    return 0;
}

// Searches the shortest way over the links between two lists of them in linkLists:
// `count1` links at the start, then `count2` at the goal. Both fronts grow by one
// link per pass, from side to side of the regions, and carry their distance in
// linkDist. Where they meet, writeLinkPath writes the path. Returns its length, or
// 0 when either front has nowhere left to go.
s32 CWalkGraph::findLinkPath(u16* out, s32 count1, s32 count2)
{
    u16* dist = mLinkDist;
    u32* bits = Coli_GetWorkArea();
    u32 entries = mHeader->linkCount;
    u16* cur = mLinkLists;
    u16* next = cur + ((entries >> 1) + 10);
    s32 i;
    s32 n;
    s32 depth;
    memset(bits, 0, ((entries >> 5) + 1) * 4);

    for (i = 0; i < count1; i++) {
        bits[cur[i] >> 5] |= 1 << (cur[i] & 31);
        dist[cur[i]] = FRONT_START;
    }
    n = count1 + count2;
    for (i = count1; i < n; i++) {
        bits[cur[i] >> 5] |= 1 << (cur[i] & 31);
        dist[cur[i]] = FRONT_GOAL;
    }

    depth = 1;
    while (n != 0) {
        s32 count = n;
        s32 phases = 0;
        n = 0;
        for (s32 j = 0; j < count; j++) {
            const WalkLink& rec = mLinks[cur[j]];
            for (s32 axis = 0; axis < 2; axis++) {
                s32 grp = rec.side[axis];
                const WalkRegion& region = mRegions[rec.region[axis]];
                u16 linkCount = getEdge(region.getLinkList());
                const u16* p = &getEdge(region.getLinkList() + 1);
                for (s32 k = 0; k < linkCount; k++, p++) {
                    const u16& id = *p;
                    const WalkLink& link = mLinks[id];
                    // the side of the neighbour facing this region
                    if (grp != link.side[rec.region[axis] != link.region[0]])
                        continue;
                    if (!(bits[id >> 5] & (1 << (id & 31)))) {
                        bits[id >> 5] |= 1 << (id & 31);
                        n++;
                        next[n - 1] = *p;
                        dist[*p] = dist[cur[j]] + 1;
                        phases |= dist[*p];
                    } else if (dist[id] & FRONT_START) {
                        if (!(dist[cur[j]] & FRONT_START))
                            return writeLinkPath(out, cur[j], depth);
                    } else if (dist[cur[j]] & FRONT_START) {
                        return writeLinkPath(out, cur[j], depth);
                    }
                }
            }
        }
        // both fronts must still be growing
        if ((phases & (FRONT_START | FRONT_GOAL)) == (FRONT_START | FRONT_GOAL)) {
            u16* swap = cur;
            cur = next;
            next = swap;
            depth++;
        } else {
            return 0;
        }
    }
    return 0;
}

// The links to walk through from a node to a node of another region: `outPath`, their
// number goes to `outCount`. Returns 0 when there is no way.
s32 CWalkGraph::findRegionPath(u16* outCount, u16* outPath, s32 startRegion, s32 startNode,
    s32 goalRegion, s32 goalNode) {
    mLinkDist = sWalkerPool.mWorkTable;
    mLinkLists = mLinkDist + mHeader->linkCount;
    u32 count1 = collectReachableLinks(mLinkLists, startRegion, startNode, 0);
    if (count1 == 0)
        return 0;
    s32 count2 = collectReachableLinks(mLinkLists + count1, goalRegion, goalNode, 1);
    if (count2 == 0)
        return 0;
    if (areLinkListsDisjoint(outPath, count1, count2)) {
        u16 length = findLinkPath(outPath, count1, count2);
        *outCount = length;
        if (length == 0)
            return 0;
    } else {
        *outCount = 1;
    }
    return 1;
}

// Writes the path found by findPathBidirectional. `from` and `to` are the
// neighbours where the two fronts met: the one of the start goes to
// out[end - 1] and the path is walked back from there through nodes with a smaller
// distance; the one of the goal goes to out[end] and is walked on through nodes
// still at 10000 or more. Returns the length.
s32 CWalkGraph::writeNodePath(u16* out, u16* dist,
    const u32* bits, s32, s32, s32 from, s32 to, s32 depth) {
    s32 back;
    s32 fwd;
    s32 end;
    if (dist[from] >= 10000) {
        back = to;
        fwd = from;
        end = depth + 1;
    } else {
        back = from;
        fwd = to;
        end = depth;
    }
    s32 last = end - 1;
    out[last] = back;
    for (s32 i = end - 2; i >= 0; i--) {
        const WalkNode& node = mNodes[back];
        u32 d = dist[back];
        u16 count = getEdge(node.edgeOffset);
        const u16* p = &getEdge(node.edgeOffset + 1);
        for (s32 k = 0; k < count; k++, p++) {
            if (bits[*p >> 5] & (1 << (*p & 31))) {
                if (dist[*p] < d) {
                    out[i] = *p;
                    back = *p;
                    break;
                }
            }
        }
    }
    out[end] = fwd;
    for (s32 i = 1; i < depth; i++) {
        const WalkNode& node = mNodes[fwd];
        u32 d = dist[fwd];
        u16 count = getEdge(node.edgeOffset);
        const u16* p = &getEdge(node.edgeOffset + 1);
        for (s32 k = 0; k < count; k++, p++) {
            if (bits[*p >> 5] & (1 << (*p & 31))) {
                if (dist[*p] < d && dist[*p] >= 10000) {
                    out[end + i] = *p;
                    fwd = *p;
                    break;
                }
            }
        }
    }
    return end + depth;
}

// Writes the way from node `start` back to where the search began: `count` times the
// first visited neighbour in the region with a smaller distance.
void CWalkGraph::tracePathBack(u16* out, const u16* dist,
    const u32* bits, s32 start, s32 count, const WalkRegion& region) {
    for (s32 i = 0; i < count; out++, i++) {
        s32 base = region.nodeBase;
        const u16 startDist = dist[start - base];
        u16 cnt = getEdge(mNodes[start].edgeOffset);
        const u16* p = &getEdge(mNodes[start].edgeOffset + 1);
        for (s32 k = 0; k < cnt; k++, p++) {
            s32 d = *p - base;
            if (d >= 0 && d < region.nodeCount && (bits[d >> 5] & (1 << (d & 31))) && dist[d] < startDist) {
                *out = *p;
                start = *p;
                break;
            }
        }
    }
}

// The path from `node` to link `linkIdx` inside a region, ending with the node on the
// other side of the link. The search runs backwards from the link. Returns 0
// when there is no way or it has `limit` nodes or more.
s32 CWalkGraph::findPathToLink(u16* outCount, u16* outPath, s32 limit, s32 regionIdx, s32 node, s32 linkIdx) {
    const u16* fr;
    u16* dst;
    u16 start;
    s32 otherEnd;
    u32 bit;
    if (regionIdx == mLinks[linkIdx].region[0]) {
        start = mLinks[linkIdx].node[0];
        otherEnd = 1;
    } else {
        start = mLinks[linkIdx].node[1];
        otherEnd = 0;
    }
    if (start == node) {
        *outCount = 1;
        *outPath = mLinks[linkIdx].node[otherEnd];
        return 1;
    }
    const WalkRegion& region = mRegions[regionIdx];
    u16* dist = sWalkerPool.mWorkTable;
    s32 span = region.nodeCount;
    u16* frontierA = dist + span;
    u32* bits = Coli_GetWorkArea();
    memset(bits, 0, ((region.nodeCount >> 5) + 1) * 4);
    u16* frontierB = frontierA + span;
    u16* frontier = frontierA;
    u16* other = frontierB;
    frontier[0] = start;
    dist[start - region.nodeBase] = 0;
    bits[(start - region.nodeBase) >> 5] |= 1 << ((start - region.nodeBase) & 31);
    s32 frontierCount = 1;
    s32 depth = 1;
    while (frontierCount != 0) {
        fr = frontier;
        dst = other;
        s32 n = frontierCount;
        frontierCount = 0;
        for (s32 i = 0; i < n; i++) {
            const WalkNode& from = mNodes[*fr];
            u16 ecnt = getEdge(from.edgeOffset);
            const u16* ep = &getEdge(from.edgeOffset + 1);
            for (s32 k = 0; k < ecnt; k++, ep++) {
                s32 c = *ep - region.nodeBase;
                if (c < 0 || c >= region.nodeCount)
                    continue;
                bit = 1 << (c & 31);
                if (bits[c >> 5] & bit)
                    continue;
                if (!canEnterNode(&mNodes[*ep], *fr, 1))
                    continue;
                dist[c] = depth;
                if (*ep == node) {
                    if (depth + 1 < limit) {
                        tracePathBack(outPath, dist, bits, node, depth, region);
                        outPath[depth] = mLinks[linkIdx].node[otherEnd];
                        *outCount = depth + 1;
                        return 1;
                    }
                    return 0;
                }
                *dst++ = *ep;
                frontierCount++;
                bits[c >> 5] |= bit;
            }
            fr++;
        }
        u16* t = frontier;
        frontier = other;
        other = t;
        depth++;
    }
    return 0;
}

// The path from node `start` to node `goal`; its length goes to `outCount`. The search
// grows from both ends, with distances from 0 at the start and from 10000 at the
// goal, until the two fronts meet. Returns 0 when there is no way or the path
// would reach `limit`.
s32 CWalkGraph::findPathBidirectional(u16* outCount, u16* outPath, s32 limit, s32 start, s32 goal) {
    u16* dist;
    u32* bits;
    s32 n;
    u16* cur;
    u16* next;
    u32 cap;
    u32 total = mHeader->nodeCount;
    cap = total >> 1;
    if (total < 500)
        cap = total;
    cur = sWalkerPool.mWorkTable;
    next = cur + cap;
    dist = next + cap;
    bits = Coli_GetWorkArea();
    memset(bits, 0, ((mHeader->nodeCount >> 5) + 1) * 4);
    bits[goal >> 5] |= 1 << (goal & 31);
    bits[start >> 5] |= 1 << (start & 31);
    cur[0] = start;
    cur[1] = goal;
    dist[start] = 0;
    dist[goal] = 10000;

    n = 2;
    s32 depth = 1;
    while (n != 0) {
        s32 count = n;
        n = 0;
        s32 addedGoal = 0;
        s32 addedStart = 0;
        for (s32 j = 0; j < count; j++) {
            const WalkNode& node = mNodes[cur[j]];
            s32 d = dist[cur[j]] + 1;
            u16 edgeCount = getEdge(node.edgeOffset);
            const u16* p = &getEdge(node.edgeOffset + 1);
            if (d >= 10000) {
                // backward front: meets nodes below 10000
                for (s32 k = 0; k < edgeCount; k++, p++) {
                    const u16& id = *p;
                    if (!(bits[id >> 5] & (1 << (id & 31)))) {
                        if (canEnterNode(&mNodes[id], cur[j], 1)) {
                            n++;
                            addedGoal++;
                            dist[*p] = d;
                            next[n - 1] = *p;
                            bits[*p >> 5] |= 1 << (*p & 31);
                        }
                    } else if (dist[id] < 10000) {
                        if (depth * 2 + 1 < limit) {
                            *outCount = writeNodePath(outPath, dist, bits, start, goal, cur[j], id, depth);
                            return 1;
                        }
                        return 0;
                    }
                }
            } else {
                // forward front: meets nodes at or above 10000
                for (s32 k = 0; k < edgeCount; k++, p++) {
                    const u16& id = *p;
                    if (!(bits[id >> 5] & (1 << (id & 31)))) {
                        if (canEnterNode(&mNodes[id], cur[j], 0)) {
                            n++;
                            addedStart++;
                            dist[*p] = d;
                            next[n - 1] = *p;
                            bits[*p >> 5] |= 1 << (*p & 31);
                        }
                    } else if (dist[id] >= 10000) {
                        if (depth * 2 + 1 < limit) {
                            *outCount = writeNodePath(outPath, dist, bits, start, goal, cur[j], id, depth);
                            return 1;
                        }
                        return 0;
                    }
                }
            }
        }
        // both fronts must still be growing
        if (addedGoal == 0 || addedStart == 0)
            break;
        u16* swap = cur;
        cur = next;
        next = swap;
        depth++;
    }
    return 0;
}

// Can a walker at `position` in node `start` go straight
// to the centre of node `goal`? Breadth-first over the linked nodes, taking
// only the shared edges that the straight line crosses (with `clearance` of
// slack) and that lie farther from `position` than the last crossing.
bool CWalkGraph::isWayStraight(const CVec3* position, s32 start,
    s32 goal, f32 clearance) {
    if (start == goal)
        return true;

    const WalkNode& goalNode = mNodes[goal];
    CVec3 goalPos(0.5f * (f32)goalNode.x + 0.25f * (f32)(goalNode.width + 1), position->y,
        0.5f * (f32)goalNode.z + 0.25f * (f32)(goalNode.depth + 1));
    CVec3 direction;
    direction = goalPos - *position;

    f32 crossX;
    f32 crossZ;
    f32 dzPerX = 0.0f;
    f32 dxPerZ = 0.0f;
    if (direction.x)
        dzPerX = direction.z / direction.x;
    if (direction.z)
        dxPerZ = direction.x / direction.z;

    f32 maxX;
    f32 maxZ;
    f32 minX;
    f32 minZ;
    if (goalPos.x < position->x) {
        maxX = position->x;
        minX = goalPos.x;
    } else {
        maxX = goalPos.x;
        minX = position->x;
    }
    if (goalPos.z < position->z) {
        maxZ = position->z;
        minZ = goalPos.z;
    } else {
        maxZ = goalPos.z;
        minZ = position->z;
    }

    s32 frontierA[10];
    s32 frontierB[10];
    s32* frontier = frontierA;
    s32* other = frontierB;
    frontier[0] = start;
    f32 lastDist2 = -100000.0f;
    s32 frontierCount = 1;
    s32 pass = 0;
    while (frontierCount != 0 && ++pass < 90) {
        s32 n = 0;
        for (s32 i = 0; i < frontierCount; i++) {
            const WalkNode& cur = mNodes[frontier[i]];
            CVec3 curMax;
            CVec3 curMin;
            setWalkRect(curMin, curMax, cur);
            u16 count = getEdge(cur.edgeOffset);
            const u16* p = &getEdge(cur.edgeOffset + 1);
            for (s32 k = 0; k < count; k++, p++) {
                const WalkNode& next = mNodes[*p];
                CVec3 portalMax;
                CVec3 portalMin;
                CVec3 nextMax;
                CVec3 nextMin;
                setWalkRect(nextMin, nextMax, next);
                if (curMax.x == nextMin.x) {
                    if (maxX < curMax.x - clearance || minX > curMax.x + clearance)
                        continue;
                    if (curMax.z < nextMax.z)
                        portalMax.z = curMax.z;
                    else
                        portalMax.z = nextMax.z;
                    if (curMin.z > nextMin.z)
                        portalMin.z = curMin.z;
                    else
                        portalMin.z = nextMin.z;
                    portalMax.x = curMax.x;
                    portalMin.x = curMax.x;
                    if (!dzPerX)
                        continue;
                    crossX = curMax.x;
                    crossZ = dzPerX * (crossX - goalPos.x) + goalPos.z;
                    if (portalMax.z - clearance < crossZ)
                        continue;
                    if (portalMin.z + clearance > crossZ)
                        continue;
                } else if (nextMax.x == curMin.x) {
                    if (maxX < nextMax.x - clearance || minX > nextMax.x + clearance)
                        continue;
                    if (curMax.z < nextMax.z)
                        portalMax.z = curMax.z;
                    else
                        portalMax.z = nextMax.z;
                    if (curMin.z > nextMin.z)
                        portalMin.z = curMin.z;
                    else
                        portalMin.z = nextMin.z;
                    portalMax.x = nextMax.x;
                    portalMin.x = nextMax.x;
                    if (!dzPerX)
                        continue;
                    crossX = nextMax.x;
                    crossZ = dzPerX * (crossX - goalPos.x) + goalPos.z;
                    if (portalMax.z - clearance < crossZ)
                        continue;
                    if (portalMin.z + clearance > crossZ)
                        continue;
                } else if (curMax.z == nextMin.z) {
                    if (maxZ < curMax.z - clearance || minZ > curMax.z + clearance)
                        continue;
                    if (curMax.x < nextMax.x)
                        portalMax.x = curMax.x;
                    else
                        portalMax.x = nextMax.x;
                    if (curMin.x > nextMin.x)
                        portalMin.x = curMin.x;
                    else
                        portalMin.x = nextMin.x;
                    portalMax.z = curMax.z;
                    portalMin.z = curMax.z;
                    if (!dxPerZ)
                        continue;
                    crossZ = curMax.z;
                    crossX = dxPerZ * (crossZ - goalPos.z) + goalPos.x;
                    if (portalMax.x - clearance < crossX)
                        continue;
                    if (portalMin.x + clearance > crossX)
                        continue;
                } else if (nextMax.z == curMin.z) {
                    if (maxZ < nextMax.z - clearance || minZ > nextMax.z + clearance)
                        continue;
                    if (curMax.x < nextMax.x)
                        portalMax.x = curMax.x;
                    else
                        portalMax.x = nextMax.x;
                    if (curMin.x > nextMin.x)
                        portalMin.x = curMin.x;
                    else
                        portalMin.x = nextMin.x;
                    portalMax.z = nextMax.z;
                    portalMin.z = nextMax.z;
                    if (!dxPerZ)
                        continue;
                    crossZ = nextMax.z;
                    crossX = dxPerZ * (crossZ - goalPos.z) + goalPos.x;
                    if (portalMax.x - clearance < crossX)
                        continue;
                    if (portalMin.x + clearance > crossX)
                        continue;
                } else {
                    return false;
                }

                f32 dx = position->x - crossX;
                f32 dz = position->z - crossZ;
                f32 dist2 = dx * dx + dz * dz;
                if (lastDist2 < dist2) {
                    lastDist2 = dist2;
                    if (goal == *p)
                        return true;
                    other[n++] = *p;
                }
            }
        }
        s32* t = other;
        other = frontier;
        frontier = t;
        frontierCount = n;
    }
    return false;
}

// Node `neighbor` is in the list of neighbours of node `nodeIndex`.
bool CWalkGraph::hasNeighbor(u32 nodeIndex, s32 neighbor) {
    s32 count = getEdge(mNodes[nodeIndex].edgeOffset);
    const u16* p = &getEdge(mNodes[nodeIndex].edgeOffset + 1);
    for (s32 k = 0; k < count; k++, p++) {
        if (neighbor == *p)
            return true;
    }
    return false;
}

// Links idxA and idxB both start in `region`, at the same node.
bool CWalkGraph::areLinksAtSameNode(s32 region, s32 idxA, s32 idxB)
{
    s32 slotA;
    s32 slotB;
    if (mLinks[idxA].region[0] == region) {
        slotA = 0;
        if (mLinks[idxB].region[0] == region)
            slotB = 0;
        else if (mLinks[idxB].region[1] == region)
            slotB = 1;
        else
            return false;
    } else if (mLinks[idxA].region[1] == region) {
        slotA = 1;
        if (mLinks[idxB].region[0] == region)
            slotB = 0;
        else if (mLinks[idxB].region[1] == region)
            slotB = 1;
        else
            return false;
    } else {
        return false;
    }
    return mLinks[idxA].node[slotA] == mLinks[idxB].node[slotB];
}

// Allows step nodes, with the height a walker may climb (`rise`) and fall (`drop`)
// over one, or shuts them off when both are zero. `margin` widens the vertical
// clearance either way.
void CWalkGraph::setStepLimits(f32 rise, f32 drop, const ml::CVec3& pos, f32 margin) {
    if (rise || drop) {
        mHeightLimit[0] = drop;
        mHeightLimit[1] = rise;
        mStepLimitPos = pos;
        mFlags |= FLAG_ALLOW_STEPS;
    } else {
        mFlags &= ~FLAG_ALLOW_STEPS;
    }
    mVertClearance = mBaseVertClearance + margin;
}

// Test of setKeepAwayTest: the centre of the node is far enough from the target, within
// 63 degrees (cosine 0.45) of the walker's side. Of the other nodes it remembers the best one:
// far enough and nearest to that direction, or else the farthest.
bool CWalkGraph::isNodeAwayFromTarget(const WalkNode* node) {
    CVec3 pos;
    getNodeCenter(&pos, node);
    f32 dx = pos.x - mBoxMax.x;
    f32 dz = pos.z - mBoxMax.z;
    f32 dist2 = dx * dx + dz * dz;
    if (mMinDist * mMinDist <= dist2 && mDir.x * dx + mDir.z * dz > 0.0f) {
        f32 len = nw4r::math::FSqrt(dx * dx + dz * dz);
        f32 inv = 1.0f / len;
        dz *= inv;
        dx *= inv;
        f32 cosine = mDir.x * dx + mDir.z * dz;
        if (cosine > 0.45f) {
            mFoundPos = pos;
            return true;
        }
        if (mFoundFlags & FOUND_ASIDE) {
            if (mBestProj < cosine) {
                mFoundPos = pos;
                mBestProj = cosine;
            }
        } else {
            mFoundFlags |= FOUND_ASIDE;
            mFoundPos = pos;
            mBestProj = cosine;
        }
        return false;
    }
    if (!(mFoundFlags & FOUND_ASIDE) && mFarthestMissDist2 < dist2) {
        mFarthestMissDist2 = dist2;
        mFoundFlags |= FOUND_FARTHEST;
        mFoundPos = pos;
    }
    return false;
}

// Test of setReachTest: the node, not a step, overlaps the box at the height of its floor.
bool CWalkGraph::isNodeInBox(const WalkNode* node) {
    if (node->flags & WalkNode::FLAG_STEP)
        return false;
    if (0.5f * node->x <= mBoxMax.x && 0.5f * (node->x + node->width + 1) >= mBoxMin.x
        && 0.5f * node->z <= mBoxMax.z && 0.5f * (node->z + node->depth + 1) >= mBoxMin.z) {
        f32 dy = ml::math::abs(mBoxMin.y - node->y);
        if (dy < mVertClearance)
            return true;
    }
    return false;
}

// Test of setLineTest: the end of the line lies in the cell of the node, at its height.
bool CWalkGraph::isNodeAtPosition(const WalkNode* node) {
    if (0.5f * node->x <= mBoxMax.x && 0.5f * (node->x + node->width + 1) >= mBoxMax.x
        && 0.5f * node->z <= mBoxMax.z && 0.5f * (node->z + node->depth + 1) >= mBoxMax.z) {
        f32 dy = ml::math::abs(mBoxMax.y - node->y);
        if (dy < mVertClearance)
            return true;
    }
    return false;
}

// Prepares searchWalkGraph for a place at least `distance` away from `target`, on the side
// where the walker at `pos` is. It ends up in foundPos.
void CWalkGraph::setKeepAwayTest(const ml::CVec3* pos, const ml::CVec3* target, f32 distance) {
    mFoundFlags = 0;
    mBoxMin = *pos;
    mBoxMax = *target;
    mFarthestMissDist2 = 0.0f;
    mBestProj = -1.0f;
    mMinDist = distance;
    mDir = mBoxMin - mBoxMax;
    if (mDir.x || mDir.z)
        mDir.normalizeSub();
    else
        mDir.set(0.0f, 0.0f, 1.0f);
    mCallback = &CWalkGraph::isNodeAwayFromTarget;
}

// Prepares searchWalkGraph for a node within 1.0 of `target` in x and z.
void CWalkGraph::setReachTest(const ml::CVec3* target) {
    mFoundFlags = 0;
    mBoxMin.y = target->y;
    mBoxMax.y = target->y;
    mBoxMin.x = target->x - 1.0f;
    mBoxMin.z = target->z - 1.0f;
    mBoxMax.x = 1.0f + target->x;
    mBoxMax.z = 1.0f + target->z;
    mCallback = &CWalkGraph::isNodeInBox;
}

// Prepares walkLine for the line from `start` to `end`: its direction and its slopes in x
// and z (0 for a line along the other axis).
void CWalkGraph::setLineTest(const ml::CVec3* start, const ml::CVec3* end) {
    mFoundFlags = 0;
    mBoxMin = *start;
    mBoxMax = *end;
    mDir = mBoxMax - mBoxMin;
    mLineDxPerZ = 0.0f;
    mLineDzPerX = 0.0f;
    if (mDir.x)
        mLineDzPerX = mDir.z / mDir.x;
    if (mDir.z)
        mLineDxPerZ = mDir.x / mDir.z;
    mCallback = &CWalkGraph::isNodeAtPosition;
}

// Breadth-first search from `startNode` over the nodes that can be entered, 31
// passes at most, for one that the test accepts. Also true when setKeepAwayTest
// found a second choice.
bool CWalkGraph::searchWalkGraph(s32 startNode) {
    if ((this->*mCallback)(&mNodes[startNode]))
        return true;
    u32 total = mHeader->nodeCount;
    u32 cap = total >> 1;
    if (total < 500)
        cap = total;
    const u16* fr;
    u16* dst;
    u32* bits;
    s32 frontierCount;
    s32 pass;
    u16* frontier;
    frontier = sWalkerPool.mWorkTable;
    bits = Coli_GetWorkArea();
    memset(bits, 0, ((mHeader->nodeCount >> 5) + 1) * 4);
    frontier[0] = startNode;
    bits[startNode >> 5] |= 1 << (startNode & 31);
    frontierCount = 1;
    pass = 0;
    u16* other = frontier + cap;
    while (frontierCount != 0) {
        fr = frontier;
        dst = other;
        s32 n = frontierCount;
        frontierCount = 0;
        for (s32 i = 0; i < n; i++) {
            const WalkNode& from = mNodes[*fr];
            u16 count = getEdge(from.edgeOffset);
            const u16* p = &getEdge(from.edgeOffset + 1);
            for (s32 k = 0; k < count; k++, p++) {
                if (bits[*p >> 5] & (1 << (*p & 31)))
                    continue;
                if (!canEnterNode(&mNodes[*p], *fr, 0))
                    continue;
                if ((this->*mCallback)(&mNodes[*p]))
                    return true;
                *dst++ = *p;
                bits[*p >> 5] |= 1 << (*p & 31);
                frontierCount++;
            }
            fr++;
        }
        u16* t = frontier;
        frontier = other;
        other = t;
        if (pass++ >= 30)
            break;
    }
    if (mFoundFlags & (FOUND_FARTHEST | FOUND_ASIDE))
        return true;
    return false;
}

// The node is a step.
bool CWalkGraph::isStepNode(u32 nodeIndex) {
    return (mNodes[nodeIndex].flags & WalkNode::FLAG_STEP) != 0;
}

// Follows the line of setLineTest from node `idx`, up to 90 nodes far, always through the
// edge that the line crosses, and never over a step. True when the test accepts
// a node on the way.
bool CWalkGraph::walkLine(s32 idx) {
    if ((this->*mCallback)(&mNodes[idx]))
        return true;

    // the range the walk line covers; retail computes it and never uses it
    f32 maxX;
    f32 maxZ;
    f32 minX;
    f32 minZ;
    if (mBoxMax.x < mBoxMin.x) {
        maxX = mBoxMin.x;
        minX = mBoxMax.x;
    } else {
        maxX = mBoxMax.x;
        minX = mBoxMin.x;
    }
    if (mBoxMax.z < mBoxMin.z) {
        maxZ = mBoxMin.z;
        minZ = mBoxMax.z;
    } else {
        maxZ = mBoxMax.z;
        minZ = mBoxMin.z;
    }

    s32 pass = 0;
    while (++pass < 90) {
        const WalkNode& cur = mNodes[idx];
        idx = -1;
        CVec3 curMax;
        CVec3 curMin;
        setWalkRect(curMin, curMax, cur);
        u16 count = getEdge(cur.edgeOffset);
        const u16* p = &getEdge(cur.edgeOffset + 1);
        for (s32 k = 0; k < count; k++, p++) {
            const WalkNode& next = mNodes[*p];
            if (next.flags & WalkNode::FLAG_STEP)
                continue;
            CVec3 portalMax;
            CVec3 portalMin;
            CVec3 nextMax;
            CVec3 nextMin;
            setWalkRect(nextMin, nextMax, next);
            // the walk line must cross the edge the two cells share
            if (curMax.x == nextMin.x) {
                if (mDir.x <= 0.0f)
                    continue;
                if (curMax.z < nextMax.z)
                    portalMax.z = curMax.z;
                else
                    portalMax.z = nextMax.z;
                if (curMin.z > nextMin.z)
                    portalMin.z = curMin.z;
                else
                    portalMin.z = nextMin.z;
                portalMax.x = curMax.x;
                portalMin.x = curMax.x;
                if (!mLineDzPerX)
                    continue;
                f32 cross = mLineDzPerX * (curMax.x - mBoxMax.x) + mBoxMax.z;
                if (portalMax.z < cross)
                    continue;
                if (portalMin.z > cross)
                    continue;
            } else if (nextMax.x == curMin.x) {
                if (mDir.x >= 0.0f)
                    continue;
                if (curMax.z < nextMax.z)
                    portalMax.z = curMax.z;
                else
                    portalMax.z = nextMax.z;
                if (curMin.z > nextMin.z)
                    portalMin.z = curMin.z;
                else
                    portalMin.z = nextMin.z;
                portalMax.x = nextMax.x;
                portalMin.x = nextMax.x;
                if (!mLineDzPerX)
                    continue;
                f32 cross = mLineDzPerX * (nextMax.x - mBoxMax.x) + mBoxMax.z;
                if (portalMax.z < cross)
                    continue;
                if (portalMin.z > cross)
                    continue;
            } else if (curMax.z == nextMin.z) {
                if (mDir.z <= 0.0f)
                    continue;
                if (curMax.x < nextMax.x)
                    portalMax.x = curMax.x;
                else
                    portalMax.x = nextMax.x;
                if (curMin.x > nextMin.x)
                    portalMin.x = curMin.x;
                else
                    portalMin.x = nextMin.x;
                portalMax.z = curMax.z;
                portalMin.z = curMax.z;
                if (!mLineDxPerZ)
                    continue;
                f32 cross = mLineDxPerZ * (curMax.z - mBoxMax.z) + mBoxMax.x;
                if (portalMax.x < cross)
                    continue;
                if (portalMin.x > cross)
                    continue;
            } else if (nextMax.z == curMin.z) {
                if (mDir.z >= 0.0f)
                    continue;
                if (curMax.x < nextMax.x)
                    portalMax.x = curMax.x;
                else
                    portalMax.x = nextMax.x;
                if (curMin.x > nextMin.x)
                    portalMin.x = curMin.x;
                else
                    portalMin.x = nextMin.x;
                portalMax.z = nextMax.z;
                portalMin.z = nextMax.z;
                if (!mLineDxPerZ)
                    continue;
                f32 cross = mLineDxPerZ * (nextMax.z - mBoxMax.z) + mBoxMax.x;
                if (portalMax.x < cross)
                    continue;
                if (portalMin.x > cross)
                    continue;
            } else {
                continue;
            }
            if ((this->*mCallback)(&mNodes[*p]))
                return true;
            idx = *p;
            break;
        }
        if (idx == -1)
            break;
    }
    return false;
}
