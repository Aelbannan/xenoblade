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

static inline void setWalkRect(CVec3& min, CVec3& max, const ScnWalkNode& node) {
    min.x = 0.5f * (f32)(node.x);
    max.x = min.x + 0.5f * (f32)(node.width + 1);
    min.z = 0.5f * (f32)(node.z);
    max.z = min.z + 0.5f * (f32)(node.depth + 1);
}

CWalkGraph sWalkGraph; // the global walk-graph manager

// init -- bind a spawn descriptor: its offsets become pointers.
void CWalkGraph::init(WalkSpawnDesc* desc) {
    spawnDesc = desc;
    nodes = (ScnWalkNode*)((u32)desc + desc->offNodes);
    nodeRefs = (ScnNodeRef*)((u32)desc + desc->offNodeRefs);
    links = (ScnWalkLink*)((u32)desc + desc->offLinks);
    field_0x10 = (u32)desc + desc->offField24;
    edges = (u16*)((u32)desc + desc->offEdges);
    waypointCellSize = desc->waypointCellSize;
    vertClearance = baseVertClearance = 1.0f + desc->vertClearanceMargin;
    const WalkDescRef* ref = (const WalkDescRef*)((u32)desc + desc->offRef);
    boundsBlock = ref;
    kdNodePool = (const ScnKdNode*)((u32)desc + ref->offNodes);
    projSlotPool = (const ScnKdSlot*)((u32)desc + ref->offSlots);
    callback = nullptr;
}

// findNodeContaining -- index of the walk region under `pos`, or -1: check
// the area bounds, then walk the kd-tree of cell grids down to a leaf and
// search the region list of the cell for one whose square holds `pos`.
s32 CWalkGraph::findNodeContaining(const ml::CVec3* pos)
{
    const WalkDescRef& tree = *boundsBlock;
    if (tree.maxX >= pos->x && pos->x >= tree.minX && tree.maxZ >= pos->z && pos->z >= tree.minZ) {
        const ScnKdNode* node = kdNodePool;
        const u16* lists = &edges[tree.listBase];
        for (;;) {
            const ScnKdSlot& scale = projSlotPool[node->slotB];
            const ScnKdSlot& origin = projSlotPool[node->slotA];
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
                    const ScnNodeRef& region = nodeRefs[*p];
                    f32 x = __OSs16tof32((s16*)&region.q0); // GQR5 dequantized
                    f32 z = __OSs16tof32((s16*)&region.q1);
                    if (x + waypointCellSize > pos->x && x <= pos->x
                        && z + waypointCellSize > pos->z && z <= pos->z)
                        return *p;
                }
                return -1;
            }
            if (child == 0)
                break;
            node = &kdNodePool[child];
        }
        return -1;
    }
    return -1;
}

