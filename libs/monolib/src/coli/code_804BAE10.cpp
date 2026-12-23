// monolib/src/coli/code_804BAE10: collision tree walkers and the queries that start them.

#include <harness_catalog.h>
#include <monolib/coli/code_804B59C8.hpp>
#include <monolib/scn/code_804BC9EC.hpp>
#include <nw4r/math/math_types.h>
#include <cmath>

// --- shared collision-query state ----------------------------------------
// Three vectors and a scalar shared by the query entries and the tree walkers.
//   sphere:  sColiQueryVec = centre, sColiQueryLimit = squared radius
//   ray:     sColiQueryVec = point, sColiQueryLimit = other end's height
//   segment: sColiQueryVec = midpoint, sColiQueryVec2 = half segment,
//            sColiQueryExt = |half segment| + epsilon
//   box:     sColiQueryVec = max corner, sColiQueryVec2 = min corner
ml::CVec3 sColiQueryVec;
ml::CVec3 sColiQueryVec2;
ml::CVec3 sColiQueryExt;
f32 sColiQueryLimit;

// 12-byte triangle element inside the collision object's element array
// (layout matches walkBoxTreeA / walkSphereTree).
struct ColiTri {
    u8 field_0x0;
    u8 field_0x1;
    u16 field_0x2;
    u16 field_0x4;
    u16 field_0x6;
    int field_0x8;
};

// Collision BVH node in the secondary triangle array (12-byte stride).
// field_0x8 selects the split axis (0-2) or 3 for a leaf.
struct ColiNode {
    int field_0x0;  // child/start index into indices2
    f32 field_0x4;  // split plane position
    u16 field_0x8;  // axis or 3 = leaf
};

// The walkers below take the collision mover state (CColiMoverState, shared
// header): its triangle tree (tris / verts / indices) and BVH node tree
// (tris2 / indices2) live in its first five words.

void CColiTriTree::reset() { tris = NULL; }

// Clamp the query box (a = max corner, b = min corner) to the shared world
// AABB origin per-axis, then test the squared distance of the clamped point
// against the query radius stored in sColiQueryLimit.
bool ColiTestQueryRadius(const ml::CVec3& a, const ml::CVec3& b) {
    ml::CVec3 v(sColiQueryVec);
    if (a.x < sColiQueryVec.x) v.x = a.x;
    if (a.y < sColiQueryVec.y) v.y = a.y;
    if (a.z < sColiQueryVec.z) v.z = a.z;
    if (b.x > sColiQueryVec.x) v.x = b.x;
    if (b.y > sColiQueryVec.y) v.y = b.y;
    if (b.z > sColiQueryVec.z) v.z = b.z;
    nw4r::math::VEC3Sub(v, v, sColiQueryVec);
    return ml::CVec3::dot(v, v) < sColiQueryLimit;
}

// Segment-vs-box test: the box [b, a] becomes centre + half size, d is the
// query segment's midpoint relative to it, then the three box axes and the
// three segment cross axes are tested for separation.
bool ColiTestSegBoxEdge(ml::CVec3& a, ml::CVec3& b) {
    ml::CVec3 half;
    nw4r::math::VEC3Sub(half, a, b);
    nw4r::math::VEC3Scale(half, half, 0.5f);
    ml::CVec3 mid;
    nw4r::math::VEC3Add(mid, b, half);
    ml::CVec3 d(sColiQueryVec.x - mid.x, sColiQueryVec.y - mid.y, sColiQueryVec.z - mid.z);
    if (ml::math::abs(d.x) > half.x + sColiQueryExt.x) return false;
    if (ml::math::abs(d.y) > half.y + sColiQueryExt.y) return false;
    if (ml::math::abs(d.z) > half.z + sColiQueryExt.z) return false;
    if (ml::math::abs(d.y * sColiQueryVec2.z - d.z * sColiQueryVec2.y) >
        half.y * sColiQueryExt.z + half.z * sColiQueryExt.y) return false;
    if (ml::math::abs(d.z * sColiQueryVec2.x - d.x * sColiQueryVec2.z) >
        half.x * sColiQueryExt.z + half.z * sColiQueryExt.x) return false;
    return !(ml::math::abs(d.x * sColiQueryVec2.y - d.y * sColiQueryVec2.x) >
        half.x * sColiQueryExt.y + half.y * sColiQueryExt.x);
}

