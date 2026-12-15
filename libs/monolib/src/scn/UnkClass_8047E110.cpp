// Translation unit: monolib/src/scn/UnkClass_8047E110
// Unknown scene class implementation.
//
// Status: Only sinit_80481E68 is FULL_MATCH (empty .ctors hook, 4 bytes).
//         Remaining 29 functions are NOT_STARTED stubs.

#include "libs/monolib/src/scn/UnkClass_8047E110.hpp"
#include <monolib/math/CVec3.hpp>
#include <revolution/os/OSFastCast.h>
#include <math.h>
#include <string.h>
#include <monolib/scn/CScnItemCameraNw4r.hpp>
#include <monolib/scn/UnkClass_8047CD0C.hpp>

using ml::CVec3;

// scratch bitmap allocator (coli unit); retail symbol is C-linkage
extern "C" void* Coli_GetBitTable_5A68();

// stride-8 threshold slot overlaid at 0x24 by scanNeighbors
struct ScnSlot8 {
    f32 value;
    f32 pad;
};


// Data-global imports referenced by the accessors below (retail names).
// A890/A8A0 are defined in this TU (see tools/coop/lbls_exclusions.json):
// planting the conversion magic under its retail name lets MWCC's literal
// pool unify the builtin int->float conversions onto it.
extern "C" const f32 lbl_eu_8066A890; // box half-size / clearance radius
// nw4r db Warning rodata strings
// Walk-box waypoint table (3 x 12-byte blocks, initialized on first use by
// fetchWalkTarget) and its init-once flag. Defined in UnkClass_8047CD0C.cpp.
extern u8 sWalkWaypointTable[0x30];
extern s8 sWalkWaypointInitFlags[8]; // init-once flag (read as signed char)

union F64Conv_A8A0 {
    f64 d;
    u32 w[2];
};
static inline f64 s32ToF64_A8A0(s32 v) {
    F64Conv_A8A0 c;
    c.w[0] = 0x43300000u;
    c.w[1] = (u32)v ^ 0x80000000u;
    return c.d - 4503601774854144.0;
}

// scanNeighbors is declared with its recovered signature in the owning
// class header; call sites use ordinary C++ member syntax below.
// No TU-local pre-mangled C-linkage redeclaration is needed.
//

static inline void setWalkRect(CVec3& min, CVec3& max, const ScnWalkNode& node) {
    min.x = 0.5f * (f32)(node.x);
    max.x = min.x + 0.5f * (f32)(node.width + 1);
    min.z = 0.5f * (f32)(node.z);
    max.z = min.z + 0.5f * (f32)(node.depth + 1);
}

// ============================================================
// FULL_MATCH functions
// ============================================================

/**
 * sinit_80481E68 -- static initializer registered in .ctors.
 *
 * Empty body (just blr). Referenced from the .ctors section at
 * 0x804FA158 to trigger TU-level construction ordering.
 *
 * Retail: 4E 80 00 20  (blr)
 */
extern "C" void sinit_80481E68() {}

// ============================================================
// NOT_STARTED stubs (to be decompiled)
// ============================================================

// func_8047E110 -- rebase-copy a spawn descriptor into this manager: raw
// offsets in the descriptor are converted to absolute pointers, the two
// distance fields are summed with the clearance radius, the referenced sub-
// block pointer is stored and the null member-pointer slot is filled.
// __ptmf_null viewed as a u32 triplet (see CREvtModelMap ptmf-copy shape):
// the post-increment walk makes MWCC fold the low half into a single
// lwzu @l at first use instead of an eager addi.
extern const u32 __ptmf_null[3];

void UnkClass_8047E110::init(WalkSpawnDesc* desc) {
    // null member-pointer slot: triplet copy; elem0 through a temp stored
    // late (retail keeps it across the [4]-slot store), elem1/elem2 direct
    spawnDesc = (u32)desc;
    // clearance radius: loaded up front so the f-sum below reuses it
    f32 clearance = 1.0f;
    nodes = (ScnWalkNode*)((u32)desc + desc->offNodes);
    nodeRefs = (ScnNodeRef*)((u32)desc + desc->offEdges);
    links = (ScnRec10*)((u32)desc + desc->offField14);
    field_0x10 = (u32)desc + desc->offField24;
    edges = (u16*)((u32)desc + desc->offField1C);
    waypointCellSize = desc->waypointCellSize;
    vertClearance = baseVertClearance = clearance + desc->vertClearanceMargin;
    const WalkDescRef* ref = (const WalkDescRef*)((u32)desc + desc->offRef);
    boundsBlock = (u32)ref;
    kdNodePool = (u32)desc + ref->relField1C;
    projSlotPool = (u32)desc + ref->relField18;
    callback = NULL;
}

// findNodeContaining -- point-in-walk-region lookup: validate the position against
// the open interval of the bounds block pointed to by 0x3C (strict compares),
// then walk the kd-tree (node pool at 0x40, projection slots at 0x44, lists at
// 0x14 offset by bounds word 5) down to a leaf and scan its quantized waypoint
// rects for one containing the point. Returns the entry index or -1.
// The retail Fv symbol maps, via the symbol map, to this member's emitted
// C++ name; the recovered parameters come from the caller register setup.
// Member syntax keeps the same ABI (this in r3, position in r4).
s32 UnkClass_8047E110::findNodeContaining(const ml::CVec3* pos)
{
    UnkClass_8047E110& m = *this;
    const f32* bnd = (const f32*)m.boundsBlock;
    // inclusive bounds interval, stored high/low; nested ifs so every failed
    // test converges on the single shared return block
    if (bnd[1] >= pos->x)
        if (pos->x >= bnd[2])
            if (bnd[3] >= pos->z)
                if (pos->z >= bnd[4]) {

    u32 word5 = ((const u32*)bnd)[5];
    const ScnSlot8* slots = (const ScnSlot8*)m.projSlotPool;
    const ScnKdNode* nodePool = (const ScnKdNode*)m.kdNodePool;
    const u16* edges = this->edges;
    const ScnKdNode* node = nodePool;
    const u16* list = edges + word5;
    u32 probe = 1;
    for (;;) {
        const ScnKdNode& nd = *node;
        const ScnSlot8* sb = &slots[nd.slotB];
        const ScnSlot8* sa = &slots[nd.slotA];
        // cell projection against the A-slot origin, scaled by the B-slot size
        f32 dx = pos->x - sa->value;
        s32 ix = dx * sb->value;
        f32 dz = pos->z - sa->pad;
        s32 iz = dz * sb->pad;
        s32 cell;
        if (ix < 0 || ix >= ((nd.dims >> 4) & 0xF))
            return -1;
        if (iz < 0 || iz >= (nd.dims & 0xF))
            return -1;
        cell = ix * (nd.dims & 0xF) + iz;
        u16 edgeBase = nd.edgeBase;
        u16 mask = nd.mask;
        cell = ix * (nd.dims & 0xF) + iz;
        u16 e = list[edgeBase + cell];
        if (((probe << cell) & mask) != 0) {
            // leaf: the list word indexes a waypoint rect sublist (count +
            // entries)
            const u16* q = &list[e + 1];
            u16 count = list[e];
            for (s32 k = 0; k < count; k++, q++) {
                u16 ent = *q;
                const ScnNodeRef& wp = m.nodeRefs[ent];
                f32 fy = __OSs16tof32((s16*)&wp.q0); // GQR5 dequantized
                f32 fz = __OSs16tof32((s16*)&wp.q1);
                f32 cc = m.waypointCellSize;
                if (fy + cc > pos->x && fy <= pos->x && fz + cc > pos->z
                    && fz <= pos->z)
                    return ent;
            }
            return -1;
        }
        // internal cell: the list word is the stride-8 child index
        if (e == 0)
            break;
        node = (const ScnKdNode*)((const u8*)nodePool + (e << 3));
    }
    return -1;
                }
    return -1;
}