// findClosestNeighbor -- neighbour search around a walk cell: scan the second
// candidate list of record `index` (stride-10 pool at 0x8), apply the box/
// flag visibility gate, expand each node's s16 rect by `clearance` and track
// the closest node to `pos`, with a priority scheme for flagged nodes.
s32 CWalkGraph::findClosestNeighbor(const ml::CVec3* pos,
    s32 index, f32 clearance) {
    f32 bestDist = 100000.0f;
    f32 loX = pos->x - clearance;
    f32 loZ = pos->z - clearance;
    f32 hiX = pos->x + clearance;
    f32 hiZ = pos->z + clearance;
    const ScnNodeRef& region = nodeRefs[index];
    s32 base = region.nodeBase;
    s32 count = region.nodeCount;
    const ScnWalkNode* node = &nodes[base];
    s32 best = -1;
    s32 noInside = 1;
    s32 noOutside = 1;
    s32 noPreferred = 1;
    for (s32 i = 0; i < count; i++, node++) {
        if (!isNodeUsable(node))
            continue;
        u32 flags = this->flags;
        f32 minX = 0.5f * node->x;
        f32 minZ = 0.5f * node->z;
        if (!(hiX >= minX && hiZ >= minZ))
            continue;
        f32 maxX = 0.5f * (node->x + node->width + 1);
        f32 maxZ = 0.5f * (node->z + node->depth + 1);
        if (!(loX < maxX && loZ < maxZ))
            continue;
        f32 dy = ml::math::abs(pos->y - node->xPos);
        if (!(dy < vertClearance))
            continue;
        if (pos->x >= minX && pos->z >= minZ && pos->x < maxX && pos->z < maxZ) {
            // inside the node: beats every candidate found in the margin
            if (noInside) {
                bestDist = dy;
                best = i + base;
                noInside = 0;
                noOutside = 0;
                if ((flags & 4) && (node->reserved8 & 4))
                    noPreferred = 0;
                continue;
            }
            if (flags & 4) {
                if (node->reserved8 & 4) {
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

// findNode -- the region and the closest node at `pos`; true when both exist.
bool CWalkGraph::findNode(s32* outSeg, s32* outNode, const ml::CVec3* pos, f32 clearance) {
    s32 seg = findNodeContaining(pos);
    *outSeg = seg;
    if (seg != -1) {
        s32 node = findClosestNeighbor(pos, seg, clearance);
        *outNode = node;
        if (node != -1)
            return true;
    }
    return false;
}

// resolveNodeAtPos -- re-resolve the node under `pos`, starting from node
// `idx` of region `value`. Takes `idx` when `pos` lies in its cell (a closed
// node only while the walk box is active), otherwise looks for a usable
// linked node whose cell holds `pos`: a closed one only within the height
// step limits, an open one only when `pos` lies strictly inside. The cell
// tests allow `clearance` of slack and a vertical gap up to vertClearance.
bool CWalkGraph::resolveNodeAtPos(s32* outValue, s32* outNode, s32 value, s32 idx, const ml::CVec3* pos,
    f32 clearance) {
    const ScnWalkNode& node = nodes[idx];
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
        && (f32)ml::math::fabs(pos->y - node.xPos) <= vertClearance) {
        if ((node.reserved8 & 2) && (flags & 1)) {
            *outValue = value;
            *outNode = idx;
            return true;
        }
        nearby = true;
    }
    if (pos->x >= minX && pos->z >= minZ && pos->x <= maxX && pos->z <= maxZ
        && (f32)ml::math::fabs(pos->y - node.xPos) <= vertClearance) {
        *outValue = value;
        *outNode = idx;
        return true;
    }

    s32 found = -1;
    u16 count = getEdge(node.edgeOffset);
    const u16* p = &getEdge(node.edgeOffset + 1);
    for (s32 k = 0; k < count; k++, p++) {
        const ScnWalkNode& next = nodes[*p];
        if (!isNodeUsable(&next))
            continue;
        f32 nextMinX = 0.5f * (f32)next.x;
        f32 nextMinZ = 0.5f * (f32)next.z;
        if (x1 >= nextMinX && z1 >= nextMinZ) {
            f32 nextMaxX = 0.5f * (f32)(next.x + next.width + 1);
            f32 nextMaxZ = 0.5f * (f32)(next.z + next.depth + 1);
            if (x0 <= nextMaxX && z0 <= nextMaxZ) {
                f32 dy = ml::math::abs(pos->y - next.xPos);
                if (!(dy <= vertClearance))
                    continue;
                if (next.reserved8 & 2) {
                    // closed node: only while the walk box is active, and
                    // within the height step limits
                    if (flags & 1) {
                        if (next.xPos < node.xPos) {
                            if (heightLimit[0] < node.xPos - next.xPos)
                                continue;
                        } else if (next.xPos > node.xPos) {
                            if (heightLimit[1] < next.xPos - node.xPos)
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
        s32 hit = findNodeContaining(pos);
        *outValue = hit;
        if (hit != -1) {
            *outNode = found;
            return true;
        }
    } else if (nearby) {
        *outValue = value;
        *outNode = idx;
        return true;
    }
    return false;
}

// buildCandidateList -- build a candidate node list for record pair (a,b). When
// node b's low flag is set, filter the edge list selected by walk-table record
// a: keep entries whose group byte (found by locating b in the candidate
// slots) matches a's slot for the requested side. Otherwise breadth-first
// expand from b through EEB0-vetted neighbours until a flagged node yields a
// filtered sublist.
s32 CWalkGraph::buildCandidateList(u16* out, s32 a, s32 b, s32 mode)
{
    const u16* fr;
    u16* dst;
    u16 id;
    u16* frontier;
    u16* other;
    u32 bit;
    const ScnNodeRef& region = nodeRefs[a];
    const u16 count = getEdge(region.getLinkList());
    const u16* list = &getEdge(region.getLinkList()) + 1;
    if (nodes[b].reserved8 & 1) {
        // the side group of the link that reaches `b`
        s32 group;
        s32 found = 0;
        for (s32 i = 0; i < count; i++) {
            if (b == links[list[i]].node[0]) {
                group = links[list[i]].grp[0];
                break;
            }
            if (b == links[list[i]].node[1]) {
                group = links[list[i]].grp[1];
                break;
            }
        }
        // keep the links that leave region a on that side
        for (s32 i = 0; i < count; i++) {
            if (a == links[list[i]].coord[0]) {
                if (group == links[list[i]].grp[0])
                    out[found++] = list[i];
            } else if (group == links[list[i]].grp[1]) {
                out[found++] = list[i];
            }
        }
        return found;
    }
    // breadth-first from b, inside the region, to the first linked node
    other = out + region.nodeCount;
    u32* bits = Coli_GetWorkArea();
    memset(bits, 0, ((region.nodeCount >> 5) + 1) * 4);
    frontier = out;
    frontier[0] = b;
    s32 frontierCount = 1;
    bits[(b - region.nodeBase) >> 5] |= 1 << ((b - region.nodeBase) & 31);
    while (frontierCount != 0) {
        fr = frontier;
        dst = other;
        s32 n = frontierCount;
        frontierCount = 0;
        for (s32 i = 0; i < n; i++) {
            const ScnWalkNode& from = nodes[*fr];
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
                const ScnWalkNode& next = nodes[id];
                if (!scanNeighbors(&next, *fr, mode))
                    continue;
                if (next.reserved8 & 1) {
                    s32 node = id;
                    // the side group of the link that reaches `node`
                    s32 group;
                    s32 found = 0;
                    for (s32 i = 0; i < count; i++) {
                        if (node == links[list[i]].node[0]) {
                            group = links[list[i]].grp[0];
                            break;
                        }
                        if (node == links[list[i]].node[1]) {
                            group = links[list[i]].grp[1];
                            break;
                        }
                    }
                    // keep the links that leave region a on that side
                    for (s32 i = 0; i < count; i++) {
                        if (a == links[list[i]].coord[0]) {
                            if (group == links[list[i]].grp[0])
                                out[found++] = list[i];
                        } else if (group == links[list[i]].grp[1]) {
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

// scanNeighbors -- neighbour scan with per-slot distance thresholds. When the
// walk box is inactive only the flag bits decide; otherwise every neighbour of
// info's edge list (except `value`) must pass a distance test whose threshold
// slot is selected by `slotSel`.
bool CWalkGraph::scanNeighbors(const ScnWalkNode* info,
    s32 value, s32 slotSel) {
    u32 flags = this->flags;
    u16 f8;
    if (flags & 1) {
        f8 = info->reserved8;
        if (f8 & 2) {
            // a closed node: the first neighbour other than `value` decides,
            // by the height step between the two against the slot's limit
            u16 count = getEdge(info->edgeOffset);
            const u16* p = &getEdge(info->edgeOffset + 1);
            for (s32 k = 0; k < count; k++, p++) {
                u16 n = *p;
                if (n == value)
                    continue;
                if (nodes[value].xPos < nodes[n].xPos) {
                    if (heightLimit[slotSel == 0] >= nodes[n].xPos - nodes[value].xPos)
                        return true;
                } else if (nodes[value].xPos > nodes[n].xPos) {
                    if (heightLimit[slotSel] >= nodes[value].xPos - nodes[n].xPos)
                        return true;
                } else {
                    return true;
                }
                return false;
            }
            return false;
        }
    } else {
        f8 = info->reserved8;
        if (f8 & 2)
            return false;
    }
    if (!(flags & 2) && (f8 & 4))
        return false;
    return true;
}

// expandWalkPath -- write the path through link `seed`, where the two
// floodFillWalkTable fronts met, into out[]. Each half is walked from `seed`
// one link at a time towards its own seed front (FRONT_START backwards,
// FRONT_GOAL forwards), taking a visited neighbour of the same phase with a smaller
// distance. Returns the path length, or 0 when it would not fit.
s32 CWalkGraph::expandWalkPath(u16* out, s32 seed, s32 depth)
{
    u16* dist = waypointTable;
    u32* bits = Coli_GetWorkArea();
    s32 len[2];
    u16 limit[2];
    s32 mid;
    if (dist[seed] & FRONT_START) {
        len[0] = mid = depth - 1;
        len[1] = depth;
        limit[0] = dist[seed] & FRONT_DISTANCE;
        limit[1] = (dist[seed] & FRONT_DISTANCE) + 1;
    } else {
        len[0] = mid = depth + 1;
        len[1] = depth - 1;
        limit[1] = dist[seed] & FRONT_DISTANCE;
        limit[0] = limit[1] + 2;
    }
    if (len[0] + len[1] + 1 >= sWalkerPool.mStride)
        return 0;

    out[mid] = seed;
    for (s32 half = 0; half < 2; half++) {
        u16 phase;
        s32 link = seed;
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
            const ScnWalkLink& rec = links[link];
            for (s32 axis = 0; axis < 2; axis++) {
                const ScnNodeRef& region = nodeRefs[rec.coord[axis]];
                s32 grp = rec.grp[axis];
                u16 linkCount = getEdge(region.getLinkList());
                const u16* p = &getEdge(region.getLinkList() + 1);
                for (s32 k = 0; k < linkCount; k++, p++) {
                    const u16& id = *p;
                    if (id == link)
                        continue;
                    // the side of the neighbour facing this region
                    if (grp != links[id].grp[links[id].coord[0] != rec.coord[axis]])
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

// getNodeCenter -- the centre of a node's cell, at the node's height. Retail's linker dropped
// the out-of-line copy: it is why 0.25 comes before computeWalkDirection's 0.0 in .sdata2.
void CWalkGraph::getNodeCenter(ml::CVec3* out, const ScnWalkNode* node) {
    out->x = 0.5f * (f32)node->x + 0.25f * (f32)(node->width + 1);
    out->z = 0.5f * (f32)node->z + 0.25f * (f32)(node->depth + 1);
    out->y = node->xPos;
}

// computeWalkDirection -- unit direction (in the xz plane) from `pos` toward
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
    const ScnWalkNode& a = nodes[from];
    const ScnWalkNode& b = nodes[to];
    setWalkRect(toMin, toMax, b);

    if (isLinked(a, to)) {
        setWalkRect(fromMin, fromMax, a);
        target.y = 0.5f * (a.xPos + b.xPos);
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

// fetchWalkTarget -- the way off a closed node `idx` that lies at least 2.0
// above node `idx2`: the unit direction selected by the node's high flag
// nibble goes to `out`.
s32 CWalkGraph::fetchWalkTarget(ml::CVec3* out, s32 idx, s32 idx2)
{
    const ScnWalkNode& node = nodes[idx];

    if ((flags & 1) && (node.reserved8 & 2) && node.xPos - nodes[idx2].xPos >= 2.0f) {
        s32 sel = (node.reserved8 >> 12) & 0xF;
        // name-guess: the four horizontal directions a closed node can face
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

// floodFillWalkTable -- meet-in-the-middle flood fill over the region links:
// the first `count1` ids of the cursor buffer are seeded with phase FRONT_START
// and the next `count2` with FRONT_GOAL (all marked in the scratch bitmap). Each
// pass expands every frontier link through its two regions' link lists into
// the swap buffer, giving each new link its parent's distance + 1. When an
// already-visited link of the other phase is reached the fronts have met and
// expandWalkPath backfills the path. Returns its result, or 0 once either
// phase dies out.
s32 CWalkGraph::floodFillWalkTable(u16* out, s32 count1, s32 count2)
{
    u16* dist = waypointTable;
    u32* bits = Coli_GetWorkArea();
    u32 entries = spawnDesc->linkCount;
    u16* cur = tableCursor;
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
            const ScnWalkLink& rec = links[cur[j]];
            for (s32 axis = 0; axis < 2; axis++) {
                s32 grp = rec.grp[axis];
                const ScnNodeRef& region = nodeRefs[rec.coord[axis]];
                u16 linkCount = getEdge(region.getLinkList());
                const u16* p = &getEdge(region.getLinkList() + 1);
                for (s32 k = 0; k < linkCount; k++, p++) {
                    const u16& id = *p;
                    const ScnWalkLink& link = links[id];
                    // the side of the neighbour facing this region
                    if (grp != link.grp[rec.coord[axis] != link.coord[0]])
                        continue;
                    if (!(bits[id >> 5] & (1 << (id & 31)))) {
                        bits[id >> 5] |= 1 << (id & 31);
                        n++;
                        next[n - 1] = *p;
                        dist[*p] = dist[cur[j]] + 1;
                        phases |= dist[*p];
                    } else if (dist[id] & FRONT_START) {
                        if (!(dist[cur[j]] & FRONT_START))
                            return expandWalkPath(out, cur[j], depth);
                    } else if (dist[cur[j]] & FRONT_START) {
                        return expandWalkPath(out, cur[j], depth);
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

// queryWalkTable -- query the walk table: fetch two candidate lists via
// buildCandidateList (modes 0/1), report the first common entry, falling back to
// floodFillWalkTable when the lists share nothing.
s32 CWalkGraph::queryWalkTable(u16* outResult, u16* outValue, s32 startRegion, s32 startNode,
    s32 goalRegion, s32 goalNode) {
    waypointTable = sWalkerPool.mWorkTable;
    tableCursor = waypointTable + spawnDesc->linkCount;
    u32 count1 = buildCandidateList(tableCursor, startRegion, startNode, 0);
    if (count1 == 0)
        return 0;
    s32 count2 = buildCandidateList(tableCursor + count1, goalRegion, goalNode, 1);
    if (count2 == 0)
        return 0;
    if (isCandidatesDisjoint(outValue, count1, count2)) {
        u16 res = floodFillWalkTable(outValue, count1, count2);
        *outResult = res;
        if (res == 0)
            return 0;
    } else {
        *outResult = 1;
    }
    return 1;
}

// seedPathTable -- write the path found by findPathBidirectional: `from`
// and `to` are the adjacent nodes where the two fronts met. The forward-front
// one goes at out[end - 1] and the path is walked back to the forward seed by
// repeatedly taking a visited neighbour with a smaller distance; the
// backward-front one goes at out[end] and is walked on to the backward seed
// through visited neighbours still at 10000 or more. Returns the path length.
s32 CWalkGraph::seedPathTable(u16* out, u16* dist,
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
        const ScnWalkNode& node = nodes[back];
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
        const ScnWalkNode& node = nodes[fwd];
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

// stepToBestNeighbor -- for each of `count` outputs, walk the edge list of node
// `start` and pick the first neighbour that lies in the node range of `info`, has
// its bit set in `bits`, and whose weight is lower than that of the current
// node; that neighbour becomes the next start.
void CWalkGraph::stepToBestNeighbor(u16* out, const u16* weights,
    const u32* bits, s32 start, s32 count, const ScnNodeRef& info) {
    // per-output greedy step: take the first lighter flagged neighbour of
    // `start` inside [base, base+limit) as the next node.
    for (s32 i = 0; i < count; out++, i++) {
        s32 base = info.nodeBase;
        const u16 w = weights[start - base];
        u16 cnt = getEdge(nodes[start].edgeOffset);
        const u16* p = &getEdge(nodes[start].edgeOffset + 1);
        for (s32 k = 0; k < cnt; k++, p++) {
            s32 d = *p - base;
            if (d >= 0 && d < info.nodeCount && (bits[d >> 5] & (1 << (d & 31))) && weights[d] < w) {
                *out = *p;
                start = *p;
                break;
            }
        }
    }
}
// findPathBfs -- BFS path search between two walk records: resolve the start
// node from record `recIdx` (candidate slot matching `key`), then breadth-first
// expand the graph (distance map + visited bitmap in the scratch area, frontier
// queues in the FE48 work buffer) until `goal` is reached; stepToBestNeighbor
// backfills the path into outBuf.
s32 CWalkGraph::findPathBfs(u16* outFound, u16* outBuf, s32 limit, s32 key, s32 goal, s32 recIdx) {
    const u16* fr;
    u16* dst;
    u16 start;
    s32 sel;
    u32 bit;
    if (key == links[recIdx].coord[0]) {
        start = links[recIdx].node[0];
        sel = 1;
    } else {
        start = links[recIdx].node[1];
        sel = 0;
    }
    if (start == goal) {
        *outFound = 1;
        *outBuf = links[recIdx].node[sel];
        return 1;
    }
    const ScnNodeRef& region = nodeRefs[key];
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
            const ScnWalkNode& from = nodes[*fr];
            u16 ecnt = getEdge(from.edgeOffset);
            const u16* ep = &getEdge(from.edgeOffset + 1);
            for (s32 k = 0; k < ecnt; k++, ep++) {
                s32 c = *ep - region.nodeBase;
                if (c < 0 || c >= region.nodeCount)
                    continue;
                bit = 1 << (c & 31);
                if (bits[c >> 5] & bit)
                    continue;
                if (!scanNeighbors(&nodes[*ep], *fr, 1))
                    continue;
                dist[c] = depth;
                if (*ep == goal) {
                    if (depth + 1 < limit) {
                        stepToBestNeighbor(outBuf, dist, bits, goal, depth, region);
                        outBuf[depth] = links[recIdx].node[sel];
                        *outFound = depth + 1;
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

// findPathBidirectional -- bidirectional breadth-first search between two
// nodes: seedA grows the forward front (distances from 0) and seedB the
// backward one (distances from 10000), both sharing one visit bitmap. When a
// node reaches an already-visited node of the other front the two meet, and
// seedPathTable writes the path into outAux; its length goes to *outPath.
// Fails once the path would exceed `limit` or either front stops growing.
s32 CWalkGraph::findPathBidirectional(u16* outPath, u16* outAux, s32 limit, s32 seedA, s32 seedB) {
    u16* dist;
    u32* bits;
    s32 n;
    u16* cur;
    u16* next;
    u32 cap;
    u32 total = spawnDesc->nodeCount;
    cap = total >> 1;
    if (total < 500)
        cap = total;
    cur = sWalkerPool.mWorkTable;
    next = cur + cap;
    dist = next + cap;
    bits = Coli_GetWorkArea();
    memset(bits, 0, ((spawnDesc->nodeCount >> 5) + 1) * 4);
    bits[seedB >> 5] |= 1 << (seedB & 31);
    bits[seedA >> 5] |= 1 << (seedA & 31);
    cur[0] = seedA;
    cur[1] = seedB;
    dist[seedA] = 0;
    dist[seedB] = 10000;

    n = 2;
    s32 depth = 1;
    while (n != 0) {
        s32 count = n;
        n = 0;
        s32 addedA = 0;
        s32 addedB = 0;
        for (s32 j = 0; j < count; j++) {
            const ScnWalkNode& node = nodes[cur[j]];
            s32 d = dist[cur[j]] + 1;
            u16 edgeCount = getEdge(node.edgeOffset);
            const u16* p = &getEdge(node.edgeOffset + 1);
            if (d >= 10000) {
                // backward front: meets nodes below 10000
                for (s32 k = 0; k < edgeCount; k++, p++) {
                    const u16& id = *p;
                    if (!(bits[id >> 5] & (1 << (id & 31)))) {
                        if (scanNeighbors(&nodes[id], cur[j], 1)) {
                            n++;
                            addedA++;
                            dist[*p] = d;
                            next[n - 1] = *p;
                            bits[*p >> 5] |= 1 << (*p & 31);
                        }
                    } else if (dist[id] < 10000) {
                        if (depth * 2 + 1 < limit) {
                            *outPath = seedPathTable(outAux, dist, bits, seedA, seedB, cur[j], id, depth);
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
                        if (scanNeighbors(&nodes[id], cur[j], 0)) {
                            n++;
                            addedB++;
                            dist[*p] = d;
                            next[n - 1] = *p;
                            bits[*p >> 5] |= 1 << (*p & 31);
                        }
                    } else if (dist[id] >= 10000) {
                        if (depth * 2 + 1 < limit) {
                            *outPath = seedPathTable(outAux, dist, bits, seedA, seedB, cur[j], id, depth);
                            return 1;
                        }
                        return 0;
                    }
                }
            }
        }
        // both fronts must still be growing
        if (addedA == 0 || addedB == 0)
            break;
        u16* swap = cur;
        cur = next;
        next = swap;
        depth++;
    }
    return 0;
}

// testPortalCrossing -- can a walker at `position` in node `start` go straight
// to the centre of node `goal`? Breadth-first over the linked nodes, taking
// only the shared edges that the straight line crosses (with `clearance` of
// slack) and that lie farther from `position` than the last crossing.
bool CWalkGraph::testPortalCrossing(const CVec3* position, s32 start,
    s32 goal, f32 clearance) {
    if (start == goal)
        return true;

    const ScnWalkNode& goalNode = nodes[goal];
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
            const ScnWalkNode& cur = nodes[frontier[i]];
            CVec3 curMax;
            CVec3 curMin;
            setWalkRect(curMin, curMax, cur);
            u16 count = getEdge(cur.edgeOffset);
            const u16* p = &getEdge(cur.edgeOffset + 1);
            for (s32 k = 0; k < count; k++, p++) {
                const ScnWalkNode& next = nodes[*p];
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

// hasNeighbor -- node `value` is in the link list of node `nodeIndex`.
bool CWalkGraph::hasNeighbor(u32 nodeIndex, s32 value) {
    s32 count = getEdge(nodes[nodeIndex].edgeOffset);
    const u16* p = &getEdge(nodes[nodeIndex].edgeOffset + 1);
    for (s32 k = 0; k < count; k++, p++) {
        if (value == *p)
            return true;
    }
    return false;
}

// compareRecords -- links idxA and idxB both reach region `value`, through the
// same node.
bool CWalkGraph::compareRecords(s32 value, s32 idxA, s32 idxB)
{
    s32 slotA;
    s32 slotB;
    if (links[idxA].coord[0] == value) {
        slotA = 0;
        if (links[idxB].coord[0] == value)
            slotB = 0;
        else if (links[idxB].coord[1] == value)
            slotB = 1;
        else
            return false;
    } else if (links[idxA].coord[1] == value) {
        slotA = 1;
        if (links[idxB].coord[0] == value)
            slotB = 0;
        else if (links[idxB].coord[1] == value)
            slotB = 1;
        else
            return false;
    } else {
        return false;
    }
    return links[idxA].node[slotA] == links[idxB].node[slotB];
}

// setWalkBox -- turn the walk box on with the height a step may rise (`rise`)
// and drop (`drop`), or off when both are zero. `margin` widens the vertical
// clearance either way.
void CWalkGraph::setWalkBox(f32 rise, f32 drop, const ml::CVec3& pos, f32 margin) {
    if (rise || drop) {
        heightLimit[0] = drop;
        heightLimit[1] = rise;
        walkBoxPos = pos;
        flags |= 1;
    } else {
        flags &= ~1;
    }
    vertClearance = baseVertClearance + margin;
}

// probeWalkerContact -- walker contact probe: build the world position of the
// queried grid cell, reject it when it leaves the box (radius 0x7C, direction
// dot test); otherwise normalize the offset and record either the farthest
// miss (flags bit 0) or the best forward projection (bit 1).
bool CWalkGraph::probeWalkerContact(const ScnWalkNode* node) {
    CVec3 pos;
    getNodeCenter(&pos, node);
    f32 dx = pos.x - boxMax.x;
    f32 dz = pos.z - boxMax.z;
    f32 dist2 = dx * dx + dz * dz;
    if (boxRadius * boxRadius <= dist2 && dir.x * dx + dir.z * dz > 0.0f) {
        f32 len = nw4r::math::FSqrt(dx * dx + dz * dz);
        f32 inv = 1.0f / len;
        dz *= inv;
        dx *= inv;
        f32 proj = dir.x * dx + dir.z * dz;
        if (proj > 0.45f) {
            contactPos = pos;
            return true;
        }
        if (contactFlags & 2) {
            if (bestProj < proj) {
                contactPos = pos;
                bestProj = proj;
            }
        } else {
            contactFlags |= 2;
            contactPos = pos;
            bestProj = proj;
        }
        return false;
    }
    if (!(contactFlags & 2) && farthestMissDist2 < dist2) {
        farthestMissDist2 = dist2;
        contactFlags |= 1;
        contactPos = pos;
    }
    return false;
}

// isNodeInWalkBox -- the cell of an open node overlaps the walk box, at the
// height of the box floor.
bool CWalkGraph::isNodeInWalkBox(const ScnWalkNode* node) {
    if (node->reserved8 & 2)
        return false;
    if (0.5f * node->x <= boxMax.x && 0.5f * (node->x + node->width + 1) >= boxMin.x
        && 0.5f * node->z <= boxMax.z && 0.5f * (node->z + node->depth + 1) >= boxMin.z) {
        f32 dy = ml::math::abs(boxMin.y - node->xPos);
        if (dy < vertClearance)
            return true;
    }
    return false;
}

// isNodeAtPosition -- the point boxMax lies in the cell of `node`, at its height.
bool CWalkGraph::isNodeAtPosition(const ScnWalkNode* node) {
    if (0.5f * node->x <= boxMax.x && 0.5f * (node->x + node->width + 1) >= boxMax.x
        && 0.5f * node->z <= boxMax.z && 0.5f * (node->z + node->depth + 1) >= boxMax.z) {
        f32 dy = ml::math::abs(boxMax.y - node->xPos);
        if (dy < vertClearance)
            return true;
    }
    return false;
}

// rebuildWalkBox -- rebuild the walk box corners from two points, derive the
// travel direction (normalized, with degenerate handling), reset the contact
// flags and make probeWalkerContact the step callback.
void CWalkGraph::rebuildWalkBox(const ml::CVec3* cornerA, const ml::CVec3* cornerB, f32 paramF) {
    contactFlags = 0;
    boxMin = *cornerA;
    boxMax = *cornerB;
    farthestMissDist2 = 0.0f;
    bestProj = -1.0f;
    boxRadius = paramF;
    dir = boxMin - boxMax;
    if (dir.x || dir.z)
        dir.normalizeSub();
    else
        dir.set(0.0f, 0.0f, 1.0f);
    callback = &CWalkGraph::probeWalkerContact;
}

// setWalkBoxCenter -- the walk box reaching 1.0 around `v` in x and z.
void CWalkGraph::setWalkBoxCenter(const ml::CVec3* v) {
    contactFlags = 0;
    boxMin.y = v->y;
    boxMax.y = v->y;
    boxMin.x = v->x - 1.0f;
    boxMin.z = v->z - 1.0f;
    boxMax.x = 1.0f + v->x;
    boxMax.z = 1.0f + v->z;
    callback = &CWalkGraph::isNodeInWalkBox;
}

// setWalkBoxBounds -- the walk line from cornerMin to cornerMax for stepWalker:
// its direction and its slopes in x and z (0 for a line along the other axis).
void CWalkGraph::setWalkBoxBounds(const ml::CVec3* cornerMin, const ml::CVec3* cornerMax) {
    contactFlags = 0;
    boxMin = *cornerMin;
    boxMax = *cornerMax;
    dir = boxMax - boxMin;
    portalScaleZ = 0.0f;
    portalScaleX = 0.0f;
    if (dir.x)
        portalScaleX = dir.z / dir.x;
    if (dir.z)
        portalScaleZ = dir.x / dir.z;
    callback = &CWalkGraph::isNodeAtPosition;
}

// searchWalkGraph -- BFS over the walk graph from `startNode`: each pass scans
// the frontier's edge lists, filters unvisited entries through the EEB0
// neighbour test and the step callback (ptmf at 0x9C), marks visited entries
// in a scratch bitmap and swaps double-buffered frontiers (work area comes
// from the FE48 locator block). True when the callback accepts a node or
// the finish flags are set.
bool CWalkGraph::searchWalkGraph(s32 startNode) {
    if ((this->*callback)(&nodes[startNode]))
        return true;
    u32 total = spawnDesc->nodeCount;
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
    memset(bits, 0, ((spawnDesc->nodeCount >> 5) + 1) * 4);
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
            const ScnWalkNode& from = nodes[*fr];
            u16 count = getEdge(from.edgeOffset);
            const u16* p = &getEdge(from.edgeOffset + 1);
            for (s32 k = 0; k < count; k++, p++) {
                if (bits[*p >> 5] & (1 << (*p & 31)))
                    continue;
                if (!scanNeighbors(&nodes[*p], *fr, 0))
                    continue;
                if ((this->*callback)(&nodes[*p]))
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
    if (contactFlags & 3)
        return true;
    return false;
}

// isNodeBlocked -- the node is closed.
bool CWalkGraph::isNodeBlocked(u32 nodeIndex) {
    return (nodes[nodeIndex].reserved8 & 2) != 0;
}

// stepWalker -- step the walker from `idx`: run the 0x9C callback on the
// start node, then hop up to 90 times: each pass scans the current node's
// edge list for a neighbour sharing a portal edge (x+, z+ or z- side) that
// passes the per-axis distance threshold (0x88/0x8C scaled, gated by the
// travel direction at 0x60/0x68); the callback runs on each accepted hop and
// ends the walk with true when it accepts.
bool CWalkGraph::stepWalker(s32 idx) {
    if ((this->*callback)(&nodes[idx]))
        return true;

    // the range the walk line covers; retail computes it and never uses it
    f32 maxX;
    f32 maxZ;
    f32 minX;
    f32 minZ;
    if (boxMax.x < boxMin.x) {
        maxX = boxMin.x;
        minX = boxMax.x;
    } else {
        maxX = boxMax.x;
        minX = boxMin.x;
    }
    if (boxMax.z < boxMin.z) {
        maxZ = boxMin.z;
        minZ = boxMax.z;
    } else {
        maxZ = boxMax.z;
        minZ = boxMin.z;
    }

    s32 pass = 0;
    while (++pass < 90) {
        const ScnWalkNode& cur = nodes[idx];
        idx = -1;
        CVec3 curMax;
        CVec3 curMin;
        setWalkRect(curMin, curMax, cur);
        u16 count = getEdge(cur.edgeOffset);
        const u16* p = &getEdge(cur.edgeOffset + 1);
        for (s32 k = 0; k < count; k++, p++) {
            const ScnWalkNode& next = nodes[*p];
            if (next.reserved8 & 2)
                continue;
            CVec3 portalMax;
            CVec3 portalMin;
            CVec3 nextMax;
            CVec3 nextMin;
            setWalkRect(nextMin, nextMax, next);
            // the walk line must cross the edge the two cells share
            if (curMax.x == nextMin.x) {
                if (dir.x <= 0.0f)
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
                if (!portalScaleX)
                    continue;
                f32 cross = portalScaleX * (curMax.x - boxMax.x) + boxMax.z;
                if (portalMax.z < cross)
                    continue;
                if (portalMin.z > cross)
                    continue;
            } else if (nextMax.x == curMin.x) {
                if (dir.x >= 0.0f)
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
                if (!portalScaleX)
                    continue;
                f32 cross = portalScaleX * (nextMax.x - boxMax.x) + boxMax.z;
                if (portalMax.z < cross)
                    continue;
                if (portalMin.z > cross)
                    continue;
            } else if (curMax.z == nextMin.z) {
                if (dir.z <= 0.0f)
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
                if (!portalScaleZ)
                    continue;
                f32 cross = portalScaleZ * (curMax.z - boxMax.z) + boxMax.x;
                if (portalMax.x < cross)
                    continue;
                if (portalMin.x > cross)
                    continue;
            } else if (nextMax.z == curMin.z) {
                if (dir.z >= 0.0f)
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
                if (!portalScaleZ)
                    continue;
                f32 cross = portalScaleZ * (nextMax.z - boxMax.z) + boxMax.x;
                if (portalMax.x < cross)
                    continue;
                if (portalMin.x > cross)
                    continue;
            } else {
                continue;
            }
            if ((this->*callback)(&nodes[*p]))
                return true;
            idx = *p;
            break;
        }
        if (idx == -1)
            break;
    }
    return false;
}