// Segment-vs-AABB slab test over the three axes.  Returns false as soon as
// the running [min,max] interval (initially empty)
// collapses; axes whose scale equals the epsilon constant fall back to a
// point-in-range check of the AABB corner.
bool ColiTestSegSlab(const ml::CVec3& a, const ml::CVec3& b) {
    f32 s;
    f32 eps;
    f32 maxVal = 1000000.0f;
    f32 minVal = (-1000000.0f);
    eps = 0.0f;
    for (int i = 0; i < 3; i++) {
        s = sColiQueryVec2.v[i];
        if (eps != s) {
            f32 tB = s * (b.v[i] - sColiQueryVec.v[i]);
            f32 tA = s * (a.v[i] - sColiQueryVec.v[i]);
            if (tB > tA) {
                if (tA > minVal) minVal = tA;
                if (tB < maxVal) maxVal = tB;
            } else {
                if (tB > minVal) minVal = tB;
                if (tA < maxVal) maxVal = tA;
            }
            if (minVal > maxVal) return false;
        } else {
            // degenerate axis: box must straddle the slab position
            if (sColiQueryVec.v[i] < b.v[i] || sColiQueryVec.v[i] > a.v[i]) return false;
        }
    }
    return true;
}

bool Coli_PointInSlab(const ml::CVec3& a, const ml::CVec3& b) {
    if (b.x <= sColiQueryVec.x && sColiQueryVec.x <= a.x &&
        b.z <= sColiQueryVec.z && sColiQueryVec.z <= a.z &&
        a.y >= sColiQueryVec.y && sColiQueryLimit >= b.y) {
        return true;
    }
    return false;
}

bool Coli_PointInBox(const ml::CVec3& a, const ml::CVec3& b) {
    if (b.x <= sColiQueryVec.x && sColiQueryVec2.x <= a.x &&
        b.z <= sColiQueryVec.z && sColiQueryVec2.z <= a.z &&
        b.y <= sColiQueryVec.y && sColiQueryVec2.y <= a.y) {
        return true;
    }
    return false;
}

// Sphere-vs-triangle-tree walker. Clamp the query point (sColiQueryVec)
// into the AABB spanned by the two vertex indices, test the squared distance
// against the query radius, then descend into the node's children (branch
// nodes) or iterate its child-triangle range (leaf nodes).
void CColiMoverState::walkSphereTree(ColiTri* tri) {
    // both vertex indices are read before any address math (retail lhz pair)
    const ml::CVec3* vA = &this->verts[tri->field_0x4];
    const ml::CVec3* vB = &this->verts[tri->field_0x6];
    ml::CVec3 v(sColiQueryVec);
    if (vA->x < sColiQueryVec.x) v.x = vA->x;
    if (vA->y < sColiQueryVec.y) v.y = vA->y;
    if (vA->z < sColiQueryVec.z) v.z = vA->z;
    if (vB->x > sColiQueryVec.x) v.x = vB->x;
    if (vB->y > sColiQueryVec.y) v.y = vB->y;
    if (vB->z > sColiQueryVec.z) v.z = vB->z;
    nw4r::math::VEC3Sub(v, v, sColiQueryVec);
    if (ml::CVec3::dot(v, v) < sColiQueryLimit) {
        if ((tri->field_0x0 & 6) != 0) {
            int idx;
            if ((tri->field_0x0 & 2) != 0) {
                this->DispatchRegCb(&this->indices[tri->field_0x8 + 1], this->indices[tri->field_0x8]);
                idx = tri->field_0x8 + this->indices[tri->field_0x8] + 1;
            } else {
                idx = tri->field_0x8;
            }
            if ((tri->field_0x0 & 4) != 0) {
                this->setSeenBitLst(&this->indices[idx + 1], this->indices[idx]);
            }
        } else {
            int start = tri->field_0x8;
            int end = start + tri->field_0x1;
            for (int i = start; i < end; i++) {
                this->walkSphereTree(&this->tris[this->indices[i]]);
            }
        }
    }
}