// findClosestNeighbor -- neighbour search around a walk cell: scan the second
// candidate list of record `index` (stride-10 pool at 0x8), apply the box/
// flag visibility gate, expand each node's s16 rect by `clearance` and track
// the closest node to `pos`, with a priority scheme for flagged nodes.
s32 UnkClass_8047E110::findClosestNeighbor(const ml::CVec3* pos,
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
        f32 dy = __fabs(pos->y - node->xPos);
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

// Real-signature views of the findNodeContaining / findClosestNeighbor member stubs
// (retail Fv mangling; signatures recovered from caller register setup).
// func_8047E62C -- two-stage segment solve: E1B0 (point-in-box) then E390
// (neighbour search with clearance); both results stored, 1 on success.
s32 UnkClass_8047E110::findNode(u32* outSeg, u32* outNode, const ml::CVec3* pos, f32 clearance) {
    s32 seg = findNodeContaining(pos);
    *outSeg = seg;
    if (seg != -1) {
        s32 node = findClosestNeighbor(pos, seg, clearance);
        *outNode = node;
        if (node != -1)
            return 1;
    }
    return 0;
}

// resolveNodeAtPos -- re-resolve the node under `pos`, starting from node
// `idx` of region `value`. Takes `idx` when `pos` lies in its cell (a closed
// node only while the walk box is active), otherwise looks for a usable
// linked node whose cell holds `pos`: a closed one only within the height
// step limits, an open one only when `pos` lies strictly inside. The cell
// tests allow `clearance` of slack and a vertical gap up to vertClearance.
s32 UnkClass_8047E110::resolveNodeAtPos(u32* outValue, u32* outNode, s32 value, s32 idx, const ml::CVec3* pos,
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
        && ml::math::abs(pos->y - node.xPos) <= vertClearance) {
        if ((node.reserved8 & 2) && (flags & 1)) {
            *outValue = value;
            *outNode = idx;
            return 1;
        }
        nearby = true;
    }
    if (pos->x >= minX && pos->z >= minZ && pos->x <= maxX && pos->z <= maxZ
        && ml::math::abs(pos->y - node.xPos) <= vertClearance) {
        *outValue = value;
        *outNode = idx;
        return 1;
    }

    s32 found = -1;
    u16 count = edges[node.edgeOffset];
    const u16* p = &edges[node.edgeOffset + 1];
    for (s32 k = 0; k < count; k++, p++) {
        s32 id = *p;
        u32 walkFlags = flags;
        const ScnWalkNode& next = nodes[id];
        if (!isNodeUsable(&next))
            continue;
        f32 nextMinX = 0.5f * (f32)next.x;
        f32 nextMinZ = 0.5f * (f32)next.z;
        if (x1 >= nextMinX && z1 >= nextMinZ) {
            f32 nextMaxX = 0.5f * (f32)(next.x + next.width + 1);
            f32 nextMaxZ = 0.5f * (f32)(next.z + next.depth + 1);
            if (x0 <= nextMaxX && z0 <= nextMaxZ
                && ml::math::abs(pos->y - next.xPos) <= vertClearance) {
                if (next.reserved8 & 2) {
                    // closed node: only while the walk box is active, and
                    // within the height step limits
                    if (walkFlags & 1) {
                        if (next.xPos < node.xPos) {
                            if (heightLimit[0] < node.xPos - next.xPos)
                                continue;
                        } else if (next.xPos > node.xPos) {
                            if (heightLimit[1] < next.xPos - node.xPos)
                                continue;
                        }
                        found = id;
                        break;
                    }
                } else if (pos->x >= nextMinX && pos->z >= nextMinZ
                           && pos->x <= nextMaxX && pos->z <= nextMaxZ) {
                    found = id;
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
            return 1;
        }
    } else if (nearby) {
        *outValue = value;
        *outNode = idx;
        return 1;
    }
    return 0;
}

// buildCandidateList -- build a candidate node list for record pair (a,b). When
// node b's low flag is set, filter the edge list selected by walk-table record
// a: keep entries whose group byte (found by locating b in the candidate
// slots) matches a's slot for the requested side. Otherwise breadth-first
// expand from b through EEB0-vetted neighbours until a flagged node yields a
// filtered sublist.
inline s32 UnkClass_8047E110::collectGroupLinks(u16* out, const u16* list, s32 count,
    s32 region, s32 node) {
    // the side group of the link that reaches `node`
    s32 group;
    s32 n = 0;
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
    // keep the links that leave `region` on that side
    for (s32 i = 0; i < count; i++) {
        u16 id = list[i];
        const ScnRec10& link = links[id];
        if (region == link.coord[0]) {
            if (group == link.grp[0])
                out[n++] = id;
        } else if (group == link.grp[1]) {
            out[n++] = id;
        }
    }
    return n;
}

s32 UnkClass_8047E110::buildCandidateList(u16* out, s32 a, s32 b, s32 mode)
{
    const u16* fr;
    u16* dst;
    u16 id;
    u16* frontier;
    u16* other;
    const ScnNodeRef& region = nodeRefs[a];
    const u16* list = &edges[region.linkList];
    s32 count = *list++;
    if (nodes[b].reserved8 & 1)
        return collectGroupLinks(out, list, count, a, b);
    // breadth-first from b, inside the region, to the first linked node
    other = out + region.nodeCount;
    u32* bits = (u32*)::Coli_GetBitTable_5A68();
    memset(bits, 0, ((region.nodeCount >> 5) + 1) * 4);
    frontier = out;
    frontier[0] = b;
    bits[(b - region.nodeBase) >> 5] |= 1 << ((b - region.nodeBase) & 31);
    s32 frontierCount = 1;
    while (frontierCount != 0) {
        fr = frontier;
        dst = other;
        s32 n = frontierCount;
        frontierCount = 0;
        for (s32 i = 0; i < n; i++) {
            const ScnWalkNode& from = nodes[*fr];
            u16 ecnt = edges[from.edgeOffset];
            const u16* ep = &edges[from.edgeOffset + 1];
            for (s32 k = 0; k < ecnt; k++, ep++) {
                id = *ep;
                s32 c = id - region.nodeBase;
                if (c < 0 || c >= region.nodeCount)
                    continue;
                if (bits[c >> 5] & (1 << (c & 31)))
                    continue;
                const ScnWalkNode& next = nodes[id];
                if (!scanNeighbors(&next, *fr, mode))
                    continue;
                if (next.reserved8 & 1)
                    return collectGroupLinks(out, list, count, a, id);
                *dst++ = id;
                frontierCount++;
                bits[c >> 5] |= 1 << (c & 31);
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
bool UnkClass_8047E110::scanNeighbors(const ScnWalkNode* info,
    s32 value, s32 slotSel) {
    u32 flags = this->flags;
    u16 f8;
    if (flags & 1) {
        f8 = info->reserved8;
        if (f8 & 2) {
            // a closed node: the first neighbour other than `value` decides,
            // by the height step between the two against the slot's limit
            u16 count = edges[info->edgeOffset];
            const u16* p = &edges[info->edgeOffset + 1];
            for (s32 k = 0; k < count; k++, p++) {
                u16 n = *p;
                if (n == value)
                    continue;
                f32 dn = nodes[n].xPos;
                f32 dv = nodes[value].xPos;
                if (dv < dn) {
                    if (!(heightLimit[slotSel == 0] >= dn - dv))
                        goto fail;
                    return true;
                } else if (dv > dn) {
                    if (!(heightLimit[slotSel] >= dv - dn))
                        goto fail;
                    return true;
                }
                return true;
            fail:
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
// one link at a time towards its own seed front (0x8000 backwards, 0x4000
// forwards), taking a visited neighbour of the same phase with a smaller
// distance. Returns the path length, or 0 when it would not fit.
s32 UnkClass_8047E110::expandWalkPath(u16* out, s32 seed, s32 depth)
{
    u16* dist = (u16*)waypointTable;
    u32* bits = (u32*)::Coli_GetBitTable_5A68();
    s32 len[2];
    u16 limit[2];
    s32 mid;
    if (dist[seed] & 0x8000) {
        len[0] = mid = depth - 1;
        len[1] = depth;
        limit[0] = dist[seed] & 0x3FFF;
        limit[1] = (dist[seed] & 0x3FFF) + 1;
    } else {
        len[0] = mid = depth + 1;
        len[1] = depth - 1;
        limit[1] = dist[seed] & 0x3FFF;
        limit[0] = limit[1] + 2;
    }
    if (len[0] + len[1] + 1 >= sWalkTableLocator.mStride)
        return 0;

    out[mid] = seed;
    for (s32 half = 0; half < 2; half++) {
        u16 best = limit[half];
        s32 link = seed;
        u16 phase;
        s32 step;
        if (half == 0) {
            phase = 0x8000;
            step = -1;
        } else {
            step = 1;
            phase = 0x4000;
        }
        u16* dst = &out[mid + step];
        s32 count = len[half];
        for (s32 i = 0; i < count; i++, dst += step) {
            const ScnRec10& rec = links[link];
            for (s32 axis = 0; axis < 2; axis++) {
                const ScnNodeRef& region = nodeRefs[rec.coord[axis]];
                s32 grp = rec.grp[axis];
                u16 linkCount = edges[region.linkList];
                const u16* p = &edges[region.linkList + 1];
                for (s32 k = 0; k < linkCount; k++, p++) {
                    u16 id = *p;
                    if (id == link)
                        continue;
                    const ScnRec10& next = links[id];
                    // the side of the neighbour facing this region
                    if (grp != next.grp[rec.coord[axis] != next.coord[0]])
                        continue;
                    if (!(bits[id >> 5] & (1 << (id & 31))))
                        continue;
                    u16 d = dist[id];
                    if (!(phase & d))
                        continue;
                    d &= 0x3FFF;
                    if (d < best) {
                        *dst = id;
                        best = d;
                        axis = 10;
                        link = *p;
                        break;
                    }
                }
            }
        }
    }
    return len[0] + len[1] + 1;
}

// computeWalkDirection -- unit direction (in the xz plane) from `pos` toward
// node `to`, coming from node `from`. When the two nodes are linked the
// target is the middle of the edge their cells share, moved to the far cell's
// side once `pos` already lies within that edge's span; otherwise it is the
// centre of `to`.
void UnkClass_8047E110::computeWalkDirection(ml::CVec3* out,
    const ml::CVec3* pos, s32 from, s32 to) {
    CVec3 target;
    CVec3 fromMax;
    CVec3 toMax;
    CVec3 fromMin;
    CVec3 toMin;
    const ScnWalkNode& a = nodes[from];
    const ScnWalkNode& b = nodes[to];
    setWalkRect(toMin, toMax, b);

    bool linked;
    {
        u16 count = edges[a.edgeOffset];
        const u16* p = &edges[a.edgeOffset + 1];
        for (s32 k = 0; k < count; k++, p++) {
            if (to == *p) {
                linked = true;
                goto done;
            }
        }
        linked = false;
    done:;
    }

    if (linked) {
        setWalkRect(fromMin, fromMax, a);
        target.y = 0.5f * (a.xPos + b.xPos);
        if (fromMax.x == toMin.x) {
            f32 hi = fromMax.z < toMax.z ? fromMax.z : toMax.z;
            f32 lo = fromMin.z > toMin.z ? fromMin.z : toMin.z;
            target.z = 0.5f * (hi + lo);
            if (lo < pos->z && hi > pos->z)
                target.x = toMax.x;
            else
                target.x = fromMax.x;
        } else if (toMax.x == fromMin.x) {
            f32 hi = fromMax.z < toMax.z ? fromMax.z : toMax.z;
            f32 lo = fromMin.z > toMin.z ? fromMin.z : toMin.z;
            target.z = 0.5f * (hi + lo);
            if (lo < pos->z && hi > pos->z)
                target.x = toMin.x;
            else
                target.x = toMax.x;
        } else if (fromMax.z == toMin.z) {
            f32 hi = fromMax.x < toMax.x ? fromMax.x : toMax.x;
            f32 lo = fromMin.x > toMin.x ? fromMin.x : toMin.x;
            target.x = 0.5f * (hi + lo);
            if (lo < pos->x && hi > pos->x)
                target.z = toMax.z;
            else
                target.z = fromMax.z;
        } else if (toMax.z == fromMin.z) {
            f32 hi = fromMax.x < toMax.x ? fromMax.x : toMax.x;
            f32 lo = fromMin.x > toMin.x ? fromMin.x : toMin.x;
            target.x = 0.5f * (hi + lo);
            if (lo < pos->x && hi > pos->x)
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

// fetchWalkTarget -- fetch the walk-target point for node `idx`: validates the
// walk box, the node flag bits and a distance test against node `idx2`, then
// copies the selected 12-byte waypoint block into `out`. The 0x30-byte
// waypoint table is filled in on first use.
s32 UnkClass_8047E110::fetchWalkTarget(ScnVecWords* out, s32 idx, s32 idx2)
{
    UnkClass_8047E110& m = *this;
    const ScnWalkNode& node = m.nodes[idx];

    if ((m.flags & 1) && (node.reserved8 & 2) &&
        node.xPos - m.nodes[idx2].xPos >= 2.0f) {
        const ScnWalkNode* nodes = m.nodes;
        u16 flags = node.reserved8;
        s32 sel = (flags >> 12) & 0xF;
        if (!(s8)sWalkWaypointInitFlags[0]) {
            // waypoint table layout (f32 triples):
            //   block 0: {A8AC, A8AC, A8B4}  block 1: {A8AC, A8AC, A890}
            //   block 2: {A8B4, A8AC, A8AC}  block 3: {A890, A8AC, A8AC}
            const f32 vDepth = -1.0f;
            const f32 vFlat = lbl_eu_8066A8AC;
            ((f32*)sWalkWaypointTable)[0] = vFlat;
            f32* wp = (f32*)sWalkWaypointTable;
            const f32 vHalf = 1.0f;
            wp[1] = vFlat;
            wp[2] = vDepth;
            wp[3] = vFlat;
            wp[4] = vFlat;
            wp[5] = vHalf;
            wp[6] = vDepth;
            wp[7] = vFlat;
            wp[8] = vFlat;
            wp[9] = vHalf;
            wp[10] = vFlat;
            wp[11] = vFlat;
            sWalkWaypointInitFlags[0] = 1;
        }

        // high nibble of the flag halfword selects the waypoint block
        const ScnVecWords* blocks = (const ScnVecWords*)sWalkWaypointTable;
        *out = blocks[sel];
        return 1;
    }
    return 0;
}

// floodFillWalkTable -- meet-in-the-middle flood fill over the region links:
// the first `count1` ids of the cursor buffer are seeded with phase 0x8000
// and the next `count2` with 0x4000 (all marked in the scratch bitmap). Each
// pass expands every frontier link through its two regions' link lists into
// the swap buffer, giving each new link its parent's distance + 1. When an
// already-visited link of the other phase is reached the fronts have met and
// expandWalkPath backfills the path. Returns its result, or 0 once either
// phase dies out.
s32 UnkClass_8047E110::floodFillWalkTable(u16* out, s32 count1, s32 count2)
{
    u16* dist = (u16*)waypointTable;
    u32* bits = (u32*)::Coli_GetBitTable_5A68();
    u32 entries = ((const WalkSpawnDesc*)spawnDesc)->walkTableEntryCount;
    u16* cur = (u16*)tableCursor;
    u16* next = cur + ((entries >> 1) + 10);
    s32 i;
    s32 n;
    s32 depth;
    memset(bits, 0, ((entries >> 5) + 1) * 4);

    for (i = 0; i < count1; i++) {
        bits[cur[i] >> 5] |= 1 << (cur[i] & 31);
        dist[cur[i]] = 0x8000;
    }
    n = count1 + count2;
    for (i = count1; i < n; i++) {
        bits[cur[i] >> 5] |= 1 << (cur[i] & 31);
        dist[cur[i]] = 0x4000;
    }

    depth = 1;
    while (n != 0) {
        s32 count = n;
        u16* dst = next;
        s32 phases = 0;
        n = 0;
        for (s32 j = 0; j < count; j++) {
            const ScnRec10& rec = links[cur[j]];
            for (s32 axis = 0; axis < 2; axis++) {
                s32 grp = rec.grp[axis];
                const ScnNodeRef& region = nodeRefs[rec.coord[axis]];
                u16 linkCount = edges[region.linkList];
                const u16* p = &edges[region.linkList + 1];
                for (s32 k = 0; k < linkCount; k++, p++) {
                    u16 id = *p;
                    const ScnRec10& link = links[id];
                    // the side of the neighbour facing this region
                    if (grp != link.grp[rec.coord[axis] != link.coord[0]])
                        continue;
                    u32 bit = 1 << (id & 31);
                    if (!(bits[id >> 5] & bit)) {
                        bits[id >> 5] |= bit;
                        n++;
                        *dst++ = *p;
                        dist[*p] = dist[cur[j]] + 1;
                        phases |= dist[*p];
                    } else if (dist[id] & 0x8000) {
                        if (!(dist[cur[j]] & 0x8000))
                            return expandWalkPath(out, cur[j], depth);
                    } else if (dist[cur[j]] & 0x8000) {
                        return expandWalkPath(out, cur[j], depth);
                    }
                }
            }
        }
        // both fronts must still be growing
        if ((phases & 0xC000) == 0xC000) {
            u16* tmp = cur;
            cur = next;
            next = tmp;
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
s32 UnkClass_8047E110::queryWalkTable(u16* outResult, u16* outValue, s32 p1, s32 p2, s32 p3, s32 p4) {
    UnkClass_8047E110& m = *this;
    u32 wpTable = sWalkTableLocator.mField08;
    m.waypointTable = wpTable;
    const WalkSpawnDesc* desc = (const WalkSpawnDesc*)m.spawnDesc;
    m.tableCursor = wpTable + desc->walkTableEntryCount * 2;
    s32 count1 = buildCandidateList(
        (u16*)m.tableCursor, p1, p2, 0);
    if (count1 == 0)
        return 0;
    s32 count2 = buildCandidateList(
        (u16*)(m.tableCursor + count1 * 2), p3, p4, 1);
    if (count2 == 0)
        return 0;
    // scan list1 x list2 for the first shared entry
    const u16* list1 = (const u16*)m.tableCursor;
    const u16* list2 = list1 + count1;
    bool notFound;
    for (s32 i = 0; i < count1; i++) {
        const u16* q = list2;
        for (s32 j = 0; j < count2; j++, q++) {
            if (list1[i] == *q) {
                *outValue = list1[i];
                notFound = false;
                goto scanned;
            }
        }
    }
    notFound = true;
scanned:
    if (notFound) {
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
s32 UnkClass_8047E110::seedPathTable(u16* out, const u16* dist,
    const u32* bits, s32, s32, s32 from, s32 to, s32 depth) {
    s32 back;
    s32 fwd;
    s32 end;
    s32 i;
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
    for (i = end - 2; i >= 0; i--) {
        const ScnWalkNode& node = nodes[back];
        u16 d = dist[back];
        u16 count = edges[node.edgeOffset];
        const u16* p = &edges[node.edgeOffset + 1];
        for (s32 k = 0; k < count; k++, p++) {
            u16 id = *p;
            if (bits[id >> 5] & (1 << (id & 31))) {
                if (dist[id] < d) {
                    out[i] = id;
                    back = *p;
                    break;
                }
            }
        }
    }
    out[end] = fwd;
    for (i = 1; i < depth; i++) {
        const ScnWalkNode& node = nodes[fwd];
        u16 d = dist[fwd];
        u16 count = edges[node.edgeOffset];
        const u16* p = &edges[node.edgeOffset + 1];
        for (s32 k = 0; k < count; k++, p++) {
            u16 id = *p;
            if (bits[id >> 5] & (1 << (id & 31))) {
                if (dist[id] < d && dist[id] >= 10000) {
                    out[end + i] = id;
                    fwd = *p;
                    break;
                }
            }
        }
    }
    return end + depth;
}

// stepToBestNeighbor -- for each of `count` outputs, walk the edge list of node
// `start` and pick the first neighbour that lies inside the [baseIndex,
// limit) range, has its bit set in `bits`, and whose weight beats the current
// node's weight; that neighbour becomes the next start.
void UnkClass_8047E110::stepToBestNeighbor(u16* out, const u16* weights,
    const u32* bits, s32 start, s32 count, const ScnNodeRef& info) {
    // per-output greedy step: take the first lighter flagged neighbour of
    // `start` inside [base, base+limit) as the next node.
    for (s32 i = 0; i < count; out++, i++) {
        s32 base = info.nodeBase;
        u32 off = nodes[start].edgeOffset;
        u16 w = weights[start - base];
        u16 cnt = edges[off];
        const u16* p = &edges[off + 1];
        for (s32 k = 0; k < cnt; k++, p++) {
            u16 n = *p;
            s32 d = n - base;
            if (d >= 0 && d < info.nodeCount && (bits[d >> 5] & (1 << (d & 31)))
                && weights[d] < w) {
                *out = n;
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
s32 UnkClass_8047E110::findPathBfs(u16* outFound, u16* outBuf, s32 limit, s32 key, s32 goal, s32 recIdx) {
    const u16* fr;
    u16* dst;
    u16 start;
    s32 sel;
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
    u16* dist = (u16*)sWalkTableLocator.mField08;
    s32 span = region.nodeCount;
    u16* frontier = dist + span;
    u32* bits = (u32*)::Coli_GetBitTable_5A68();
    memset(bits, 0, ((region.nodeCount >> 5) + 1) * 4);
    frontier[0] = start;
    u16* other = frontier + span;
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
            u16 ecnt = edges[from.edgeOffset];
            const u16* ep = &edges[from.edgeOffset + 1];
            for (s32 k = 0; k < ecnt; k++, ep++) {
                s32 c = *ep - region.nodeBase;
                if (c < 0 || c >= region.nodeCount)
                    continue;
                if (bits[c >> 5] & (1 << (c & 31)))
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
                bits[c >> 5] |= 1 << (c & 31);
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
s32 UnkClass_8047E110::findPathBidirectional(u16* outPath, u16* outAux, s32 limit, s32 seedA, s32 seedB) {
    u16* dist;
    u32* bits;
    s32 n;
    u16* cur;
    u16* next;
    u32 cap;
    u32 total = ((const WalkSpawnDesc*)spawnDesc)->nodeCount;
    cap = total >> 1;
    if (total < 500)
        cap = total;
    cur = (u16*)sWalkTableLocator.mField08;
    next = cur + cap;
    dist = next + cap;
    bits = (u32*)::Coli_GetBitTable_5A68();
    memset(bits, 0, ((((const WalkSpawnDesc*)spawnDesc)->nodeCount >> 5) + 1) * 4);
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
            u16 edgeCount = edges[node.edgeOffset];
            const u16* p = &edges[node.edgeOffset + 1];
            if (d >= 10000) {
                // backward front: meets nodes below 10000
                for (s32 k = 0; k < edgeCount; k++, p++) {
                    u16 id = *p;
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
                    u16 id = *p;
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
        u16* tmp = cur;
        cur = next;
        next = tmp;
        depth++;
    }
    return 0;
}

bool UnkClass_8047E110::testPortalCrossing(const CVec3* position, s32 startNode,
    s32 goalNode, f32 clearance) {
    if (startNode == goalNode) return true;

    ScnWalkGraph& graph = *(ScnWalkGraph*)this;
    const ScnWalkNode& goalNodeData = graph.nodes[goalNode];
    CVec3 goalCenter;
    goalCenter.y = position->y;
    goalCenter.z = 0.5f * (f32)(goalNodeData.z)
        + 0.25f * (f32)(goalNodeData.depth + 1);
    goalCenter.x = 0.5f * (f32)(goalNodeData.x)
        + 0.25f * (f32)(goalNodeData.width + 1);
    CVec3 direction;
    direction = goalCenter - *position;

    f32 crossingX;
    f32 crossingZ;
    f32 deltaX;
    f32 deltaZ;
    f32 distance;
    f32 dzPerX;
    f32 dxPerZ;
    f32 maxX;
    f32 maxZ;
    f32 minX;
    f32 minZ;
    dzPerX = 0.0f;
    dxPerZ = 0.0f;
    if (direction.x != 0.0f) dzPerX = direction.z / direction.x;
    if (direction.z != 0.0f) dxPerZ = direction.x / direction.z;

    if (goalCenter.x < position->x) {
        maxX = position->x;
        minX = goalCenter.x;
    } else {
        maxX = goalCenter.x;
        minX = position->x;
    }

    if (goalCenter.z < position->z) {
        maxZ = position->z;
        minZ = goalCenter.z;
    } else {
        maxZ = goalCenter.z;
        minZ = position->z;
    }

    s32 frontierA[10];
    s32 frontierB[10];
    s32 pass;
    s32* frontier = frontierA;
    s32* next = frontierB;
    s32 frontierCount = 1;
    frontier[0] = startNode;
    f32 bestDistance = -100000.0f;

    pass = 0;
    while (frontierCount != 0 && ++pass < 90) {
        s32 nextCount = 0;
        for (s32 i = 0; i < frontierCount; ++i) {
            CVec3 currentMax;
            CVec3 currentMin;
            const ScnWalkNode& currentNode = graph.nodes[frontier[i]];
            u16* edges = graph.edges;
            setWalkRect(currentMin, currentMax, currentNode);
            u32 edgeOffset = currentNode.edgeOffset;
            u32 neighborOffset = edgeOffset + 1;
            u16 edgeCount = edges[edgeOffset];
            const u16* neighbors = edges + neighborOffset;

            for (s32 edge = 0; edge < edgeCount; ++edge) {
                s32 candidateIndex = neighbors[edge];
                const ScnWalkNode& candidateNode = graph.nodes[candidateIndex];
                CVec3 portalMax;
                CVec3 portalMin;
                CVec3 candidateMax;
                CVec3 candidateMin;
                setWalkRect(candidateMin, candidateMax, candidateNode);
                if (currentMax.x == candidateMin.x) {
                    if (maxX < currentMax.x - clearance || minX > currentMax.x + clearance)
                        continue;
                    if (currentMax.z < candidateMax.z)
                        portalMax.z = currentMax.z;
                    else
                        portalMax.z = candidateMax.z;
                    if (currentMin.z > candidateMin.z)
                        portalMin.z = currentMin.z;
                    else
                        portalMin.z = candidateMin.z;
                    portalMax.x = currentMax.x;
                    portalMin.x = currentMax.x;
                    if (dzPerX == 0.0f) continue;
                    crossingX = portalMax.x;
                    crossingZ = goalCenter.z + dzPerX * (crossingX - goalCenter.x);
                    if (portalMax.z - clearance < crossingZ) continue;
                    if (portalMin.z + clearance > crossingZ) continue;
                    goto crossingAccepted;
                } else if (candidateMax.x == currentMin.x) {
                    if (maxX < candidateMax.x - clearance || minX > candidateMax.x + clearance)
                        continue;
                    if (currentMax.z < candidateMax.z)
                        portalMax.z = currentMax.z;
                    else
                        portalMax.z = candidateMax.z;
                    if (currentMin.z > candidateMin.z)
                        portalMin.z = currentMin.z;
                    else
                        portalMin.z = candidateMin.z;
                    portalMax.x = candidateMax.x;
                    portalMin.x = candidateMax.x;
                    if (dzPerX == 0.0f) continue;
                    crossingX = portalMax.x;
                    crossingZ = goalCenter.z + dzPerX * (crossingX - goalCenter.x);
                    if (portalMax.z - clearance < crossingZ) continue;
                    if (portalMin.z + clearance > crossingZ) continue;
                    goto crossingAccepted;
                } else if (currentMax.z == candidateMin.z) {
                    if (maxZ < currentMax.z - clearance || minZ > currentMax.z + clearance)
                        continue;
                    portalMax.x = currentMax.x < candidateMax.x ? currentMax.x : candidateMax.x;
                    portalMin.x = currentMin.x > candidateMin.x ? currentMin.x : candidateMin.x;
                    portalMax.z = currentMax.z;
                    portalMin.z = currentMax.z;
                    if (dxPerZ == 0.0f) continue;
                    crossingZ = portalMax.z;
                    crossingX = goalCenter.x + dxPerZ * (crossingZ - goalCenter.z);
                    if (portalMax.x - clearance < crossingX) continue;
                    if (portalMin.x + clearance > crossingX) continue;
                    goto crossingAccepted;
                } else if (candidateMax.z == currentMin.z) {
                    if (maxZ < candidateMax.z - clearance || minZ > candidateMax.z + clearance)
                        continue;
                    portalMax.x = currentMax.x < candidateMax.x ? currentMax.x : candidateMax.x;
                    portalMin.x = currentMin.x > candidateMin.x ? currentMin.x : candidateMin.x;
                    portalMax.z = candidateMax.z;
                    portalMin.z = candidateMax.z;
                    if (dxPerZ == 0.0f) continue;
                    crossingZ = portalMax.z;
                    crossingX = goalCenter.x + dxPerZ * (crossingZ - goalCenter.z);
                    if (portalMax.x - clearance < crossingX) continue;
                    if (portalMin.x + clearance > crossingX) continue;
                    goto crossingAccepted;
                } else {
                    return false;
                }

crossingAccepted:
                deltaX = position->x - crossingX;
                deltaZ = position->z - crossingZ;
                distance = deltaX * deltaX + deltaZ * deltaZ;
                if (bestDistance < distance) {
                    bestDistance = distance;
                    if (goalNode == candidateIndex) return true;
                    next[nextCount++] = candidateIndex;
                }
            }
        }

        s32* swap = next;
        next = frontier;
        frontier = swap;
        frontierCount = nextCount;
    }
    return false;
}

// func_80480EF0 -- scan a node's neighbour list for `value` (direct edge test).
s32 UnkClass_8047E110::hasNeighbor(u32 nodeIndex, s32 value) {
    UnkClass_8047E110& m = *this;
    u16* edges = m.edges;
    s32 count = edges[m.nodes[nodeIndex].edgeOffset];
    const u16* e = &edges[m.nodes[nodeIndex].edgeOffset + 1];
    for (; count > 0; --count) {
        if (value == *e) return 1;
        ++e;
    }
    return 0;
}

// func_80480F48 -- compare two stride-10 records against `value`: locate which
// endpoint slot (+4/+6) of record A holds it, likewise for record B, then
// report whether the two slots' paired ids (+0/+2) agree.
bool UnkClass_8047E110::compareRecords(s32 value, s32 idxA, s32 idxB)
{
    const u16* recs = (const u16*)this->links;
    const u16* lo = recs + 2; // +4 endpoint slots
    const u16* hi;            // +6 endpoint slots (else arm only)
    s32 slotA;
    s32 slotB;
    if (lo[idxA * 5] == value) {
        slotA = 0;
        if (lo[idxB * 5] == value)
            slotB = 0;
        else if (recs[idxB * 5 + 3] == value)
            slotB = 1;
        else
            return false;
    } else {
        hi = recs + 3;
        if (hi[idxA * 5] == value) {
            slotA = 1;
            if (lo[idxB * 5] == value)
                slotB = 0;
            else if (hi[idxB * 5] == value)
                slotB = 1;
            else
                return false;
        } else {
            return false;
        }
    }
    const u16* ra = recs + idxA * 5;
    const u16* rb = recs + idxB * 5;
    return ra[slotA] == rb[slotB];
}

// func_80481014 -- activate/clear the walk box: a==b==0 clears it (flag bit 0
// off); otherwise write the clearance pair, position words and set the flag.
// Either way, advance the accumulated distance by `c`.
void UnkClass_8047E110::setWalkBox(f32 a, f32 b, const ScnVecWords* v, f32 c) {
    UnkClass_8047E110& m = *this;
    if (a == lbl_eu_8066A8AC) {
        if (b == lbl_eu_8066A8AC)
            goto clear;
    }
    // set: write the clearance pair, position words and raise the flag
    m.heightLimit[0] = b;
    m.heightLimit[1] = a;
    m.field_0x2C = v->field_0x0;
    m.field_0x30 = v->field_0x4;
    m.field_0x34 = v->field_0x8;
    m.flags |= 1;
    goto end;
clear:
    m.flags &= ~1;
end:
    m.vertClearance = m.baseVertClearance + c;
}

// probeWalkerContact -- walker contact probe: build the world position of the
// queried grid cell, reject it when it leaves the box (radius 0x7C, direction
// dot test); otherwise normalize the offset and record either the farthest
// miss (flags bit 0) or the best forward projection (bit 1).
bool UnkClass_8047E110::probeWalkerContact(const ScnWalkNode* node) {
    UnkClass_8047E110& m = *this;
    CVec3 pos;
    pos.x = 0.5f * (f32)node->x + 0.25f * (f32)(node->width + 1);
    pos.y = node->xPos;
    pos.z = 0.5f * (f32)node->z + 0.25f * (f32)(node->depth + 1);
    f32 dx = pos.x - m.boxMax.x;
    f32 dz = pos.z - m.boxMax.z;
    f32 dist2 = dx * dx + dz * dz;
    if (m.boxRadius * m.boxRadius <= dist2 && m.dir.x * dx + m.dir.z * dz > 0.0f) {
        f32 len = nw4r::math::FSqrt(dx * dx + dz * dz);
        f32 inv = 1.0f / len;
        dz *= inv;
        dx *= inv;
        f32 proj = m.dir.x * dx + m.dir.z * dz;
        if (proj > 0.45f) {
            m.contactPos = pos;
            return 1;
        }
        if (m.contactFlags & 2) {
            if (m.bestProj < proj) {
                m.contactPos = pos;
                m.bestProj = proj;
            }
        } else {
            m.contactFlags |= 2;
            m.contactPos = pos;
            m.bestProj = proj;
        }
        return 0;
    }
    if (!(m.contactFlags & 2) && m.farthestMissDist2 < dist2) {
        m.farthestMissDist2 = dist2;
        m.contactFlags |= 1;
        m.contactPos = pos;
    }
    return 0;
}

// func_804812D8 -- point-in-node test against the active walk box: the node
// cell (expanded one cell up/right) must overlap the box horizontally and in z,
// and the node plane must be within vertical clearance of the box floor.
bool UnkClass_8047E110::isNodeInWalkBox(const ScnWalkNode* node) {
    UnkClass_8047E110& m = *this;
    // branch-forward shape: beq takes the check body, fall-through returns 0
    if (!(node->reserved8 & 2))
        goto checks;
    return false;
checks:
    if (!((0.5f * (f32)(node->x)) <= m.boxMax.x))
        goto fail;
    if (!((0.5f * (f32)(node->x + node->width + 1)) >= m.boxMin.x))
        goto fail;
    if (!((0.5f * (f32)(node->z)) <= m.boxMax.z))
        goto fail;
    if (!((0.5f * (f32)(node->z + node->depth + 1)) >= m.boxMin.z))
        goto fail;
    // float local forces the frsp rounding step seen in retail
    f32 dy = __fabs(m.boxMin.y - node->xPos);
    if (dy < m.vertClearance)
        return true;
fail:
    return false;
}

// func_804813E8 -- point-in-node test around the reference point kept at
// 0x54/0x58/0x5C: the point must lie inside the node cell expanded by one cell
// on every side and within vertical clearance of the node plane.
bool UnkClass_8047E110::isNodeAtPosition(const ScnWalkNode* node) {
    UnkClass_8047E110& m = *this;
    if (!((0.5f * (f32)(node->x)) <= m.boxMax.x))
        goto fail;
    if (!((0.5f * (f32)(node->x + node->width + 1)) >= m.boxMax.x))
        goto fail;
    if (!((0.5f * (f32)(node->z)) <= m.boxMax.z))
        goto fail;
    if (!((0.5f * (f32)(node->z + node->depth + 1)) >= m.boxMax.z))
        goto fail;
    // float local forces the frsp rounding step seen in retail
    f32 dy = __fabs(m.boxMax.y - node->xPos);
    if (!(dy < m.vertClearance))
        goto fail;
    return true;
fail:
    return false;
}

// rebuildWalkBox -- rebuild the walk box corners from two points, derive the
// travel direction (normalized, with degenerate handling), reset the contact
// flags and refresh the reference block at 0x9C.
void UnkClass_8047E110::rebuildWalkBox(const ml::CVec3* cornerA, const ml::CVec3* cornerB, f32 paramF) {
    UnkClass_8047E110& mgr = *this;
    mgr.contactFlags = 0;
    *(ScnVecWords*)&mgr.boxMin = *(const ScnVecWords*)cornerA;
    *(ScnVecWords*)&mgr.boxMax = *(const ScnVecWords*)cornerB;
    const CVec3& boxMin = mgr.boxMin;
    const CVec3& boxMax = mgr.boxMax;
    CVec3 dir = boxMin - boxMax;
    mgr.boxRadius = paramF;
    mgr.farthestMissDist2 = lbl_eu_8066A8AC;
    mgr.bestProj = -1.0f;
    mgr.dir = dir;
    if (mgr.dir.x != lbl_eu_8066A8AC || mgr.dir.z != lbl_eu_8066A8AC) {
        f32 lenSq = mgr.dir.z * mgr.dir.z
            + (mgr.dir.x * mgr.dir.x + mgr.dir.y * mgr.dir.y);
        if (lbl_eu_8066A8AC == lenSq) {
            mgr.dir = CVec3::zero;
        } else {
            PSVECNormalize(mgr.dir, mgr.dir);
        }
    } else {
        // degenerate: axis-aligned fallback direction
        mgr.dir.x = lbl_eu_8066A8AC;
        mgr.dir.y = lbl_eu_8066A8AC;
        mgr.dir.z = lbl_eu_8066A890;
    }
    // interleaved load/store order matters for byte-identity: word A is
    // fetched (lwzu), word B feeds its store before A's, then word C loads.
    mgr.callback = &UnkClass_8047E110::probeWalkerContact;
}

// func_8048163C -- build the walk box (half-size lbl_eu_8066A890) around `v`
// into 0x48-0x5C, reset the contact flags (0x90) and refresh the reference
// block at 0x9C from the data global.
void UnkClass_8047E110::setWalkBoxCenter(const ml::CVec3* v) {
    UnkClass_8047E110& m = *this;
    m.contactFlags = 0;
    m.boxMin.y = v->y;
    m.boxMax.y = v->y;
    m.boxMin.x = v->x - lbl_eu_8066A890;
    m.boxMin.z = v->z - lbl_eu_8066A890;
    m.boxMax.x = lbl_eu_8066A890 + v->x;
    m.boxMax.z = lbl_eu_8066A890 + v->z;
    // interleaved load/store order matters for byte-identity: word A is
    // fetched (lwzu), word B feeds its store before A's, then word C loads.
    m.callback = &UnkClass_8047E110::isNodeInWalkBox;
}

// func_8048169C -- build the walk box from a min/max corner pair: corners go
// to 0x48/0x54, the size delta seeds the travel direction at 0x60-0x68, the
// ratios z/x and x/z whenever the corresponding direction axis isn't 1.0,
// the contact flags clear and the reference block at 0x9C reloads.
void UnkClass_8047E110::setWalkBoxBounds(const ml::CVec3* cornerMin, const ml::CVec3* cornerMax) {
    UnkClass_8047E110& m = *this;
    m.contactFlags = 0;
    *(ScnVecWords*)&m.boxMin.x = *(const ScnVecWords*)cornerMin;
    *(ScnVecWords*)&m.boxMax.x = *(const ScnVecWords*)cornerMax;
    const CVec3& boxMin = *(const CVec3*)&m.boxMin.x;
    const CVec3& boxMax = *(const CVec3*)&m.boxMax.x;
    // operator- lowers to a VEC3Sub temp plus set(); keeping the named local
    // makes MWCC spill through two stack blocks like retail before the copy
    // into the direction member.
    CVec3 dir = boxMax - boxMin;
    m.dir = dir;
    m.portalScaleZ = lbl_eu_8066A8AC;
    m.portalScaleX = lbl_eu_8066A8AC;
    if (m.dir.x != lbl_eu_8066A8AC) {
        m.portalScaleX = m.dir.z / m.dir.x;
    }
    if (m.dir.z != lbl_eu_8066A8AC) {
        m.portalScaleZ = m.dir.x / m.dir.z;
    }
    m.callback = &UnkClass_8047E110::isNodeAtPosition;
}

// searchWalkGraph -- BFS over the walk graph from `startNode`: each pass scans
// the frontier's edge lists, filters unvisited entries through the EEB0
// neighbour test and the step callback (ptmf at 0x9C), marks visited entries
// in a scratch bitmap and swaps double-buffered frontiers (work area comes
// from the FE48 locator block). Returns 1 when the callback accepts a node or
// the finish flags are set.
s32 UnkClass_8047E110::searchWalkGraph(s32 startNode) {
    UnkClass_8047E110& mgr = *this;
    // the ptmf slot stays in memory; calls lower to __ptmf_scall with r12 =
    // this + 0x9C recomputed at each call site
    if ((this->*callback)(&mgr.nodes[startNode]))
        return 1;
    u32 total = ((const WalkSpawnDesc*)mgr.spawnDesc)->nodeCount;
    // speculative shift shape: compute cap>>1 first, overwrite when small
    u32 cap = total >> 1;
    if (total < 500)
        cap = total;
    u32* bits;
    s32 count;
    s32 pass;
    u16* front = (u16*)sWalkTableLocator.mField08;
    bits = (u32*)::Coli_GetBitTable_5A68();
    // size re-read through the manager so the load isn't reused
    memset(bits, 0,
        ((((const WalkSpawnDesc*)mgr.spawnDesc)->nodeCount >> 5) + 1) * 4);
    front[0] = (u16)startNode;
    bits[startNode >> 5] |= 1u << (startNode & 31);
    count = 1;
    pass = 0;
    u16* next = front + cap;
    while (count != 0) {
        s32 prevCount = count;
        count = 0;
        u16* dst = next;
        for (s32 i = 0; i < prevCount; ++i) {
            const ScnWalkNode& node = mgr.nodes[front[i]];
            u16 ecnt = mgr.edges[node.edgeOffset];
            const u16* ep = &mgr.edges[node.edgeOffset + 1];
            for (s32 k = 0; k < ecnt; ++k) {
                u16 ent = ep[k];
                if (bits[ent >> 5] & (1u << (ent & 31)))
                    continue;
                // entries re-read through ep/front after every call: the dst/
                // bitmap stores may alias the queues, forcing the reloads
                if (!scanNeighbors(
                        &mgr.nodes[ep[k]], front[i],
                        0))
                    continue;
                if ((this->*callback)(&mgr.nodes[ep[k]]))
                    return 1;
                *dst++ = ep[k];
                bits[ep[k] >> 5] |= 1u << (ep[k] & 31);
                ++count;
            }
        }
        u16* tmp = front;
        front = next;
        next = tmp;
        if (pass++ >= 30)
            break;
    }
    if (mgr.contactFlags & 3)
        return 1;
    return 0;
}

// func_804819AC -- test bit 1 of the node flag word (offset 0x8); the walker
// skips nodes whose closed/blocked bit is set.
s32 UnkClass_8047E110::isNodeBlocked(u32 nodeIndex) {
    UnkClass_8047E110& m = *this;
    return (m.nodes[nodeIndex].reserved8 & 2) != 0;
}

// stepWalker -- step the walker from `idx`: run the 0x9C callback on the
// start node, then hop up to 90 times: each pass scans the current node's
// edge list for a neighbour sharing a portal edge (x+, z+ or z- side) that
// passes the per-axis distance threshold (0x88/0x8C scaled, gated by the
// travel direction at 0x60/0x68); the callback runs on each accepted hop and
// ends the walk with 1 when it accepts.
s32 UnkClass_8047E110::stepWalker(s32 idx) {
    if ((this->*callback)(&nodes[idx]))
        return 1;
    s32 pass = 0;
    while (++pass < 90) {
        const ScnWalkNode& cur = nodes[idx];
        idx = -1;
        CVec3 curMax;
        CVec3 curMin;
        setWalkRect(curMin, curMax, cur);
        u16 count = edges[cur.edgeOffset];
        const u16* p = &edges[cur.edgeOffset + 1];
        for (s32 k = 0; k < count; k++, p++) {
            const ScnWalkNode& next = nodes[*p];
            if (next.reserved8 & 2)
                continue;
            CVec3 b;
            CVec3 a;
            CVec3 nextMax;
            CVec3 nextMin;
            setWalkRect(nextMin, nextMax, next);
            // the walk line must cross the edge the two cells share
            if (curMax.x == nextMin.x) {
                if (dir.x <= 0.0f)
                    continue;
                if (curMax.z < nextMax.z)
                    b.z = curMax.z;
                else
                    b.z = nextMax.z;
                if (curMin.z > nextMin.z)
                    a.z = curMin.z;
                else
                    a.z = nextMin.z;
                b.x = a.x = curMax.x;
                if (0.0f == portalScaleX)
                    continue;
                f32 t = boxMax.z + portalScaleX * (a.x - boxMax.x);
                if (b.z < t || a.z > t)
                    continue;
            } else if (nextMax.x == curMin.x) {
                if (dir.x >= 0.0f)
                    continue;
                if (curMax.z < nextMax.z)
                    b.z = curMax.z;
                else
                    b.z = nextMax.z;
                if (curMin.z > nextMin.z)
                    a.z = curMin.z;
                else
                    a.z = nextMin.z;
                b.x = a.x = nextMax.x;
                if (0.0f == portalScaleX)
                    continue;
                f32 t = boxMax.z + portalScaleX * (a.x - boxMax.x);
                if (b.z < t || a.z > t)
                    continue;
            } else if (curMax.z == nextMin.z) {
                if (dir.z <= 0.0f)
                    continue;
                b.x = curMax.x < nextMax.x ? curMax.x : nextMax.x;
                a.x = curMin.x > nextMin.x ? curMin.x : nextMin.x;
                b.z = a.z = curMax.z;
                if (0.0f == portalScaleZ)
                    continue;
                f32 t = boxMax.x + portalScaleZ * (a.z - boxMax.z);
                if (b.x < t || a.x > t)
                    continue;
            } else if (nextMax.z == curMin.z) {
                if (dir.z >= 0.0f)
                    continue;
                b.x = curMax.x < nextMax.x ? curMax.x : nextMax.x;
                a.x = curMin.x > nextMin.x ? curMin.x : nextMin.x;
                b.z = a.z = nextMax.z;
                if (0.0f == portalScaleZ)
                    continue;
                f32 t = boxMax.x + portalScaleZ * (a.z - boxMax.z);
                if (b.x < t || a.x > t)
                    continue;
            } else {
                continue;
            }
            if ((this->*callback)(&nodes[*p]))
                return 1;
            idx = *p;
            break;
        }
        if (idx == -1)
            break;
    }
    return 0;
}

// ===== Dissolved monolibdata2 (blob surgery) data owned by this TU =====
// [.data] 0x8056DC68-0x8056DC90 (40B): three 12-byte reference blocks (the
// CScnItemCameraNw4r vtable and base lists after them are compiler-emitted in
// CScnItemCameraNw4r.cpp).
// The own-member symbols probeWalkerContact/804812D8/804813E8 are the stub member
// functions defined above (retail Fv mangling); the remaining slots are
// foreign functions/locators.
// isNodeInWalkBox/isNodeAtPosition are defined above; the remaining slots are foreign.

