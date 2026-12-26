// Walks through the trees of the collision data, and the queries that start them.

#include <types.h>
#include <monolib/coli/ColiQueryState.hpp>
#include <monolib/coli/CColiMoverState.hpp>
#include <nw4r/math/math_types.h>
#include <cmath>

// Bounds of the current query:
//   sphere:    sColiQueryVec = centre, sColiQueryLimit = squared radius
//   vertical:  sColiQueryVec = lower end, sColiQueryLimit = height of the upper end
//   segment:   sColiQueryVec = middle, sColiQueryVec2 = half of it, sColiQueryExt = the
//              absolute values of that, a little enlarged
//   box:       sColiQueryVec = max corner, sColiQueryVec2 = min corner
//   sight:     sColiQueryVec = from, sColiQueryVec2 = to
ml::CVec3 sColiQueryVec;
ml::CVec3 sColiQueryVec2;
ml::CVec3 sColiQueryExt;
f32 sColiQueryLimit;

// Node of the tree over the faces and volumes. listStart points into treeIndices: at the
// numbers of the child nodes, or for a leaf at a list of faces, a list of volumes, or both.
// Each list starts with its length.
struct ColiTreeNode {
    u8 flags;        // 0x00 - COLI_TREE_*
    u8 childCount;   // 0x01
    u16 pad_02;
    u16 maxVertIdx;  // 0x04 - max corner of its box
    u16 minVertIdx;  // 0x06 - min corner
    int listStart;   // 0x08
};

enum {
    COLI_TREE_FACES = 2,    // leaf with a list of faces
    COLI_TREE_VOLUMES = 4   // leaf with a list of volumes
};

// Node of the tree over the sight quads. listStart points into bvhIndices: at the numbers of
// the two child nodes, or for a leaf at its list of quads.
struct ColiBvhNode {
    int listStart;  // 0x00
    f32 splitPos;   // 0x04 - the plane between the children
    u16 axis;       // 0x08 - its axis (0 to 2), 3: leaf
};

void CColiTriTree::reset() { treeNodes = nullptr; }

// Sphere against a box: the distance of its centre from the nearest point of the box.
bool ColiTestSphereBox(const ml::CVec3& boxMax, const ml::CVec3& boxMin) {
    ml::CVec3 v(sColiQueryVec);
    if (boxMax.x < sColiQueryVec.x) v.x = boxMax.x;
    if (boxMax.y < sColiQueryVec.y) v.y = boxMax.y;
    if (boxMax.z < sColiQueryVec.z) v.z = boxMax.z;
    if (boxMin.x > sColiQueryVec.x) v.x = boxMin.x;
    if (boxMin.y > sColiQueryVec.y) v.y = boxMin.y;
    if (boxMin.z > sColiQueryVec.z) v.z = boxMin.z;
    nw4r::math::VEC3Sub(v, v, sColiQueryVec);
    return ml::CVec3::dot(v, v) < sColiQueryLimit;
}