// Segment-vs-triangle-tree walker. Scale the segment (vertex A toward
// vertex B), step from B by the scaled difference, and reject the node when
// the point escapes the box expanded by the extents or fails one of the
// three edge-plane tests (each compared against the two perpendicular
// extent axes); otherwise dispatch into children/leaves.
void CColiMoverState::walkSegTree(ColiTri* tri) {
    const ml::CVec3& a = this->verts[tri->field_0x4];
    const ml::CVec3& b = this->verts[tri->field_0x6];
    ml::CVec3 half;
    nw4r::math::VEC3Sub(half, a, b);
    nw4r::math::VEC3Scale(half, half, 0.5f);
    ml::CVec3 mid;
    nw4r::math::VEC3Add(mid, b, half);
    ml::CVec3 d(sColiQueryVec.x - mid.x, sColiQueryVec.y - mid.y, sColiQueryVec.z - mid.z);
    if (ml::math::abs(d.x) > half.x + sColiQueryExt.x) return;
    if (ml::math::abs(d.y) > half.y + sColiQueryExt.y) return;
    if (ml::math::abs(d.z) > half.z + sColiQueryExt.z) return;
    if (ml::math::abs(d.y * sColiQueryVec2.z - d.z * sColiQueryVec2.y) >
        half.y * sColiQueryExt.z + half.z * sColiQueryExt.y) return;
    if (ml::math::abs(d.z * sColiQueryVec2.x - d.x * sColiQueryVec2.z) >
        half.x * sColiQueryExt.z + half.z * sColiQueryExt.x) return;
    if (ml::math::abs(d.x * sColiQueryVec2.y - d.y * sColiQueryVec2.x) >
        half.x * sColiQueryExt.y + half.y * sColiQueryExt.x) return;
    if ((tri->field_0x0 & 6) != 0) {
        int idx;
        if ((tri->field_0x0 & 2) != 0) {
            this->DispatchRegCb(&this->indices[tri->field_0x8 + 1], this->indices[tri->field_0x8]);
            idx = tri->field_0x8 + this->indices[tri->field_0x8] + 1;
        } else {
            idx = tri->field_0x8;
        }
        if ((tri->field_0x0 & 4) != 0) {
            this->setSeenBitLst(&this->indices[idx + 1], this->indices[idx]);
        }
    } else {
        // bounds hoisted; signed ints so retail emits cmpw/blt
        int start = tri->field_0x8;
        int end = start + tri->field_0x1;
        for (int i = start; i < end; i++) {
            this->walkSegTree(&this->tris[this->indices[i]]);
        }
    }
}

// Box-vs-triangle-tree walker. Culls the subtree as soon as one of the
// node's bounding planes puts the query box entirely on the near side
// (vertex B below the min corner on x/z, vertex A above it, or the y span /
// radius test failing); otherwise dispatches into branch children or the
// leaf triangle range, mirroring walkSphereTree.
void CColiMoverState::walkBoxTreeA(ColiTri* tri) {
    // vertex indices are cached; descend only when the query box lies
    // inside the node's bounds (x/z span contains min corner, y below A,
    // B above the query sphere)
    const ml::CVec3* vA = &this->verts[tri->field_0x4];
    const ml::CVec3* vB = &this->verts[tri->field_0x6];
    if (vB->x <= sColiQueryVec.x && sColiQueryVec.x <= vA->x &&
        vB->z <= sColiQueryVec.z && sColiQueryVec.z <= vA->z &&
        vA->y >= sColiQueryVec.y && sColiQueryLimit >= vB->y) {
        if ((tri->field_0x0 & 6) != 0) {
            u32 idx;
            if ((tri->field_0x0 & 2) != 0) {
                this->DispatchRegCb(&this->indices[tri->field_0x8 + 1], this->indices[tri->field_0x8]);
                idx = tri->field_0x8 + this->indices[tri->field_0x8] + 1;
            } else {
                idx = tri->field_0x8;
            }
            if ((tri->field_0x0 & 4) != 0) {
                this->setSeenBitLst(&this->indices[idx + 1], this->indices[idx]);
            }
        } else {
            int start = tri->field_0x8;
            int end = start + tri->field_0x1;
            for (int i = start; i < end; i++) {
                this->walkBoxTreeA(&this->tris[this->indices[i]]);
            }
        }
    }
}