// Segment against a box, by separating axes: the three axes of the box, then the cross
// products of these with the segment.
bool ColiTestSegmentBox(ml::CVec3& boxMax, ml::CVec3& boxMin) {
    ml::CVec3 half;
    nw4r::math::VEC3Sub(half, boxMax, boxMin);
    nw4r::math::VEC3Scale(half, half, 0.5f);
    ml::CVec3 mid;
    nw4r::math::VEC3Add(mid, boxMin, half);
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

// Ray against a box: the parts of the ray between each pair of sides must overlap. Reads
// sColiQueryVec2 as the inverse of the direction, but querySegment leaves half of the segment there;
// only collideRay, which the game never calls, comes here.
bool ColiTestRayBox(const ml::CVec3& boxMax, const ml::CVec3& boxMin) {
    f32 dir;
    f32 zero;
    f32 last = 1000000.0f;
    f32 first = (-1000000.0f);
    zero = 0.0f;
    for (int i = 0; i < 3; i++) {
        dir = sColiQueryVec2.v[i];
        if (zero != dir) {
            f32 atMin = dir * (boxMin.v[i] - sColiQueryVec.v[i]);
            f32 atMax = dir * (boxMax.v[i] - sColiQueryVec.v[i]);
            if (atMin > atMax) {
                if (atMax > first) first = atMax;
                if (atMin < last) last = atMin;
            } else {
                if (atMin > first) first = atMin;
                if (atMax < last) last = atMax;
            }
            if (first > last) return false;
        } else {
            // parallel to these sides: must lie between them
            if (sColiQueryVec.v[i] < boxMin.v[i] || sColiQueryVec.v[i] > boxMax.v[i]) return false;
        }
    }
    return true;
}

// Vertical segment against a box.
bool ColiTestVerticalBox(const ml::CVec3& boxMax, const ml::CVec3& boxMin) {
    if (boxMin.x <= sColiQueryVec.x && sColiQueryVec.x <= boxMax.x &&
        boxMin.z <= sColiQueryVec.z && sColiQueryVec.z <= boxMax.z &&
        boxMax.y >= sColiQueryVec.y && sColiQueryLimit >= boxMin.y) {
        return true;
    }
    return false;
}

// Box against a box.
bool ColiTestBoxBox(const ml::CVec3& boxMax, const ml::CVec3& boxMin) {
    if (boxMin.x <= sColiQueryVec.x && sColiQueryVec2.x <= boxMax.x &&
        boxMin.z <= sColiQueryVec.z && sColiQueryVec2.z <= boxMax.z &&
        boxMin.y <= sColiQueryVec.y && sColiQueryVec2.y <= boxMax.y) {
        return true;
    }
    return false;
}

// Pass on the lists of a leaf. (name-guess)
inline void CColiMoverState::visitLeaf(ColiTreeNode* node) {
    int idx;
    if ((node->flags & COLI_TREE_FACES) != 0) {
        dispatchFaces(&treeIndices[node->listStart + 1], treeIndices[node->listStart]);
        idx = node->listStart + treeIndices[node->listStart] + 1;
    } else {
        idx = node->listStart;
    }
    if ((node->flags & COLI_TREE_VOLUMES) != 0) {
        visitVolumeRefs(&treeIndices[idx + 1], treeIndices[idx]);
    }
}

// The walk functions visit the leaves whose box the query touches, and pass on their faces
// and volumes. The test of the box is the one of the function above with the same name.
void CColiMoverState::walkSphereTree(ColiTreeNode* node) {
    const ml::CVec3* boxMax = &treeVerts[node->maxVertIdx];
    const ml::CVec3* boxMin = &treeVerts[node->minVertIdx];
    ml::CVec3 v(sColiQueryVec);
    if (boxMax->x < sColiQueryVec.x) v.x = boxMax->x;
    if (boxMax->y < sColiQueryVec.y) v.y = boxMax->y;
    if (boxMax->z < sColiQueryVec.z) v.z = boxMax->z;
    if (boxMin->x > sColiQueryVec.x) v.x = boxMin->x;
    if (boxMin->y > sColiQueryVec.y) v.y = boxMin->y;
    if (boxMin->z > sColiQueryVec.z) v.z = boxMin->z;
    nw4r::math::VEC3Sub(v, v, sColiQueryVec);
    if (ml::CVec3::dot(v, v) < sColiQueryLimit) {
        if ((node->flags & (COLI_TREE_FACES | COLI_TREE_VOLUMES)) != 0) {
            visitLeaf(node);
        } else {
            int start = node->listStart;
            int end = start + node->childCount;
            for (int i = start; i < end; i++) {
                walkSphereTree(&treeNodes[treeIndices[i]]);
            }
        }
    }
}

void CColiMoverState::walkSegTree(ColiTreeNode* node) {
    const ml::CVec3& boxMax = treeVerts[node->maxVertIdx];
    const ml::CVec3& boxMin = treeVerts[node->minVertIdx];
    ml::CVec3 half;
    nw4r::math::VEC3Sub(half, boxMax, boxMin);
    nw4r::math::VEC3Scale(half, half, 0.5f);
    ml::CVec3 mid;
    nw4r::math::VEC3Add(mid, boxMin, half);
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
    if ((node->flags & (COLI_TREE_FACES | COLI_TREE_VOLUMES)) != 0) {
        visitLeaf(node);
    } else {
        int start = node->listStart;
        int end = start + node->childCount;
        for (int i = start; i < end; i++) {
            walkSegTree(&treeNodes[treeIndices[i]]);
        }
    }
}

void CColiMoverState::walkVerticalTree(ColiTreeNode* node) {
    const ml::CVec3* boxMax = &treeVerts[node->maxVertIdx];
    const ml::CVec3* boxMin = &treeVerts[node->minVertIdx];
    if (boxMin->x <= sColiQueryVec.x && sColiQueryVec.x <= boxMax->x &&
        boxMin->z <= sColiQueryVec.z && sColiQueryVec.z <= boxMax->z &&
        boxMax->y >= sColiQueryVec.y && sColiQueryLimit >= boxMin->y) {
        if ((node->flags & (COLI_TREE_FACES | COLI_TREE_VOLUMES)) != 0) {
            visitLeaf(node);
        } else {
            int start = node->listStart;
            int end = start + node->childCount;
            for (int i = start; i < end; i++) {
                walkVerticalTree(&treeNodes[treeIndices[i]]);
            }
        }
    }
}

void CColiMoverState::walkBoxTree(ColiTreeNode* node) {
    const ml::CVec3* boxMax = &treeVerts[node->maxVertIdx];
    const ml::CVec3* boxMin = &treeVerts[node->minVertIdx];
    if (boxMin->x <= sColiQueryVec.x && sColiQueryVec2.x <= boxMax->x &&
        boxMin->z <= sColiQueryVec.z && sColiQueryVec2.z <= boxMax->z &&
        boxMin->y <= sColiQueryVec.y && sColiQueryVec2.y <= boxMax->y) {
        if ((node->flags & (COLI_TREE_FACES | COLI_TREE_VOLUMES)) != 0) {
            visitLeaf(node);
        } else {
            int start = node->listStart;
            int end = start + node->childCount;
            for (int i = start; i < end; i++) {
                walkBoxTree(&treeNodes[treeIndices[i]]);
            }
        }
    }
}

// Whether one of the quads near the segment is hit.
bool CColiMoverState::walkBvh(ColiBvhNode* node) {
    if (node->axis == 3) {
        return testQuads(&bvhIndices[node->listStart + 1], bvhIndices[node->listStart]);
    }
    f32 fromDist = node->splitPos - (&sColiQueryVec.x)[node->axis];
    f32 toDist = node->splitPos - (&sColiQueryVec2.x)[node->axis];
    if (fromDist * toDist < 0.0f) {
        if (walkBvh(&bvhNodes[bvhIndices[node->listStart]])) return true;
        return walkBvh(&bvhNodes[bvhIndices[node->listStart + 1]]);
    }
    if (fromDist < 0.0f) return walkBvh(&bvhNodes[bvhIndices[node->listStart]]);
    return walkBvh(&bvhNodes[bvhIndices[node->listStart + 1]]);
}

void CColiMoverState::querySphere(const ml::CVec3& center, int root, f32 radius) {
    sColiQueryVec = center;
    sColiQueryLimit = radius * radius;
    walkSphereTree(&treeNodes[root]);
}

void CColiMoverState::querySegment(const ml::CVec3& start, const ml::CVec3& end, int root) {
    sColiQueryVec = (start + end) * 0.5f;
    sColiQueryVec2 = end - sColiQueryVec;
    sColiQueryExt.x = 1e-06f + ml::math::abs(sColiQueryVec2.x);
    sColiQueryExt.y = 1e-06f + ml::math::abs(sColiQueryVec2.y);
    sColiQueryExt.z = 1e-06f + ml::math::abs(sColiQueryVec2.z);
    walkSegTree(&treeNodes[root]);
}

void CColiMoverState::queryVertical(const ml::CVec3& bottom, int root, f32 topY) {
    sColiQueryVec = bottom;
    sColiQueryLimit = topY;
    walkVerticalTree(&treeNodes[root]);
}

// `axes` holds the normals of the six sides. The query uses the upright box around the
// eight corners.
void CColiMoverState::queryBox(const ml::CVec3* axes, const ml::CVec3& center, f32 halfY, f32 halfX, f32 halfZ,
                   int root) {
    ml::CVec3 corners[8];
    ml::CVec3 steps[6];
    nw4r::math::VEC3Scale(steps[0], axes[0], halfX);
    nw4r::math::VEC3Scale(steps[1], axes[1], halfX);
    nw4r::math::VEC3Scale(steps[2], axes[2], halfY);
    nw4r::math::VEC3Scale(steps[3], axes[3], halfY);
    nw4r::math::VEC3Scale(steps[4], axes[4], halfZ);
    nw4r::math::VEC3Scale(steps[5], axes[5], halfZ);
    ml::CVec3 sum;
    nw4r::math::VEC3Add(sum, steps[0], center);
    nw4r::math::VEC3Add(sum, sum, steps[2]);
    nw4r::math::VEC3Add(corners[0], sum, steps[4]);
    nw4r::math::VEC3Add(corners[1], sum, steps[5]);
    nw4r::math::VEC3Add(sum, steps[0], center);
    nw4r::math::VEC3Add(sum, sum, steps[3]);
    nw4r::math::VEC3Add(corners[2], sum, steps[4]);
    nw4r::math::VEC3Add(corners[3], sum, steps[5]);
    nw4r::math::VEC3Add(sum, steps[1], center);
    nw4r::math::VEC3Add(sum, sum, steps[2]);
    nw4r::math::VEC3Add(corners[4], sum, steps[4]);
    nw4r::math::VEC3Add(corners[5], sum, steps[5]);
    nw4r::math::VEC3Add(sum, steps[1], center);
    nw4r::math::VEC3Add(sum, sum, steps[3]);
    nw4r::math::VEC3Add(corners[6], sum, steps[4]);
    nw4r::math::VEC3Add(corners[7], sum, steps[5]);
    sColiQueryVec.set(-100000.0f, -100000.0f, -100000.0f);
    sColiQueryVec2.set(100000.0f, 100000.0f, 100000.0f);
    const ml::CVec3* corner = corners;
    for (int i = 0; i < 8; i++, corner++) {
        for (int k = 0; k < 3; k++) {
            if ((&sColiQueryVec.x)[k] < (&corner->x)[k]) (&sColiQueryVec.x)[k] = (&corner->x)[k];
            if ((&sColiQueryVec2.x)[k] > (&corner->x)[k]) (&sColiQueryVec2.x)[k] = (&corner->x)[k];
        }
    }
    walkBoxTree(&treeNodes[root]);
}

bool CColiMoverState::queryBvh(const ml::CVec3& from, const ml::CVec3& to) {
    sColiQueryVec = from;
    sColiQueryVec2 = to;
    return walkBvh(bvhNodes);
}

bool CColiTriTree::hasTriTree() { return treeNodes != nullptr; }

void CColiTriTree::setTriTree(ScnIdFile* file, ColiTreeChunk* chunk) {
    treeNodes = file->getData<ColiTreeNode>(chunk->nodesOffset);
    treeVerts = file->getData<ml::CVec3>(chunk->vertsOffset);
    treeIndices = file->getData<u16>(chunk->indicesOffset);
}

void CColiTriTree::setBvh(ColiBvhNode* nodes, u16* nodeIndices) {
    bvhNodes = nodes;
    bvhIndices = nodeIndices;
}