// Box-vs-triangle-tree walker. Culls the subtree as soon as the query box
// (sColiQueryVec min / sColiQueryBounds max) lies entirely on the near side
// of one of the node's bounding planes (vertex A far side / vertex B near
// side); otherwise dispatches into branch children or the leaf triangle
// range, mirroring walkSphereTree.
void CColiMoverState::walkBoxTreeB(ColiTri* tri) {
    const ml::CVec3* vA = &this->verts[tri->field_0x4];
    const ml::CVec3* vB = &this->verts[tri->field_0x6];
    if (vB->x <= sColiQueryVec.x && sColiQueryVec2.x <= vA->x &&
        vB->z <= sColiQueryVec.z && sColiQueryVec2.z <= vA->z &&
        vB->y <= sColiQueryVec.y && sColiQueryVec2.y <= vA->y) {
        if ((tri->field_0x0 & 6) != 0) {
            u32 idx;
            if ((tri->field_0x0 & 2) != 0) {
                this->DispatchRegCb(&this->indices[tri->field_0x8 + 1], this->indices[tri->field_0x8]);
                idx = tri->field_0x8 + this->indices[tri->field_0x8] + 1;
            } else {
                idx = tri->field_0x8;
            }
            if ((tri->field_0x0 & 4) != 0) {
                this->setSeenBitLst(&this->indices[idx + 1], this->indices[idx]);
            }
        } else {
            // bounds hoisted: retail keeps start/end/2*i live across the loop
            // (signed ints: retail emits cmpw/blt)
            int start = tri->field_0x8;
            int end = start + tri->field_0x1;
            for (int i = start; i < end; i++) {
                this->walkBoxTreeB(&this->tris[this->indices[i]]);
            }
        }
    }
}

// Axis-aligned BVH walker over the secondary arrays: split nodes test the
// query box (sColiQueryVec min / sColiQueryBounds max) against the node's
// split plane on its axis; if the box lies entirely on one side only that
// side's child is visited, otherwise the second child is visited only when
// the first reported no hit.
bool CColiMoverState::walkBvhSplit(ColiNode* node) {
    if (node->field_0x8 == 3) {
        return this->rayBoxHitTest(&this->indices2[node->field_0x0 + 1], this->indices2[node->field_0x0]);
    }
    f32 dmin = node->field_0x4 - (&sColiQueryVec.x)[node->field_0x8];
    f32 dmax = node->field_0x4 - (&sColiQueryVec2.x)[node->field_0x8];
    if (dmin * dmax < 0.0f) {
        if (this->walkBvhSplit(&this->tris2[this->indices2[node->field_0x0]])) return true;
        return this->walkBvhSplit(&this->tris2[this->indices2[node->field_0x0 + 1]]);
    }
    if (dmin < 0.0f) return this->walkBvhSplit(&this->tris2[this->indices2[node->field_0x0]]);
    return this->walkBvhSplit(&this->tris2[this->indices2[node->field_0x0 + 1]]);
}

// Record the query box (src) + squared radius, then dispatch to the
// sphere-vs-object walker with the triangle selected by idx.
void CColiMoverState::querySphere(const ml::CVec3& src, int idx, f32 radius) {
    sColiQueryVec = src;
    sColiQueryLimit = radius * radius;
    this->walkSphereTree(&this->tris[idx]);
}

// Segment query [a, b]: record its midpoint, half vector and absolute half
// size (plus an epsilon), then walk the triangle tree from node idx.
void CColiMoverState::querySegmentSweep(const ml::CVec3& a, const ml::CVec3& b, int idx) {
    sColiQueryVec = (a + b) * 0.5f;
    sColiQueryVec2 = b - sColiQueryVec;
    sColiQueryExt.x = 1e-06f + ml::math::abs(sColiQueryVec2.x);
    sColiQueryExt.y = 1e-06f + ml::math::abs(sColiQueryVec2.y);
    sColiQueryExt.z = 1e-06f + ml::math::abs(sColiQueryVec2.z);
    this->walkSegTree(&this->tris[idx]);
}

// Record the query box (src) + radius, then dispatch to the box-vs-object
// walker with the triangle selected by idx.
void CColiMoverState::queryBoxPt(const ml::CVec3& src, int idx, f32 radius) {
    sColiQueryVec = src;
    sColiQueryLimit = radius;
    this->walkBoxTreeA(&this->tris[idx]);
}

// Oriented-box query setup: pts holds the six signed extent axes
// (+X,-X,+Y,-Y,+Z,-Z); each corner bit picks one vector from every pair,
// scales it and offsets by base. The shared query AABB is then
// folded over the 8 corners.
void CColiMoverState::queryOrientBox(const ml::CVec3* pts, const ml::CVec3& base, f32 s0, f32 s1, f32 s2,
                   int idx) {
    ml::CVec3 corners[8];
    ml::CVec3 axes[6];
    nw4r::math::VEC3Scale(axes[0], pts[0], s1);
    nw4r::math::VEC3Scale(axes[1], pts[1], s1);
    nw4r::math::VEC3Scale(axes[2], pts[2], s0);
    nw4r::math::VEC3Scale(axes[3], pts[3], s0);
    nw4r::math::VEC3Scale(axes[4], pts[4], s2);
    nw4r::math::VEC3Scale(axes[5], pts[5], s2);
    ml::CVec3 sum;
    nw4r::math::VEC3Add(sum, axes[0], base);
    nw4r::math::VEC3Add(sum, sum, axes[2]);
    nw4r::math::VEC3Add(corners[0], sum, axes[4]);
    nw4r::math::VEC3Add(corners[1], sum, axes[5]);
    nw4r::math::VEC3Add(sum, axes[0], base);
    nw4r::math::VEC3Add(sum, sum, axes[3]);
    nw4r::math::VEC3Add(corners[2], sum, axes[4]);
    nw4r::math::VEC3Add(corners[3], sum, axes[5]);
    nw4r::math::VEC3Add(sum, axes[1], base);
    nw4r::math::VEC3Add(sum, sum, axes[2]);
    nw4r::math::VEC3Add(corners[4], sum, axes[4]);
    nw4r::math::VEC3Add(corners[5], sum, axes[5]);
    nw4r::math::VEC3Add(sum, axes[1], base);
    nw4r::math::VEC3Add(sum, sum, axes[3]);
    nw4r::math::VEC3Add(corners[6], sum, axes[4]);
    nw4r::math::VEC3Add(corners[7], sum, axes[5]);
    sColiQueryVec.set(-100000.0f, -100000.0f, -100000.0f);
    sColiQueryVec2.set(100000.0f, 100000.0f, 100000.0f);
    const ml::CVec3* corner = corners;
    for (int i = 0; i < 8; i++, corner++) {
        for (int k = 0; k < 3; k++) {
            if ((&sColiQueryVec.x)[k] < (&corner->x)[k]) (&sColiQueryVec.x)[k] = (&corner->x)[k];
            if ((&sColiQueryVec2.x)[k] > (&corner->x)[k]) (&sColiQueryVec2.x)[k] = (&corner->x)[k];
        }
    }
    this->walkBoxTreeB(&this->tris[idx]);
}

// Box query entry: record the two corners of the query box and walk the
// secondary BVH from its root.
bool CColiMoverState::queryBoxBvh(const ml::CVec3& minSrc, const ml::CVec3& maxSrc) {
    sColiQueryVec = minSrc;
    sColiQueryVec2 = maxSrc;
    return this->walkBvhSplit(this->tris2);
}

u32 CColiTriTree::hasTriTree() { return this->tris != 0; }

void CColiTriTree::setTriTree(ScnIdFile* file, ColiTreeChunk* chunk) {
    tris = (ColiTri*)((u8*)file + chunk->trisOffset);
    verts = (ml::CVec3*)((u8*)file + chunk->vertsOffset);
    indices = (u16*)((u8*)file + chunk->indicesOffset);
}

void CColiTriTree::setBvh(ColiNode* nodes, u16* nodeIndices) {
    tris2 = nodes;
    indices2 = nodeIndices;
}
