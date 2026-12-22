// Auto-scaffolded catalog TU for monolib/src/coli/code_804B59C8
// Replace stubs with high-level C/C++ during decomp.

#include <harness_catalog.h>
#include <math.h>
#include <cstring>
#include <revolution/os/OSFastCast.h>
#include <decomp.h>
#include <revolution/mtx/mtxvec.h>
#include <revolution/mtx/mtx.h>
#include <revolution/mtx/vec.h>
#include <nw4r/math/math_types.h>
#include <nw4r/math/math_triangular.h>
#include "monolib/math/CVec3.hpp"
#include "monolib/util/MemManager.hpp"
#include "monolib/coli/code_804B59C8.hpp"
#include "monolib/coli/CColiMoverState.hpp"

// ---------------------------------------------------------------------------
// Data globals
// ---------------------------------------------------------------------------

// Scene-resource entry count (sbss; shared with monolib/scn/code_804BD8E8).
extern s32 sColiHitCount;

// Scene-resource registration bitmask / counters (sbss).
extern u32 sColiHitMask;
extern u32 sSceneResRegMaskCounts;


// The query manager and the aliased workspace views live in
// monolib/coli/code_804B59C8.hpp, next to the owning TU's data definition.


// The 0.0/-1.0 normal flip used by the constant-vector setup near the end of
// the TU is written as plain literals; MWCC pools them with its other .sdata2 values.



__declspec(align(8)) u8 sColiWorkArea[0x2000];
u32 sColiSeenBitTable[10];
CColiMgr sColiQueryState;
u16 sScnResourceCategoryList[0x10];

// 0x24-byte scene-resource entry (sColiHitList holds 32 of these).
// Same layout as code_804BD8E8's view: a hit position, the hit normal, then
// the manager-owned mover hook and counters.
struct ScnResourceEntry {
    ml::CVec3 head;     // 0x00 - hit position
    ml::CVec3 info;     // 0x0C - hit normal
    CColiMover* field_0x18; // 0x18 - mover/triangle record that was hit
    f32 (*field_0x1C)[4];   // 0x1C - volume matrix of the hit (null for static)
    int field_0x20;     // 0x20
};

extern ScnResourceEntry sColiHitList[32];

// Segment tests shared with the sibling coli unit (code_804BAE10).
// Oriented-box BVH query (defined in code_804BAE10.cpp); idx selects the
// starting triangle record.
bool ColiTestQueryRadius(const ml::CVec3& a, const ml::CVec3& b);
bool ColiTestSegBoxEdge(ml::CVec3& a, ml::CVec3& b);
// C linkage for ColiTestSegSlab: the bl reloc must carry the retail name.
bool ColiTestSegSlab(const f32* a, const f32* b);

// C linkage so the bl relocs carry the retail plain symbol names.
bool Coli_PointInSlab(const ml::CVec3& a, const ml::CVec3& b);
bool Coli_PointInBox(const ml::CVec3& a, const ml::CVec3& b);


// Sibling-unit helpers (global scope: MWCC emits C names).


extern "C" u32* Coli_GetBitTable_5A68(void) {
    return spColiSeenBits;
}

void* Coli_GetWorkBase_5A70(void){ return (void*)&sColiSeenBitTable; }

// Base dtor: emitted out of line here and auto-inlined into the derived
// dtor below (hence its second `this` test).
CColiTriTree::~CColiTriTree() { reset(); }

CColiMoverState::~CColiMoverState() { initColiMover(); }

void CColiMoverState::Coli_Noop_5B34(CColiMover* tri) {}

// samplePlaneAbs - like samplePlaneOk but symmetric: accept only when the
// plane offset magnitude is under the acceptance radius at +0x120.
// name-guess: samplePlaneAbs (family of samplePlaneOk/sampleCastRay)
void CColiMoverState::samplePlaneAbs(CColiMover* tri) {
    u16 idx = tri->field_0x10;
    s16* nrm = this->field_0x1C[idx];
    sColiQueryState.sampledNormal.x = __OSs16tof32(&nrm[0]);
    sColiQueryState.sampledNormal.y = __OSs16tof32(&nrm[1]);
    sColiQueryState.sampledNormal.z = __OSs16tof32(&nrm[2]);
    // dot(normal, offset); MWCC lowers this to the paired-single
    // mul/madd/sum0 chain seen in retail.
    f32 diff = ml::CVec3::dot(sColiQueryState.sampledNormal, sColiQueryState.rayOrigin)
             - tri->field_0x00;
    sColiQueryState.rayT = diff;
    // Negated strict-less form (with fabs narrowing through an f32 local)
    // is what makes MWCC emit the direct bgelr without a cror merge.
    f32 absDiff = __fabs(diff);
    if (!(absDiff < sColiQueryState.acceptanceRadius)) return;
    sColiQueryState.curMover = tri;
    resolveHitBwd();
}

// sampleCastRay - sample the half-float normal triple, then ray-cast against
// the manager's reference vectors; register the mover only when t lands in
// [0, 1.0f].  Same shape as sampleGateRay without the height gate.
void CColiMoverState::sampleCastRay(CColiMover* tri) {
    u16 idx = tri->field_0x10;
    s16* nrm = this->field_0x1C[idx];
    sColiQueryState.sampledNormal.x = __OSs16tof32(&nrm[0]);
    sColiQueryState.sampledNormal.y = __OSs16tof32(&nrm[1]);
    sColiQueryState.sampledNormal.z = __OSs16tof32(&nrm[2]);
    // dot(normal, ray direction)
    f32 dot2 = ml::CVec3::dot(sColiQueryState.sampledNormal, sColiQueryState.rayDir);
    if (!dot2) return;
    // dot(normal, offset)
    f32 dot = ml::CVec3::dot(sColiQueryState.sampledNormal, sColiQueryState.rayOrigin);
    sColiQueryState.rayT = (tri->field_0x00 - dot) / dot2;
    if (!(sColiQueryState.rayT >= 0.0f)) return;
    if (!(sColiQueryState.rayT <= 1.0f)) return;
    sColiQueryState.curMover = tri;
    resolveHitFwd();
}

// sampleInFront - sample the half-float triple for the mover's table index,
// then ray-cast against the manager's reference vectors: t is the distance
// along the direction vector (0x0C) from the offset plane (0x00) to the
// mover. Register the mover when the hit is in front.
void CColiMoverState::sampleInFront(CColiMover* tri) {
    u16 idx = tri->field_0x10;
    s16* nrm = this->field_0x1C[idx];
    sColiQueryState.sampledNormal.x = __OSs16tof32(&nrm[0]);
    sColiQueryState.sampledNormal.y = __OSs16tof32(&nrm[1]);
    sColiQueryState.sampledNormal.z = __OSs16tof32(&nrm[2]);
    f32 dot2 = ml::CVec3::dot(sColiQueryState.sampledNormal, sColiQueryState.rayDir);
    if (!dot2) return;
    f32 dot = ml::CVec3::dot(sColiQueryState.sampledNormal, sColiQueryState.rayOrigin);
    f32 t = (tri->field_0x00 - dot) / dot2;
    sColiQueryState.rayT = t;
    if (!(t > 0.0f)) return;
    sColiQueryState.curMover = tri;
    resolveHitFwd();
}

// sampleGateRay - sample the half-float triple for the mover's table index,
// then ask the object's height gate (ptmf +0xB8) whether the Y component is
// acceptable. When it is, ray-cast against the manager's reference vectors:
// t is the distance along the direction vector (0x0C) from the offset plane
// (0x00) to the mover. Register the mover when t lands in [0, 0x8066AED4].
void CColiMoverState::sampleGateRay(CColiMover* tri) {
    u16 idx = tri->field_0x10;
    s16* nrm = this->field_0x1C[idx];
    sColiQueryState.sampledNormal.x = __OSs16tof32(&nrm[0]);
    sColiQueryState.sampledNormal.y = __OSs16tof32(&nrm[1]);
    sColiQueryState.sampledNormal.z = __OSs16tof32(&nrm[2]);
    if ((this->*field_0xB8)(sColiQueryState.sampledNormal.y) != 0) return;
    f32 dot2 = ml::CVec3::dot(sColiQueryState.sampledNormal, sColiQueryState.rayDir);
    if (!dot2) return;
    f32 dot = ml::CVec3::dot(sColiQueryState.sampledNormal, sColiQueryState.rayOrigin);
    sColiQueryState.rayT = (tri->field_0x00 - dot) / dot2;
    if (!(sColiQueryState.rayT >= 0.0f)) return;
    if (!(sColiQueryState.rayT <= 1.0f)) return;
    sColiQueryState.curMover = tri;
    resolveHitFwd();
}

// samplePlaneOk - sample the half-float triple for the mover's table index,
// then check the offset of the mover from the plane defined by the sampled
// normal (0xC8) and the offset vector (0x00). Register the mover when the
// offset lands in the acceptance window [const, 0x120).
void CColiMoverState::samplePlaneOk(CColiMover* tri) {
    u16 idx = tri->field_0x10;
    s16* nrm = this->field_0x1C[idx];
    sColiQueryState.sampledNormal.x = __OSs16tof32(&nrm[0]);
    sColiQueryState.sampledNormal.y = __OSs16tof32(&nrm[1]);
    sColiQueryState.sampledNormal.z = __OSs16tof32(&nrm[2]);
    // The sampled normal is the first dot operand, the plane offset the
    // second; ml::CVec3::dot is the monolib wrapper over VEC3Dot.
    f32 dot = ml::CVec3::dot(sColiQueryState.sampledNormal, sColiQueryState.rayOrigin);
    f32 diff = dot - tri->field_0x00;
    sColiQueryState.rayT = diff;
    if (!(0.0f <= diff)) return;
    if (!(diff < sColiQueryState.acceptanceRadius)) return;
    sColiQueryState.curMover = tri;
    resolveHitBwd();
}

// clipTri6Plane - sample the mover's half-float normal triple into the
// manager, then clip the mover's three-vertex polygon against the six OBB
// planes (normals at 0x3C, offsets at 0x84).  Each clip pass computes the
// signed distance of every polygon vertex from the plane, returns early when
// the whole polygon is on the far side, and otherwise Sutherland-Hodgman
// clips the polygon: vertices inside are kept, and edges crossing the plane
// contribute an intersection point (vertex + edge * (-dist / (n.edge))).  The
// surviving polygon and the sampled normal go to the mover callback (ptmf
// +0x94) and the scene-resource count is incremented.
void CColiMoverState::clipTri6Plane(CColiMover* tri) {
    u16 idx = tri->field_0x10;
    s16* nrm = this->field_0x1C[idx];
    sColiQueryState.sampledNormal.x = __OSs16tof32(&nrm[0]);
    sColiQueryState.sampledNormal.y = __OSs16tof32(&nrm[1]);
    sColiQueryState.sampledNormal.z = __OSs16tof32(&nrm[2]);
    ml::CVec3 poly[9];
    ml::CVec3 out[9];
    f32 dist[9];
    ml::CVec3 edge;
    const ml::CVec3* v0 = &this->field_0x18[tri->field_0x04[0]];
    const ml::CVec3* v1 = &this->field_0x18[tri->field_0x04[1]];
    const ml::CVec3* v2 = &this->field_0x18[tri->field_0x04[2]];
    poly[0] = *v0;
    poly[1] = *v1;
    poly[2] = *v2;
    int count = 3;
    ml::CVec3* cur = poly;
    ml::CVec3* nxt = out;
    for (int i = 0; i < 6; i++) {
        u32 below = 0;
        u32 all = 0;
        for (int j = 0; j < count; j++) {
            dist[j] = ml::CVec3::dot(sColiQueryState.obbPlaneNormals[i], cur[j]) - sColiQueryState.obbPlaneOffsets[i];
            all |= 1u << j;
            if (dist[j] < 0.0f) below |= 1u << j;
        }
        if (all == below) return;
        if (below != 0) {
            int k = 0;
            for (int j = 0; j < count; j++) {
                int j2 = j + 1;
                if (j2 >= count) j2 = 0;
                if (below & (1u << j)) {
                    if (!(below & (1u << j2))) {
                        nw4r::math::VEC3Sub(edge, cur[j2], cur[j]);
                        f32 denom = ml::CVec3::dot(sColiQueryState.obbPlaneNormals[i], edge);
                        if (denom) {
                            f32 t = -dist[j] / denom;
                            nw4r::math::VEC3Scale(nxt[k], edge, t);
                            nw4r::math::VEC3Add(nxt[k], nxt[k], cur[j]);
                            k++;
                        }
                    }
                } else {
                    nxt[k] = cur[j];
                    k++;
                    if (below & (1u << j2)) {
                        nw4r::math::VEC3Sub(edge, cur[j2], cur[j]);
                        f32 denom = ml::CVec3::dot(sColiQueryState.obbPlaneNormals[i], edge);
                        if (denom) {
                            f32 t = -dist[j] / denom;
                            nw4r::math::VEC3Scale(nxt[k], edge, t);
                            nw4r::math::VEC3Add(nxt[k], nxt[k], cur[j]);
                            k++;
                        }
                    }
                }
            }
            ml::CVec3* swp = nxt;
            nxt = cur;
            cur = swp;
            count = k;
        }
    }
    sColiQueryState.vecCount = count;
    (this->*field_0x94)(cur, &sColiQueryState.sampledNormal);
    sColiHitCount++;
}

void CColiMoverState::Coli_Noop_61F8(CColiQuery* query) {}

// appendQryIdx1 / appendQryIdx2 / appendQryIdx3 / appendQryIdx4 - register
// the query's collision index when its entry's segment test passes and the
// index is not already registered: the entry's flag bits address the shared
// bit-table (sColiWorkArea+0x2000) and the accepted indices are appended to
// the 16-slot list at +0x2160.  The four wrappers differ only in the
// segment-test callee.
void CColiMoverState::appendQryIdx1(CColiQuery* query) {
    if (query->field_0x00 != 0) return;
    CColiVolEntry* entry = &this->field_0x40[query->field_0x02];
    u32 flags = entry->field_0x02;
    if (sColiSeenBitTable[(flags >> 5) & 0x7F] & (1u << (flags & 0x1F))) return;
    if (!ColiTestQueryRadius(entry->field_0x64, entry->field_0x70)) return;
    CColiMgr* mgr = &sColiQueryState;
    u16 idx = query->field_0x02;
    if (mgr->registeredIdxCount < 0x10) {
        sScnResourceCategoryList[mgr->registeredIdxCount] = idx;
        mgr->registeredIdxCount++;
    }
}

void CColiMoverState::appendQryIdx2(CColiQuery* query) {
    if (query->field_0x00 != 0) return;
    CColiVolEntry* entry = &this->field_0x40[query->field_0x02];
    u32 flags = entry->field_0x02;
    u32* bits = sColiSeenBitTable;
    if (bits[(flags >> 5) & 0x7F] & (1u << (flags & 0x1F))) return;
    if (!ColiTestQueryRadius(entry->field_0x64, entry->field_0x70)) return;
    CColiMgr* mgr = &sColiQueryState;
    u16 idx = query->field_0x02;
    if (mgr->registeredIdxCount < 0x10) {
        sScnResourceCategoryList[mgr->registeredIdxCount] = idx;
        mgr->registeredIdxCount++;
    }
}

void CColiMoverState::appendQryIdx3(CColiQuery* query) {
    if (query->field_0x00 != 0) return;
    CColiVolEntry* entry = &this->field_0x40[query->field_0x02];
    u32 flags = entry->field_0x02;
    u32* bits = sColiSeenBitTable;
    if (bits[(flags >> 5) & 0x7F] & (1u << (flags & 0x1F))) return;
    if (!ColiTestSegBoxEdge(entry->field_0x64, entry->field_0x70)) return;
    CColiMgr* mgr = &sColiQueryState;
    u16 idx = query->field_0x02;
    if (mgr->registeredIdxCount < 0x10) {
        sScnResourceCategoryList[mgr->registeredIdxCount] = idx;
        mgr->registeredIdxCount++;
    }
}


// appendQryIdx4 - register the query's collision index when its entry's
// segment test passes and the index is not already registered.  See the
// wrapper family comment above for the shared shape.
void CColiMoverState::appendQryIdx4(CColiQuery* query) {
    if (query->field_0x00 != 0) return;
    CColiVolEntry* entry = &this->field_0x40[query->field_0x02];
    u32 flags = entry->field_0x02;
    u32* bits = sColiSeenBitTable;
    if (bits[(flags >> 5) & 0x7F] & (1u << (flags & 0x1F))) return;
    if (!ColiTestSegSlab((const f32*)&entry->field_0x64, (const f32*)&entry->field_0x70)) return;
    CColiMgr* mgr = &sColiQueryState;
    u16 idx = query->field_0x02;
    if (mgr->registeredIdxCount < 0x10) {
        sScnResourceCategoryList[mgr->registeredIdxCount] = idx;
        mgr->registeredIdxCount++;
    }
}

void CColiMoverState::appendSlabIdx(CColiQuery* query) {
    if (query->field_0x00 != 0) return;
    u16 idx = query->field_0x02;
    u32* bits = sColiSeenBitTable;
    CColiVolEntry* entry = &this->field_0x40[idx];
    u16 flags = entry->field_0x02;
    u32 mask = 1u << (flags & 0x1F);
    if (bits[(flags >> 5) & 0x7F] & mask) return;
    if (!Coli_PointInSlab(entry->field_0x64, entry->field_0x70)) return;
    CColiMgr* mgr = &sColiQueryState;
    u16 v = query->field_0x02;
    if (mgr->registeredIdxCount < 0x10) {
        sScnResourceCategoryList[mgr->registeredIdxCount] = v;
        mgr->registeredIdxCount++;
    }
}

// appendBoxIdx - like appendSlabIdx but gated by Coli_PointInBox.
// name-guess: appendBoxIdx (appendQryIdx/appendSlabIdx family)
void CColiMoverState::appendBoxIdx(CColiQuery* query) {
    if (query->field_0x00 != 0) return;
    u16 idx = query->field_0x02;
    u32* bits = sColiSeenBitTable;
    CColiVolEntry* entry = &this->field_0x40[idx];
    u16 flags = entry->field_0x02;
    if (bits[(flags >> 5) & 0x7F] & (1u << (flags & 0x1F))) return;
    if (!Coli_PointInBox(entry->field_0x64, entry->field_0x70)) return;
    CColiMgr* mgr = &sColiQueryState;
    u16 v = query->field_0x02;
    if (mgr->registeredIdxCount < 0x10) {
        sScnResourceCategoryList[mgr->registeredIdxCount] = v;
        mgr->registeredIdxCount++;
    }
}

void CColiMoverState::Coli_Noop_6634(ml::CVec3* pos, ml::CVec3* nrm) {}

// appendScnEntA / appendScnEntB - append a new scene-resource entry to the
// 32-slot table (sColiHitList): copy the 12-byte header and info block
// from the arguments and fill the manager-owned fields from sColiQueryState.
// The leading parameter is unused in the retail body (r3 is immediately
// reused as scratch for the manager address).
void CColiMoverState::appendScnEntA(ml::CVec3* head, ml::CVec3* info) {
    s32 count = sColiHitCount;
    if (count >= 0x20) return;
    sColiHitList[count].head = *head;
    sColiHitList[count].info = *info;
    sColiHitList[count].field_0x18 = sColiQueryState.curMover;
    sColiHitList[count].field_0x1C = sColiQueryState.secondMtxPtr;
    sColiHitList[count].field_0x20 = sColiQueryState.volumeIndexPlus1;
    sColiHitCount = count + 1;
}

// The leading parameter is unused in the retail body (r3 is immediately
// reused as scratch for the manager address).
void CColiMoverState::appendScnEntB(ml::CVec3* head, ml::CVec3* info) {
    s32 count = sColiHitCount;
    if (count >= 0x20) return;
    sColiHitList[count].head = *head;
    sColiHitList[count].info = *info;
    sColiHitList[count].field_0x18 = sColiQueryState.curMover;
    sColiHitList[count].field_0x1C = sColiQueryState.secondMtxPtr;
    sColiHitList[count].field_0x20 = sColiQueryState.volumeIndexPlus1;
    sColiHitCount = count + 1;
}

// regScnHitDist - register a scene-resource hit by distance: when the
// squared distance from head to the manager's reference position is within
// the threshold (0xD8) and, when an entry already exists, only if the new
// distance is smaller than the last registered one, overwrite slot 0 with
// the head/info blocks and the manager's mover hook + counters.
void CColiMoverState::regScnHitDist(ml::CVec3* head, ml::CVec3* info) {
    ml::CVec3 d;
    nw4r::math::VEC3Sub(d, sColiQueryState.refPos, *head);
    f32 dist2 = ml::CVec3::dot(d, d);
    if (sColiQueryState.distThreshold < dist2) {
        return;
    }
    if (sColiHitCount != 0) {
        if (sColiQueryState.lastRegisteredDist > dist2) {
            sColiHitList[0].head = *head;
            sColiHitList[0].info = *info;
            sColiHitList[0].field_0x18 = sColiQueryState.curMover;
            sColiHitList[0].field_0x1C = sColiQueryState.secondMtxPtr;
            sColiHitList[0].field_0x20 = sColiQueryState.volumeIndexPlus1;
            sColiQueryState.lastRegisteredDist = dist2;
        }
    } else {
        sColiHitList[0].head = *head;
        sColiHitList[0].info = *info;
        sColiHitList[0].field_0x18 = sColiQueryState.curMover;
        sColiHitList[0].field_0x1C = sColiQueryState.secondMtxPtr;
        sColiHitList[0].field_0x20 = sColiQueryState.volumeIndexPlus1;
        sColiQueryState.lastRegisteredDist = dist2;
    }
    sColiHitCount = 1;
}

void CColiMoverState::regScnHitVert(ml::CVec3* head, ml::CVec3* info) {
    if (sColiHitCount != 0) {
        f32 dy = __fabs(sColiQueryState.refPos.y - head->y);
        if (sColiQueryState.lastRegisteredDist > dy) {
            sColiHitList[0].head = *head;
            sColiHitList[0].info = *info;
            sColiHitList[0].field_0x18 = sColiQueryState.curMover;
            sColiHitList[0].field_0x1C = sColiQueryState.secondMtxPtr;
            sColiHitList[0].field_0x20 = sColiQueryState.volumeIndexPlus1;
            sColiQueryState.lastRegisteredDist = dy;
        }
    } else {
        sColiHitList[0].head = *head;
        sColiHitList[0].info = *info;
        sColiHitList[0].field_0x18 = sColiQueryState.curMover;
        sColiHitList[0].field_0x1C = sColiQueryState.secondMtxPtr;
        sColiHitList[0].field_0x20 = sColiQueryState.volumeIndexPlus1;
        sColiQueryState.lastRegisteredDist = __fabs(sColiQueryState.refPos.y - head->y);
    }
    sColiHitCount = 1;
}

// Invoke the manager's callback slot with the stored context pointer.
void CColiMoverState::Coli_InvokeMgrCb_6954(ml::CVec3* pos, ml::CVec3* nrm) {
    void (*fn)(ml::CVec3*, const ml::CVec3*, void*) = (void (*)(ml::CVec3*, const ml::CVec3*, void*))sColiQueryState.callbackFn;
    void* p = (void*)sColiQueryState.vecCount;
    fn(pos, nrm, p);
}

// xformNrmVecCb - transform the two input vectors by the manager's matrix
// source (0xE8) and embedded matrix (0xF0), then normalise the second result
// (falling back to ml::CVec3::zero for a null vector) and hand both to the
// mover callback (member-function pointer at +0xA0).
void CColiMoverState::xformNrmVecCb(ml::CVec3* in1, ml::CVec3* in2) {
    ml::CVec3 out1;
    ml::CVec3 out2;
    PSMTXMultVec(*sColiQueryState.srcMtxPtr, *in1, out1);
    PSMTXMultVec(sColiQueryState.embeddedMtx, *in2, out2);
    f32 zero = 0.0f;
    f32 len2 = out2.x * out2.x + out2.y * out2.y;
    len2 = out2.z * out2.z + len2;
    if (zero == len2) {
        out2 = ml::CVec3::zero;
    } else {
        PSVECNormalize(out2, out2);
    }
    (this->*field_0xA0)(&out1, &out2);
}

// buildRayTriCb - build the ray-triangle surface: out1 is the anchor
// transformed by the matrix source (0xE8); p0/p1 are the anchor plus the
// manager's per-vertex sampled points (0xA4), transformed, and used as the
// triangle edges.  The cross-product normal is oriented toward the query
// point transformed by the embedded matrix (0xF0), normalised (falling back
// to ml::CVec3::zero), and both vectors go to the mover callback (ptmf
// +0xA0).
void CColiMoverState::buildRayTriCb(ml::CVec3* in1, ml::CVec3* in2) {
    ml::CVec3 out1;
    ml::CVec3 out2;
    ml::CVec3 p0;
    ml::CVec3 p1;
    PSMTXMultVec(*sColiQueryState.srcMtxPtr, *in1, out1);
    nw4r::math::VEC3Add(p0, *in1, sColiQueryState.samplePoints[0]);
    nw4r::math::VEC3Add(p1, *in1, sColiQueryState.samplePoints[1]);
    PSMTXMultVec(*sColiQueryState.srcMtxPtr, p0, p0);
    PSMTXMultVec(*sColiQueryState.srcMtxPtr, p1, p1);
    PSMTXMultVec(sColiQueryState.embeddedMtx, *in2, out2);
    nw4r::math::VEC3Sub(p0, p0, out1);
    nw4r::math::VEC3Sub(p1, p1, out1);
    PSVECCrossProduct(p0, p1, p0);
    if (ml::CVec3::dot(p0, out2) < 0.0f) {
        f32 sign = -1.0f;
        out2 = p0 * sign;
    } else {
        out2 = p0;
    }
    out2.normalizeSub();
    (this->*field_0xA0)(&out1, &out2);
}

// Coli_XformNotifyA_6C48 - normalise `in` against the manager's embedded matrix
// (falling back to ml::CVec3::zero for a null vector), then ask the object's
// height gate (ptmf +0xB8) whether the Y component is acceptable. When it is,
// transform `a` by the matrix source and hand both vectors to the mover
// callback (ptmf +0xA0).
void CColiMoverState::Coli_XformNotifyA_6C48(ml::CVec3* a, ml::CVec3* in) {
    ml::CVec3 out;
    PSMTXMultVec(sColiQueryState.embeddedMtx, *in, out);
    out.normalizeSub();
    if ((this->*field_0xB8)(out.y) == 0) {
        ml::CVec3 transformed;
        PSMTXMultVec(*sColiQueryState.srcMtxPtr, *a, transformed);
        (this->*field_0xA0)(&transformed, &out);
    }
}

// buildRayTriC2 - like buildRayTriCb, but the oriented normal is first
// passed to the object's height gate (ptmf +0xB8); the mover callback
// (ptmf +0xA0) only fires when the gate accepts out2.y.
void CColiMoverState::buildRayTriC2(ml::CVec3* in1, ml::CVec3* in2) {
    ml::CVec3 out1;
    ml::CVec3 out2;
    ml::CVec3 p0;
    ml::CVec3 p1;
    PSMTXMultVec(*sColiQueryState.srcMtxPtr, *in1, out1);
    nw4r::math::VEC3Add(p0, *in1, sColiQueryState.samplePoints[0]);
    nw4r::math::VEC3Add(p1, *in1, sColiQueryState.samplePoints[1]);
    PSMTXMultVec(*sColiQueryState.srcMtxPtr, p0, p0);
    PSMTXMultVec(*sColiQueryState.srcMtxPtr, p1, p1);
    PSMTXMultVec(sColiQueryState.embeddedMtx, *in2, out2);
    nw4r::math::VEC3Sub(p0, p0, out1);
    nw4r::math::VEC3Sub(p1, p1, out1);
    PSVECCrossProduct(p0, p1, p0);
    if (ml::CVec3::dot(p0, out2) < 0.0f) {
        f32 sign = -1.0f;
        out2 = p0 * sign;
    } else {
        out2 = p0;
    }
    out2.normalizeSub();
    if ((this->*field_0xB8)(out2.y) == 0) {
        (this->*field_0xA0)(&out1, &out2);
    }
}

// Coli_XformNotifyB_6F58 - normalise `in` against the manager's embedded matrix,
// transform every vector of the `vecs` array by the matrix source in place,
// then hand the array and the normalised vector to the mover callback
// (ptmf +0xA0).
void CColiMoverState::Coli_XformNotifyB_6F58(ml::CVec3* vecs, ml::CVec3* in) {
    ml::CVec3 out;
    PSMTXMultVec(sColiQueryState.embeddedMtx, *in, out);
    out.normalizeSub();
    for (int i = 0; i < sColiQueryState.vecCount; i++) {
        PSMTXMultVec(*sColiQueryState.srcMtxPtr, (const Vec*)&vecs[i], (Vec*)&vecs[i]);
    }
    (this->*field_0xA0)(vecs, &out);
}

u32 CColiMoverState::Coli_IsHeightInRange_7044(f32 y) {
    u32 r = 0;
    if (y <= this->field_0x64 && y >= this->field_0x68) r = 1;
    return r;
}

u32 CColiMoverState::Coli_IsUnderCeiling_7074(f32 y) { return y <= this->field_0x64; }

// resolveHitFwd - resolve the raycast hit point (offset + dir * t) and test
// it against the mover's three vertices: store the mover's half-float vertex
// triple into the manager's point slot and bail out as soon as any vertex
// is within the acceptance radius; otherwise hand the hit point and sampled
// normal to the object's mover callback (ptmf +0x94).
void CColiMoverState::resolveHitFwd() {
    ml::CVec3 pos;
    ml::CVec3 d;
    pos.set(sColiQueryState.rayOrigin.x + sColiQueryState.rayDir.x * sColiQueryState.rayT,
            sColiQueryState.rayOrigin.y + sColiQueryState.rayDir.y * sColiQueryState.rayT,
            sColiQueryState.rayOrigin.z + sColiQueryState.rayDir.z * sColiQueryState.rayT);
    s16 (*tri)[3] = this->field_0x20[sColiQueryState.curMover->field_0x0A];
    for (int i = 0; i < 3; i++) {
        // Mover pointer re-read inside the loop: the global may change.
        const ml::CVec3* e =
            &this->field_0x18[sColiQueryState.curMover->field_0x04[i]];
        nw4r::math::VEC3Sub(d, pos, *e);
        sColiQueryState.samplePoints[i].x = __OSs16tof32(&tri[i][0]);
        sColiQueryState.samplePoints[i].y = __OSs16tof32(&tri[i][1]);
        sColiQueryState.samplePoints[i].z = __OSs16tof32(&tri[i][2]);
        if (ml::CVec3::dot(d, sColiQueryState.samplePoints[i]) <= -0.0001f) return;
    }
    (this->*field_0x94)(&pos, &sColiQueryState.sampledNormal);
}

// resolveHitBwd - resolve the hit point (offset - normal * t) and test it
// against the mover's three vertices: the vertex sample triples are stored
// into the manager's point slot and the loop breaks as soon as any vertex is
// within the acceptance radius.  When a vertex is too close, the closest
// point on the polygon edge (j, j+1) is found by projection and, when the
// offset is within the squared acceptance radius, the scene-resource bit is
// set and the mover callback (ptmf +0x94) is invoked with the closest point
// and the sampled normal.  When all three vertices pass, the callback gets
// the raw hit point.
void CColiMoverState::resolveHitBwd() {
    ml::CVec3 d[3];
    ml::CVec3 pos;
    const nw4r::math::VEC3* v[4];
    pos.z = sColiQueryState.rayOrigin.z - sColiQueryState.sampledNormal.z * sColiQueryState.rayT;
    pos.x = sColiQueryState.rayOrigin.x - sColiQueryState.sampledNormal.x * sColiQueryState.rayT;
    pos.y = sColiQueryState.rayOrigin.y - sColiQueryState.sampledNormal.y * sColiQueryState.rayT;
    const CColiMover* mover = sColiQueryState.curMover;
    const nw4r::math::VEC3* verts = *this->field_0x18;
    int i;
    for (i = 0; i < 3; i++) {
        v[i] = &verts[mover->field_0x04[i]];
        nw4r::math::VEC3Sub(d[i], pos, v[i]);
    }
    s16 (*tri)[3] = this->field_0x20[mover->field_0x0A];
    for (i = 0; i < 3; i++) {
        sColiQueryState.samplePoints[i].x = __OSs16tof32(&tri[i][0]);
        sColiQueryState.samplePoints[i].y = __OSs16tof32(&tri[i][1]);
        sColiQueryState.samplePoints[i].z = __OSs16tof32(&tri[i][2]);
        if (ml::CVec3::dot(d[i], sColiQueryState.samplePoints[i]) <= -1e-05f) break;
    }
    if (i != 3) {
        // Outside an edge: clamp the hit onto the nearest edge and accept it
        // when it lies within the acceptance radius of the ray origin.
        v[3] = v[0];
        for (int j = 0; j < 3; j++) {
            const nw4r::math::VEC3** edge = &v[j];
            nw4r::math::VEC3Sub(pos, edge[1], edge[0]);
            f32 len = ml::CVec3::dot(pos, pos);
            f32 t = ml::CVec3::dot(pos, d[j]) / len;
            if (0.0f > t) t = 0.0f;
            if (1.0f < t) t = 1.0f;
            nw4r::math::VEC3Scale(pos, pos, t);
            nw4r::math::VEC3Add(pos, v[j], pos);
            ml::CVec3 diff;
            nw4r::math::VEC3Sub(diff, sColiQueryState.rayOrigin, pos);
            if (ml::CVec3::dot(diff, diff) < sColiQueryState.acceptanceRadiusSq) {
                sColiHitMask |= 1u << sColiHitCount;
                (this->*field_0x94)(&pos, &sColiQueryState.sampledNormal);
                return;
            }
        }
    } else {
        (this->*field_0x94)(&pos, &sColiQueryState.sampledNormal);
    }
}

// 16-byte raycast entry
struct CColiEntry16 {
    f32 field_0x00;  // 0x00 - plane offset
    u16 field_0x04;  // 0x04
    u16 field_0x06;  // 0x06 - second segment vertex index (field_0x50)
    u16 field_0x08;  // 0x08
    u16 field_0x0A;  // 0x0A - third segment vertex index (field_0x50)
    u16 field_0x0C;  // 0x0C - matrix record index (field_0x58)
    u16 field_0x0E;  // 0x0E - ray origin vertex index (field_0x54)
};

// 48-byte matrix record: four direction vectors (0x30-byte stride table).
struct CColiMtx4 {
    nw4r::math::VEC3 v[4];
};

// installRayTables - relocate the raycast object's table pointers from a base
// record whose first words are byte-offsets into the record itself.

void CColiMoverState::installRayTables(u8* data) {
    u32* w = (u32*)data;
    this->field_0x50 = (nw4r::math::VEC3*)(data + w[0]);
    this->field_0x54 = (ml::CVec3*)(data + w[1]);
    this->field_0x58 = (CColiMtx4*)(data + w[2]);
    this->field_0x5C = (CColiEntry16*)(data + w[3]);
    this->field_0x74 = w[4];
    setBvh((ColiNode*)(data + w[5]), (u16*)(data + w[6]));
}

// allocMoverTbl - (re)allocate the mover-state entry table: free the old
// allocation, allocate count * 0xE0 bytes, then fill each entry from the
// 0x3C-byte input records (matrix copy, inverse, previous-matrix copies,
// AABB = translation +/- half-extent).
void CColiMoverState::allocMoverTbl(CColiInEntry* input, int count) {
    this->field_0x44 = input;
    this->field_0x78 = count;
    if (count == 0) return;
    if (this->field_0x60 != 0) {
        mtl::MemManager::deallocate(this->field_0x60);
        this->field_0x60 = 0;
    }
    this->field_0x60 = (CColiOutEntry*)mtl::MemManager::allocate_head(
        mtl::MemManager::getHandleMEM1(), count * sizeof(CColiOutEntry), 0x20);
    for (int i = 0; i < count; i++, input++) {
        this->field_0x60[i].mtx.m[0][0] = input->m[0];
        this->field_0x60[i].mtx.m[0][1] = input->m[1];
        this->field_0x60[i].mtx.m[0][2] = input->m[2];
        this->field_0x60[i].mtx.m[0][3] = input->m[3];
        this->field_0x60[i].mtx.m[1][0] = input->m[4];
        this->field_0x60[i].mtx.m[1][1] = input->m[5];
        this->field_0x60[i].mtx.m[1][2] = input->m[6];
        this->field_0x60[i].mtx.m[1][3] = input->m[7];
        this->field_0x60[i].mtx.m[2][0] = input->m[8];
        this->field_0x60[i].mtx.m[2][1] = input->m[9];
        this->field_0x60[i].mtx.m[2][2] = input->m[10];
        this->field_0x60[i].mtx.m[2][3] = input->m[11];
        PSMTXInverse(this->field_0x60[i].mtx.m, this->field_0x60[i].inv.m);
        this->field_0x60[i].savedMtx = this->field_0x60[i].mtx;
        this->field_0x60[i].savedInv = this->field_0x60[i].inv;
        this->field_0x60[i].field_0x04 = 0.0f;
        this->field_0x60[i].aabbMax.set(input->m[3] + input->field_0x38, input->m[7] + input->field_0x38,
                                        input->m[11] + input->field_0x38);
        this->field_0x60[i].aabbMin.set(input->m[3] - input->field_0x38, input->m[7] - input->field_0x38,
                                        input->m[11] - input->field_0x38);
        this->field_0x60[i].field_0x00 = 0;
    }
}

// initColiMover - initialise the mover-state object: zero the counters, copy
// the 9-word default configuration table, reset the shared manager
// (identity matrix, active flag, seen-bit window) and free the previous
// allocation.
void CColiMoverState::initColiMover() {
    this->field_0x14 = 0;
    this->field_0x18 = 0;
    this->field_0x1C = 0;
    this->field_0x20 = 0;
    this->field_0x28 = 0;
    this->field_0x2C = 0;
    this->field_0x30 = 0;
    this->field_0x38 = 0;
    this->field_0x3C = 0;
    this->field_0x40 = 0;
    this->field_0x44 = 0;
    this->field_0x6C = 0;
    this->field_0x70 = 0;
    this->field_0x78 = 0;
    this->field_0x7C = &CColiMoverState::Coli_Noop_5B34;
    this->field_0x88 = &CColiMoverState::Coli_Noop_61F8;
    this->field_0x94 = &CColiMoverState::Coli_Noop_6634;
    this->field_0x5C = 0;
    this->reset();
    PSMTXIdentity(sColiQueryState.embeddedMtx);
    sColiQueryState.linkedMatrixFlag = 1;
    memset(sColiSeenBitTable, 0, 0x28);
    if (this->field_0x60 != 0) {
        mtl::MemManager::deallocate(this->field_0x60);
        this->field_0x60 = 0;
    }
}

// Coli_DispatchRegCb_791C: forward the entry pointer + value to the +0xAC register
// callback member pointer (MWCC lowers the call to `addi r12,self,0xAC; bl
// __ptmf_scall` with the args passed through untouched).
void CColiMoverState::DispatchRegCb(u16* entry, u16 value) {
    (this->*this->field_0xAC)(entry, value);
}

// regSeenListCb - register every index of the u16 list: set the index's bit
// in the shared bit-table (base held in spColiSeenBits) and, when the
// entry's category passes the manager's filter flags, invoke the register
// callback (member-function pointer at +0x7C).
void CColiMoverState::regSeenListCb(u16* list, int count) {
    for (int i = 0; i < count; i++, list++) {
        if (spColiSeenBits[*list >> 5] & (1u << (*list & 0x1F))) continue;
        spColiSeenBits[*list >> 5] |= 1u << (*list & 0x1F);
        CColiMover* tri = &this->field_0x30[*list];
        if (sColiQueryState.excludeFilterFlags & this->field_0x28[tri->field_0x12]) continue;
        (this->*field_0x7C)(tri);
    }
}

// regSeenListC2 - like regSeenListCb, but the entry's category value must
// also pass the manager's second acceptance flag (0x12C) before the register
// callback fires.
void CColiMoverState::regSeenListC2(u16* list, int count) {
    for (int i = 0; i < count; i++, list++) {
        u16 idx = *list;
        if (spColiSeenBits[idx >> 5] & (1u << (idx & 0x1F))) continue;
        spColiSeenBits[idx >> 5] |= 1u << (idx & 0x1F);
        CColiMover* tri = &this->field_0x30[*list];
        u32 v = this->field_0x28[tri->field_0x12];
        if (sColiQueryState.excludeFilterFlags & v) continue;
        if ((sColiQueryState.includeFilterFlags & v) == 0) continue;
        (this->*field_0x7C)(tri);
    }
}

void CColiMoverState::Coli_Noop_7AC8(u16* list, int count) {}


// setSeenBitLst - reserve the seen-bit for every index in `list` (bit index
// is the entry index plus the object's bit-array offset; spColiSeenBits
// holds the base pointer of the shared bit array) and invoke the dispatch
// callback for each newly reserved entry.
void CColiMoverState::setSeenBitLst(u16* list, int count) {
    for (int i = 0; i < count; i++, list++) {
        int n = *list + this->field_0x6C;
        if ((spColiSeenBits[n >> 5] & (1u << (n & 0x1F))) == 0) {
            spColiSeenBits[n >> 5] |= (1u << (n & 0x1F));
            (this->*(this->field_0x88))(&this->field_0x3C[*list]);
        }
    }
}

// rayBoxHitTest - raycast against a box: reserve the entry's seen-bit,
// intersect the ray (manager offset 0x00 / direction 0x0C) with the entry's
// plane and vertex, and accept when the hit point passes the four
// plane-distance tests of the two segments (t in [0, 0x8066AED4]).
bool CColiMoverState::rayBoxHitTest(u16* list, int count) {
    for (int i = 0; i < count; i++, list++) {
        if (spColiZeroWindow[*list >> 5] & (1u << (*list & 0x1F))) continue;
        spColiZeroWindow[*list >> 5] |= 1u << (*list & 0x1F);
        CColiEntry16* entry = &this->field_0x5C[*list];
        const ml::CVec3& normal = this->field_0x54[entry->field_0x0E];
        f32 denom = ml::CVec3::dot(normal, sColiQueryState.rayDir);
        if (!denom) continue;
        f32 t = (entry->field_0x00 - ml::CVec3::dot(normal, sColiQueryState.rayOrigin)) / denom;
        if (!(t >= 0.0f)) continue;
        if (!(t <= 1.0f)) continue;
        ml::CVec3 hit;
        hit.set(sColiQueryState.rayOrigin.x + sColiQueryState.rayDir.x * t,
                sColiQueryState.rayOrigin.y + sColiQueryState.rayDir.y * t,
                sColiQueryState.rayOrigin.z + sColiQueryState.rayDir.z * t);
        CColiMtx4* edges = &this->field_0x58[entry->field_0x0C];
        ml::CVec3 d;
        nw4r::math::VEC3Sub(d, hit, &this->field_0x50[entry->field_0x06]);
        if (nw4r::math::VEC3Dot(d, &edges->v[0]) <= -1e-05f) continue;
        if (nw4r::math::VEC3Dot(d, &edges->v[1]) <= -1e-05f) continue;
        nw4r::math::VEC3Sub(d, hit, &this->field_0x50[entry->field_0x0A]);
        if (nw4r::math::VEC3Dot(d, &edges->v[2]) <= -1e-05f) continue;
        if (nw4r::math::VEC3Dot(d, &edges->v[3]) <= -1e-05f) continue;
        return true;
    }
    return false;
}

void CColiMoverState::clrSeenBitTbl(int bit_index) {
    if (bit_index > 0x140) bit_index = 0x140;
    int word_idx = bit_index >> 5;
    int bit_off = bit_index & 0x1F;
    int mask = 1 << bit_off;
    int* bits = (int*)&sColiSeenBitTable;
    bits[word_idx] &= ~mask;
}

// setSeenBitTbl - reserve a bit in the shared seen-bit table for the given
// absolute index, clamping the index up to the first word boundary (320).
// Setter twin of clrSeenBitTbl.
void CColiMoverState::setSeenBitTbl(int idx) {
    if (idx > 320) {
        idx = 320;
    }
    u32* bits = sColiSeenBitTable;
    bits[idx >> 5] |= 1u << (idx & 0x1F);
}

// updateMoverSt - update one mover-state entry: save the current matrix and
// inverse into the previous slots, install the new 48-byte matrix block,
// recompute the inverse, then expand the AABB to cover the movement between
// the previous and new translations plus/minus the entry half-extent.
void CColiMoverState::updateMoverSt(int idx, const CColiMtx* data) {
    if (this->field_0x78 == 0) return;
    CColiOutEntry* out = &this->field_0x60[idx];
    CColiInEntry* in = &this->field_0x44[idx];
    out->field_0x00 |= 2;
    out->savedMtx = out->mtx;
    out->savedInv = out->inv;
    out->mtx = *data;
    PSMTXInverse(out->mtx.m, out->inv.m);
    if (out->savedMtx.m[0][3] > out->mtx.m[0][3]) {
        out->aabbMax.x = out->savedMtx.m[0][3] + in->field_0x38;
        out->aabbMin.x = out->mtx.m[0][3] - in->field_0x38;
    } else {
        out->aabbMax.x = out->mtx.m[0][3] + in->field_0x38;
        out->aabbMin.x = out->savedMtx.m[0][3] - in->field_0x38;
    }
    if (out->savedMtx.m[1][3] > out->mtx.m[1][3]) {
        out->aabbMax.y = out->savedMtx.m[1][3] + in->field_0x38;
        out->aabbMin.y = out->mtx.m[1][3] - in->field_0x38;
    } else {
        out->aabbMax.y = out->mtx.m[1][3] + in->field_0x38;
        out->aabbMin.y = out->savedMtx.m[1][3] - in->field_0x38;
    }
    if (out->savedMtx.m[2][3] > out->mtx.m[2][3]) {
        out->aabbMax.z = out->savedMtx.m[2][3] + in->field_0x38;
        out->aabbMin.z = out->mtx.m[2][3] - in->field_0x38;
    } else {
        out->aabbMax.z = out->mtx.m[2][3] + in->field_0x38;
        out->aabbMin.z = out->savedMtx.m[2][3] - in->field_0x38;
    }
}

// Coli_ClearOutFlag_8078: when the mover state is active, align the entry's flag word
// to 4 and store the pooled float constant at +4.
void CColiMoverState::clearOutFlag(int idx) {
    if (this->field_0x78 == 0) {
        return;
    }
    CColiOutEntry* e = &this->field_0x60[idx];
    e->field_0x00 = DECOMP_PPC_RLWINM(e->field_0x00, 0, 31, 29);
    e->field_0x04 = 0.0f;
}

// Coli_GetOutMatrix_80A4: when the mover state is active (field_0x78), return a
// pointer to the mover-state entry's matrix at +8 (0xE0 stride); else null.
CColiMtx* CColiMoverState::getOutMatrix(int idx) {
    if (this->field_0x78 != 0) {
        return &this->field_0x60[idx].mtx;
    }
    return 0;
}

// getMoverEntry - find the mover-state input entry whose id word (+0x02)
// equals idx; returns its index or 0 when none/count is zero.
int CColiMoverState::getMoverEntry(int idx) {
    if (this->field_0x78 != 0) {
        int n = this->field_0x78;
        const CColiInEntry* e = this->field_0x44;
        for (int i = 0; i < n; i++, e++) {
            if (e->field_0x02 == idx) return i;
        }
    }
    return 0;
}

// makeObbPlanes - build the six OBB plane definitions from a rotation
// matrix and the manager's reference point: the three unit axes are
// transformed by the matrix (normal transform), normalised (falling back to
// ml::CVec3::zero for null axes), then stored as the plane normals at
// 0x3C/0x48/0x54/0x60/0x6C/0x78 (+/- each axis, flipped by 0x8066AED8) with
// the plane offsets at 0x84..0x98 computed as (center +/- axis*scale).axis.
void CColiMoverState::makeObbPlanes(ml::CVec3 center, const ml::CMat34& mtx, f32 scaleY, f32 scaleX, f32 scaleZ) {
    ml::CVec3 axisY(0.0f, -1.0f, 0.0f);
    ml::CVec3 axisX(-1.0f, 0.0f, 0.0f);
    ml::CVec3 axisZ(0.0f, 0.0f, -1.0f);
    nw4r::math::VEC3TransformNormal(axisZ, mtx, axisZ);
    nw4r::math::VEC3TransformNormal(axisX, mtx, axisX);
    nw4r::math::VEC3TransformNormal(axisY, mtx, axisY);
    axisZ.normalizeSub();
    axisX.normalizeSub();
    axisY.normalizeSub();
    CColiMgr* mgr = &sColiQueryState;
    // Each plane passes through a box face: the centre pushed out along the
    // opposite normal by the half extent.
    nw4r::math::VEC3 p;
    mgr->obbPlaneNormals[0] = axisX;
    mgr->obbPlaneNormals[1] = axisX * -1.0f;
    nw4r::math::VEC3Scale(&p, mgr->obbPlaneNormals[0], scaleX);
    nw4r::math::VEC3Add(&p, &p, center);
    mgr->obbPlaneOffsets[1] = nw4r::math::VEC3Dot(&p, mgr->obbPlaneNormals[1]);
    nw4r::math::VEC3Scale(&p, mgr->obbPlaneNormals[1], scaleX);
    nw4r::math::VEC3Add(&p, &p, center);
    mgr->obbPlaneOffsets[0] = nw4r::math::VEC3Dot(&p, mgr->obbPlaneNormals[0]);
    mgr->obbPlaneNormals[2] = axisY;
    mgr->obbPlaneNormals[3] = axisY * -1.0f;
    nw4r::math::VEC3Scale(&p, mgr->obbPlaneNormals[2], scaleY);
    nw4r::math::VEC3Add(&p, &p, center);
    mgr->obbPlaneOffsets[3] = nw4r::math::VEC3Dot(&p, mgr->obbPlaneNormals[3]);
    nw4r::math::VEC3Scale(&p, mgr->obbPlaneNormals[3], scaleY);
    nw4r::math::VEC3Add(&p, &p, center);
    mgr->obbPlaneOffsets[2] = nw4r::math::VEC3Dot(&p, mgr->obbPlaneNormals[2]);
    mgr->obbPlaneNormals[4] = axisZ;
    mgr->obbPlaneNormals[5] = axisZ * -1.0f;
    nw4r::math::VEC3Scale(&p, mgr->obbPlaneNormals[4], scaleZ);
    nw4r::math::VEC3Add(&p, &p, center);
    mgr->obbPlaneOffsets[5] = nw4r::math::VEC3Dot(&p, mgr->obbPlaneNormals[5]);
    nw4r::math::VEC3Scale(&p, mgr->obbPlaneNormals[5], scaleZ);
    nw4r::math::VEC3Add(&p, &p, center);
    mgr->obbPlaneOffsets[4] = nw4r::math::VEC3Dot(&p, mgr->obbPlaneNormals[4]);
}

// regColiVolume - register a collision volume: reject when its bit is
// already set in the seen table or when its AABB overlaps the manager's
// AABB; otherwise invalidate the seen-bit window, copy the volume's 3x3
// rotation into the manager's embedded matrix and update the hook pointers.
u32 CColiMoverState::regColiVolume(CColiOutEntry* vol, CColiInEntry* in, u32 idx) {
    u16 flags = in->field_0x02;
    u32* bits = (u32*)&sColiSeenBitTable;
    if (bits[flags >> 5] & (1u << (flags & 0x1F))) return 0;
    if (vol->aabbMin.x > sColiQueryState.aabbMax.x) return 0;
    if (vol->aabbMax.x < sColiQueryState.aabbMin.x) return 0;
    if (vol->aabbMin.z > sColiQueryState.aabbMax.z) return 0;
    if (vol->aabbMax.z < sColiQueryState.aabbMin.z) return 0;
    if (vol->aabbMin.y > sColiQueryState.aabbMax.y) return 0;
    if (vol->aabbMax.y < sColiQueryState.aabbMin.y) return 0;
    CColiEntry12* entry = &this->field_0x38[in->field_0x00];
    DCZeroRange(spColiSeenBits, ((entry->field_0x02 >> 5) + 1) * 4);
    sColiQueryState.embeddedMtx[0][0] = vol->mtx.m[0][0];
    sColiQueryState.embeddedMtx[0][1] = vol->mtx.m[0][1];
    sColiQueryState.embeddedMtx[0][2] = vol->mtx.m[0][2];
    sColiQueryState.embeddedMtx[1][0] = vol->mtx.m[1][0];
    sColiQueryState.embeddedMtx[1][1] = vol->mtx.m[1][1];
    sColiQueryState.embeddedMtx[1][2] = vol->mtx.m[1][2];
    sColiQueryState.embeddedMtx[2][0] = vol->mtx.m[2][0];
    sColiQueryState.embeddedMtx[2][1] = vol->mtx.m[2][1];
    sColiQueryState.embeddedMtx[2][2] = vol->mtx.m[2][2];
    this->field_0x30 = (CColiMover*)(this->field_0x14 + this->field_0x38[in->field_0x00].field_0x08);
    sColiQueryState.srcMtxPtr = &vol->mtx.m;
    sColiQueryState.secondMtxPtr = vol->inv.m;
    sColiQueryState.volumeIndexPlus1 = idx + 1;
    return 1;
}

// beginLinkPass - like beginColiPass but the initial sphere query runs with
// the seen-list callback either kept (when manager linkedMatrixFlag is set) or
// swapped for the no-op and restored after.
void CColiMoverState::beginLinkPass(const ml::CVec3& offset, u32 flags, int mode, f32 scale) {
    sColiQueryState.rayOrigin = offset;
    sColiQueryState.acceptanceRadius = scale;
    sColiQueryState.acceptanceRadiusSq = scale * scale;
    sColiQueryState.refPos = offset;
    this->field_0x7C = &CColiMoverState::samplePlaneAbs;
    this->field_0x94 = &CColiMoverState::appendScnEntA;
    this->field_0x88 = &CColiMoverState::appendQryIdx1;
    sColiQueryState.excludeFilterFlags = flags;
    sColiQueryState.includeFilterFlags = mode;
    if (mode != 0) {
        this->field_0xAC = &CColiMoverState::regSeenListC2;
    } else {
        this->field_0xAC = &CColiMoverState::regSeenListCb;
    }
    DCZeroRange(spColiSeenBits,
                (((s32)(this->field_0x6C + this->field_0x70) >> 5) + 1) * 4);
    sColiHitCount = 0;
    sColiHitMask = 0;
    sSceneResRegMaskCounts = 0;
    OSSetGQR5(OS_GQR_TYPE_S16, 14);
    sColiQueryState.registeredIdxCount = 0;
    sColiQueryState.secondMtxPtr = 0;
    sColiQueryState.volumeIndexPlus1 = 0;
    if (this->hasTriTree() != 0) {
        if (sColiQueryState.linkedMatrixFlag != 0) {
            this->querySphere(offset, this->field_0x34->field_0x04, scale);
        } else {
            CColiMoverState::ListCb saved = this->field_0xAC;
            this->field_0xAC = &CColiMoverState::Coli_Noop_7AC8;
            this->querySphere(offset, this->field_0x34->field_0x04, scale);
            this->field_0xAC = saved;
        }
        if (sColiQueryState.registeredIdxCount != 0 || this->field_0x78 != 0) {
            this->field_0xA0 = &CColiMoverState::appendScnEntA;
            u16 count = sColiQueryState.registeredIdxCount;
            if (count != 0) {
                for (int i = 0; i < count; i++) {
                    CColiVolEntry* entry = &this->field_0x40[sScnResourceCategoryList[i]];
                    if ((entry->field_0x02 & 0x8000) != 0) {
                        this->field_0x94 = &CColiMoverState::buildRayTriCb;
                    } else {
                        this->field_0x94 = &CColiMoverState::xformNrmVecCb;
                    }
                    sColiQueryState.acceptanceRadius = scale * entry->field_0x7C;
                    sColiQueryState.acceptanceRadiusSq = sColiQueryState.acceptanceRadius * sColiQueryState.acceptanceRadius;
                    PSMTXMultVec(entry->field_0x34, offset, sColiQueryState.rayOrigin);
                    CColiEntry12* e12 = &this->field_0x38[entry->field_0x00];
                    DCZeroRange(spColiSeenBits, ((e12->field_0x02 >> 5) + 1) * 4);
                    sColiQueryState.embeddedMtx[0][0] = entry->m[0][0];
                    sColiQueryState.embeddedMtx[0][1] = entry->m[0][1];
                    sColiQueryState.embeddedMtx[0][2] = entry->m[0][2];
                    sColiQueryState.embeddedMtx[1][0] = entry->m[1][0];
                    sColiQueryState.embeddedMtx[1][1] = entry->m[1][1];
                    sColiQueryState.embeddedMtx[1][2] = entry->m[1][2];
                    sColiQueryState.embeddedMtx[2][0] = entry->m[2][0];
                    sColiQueryState.embeddedMtx[2][1] = entry->m[2][1];
                    sColiQueryState.embeddedMtx[2][2] = entry->m[2][2];
                    this->field_0x30 = (CColiMover*)(this->field_0x14 + e12->field_0x08);
                    sColiQueryState.srcMtxPtr = &entry->m;
                    sColiQueryState.secondMtxPtr = entry->field_0x34;
                    this->querySphere(sColiQueryState.rayOrigin, e12->field_0x04, sColiQueryState.acceptanceRadius);
                }
            }
            if (this->field_0x78 != 0) {
                this->field_0x94 = &CColiMoverState::xformNrmVecCb;
                sColiQueryState.aabbMax.set(offset.x + scale, offset.y + scale, offset.z + scale);
                sColiQueryState.aabbMin.set(offset.x - scale, offset.y - scale, offset.z - scale);
                CColiOutEntry* out = this->field_0x60;
                CColiInEntry* in = this->field_0x44;
                for (int i = 0; i < (s32)this->field_0x78; i++, out++, in++) {
                    if (this->regColiVolume(out, in, i) != 0) {
                        sColiQueryState.acceptanceRadius = scale * in->field_0x34;
                        sColiQueryState.acceptanceRadiusSq = sColiQueryState.acceptanceRadius * sColiQueryState.acceptanceRadius;
                        PSMTXMultVec(out->inv.m, offset, sColiQueryState.rayOrigin);
                        CColiEntry12* e12 = &this->field_0x38[in->field_0x00];
                        this->querySphere(sColiQueryState.rayOrigin, e12->field_0x04, sColiQueryState.acceptanceRadius);
                    }
                }
            }
            this->field_0x30 = this->field_0x2C;
        }
    }
    OSSetGQR5(OS_GQR_TYPE_S16, 0);
}

// segVolumePass - segment query pass: seed the manager's ray offset (+0x00)
// and direction (+0x0C) from the two endpoint vectors, install the default
// distance threshold (100000000.0f) and per-stage config blocks, then
// walk every registered scene-resource volume (expanding the manager AABB
// to both transformed endpoints) and every mover-state volume, handing each
// accepted pair to the segment registration helper ColiQuerySegmentSweep.
// Cross-TU entry point (called from monolib/src/scn code_804BD8E8 with a
// plain retail symbol name).
void CColiMoverState::segVolumePass(const ml::CVec3& data, const ml::CVec3& pos2,
                   u32 flagsA, u32 flagsB, u32 flag) {
    sColiQueryState.rayOrigin = data;
    sColiQueryState.rayDir = pos2 - data;
    sColiQueryState.distThreshold = 1e+08f;
    sColiQueryState.refPos = data;
    this->field_0x7C = &CColiMoverState::sampleCastRay;
    this->field_0x88 = &CColiMoverState::appendQryIdx3;
    if (flag != 0) {
        this->field_0x94 = &CColiMoverState::appendScnEntA;
    } else {
        this->field_0x94 = &CColiMoverState::regScnHitDist;
    }
    sColiQueryState.excludeFilterFlags = flagsA;
    sColiQueryState.includeFilterFlags = flagsB;
    if (flagsB != 0) {
        this->field_0xAC = &CColiMoverState::regSeenListC2;
    } else {
        this->field_0xAC = &CColiMoverState::regSeenListCb;
    }
    DCZeroRange(spColiSeenBits,
                (((s32)(this->field_0x6C + this->field_0x70) >> 5) + 1) * 4);
    sColiHitCount = 0;
    sColiHitMask = 0;
    sSceneResRegMaskCounts = 0;
    OSSetGQR5(OS_GQR_TYPE_S16, 14);
    sColiQueryState.registeredIdxCount = 0;
    sColiQueryState.secondMtxPtr = 0;
    sColiQueryState.volumeIndexPlus1 = 0;
    if (this->hasTriTree() != 0) {
        this->querySegmentSweep(data, pos2, this->field_0x34->field_0x04);
        if (sColiQueryState.registeredIdxCount != 0 || this->field_0x78 != 0) {
            if (flag != 0) {
                this->field_0xA0 = &CColiMoverState::appendScnEntA;
            } else {
                this->field_0xA0 = &CColiMoverState::regScnHitDist;
            }
            u16 count = sColiQueryState.registeredIdxCount;
            if (count != 0) {
                for (int i = 0; i < count; i++) {
                    CColiVolEntry* entry = &this->field_0x40[sScnResourceCategoryList[i]];
                    if ((entry->field_0x02 & 0x8000) != 0) {
                        this->field_0x94 = &CColiMoverState::buildRayTriCb;
                    } else {
                        this->field_0x94 = &CColiMoverState::xformNrmVecCb;
                    }
                    // Carry both segment endpoints into volume space.
                    ml::CVec3 end;
                    PSMTXMultVec(entry->field_0x34, data, sColiQueryState.rayOrigin);
                    PSMTXMultVec(entry->field_0x34, pos2, end);
                    sColiQueryState.rayDir = end - sColiQueryState.rayOrigin;
                    CColiEntry12* e12 = &this->field_0x38[entry->field_0x00];
                    DCZeroRange(spColiSeenBits, ((e12->field_0x02 >> 5) + 1) * 4);
                    sColiQueryState.embeddedMtx[0][0] = entry->m[0][0];
                    sColiQueryState.embeddedMtx[0][1] = entry->m[0][1];
                    sColiQueryState.embeddedMtx[0][2] = entry->m[0][2];
                    sColiQueryState.embeddedMtx[1][0] = entry->m[1][0];
                    sColiQueryState.embeddedMtx[1][1] = entry->m[1][1];
                    sColiQueryState.embeddedMtx[1][2] = entry->m[1][2];
                    sColiQueryState.embeddedMtx[2][0] = entry->m[2][0];
                    sColiQueryState.embeddedMtx[2][1] = entry->m[2][1];
                    sColiQueryState.embeddedMtx[2][2] = entry->m[2][2];
                    this->field_0x30 = (CColiMover*)(this->field_0x14 + e12->field_0x08);
                    sColiQueryState.srcMtxPtr = &entry->m;
                    sColiQueryState.secondMtxPtr = entry->field_0x34;
                    this->querySegmentSweep(sColiQueryState.rayOrigin, end, e12->field_0x04);
                }
            }
            if (this->field_0x78 != 0) {
                this->field_0x94 = &CColiMoverState::xformNrmVecCb;
                // Query AABB spans the untransformed segment.
                CColiMgr* mgr = &sColiQueryState;
                if (data.x > pos2.x) {
                    mgr->aabbMax.x = data.x;
                    mgr->aabbMin.x = pos2.x;
                } else {
                    mgr->aabbMax.x = pos2.x;
                    mgr->aabbMin.x = data.x;
                }
                if (data.y > pos2.y) {
                    mgr->aabbMax.y = data.y;
                    mgr->aabbMin.y = pos2.y;
                } else {
                    mgr->aabbMax.y = pos2.y;
                    mgr->aabbMin.y = data.y;
                }
                if (data.z > pos2.z) {
                    mgr->aabbMax.z = data.z;
                    mgr->aabbMin.z = pos2.z;
                } else {
                    mgr->aabbMax.z = pos2.z;
                    mgr->aabbMin.z = data.z;
                }
                CColiOutEntry* out = this->field_0x60;
                CColiInEntry* in = this->field_0x44;
                for (int i = 0; i < (int)this->field_0x78; i++, out++, in++) {
                    if (this->regColiVolume(out, in, i) != 0) {
                        ml::CVec3 end;
                        PSMTXMultVec(out->inv.m, data, sColiQueryState.rayOrigin);
                        PSMTXMultVec(out->inv.m, pos2, end);
                        sColiQueryState.rayDir = end - sColiQueryState.rayOrigin;
                        this->querySegmentSweep(sColiQueryState.rayOrigin, end, this->field_0x38[in->field_0x00].field_0x04);
                    }
                }
            }
            this->field_0x30 = this->field_0x2C;
        }
    }
    OSSetGQR5(OS_GQR_TYPE_S16, 0);
}

// segVolumeFrontPass - segVolumePass with the front-facing sampler and the
// fourth query-index appender.  Nothing in the shipped game calls it, so the
// linker dead-stripped its code; its eleven member-function-pointer
// constants still sit between segVolumePass's and updownRayPass's in .data.
void CColiMoverState::segVolumeFrontPass(const ml::CVec3& data, const ml::CVec3& pos2,
                   u32 flagsA, u32 flagsB, u32 flag) {
    sColiQueryState.rayOrigin = data;
    sColiQueryState.rayDir = pos2 - data;
    sColiQueryState.distThreshold = 1e+08f;
    sColiQueryState.refPos = data;
    this->field_0x7C = &CColiMoverState::sampleInFront;
    this->field_0x88 = &CColiMoverState::appendQryIdx4;
    if (flag != 0) {
        this->field_0x94 = &CColiMoverState::appendScnEntA;
    } else {
        this->field_0x94 = &CColiMoverState::regScnHitDist;
    }
    sColiQueryState.excludeFilterFlags = flagsA;
    sColiQueryState.includeFilterFlags = flagsB;
    if (flagsB != 0) {
        this->field_0xAC = &CColiMoverState::regSeenListC2;
    } else {
        this->field_0xAC = &CColiMoverState::regSeenListCb;
    }
    DCZeroRange(spColiSeenBits,
                (((s32)(this->field_0x6C + this->field_0x70) >> 5) + 1) * 4);
    sColiHitCount = 0;
    sColiHitMask = 0;
    sSceneResRegMaskCounts = 0;
    OSSetGQR5(OS_GQR_TYPE_S16, 14);
    sColiQueryState.registeredIdxCount = 0;
    sColiQueryState.secondMtxPtr = 0;
    sColiQueryState.volumeIndexPlus1 = 0;
    if (this->hasTriTree() != 0) {
        this->querySegmentSweep(data, pos2, this->field_0x34->field_0x04);
        if (sColiQueryState.registeredIdxCount != 0 || this->field_0x78 != 0) {
            if (flag != 0) {
                this->field_0xA0 = &CColiMoverState::appendScnEntA;
            } else {
                this->field_0xA0 = &CColiMoverState::regScnHitDist;
            }
            u16 count = sColiQueryState.registeredIdxCount;
            if (count != 0) {
                for (int i = 0; i < count; i++) {
                    CColiVolEntry* entry = &this->field_0x40[sScnResourceCategoryList[i]];
                    if ((entry->field_0x02 & 0x8000) != 0) {
                        this->field_0x94 = &CColiMoverState::buildRayTriCb;
                    } else {
                        this->field_0x94 = &CColiMoverState::xformNrmVecCb;
                    }
                    // Carry both segment endpoints into volume space.
                    ml::CVec3 end;
                    PSMTXMultVec(entry->field_0x34, data, sColiQueryState.rayOrigin);
                    PSMTXMultVec(entry->field_0x34, pos2, end);
                    sColiQueryState.rayDir = end - sColiQueryState.rayOrigin;
                    CColiEntry12* e12 = &this->field_0x38[entry->field_0x00];
                    DCZeroRange(spColiSeenBits, ((e12->field_0x02 >> 5) + 1) * 4);
                    sColiQueryState.embeddedMtx[0][0] = entry->m[0][0];
                    sColiQueryState.embeddedMtx[0][1] = entry->m[0][1];
                    sColiQueryState.embeddedMtx[0][2] = entry->m[0][2];
                    sColiQueryState.embeddedMtx[1][0] = entry->m[1][0];
                    sColiQueryState.embeddedMtx[1][1] = entry->m[1][1];
                    sColiQueryState.embeddedMtx[1][2] = entry->m[1][2];
                    sColiQueryState.embeddedMtx[2][0] = entry->m[2][0];
                    sColiQueryState.embeddedMtx[2][1] = entry->m[2][1];
                    sColiQueryState.embeddedMtx[2][2] = entry->m[2][2];
                    this->field_0x30 = (CColiMover*)(this->field_0x14 + e12->field_0x08);
                    sColiQueryState.srcMtxPtr = &entry->m;
                    sColiQueryState.secondMtxPtr = entry->field_0x34;
                    this->querySegmentSweep(sColiQueryState.rayOrigin, end, e12->field_0x04);
                }
            }
            if (this->field_0x78 != 0) {
                this->field_0x94 = &CColiMoverState::xformNrmVecCb;
                // Query AABB spans the untransformed segment.
                CColiMgr* mgr = &sColiQueryState;
                if (data.x > pos2.x) {
                    mgr->aabbMax.x = data.x;
                    mgr->aabbMin.x = pos2.x;
                } else {
                    mgr->aabbMax.x = pos2.x;
                    mgr->aabbMin.x = data.x;
                }
                if (data.y > pos2.y) {
                    mgr->aabbMax.y = data.y;
                    mgr->aabbMin.y = pos2.y;
                } else {
                    mgr->aabbMax.y = pos2.y;
                    mgr->aabbMin.y = data.y;
                }
                if (data.z > pos2.z) {
                    mgr->aabbMax.z = data.z;
                    mgr->aabbMin.z = pos2.z;
                } else {
                    mgr->aabbMax.z = pos2.z;
                    mgr->aabbMin.z = data.z;
                }
                CColiOutEntry* out = this->field_0x60;
                CColiInEntry* in = this->field_0x44;
                for (int i = 0; i < (int)this->field_0x78; i++, out++, in++) {
                    if (this->regColiVolume(out, in, i) != 0) {
                        ml::CVec3 end;
                        PSMTXMultVec(out->inv.m, data, sColiQueryState.rayOrigin);
                        PSMTXMultVec(out->inv.m, pos2, end);
                        sColiQueryState.rayDir = end - sColiQueryState.rayOrigin;
                        this->querySegmentSweep(sColiQueryState.rayOrigin, end, this->field_0x38[in->field_0x00].field_0x04);
                    }
                }
            }
            this->field_0x30 = this->field_0x2C;
        }
    }
    OSSetGQR5(OS_GQR_TYPE_S16, 0);
}

// updownRayPass - vertical ray registration pass. Seeds the manager's ray
// offset (+0x00) with the anchor position and the direction (+0x0C) with a
// pure-Y vector, records the symmetric Y bounds (+0x64 / -+0x68), installs
// the per-stage configuration blocks selected by mode/flag, then walks every
// registered scene-resource volume and every mover-state volume, handing
// each accepted pair to the segment registration helper ColiQuerySegmentSweep.
// GQR5 converts the s16 normals (scale 14) for the duration of the walk.
void CColiMoverState::updownRayPass(const ml::CVec3& pos, u32 filterA, u32 mode,
                   u32 flag, f32 rayLen, f32 yBound) {
    sColiQueryState.rayOrigin = pos;
    sColiQueryState.rayDir.x = sColiQueryState.rayDir.z = 0.0f; // vertical ray
    sColiQueryState.rayDir.y = rayLen;
    sColiQueryState.refPos = pos;
    this->field_0x64 = yBound;
    this->field_0x68 = -yBound;
    this->field_0x7C = &CColiMoverState::sampleGateRay;
    this->field_0x88 = &CColiMoverState::appendSlabIdx;
    this->field_0xB8 = &CColiMoverState::Coli_IsHeightInRange_7044;
    if (flag != 0) {
        this->field_0x94 = &CColiMoverState::appendScnEntA;
    } else {
        this->field_0x94 = &CColiMoverState::regScnHitVert;
    }
    sColiQueryState.excludeFilterFlags = filterA;
    sColiQueryState.includeFilterFlags = mode;
    if (mode != 0) {
        this->field_0xAC = &CColiMoverState::regSeenListC2;
    } else {
        this->field_0xAC = &CColiMoverState::regSeenListCb;
    }
    DCZeroRange(spColiSeenBits,
                (((s32)(this->field_0x6C + this->field_0x70) >> 5) + 1) * 4);
    sColiHitCount = 0;
    sColiHitMask = 0;
    sSceneResRegMaskCounts = 0;
    OSSetGQR5(OS_GQR_TYPE_S16, 14);
    sColiQueryState.registeredIdxCount = 0;
    sColiQueryState.secondMtxPtr = 0;
    sColiQueryState.volumeIndexPlus1 = 0;
    if (this->hasTriTree() != 0) {
        if (rayLen < 0.0f) {
            ml::CVec3 shifted(pos.x, pos.y + rayLen, pos.z);
            this->queryBoxPt(shifted, this->field_0x34->field_0x04, pos.y);
        } else {
            this->queryBoxPt(pos, this->field_0x34->field_0x04, rayLen + pos.y);
        }
        if (sColiQueryState.registeredIdxCount != 0 || this->field_0x78 != 0) {
            this->field_0x7C = &CColiMoverState::sampleCastRay;
            if (flag != 0) {
                this->field_0xA0 = &CColiMoverState::appendScnEntA;
            } else {
                this->field_0xA0 = &CColiMoverState::regScnHitVert;
            }
            // Anchor and anchor shifted along the ray, both carried into volume space.
            ml::CVec3 base(sColiQueryState.rayOrigin);
            ml::CVec3 lifted(sColiQueryState.rayOrigin.x, sColiQueryState.rayOrigin.y + rayLen,
                             sColiQueryState.rayOrigin.z);
            u16 count = sColiQueryState.registeredIdxCount;
        if (count != 0) {
                for (int i = 0; i < count; i++) {
                    CColiVolEntry* entry = &this->field_0x40[sScnResourceCategoryList[i]];
                    if ((entry->field_0x02 & 0x8000) != 0) {
                        this->field_0x94 = &CColiMoverState::buildRayTriC2;
                    } else {
                        this->field_0x94 = &CColiMoverState::Coli_XformNotifyA_6C48;
                    }
                    PSMTXMultVec(entry->field_0x34, base, sColiQueryState.rayOrigin);
                    ml::CVec3 t;
                    PSMTXMultVec(entry->field_0x34, lifted, t);
                    sColiQueryState.rayDir = t - sColiQueryState.rayOrigin;
                    CColiEntry12* e12 = &this->field_0x38[entry->field_0x00];
                    DCZeroRange(spColiSeenBits, ((e12->field_0x02 >> 5) + 1) * 4);
                    sColiQueryState.embeddedMtx[0][0] = entry->m[0][0];
                    sColiQueryState.embeddedMtx[0][1] = entry->m[0][1];
                    sColiQueryState.embeddedMtx[0][2] = entry->m[0][2];
                    sColiQueryState.embeddedMtx[1][0] = entry->m[1][0];
                    sColiQueryState.embeddedMtx[1][1] = entry->m[1][1];
                    sColiQueryState.embeddedMtx[1][2] = entry->m[1][2];
                    sColiQueryState.embeddedMtx[2][0] = entry->m[2][0];
                    sColiQueryState.embeddedMtx[2][1] = entry->m[2][1];
                    sColiQueryState.embeddedMtx[2][2] = entry->m[2][2];
                    this->field_0x30 = (CColiMover*)(this->field_0x14 + e12->field_0x08);
                    sColiQueryState.srcMtxPtr = &entry->m;
                    sColiQueryState.secondMtxPtr = entry->field_0x34;
                    this->querySegmentSweep(sColiQueryState.rayOrigin, t, e12->field_0x04);
                }
            }
            if (this->field_0x78 != 0) {
                this->field_0x94 = &CColiMoverState::Coli_XformNotifyA_6C48;
                // Expand the query AABB over the anchor and the ray-shifted anchor.
                if (rayLen < 0.0f) {
                    sColiQueryState.aabbMax.set(pos.x, pos.y, pos.z);
                    sColiQueryState.aabbMin.set(pos.x, pos.y + rayLen, pos.z);
                } else {
                    sColiQueryState.aabbMax.set(pos.x, pos.y + rayLen, pos.z);
                    sColiQueryState.aabbMin.set(pos.x, pos.y, pos.z);
                }
                CColiOutEntry* out = this->field_0x60;
                CColiInEntry* in = this->field_0x44;
                for (int i = 0; i < (s32)this->field_0x78; i++, out++, in++) {
                    if (this->regColiVolume(out, in, i) != 0) {
                        ml::CVec3 a;
                        PSMTXMultVec(out->inv.m, base, sColiQueryState.rayOrigin);
                        PSMTXMultVec(out->inv.m, lifted, a);
                        sColiQueryState.rayDir = a - sColiQueryState.rayOrigin;
                        this->querySegmentSweep(sColiQueryState.rayOrigin, a, this->field_0x38[in->field_0x00].field_0x04);
                    }
                }
            }
            this->field_0x30 = this->field_0x2C;
        }
    }
    OSSetGQR5(OS_GQR_TYPE_S16, 0);
}

// updownRayFlag - vertical ray registration pass, variant of updownRayPass:
// the scene-resource loop additionally skips entries whose 12-byte record
// clears the 0x8000 enable flag, and the mover-state AABB expansion feeds
// from the manager ray offset rather than the raw anchor.
void CColiMoverState::updownRayFlag(const ml::CVec3& pos, u32 filterA, u32 mode,
                   f32 rayLen, f32 yBound) {
    sColiQueryState.rayOrigin = pos;
    sColiQueryState.rayDir.x = sColiQueryState.rayDir.z = 0.0f; // vertical ray
    sColiQueryState.rayDir.y = rayLen;
    sColiQueryState.refPos = pos;
    this->field_0x64 = yBound;
    this->field_0x68 = -yBound;
    this->field_0x7C = &CColiMoverState::sampleGateRay;
    this->field_0x88 = &CColiMoverState::appendSlabIdx;
    this->field_0xB8 = &CColiMoverState::Coli_IsUnderCeiling_7074;
    this->field_0x94 = &CColiMoverState::regScnHitVert;
    sColiQueryState.excludeFilterFlags = filterA;
    sColiQueryState.includeFilterFlags = mode;
    if (mode != 0) {
        this->field_0xAC = &CColiMoverState::regSeenListC2;
    } else {
        this->field_0xAC = &CColiMoverState::regSeenListCb;
    }
    DCZeroRange(spColiSeenBits,
                (((s32)(this->field_0x6C + this->field_0x70) >> 5) + 1) * 4);
    sColiHitCount = 0;
    sColiHitMask = 0;
    sSceneResRegMaskCounts = 0;
    OSSetGQR5(OS_GQR_TYPE_S16, 14);
    sColiQueryState.registeredIdxCount = 0;
    sColiQueryState.secondMtxPtr = 0;
    sColiQueryState.volumeIndexPlus1 = 0;
    if (this->hasTriTree() != 0) {
        if (rayLen < 0.0f) {
            ml::CVec3 shifted(pos.x, pos.y + rayLen, pos.z);
            this->queryBoxPt(shifted, this->field_0x34->field_0x04, pos.y);
        } else {
            this->queryBoxPt(pos, this->field_0x34->field_0x04, rayLen + pos.y);
        }
        if (sColiQueryState.registeredIdxCount != 0 || this->field_0x78 != 0) {
            this->field_0x7C = &CColiMoverState::sampleCastRay;
            this->field_0xA0 = &CColiMoverState::regScnHitVert;
            // Anchor and anchor shifted along the ray, both carried into volume space.
            ml::CVec3 base(sColiQueryState.rayOrigin);
            ml::CVec3 lifted(sColiQueryState.rayOrigin.x, sColiQueryState.rayOrigin.y + rayLen,
                             sColiQueryState.rayOrigin.z);
            u16 count = sColiQueryState.registeredIdxCount;
            if (count != 0 || this->field_0x78 != 0) {
                for (int i = 0; i < count; i++) {
                    CColiVolEntry* entry = &this->field_0x40[sScnResourceCategoryList[i]];
                    CColiEntry12* e12 = &this->field_0x38[entry->field_0x00];
                    if (!(e12->field_0x01 & 1)) continue;
                    if ((entry->field_0x02 & 0x8000) != 0) {
                        this->field_0x94 = &CColiMoverState::buildRayTriC2;
                    } else {
                        this->field_0x94 = &CColiMoverState::Coli_XformNotifyA_6C48;
                    }
                    PSMTXMultVec(entry->field_0x34, base, sColiQueryState.rayOrigin);
                    ml::CVec3 t;
                    PSMTXMultVec(entry->field_0x34, lifted, t);
                    sColiQueryState.rayDir = t - sColiQueryState.rayOrigin;
                    DCZeroRange(spColiSeenBits, ((e12->field_0x02 >> 5) + 1) * 4);
                    sColiQueryState.embeddedMtx[0][0] = entry->m[0][0];
                    sColiQueryState.embeddedMtx[0][1] = entry->m[0][1];
                    sColiQueryState.embeddedMtx[0][2] = entry->m[0][2];
                    sColiQueryState.embeddedMtx[1][0] = entry->m[1][0];
                    sColiQueryState.embeddedMtx[1][1] = entry->m[1][1];
                    sColiQueryState.embeddedMtx[1][2] = entry->m[1][2];
                    sColiQueryState.embeddedMtx[2][0] = entry->m[2][0];
                    sColiQueryState.embeddedMtx[2][1] = entry->m[2][1];
                    sColiQueryState.embeddedMtx[2][2] = entry->m[2][2];
                    this->field_0x30 = (CColiMover*)(this->field_0x14 + e12->field_0x08);
                    sColiQueryState.srcMtxPtr = &entry->m;
                    sColiQueryState.secondMtxPtr = entry->field_0x34;
                    this->querySegmentSweep(sColiQueryState.rayOrigin, t, e12->field_0x04);
                }
            }
            if (this->field_0x78 != 0) {
                this->field_0x94 = &CColiMoverState::Coli_XformNotifyA_6C48;
                // Expand the query AABB over the anchor and the ray-shifted anchor.
                if (rayLen < 0.0f) {
                    sColiQueryState.aabbMax.set(pos.x, pos.y, pos.z);
                    sColiQueryState.aabbMin.set(pos.x, pos.y + rayLen, pos.z);
                } else {
                    sColiQueryState.aabbMax.set(pos.x, pos.y + rayLen, pos.z);
                    sColiQueryState.aabbMin.set(pos.x, pos.y, pos.z);
                }
                CColiOutEntry* out = this->field_0x60;
                CColiInEntry* in = this->field_0x44;
                for (int i = 0; i < (s32)this->field_0x78; i++, out++, in++) {
                    if (this->regColiVolume(out, in, i) != 0) {
                        ml::CVec3 a;
                        PSMTXMultVec(out->inv.m, base, sColiQueryState.rayOrigin);
                        PSMTXMultVec(out->inv.m, lifted, a);
                        sColiQueryState.rayDir = a - sColiQueryState.rayOrigin;
                        this->querySegmentSweep(sColiQueryState.rayOrigin, a, this->field_0x38[in->field_0x00].field_0x04);
                    }
                }
            }
            this->field_0x30 = this->field_0x2C;
        }
    }
    OSSetGQR5(OS_GQR_TYPE_S16, 0);
}

// beginColiPass - begin a registration pass: record the offset/scale into
// the manager, install the per-stage matrix configuration from the default
// table, zero the scene-resource state and then process every registered
// volume entry (0x80-byte stride) plus every mover-state entry, handing each
// accepted volume to the query helper.
void CColiMoverState::beginColiPass(const ml::CVec3& offset, u32 flags, int mode, f32 scale) {
    sColiQueryState.rayOrigin = offset;
    sColiQueryState.acceptanceRadius = scale;
    sColiQueryState.acceptanceRadiusSq = scale * scale;
    sColiQueryState.refPos = offset;
    sColiQueryState.distThreshold = -10000.0f;
    this->field_0x7C = &CColiMoverState::samplePlaneOk;
    this->field_0x94 = &CColiMoverState::appendScnEntB;
    this->field_0x88 = &CColiMoverState::appendQryIdx2;
    sColiQueryState.excludeFilterFlags = flags;
    sColiQueryState.includeFilterFlags = mode;
    if (mode != 0) {
        this->field_0xAC = &CColiMoverState::regSeenListC2;
    } else {
        this->field_0xAC = &CColiMoverState::regSeenListCb;
    }
    DCZeroRange(spColiSeenBits,
                (((s32)(this->field_0x6C + this->field_0x70) >> 5) + 1) * 4);
    sColiHitCount = 0;
    sColiHitMask = 0;
    sSceneResRegMaskCounts = 0;
    OSSetGQR5(OS_GQR_TYPE_S16, 14);
    sColiQueryState.registeredIdxCount = 0;
    sColiQueryState.secondMtxPtr = 0;
    sColiQueryState.volumeIndexPlus1 = 0;
    if (this->hasTriTree() != 0) {
        this->querySphere(offset, this->field_0x34->field_0x04, scale);
        if (sColiQueryState.registeredIdxCount != 0 || this->field_0x78 != 0) {
            this->field_0x7C = &CColiMoverState::samplePlaneOk;
            this->field_0xA0 = &CColiMoverState::appendScnEntB;
            u16 count = sColiQueryState.registeredIdxCount;
            if (count != 0) {
                for (int i = 0; i < count; i++) {
                    CColiVolEntry* entry = &this->field_0x40[sScnResourceCategoryList[i]];
                    if ((entry->field_0x02 & 0x8000) != 0) {
                        this->field_0x94 = &CColiMoverState::buildRayTriCb;
                    } else {
                        this->field_0x94 = &CColiMoverState::xformNrmVecCb;
                    }
                    sColiQueryState.acceptanceRadius = scale * entry->field_0x7C;
                    sColiQueryState.acceptanceRadiusSq = sColiQueryState.acceptanceRadius * sColiQueryState.acceptanceRadius;
                    PSMTXMultVec(entry->field_0x34, offset, sColiQueryState.rayOrigin);
                    CColiEntry12* e12 = &this->field_0x38[entry->field_0x00];
                    DCZeroRange(spColiSeenBits, ((e12->field_0x02 >> 5) + 1) * 4);
                    sColiQueryState.embeddedMtx[0][0] = entry->m[0][0];
                    sColiQueryState.embeddedMtx[0][1] = entry->m[0][1];
                    sColiQueryState.embeddedMtx[0][2] = entry->m[0][2];
                    sColiQueryState.embeddedMtx[1][0] = entry->m[1][0];
                    sColiQueryState.embeddedMtx[1][1] = entry->m[1][1];
                    sColiQueryState.embeddedMtx[1][2] = entry->m[1][2];
                    sColiQueryState.embeddedMtx[2][0] = entry->m[2][0];
                    sColiQueryState.embeddedMtx[2][1] = entry->m[2][1];
                    sColiQueryState.embeddedMtx[2][2] = entry->m[2][2];
                    this->field_0x30 = (CColiMover*)(this->field_0x14 + e12->field_0x08);
                    sColiQueryState.srcMtxPtr = &entry->m;
                    sColiQueryState.secondMtxPtr = entry->field_0x34;
                    this->querySphere(sColiQueryState.rayOrigin, e12->field_0x04, sColiQueryState.acceptanceRadius);
                }
            }
            if (this->field_0x78 != 0) {
                this->field_0x94 = &CColiMoverState::xformNrmVecCb;
                sColiQueryState.aabbMax.set(offset.x + scale, offset.y + scale, offset.z + scale);
                sColiQueryState.aabbMin.set(offset.x - scale, offset.y - scale, offset.z - scale);
                CColiOutEntry* out = this->field_0x60;
                CColiInEntry* in = this->field_0x44;
                for (int i = 0; i < (s32)this->field_0x78; i++, out++, in++) {
                    if (this->regColiVolume(out, in, i) != 0) {
                        sColiQueryState.acceptanceRadius = scale * in->field_0x34;
                        sColiQueryState.acceptanceRadiusSq = sColiQueryState.acceptanceRadius * sColiQueryState.acceptanceRadius;
                        PSMTXMultVec(out->inv.m, offset, sColiQueryState.rayOrigin);
                        CColiEntry12* e12 = &this->field_0x38[in->field_0x00];
                        this->querySphere(sColiQueryState.rayOrigin, e12->field_0x04, sColiQueryState.acceptanceRadius);
                    }
                }
            }
            this->field_0x30 = this->field_0x2C;
        }
    }
    OSSetGQR5(OS_GQR_TYPE_S16, 0);
}

// obbVolumePass - oriented-box query pass: rebuild the six OBB planes from
// the object matrix (its translation column is the box centre), install the
// per-stage config blocks, then walk both the mover-state volumes and every
// registered scene-resource volume; for each accepted volume the query
// centre is carried into volume space and the BVH descent (ColiQueryOrientBox)
// runs with per-axis extrusion scales.  ctx is parked in the manager context
// slot (+0xA0) and gates the early-out checks.
void CColiMoverState::obbVolumePass(ColiStreamCb ctx, const ml::CMat34& mtx, u32 flagsA, u32 flagsB,
                                    f32 sx, f32 sy, f32 sz) {
    DCZeroRange(spColiSeenBits,
                (((s32)(this->field_0x6C + this->field_0x70) >> 5) + 1) * 4);
    sColiHitCount = 0;
    sColiHitMask = 0;
    sSceneResRegMaskCounts = 0;
    OSSetGQR5(OS_GQR_TYPE_S16, 14);
    sColiQueryState.registeredIdxCount = 0;
    sColiQueryState.secondMtxPtr = 0;
    sColiQueryState.volumeIndexPlus1 = 0;
    ml::CVec3 center(mtx.m[0][3], mtx.m[1][3], mtx.m[2][3]);
    this->makeObbPlanes(center, mtx, sx, sy, sz);
    this->field_0x7C = &CColiMoverState::clipTri6Plane;
    this->field_0x88 = &CColiMoverState::appendBoxIdx;
    sColiQueryState.excludeFilterFlags = flagsA;
    sColiQueryState.includeFilterFlags = flagsB;
    if (flagsB != 0) {
        this->field_0xAC = &CColiMoverState::regSeenListC2;
    } else {
        this->field_0xAC = &CColiMoverState::regSeenListCb;
    }
    sColiQueryState.srcMtxPtr = NULL;
    sColiQueryState.callbackFn = ctx;
    if (ctx != 0) {
        this->field_0x94 = &CColiMoverState::Coli_InvokeMgrCb_6954;
    } else {
        this->field_0x94 = &CColiMoverState::Coli_Noop_6634;
    }
    if (this->hasTriTree() == 0) return;
    this->queryOrientBox(sColiQueryState.obbPlaneNormals, center, sx, sy, sz,
                         this->field_0x34->field_0x04);
    if (ctx == 0 && sColiHitCount != 0) return;
    if (sColiQueryState.registeredIdxCount == 0 && this->field_0x78 == 0) return;
    if (ctx != 0) {
        this->field_0x94 = &CColiMoverState::Coli_XformNotifyB_6F58;
        this->field_0xA0 = &CColiMoverState::Coli_InvokeMgrCb_6954;
    }
    if (this->field_0x78 != 0) {
        // Seed the query AABB from the shared collision query box.
        sColiQueryState.aabbMax = sColiQueryVec;
        sColiQueryState.aabbMin = sColiQueryVec2;
        CColiOutEntry* out = this->field_0x60;
        CColiInEntry* in = this->field_0x44;
        for (int i = 0; i < (s32)this->field_0x78; i++, out++, in++) {
            if (this->regColiVolume(out, in, i) != 0) {
                ml::CVec3 pos;
                ml::CMat34 volMtx;
                PSMTXMultVec(out->inv.m, center, pos);
                PSMTXConcat(sColiQueryState.secondMtxPtr, mtx.mtx, volMtx.mtx);
                this->makeObbPlanes(pos, volMtx, sx * in->field_0x34, sy * in->field_0x34,
                                    sz * in->field_0x34);
                this->queryOrientBox(sColiQueryState.obbPlaneNormals, pos, sx * in->field_0x34,
                                     sy * in->field_0x34, sz * in->field_0x34,
                                     this->field_0x38[in->field_0x00].field_0x04);
                if (ctx == 0 && sColiHitCount != 0) {
                    this->field_0x30 = this->field_0x2C;
                    return;
                }
            }
        }
    }
    u16 count = sColiQueryState.registeredIdxCount;
    if (count != 0) {
        for (int i = 0; i < count; i++) {
            CColiVolEntry* entry = &this->field_0x40[sScnResourceCategoryList[i]];
            CColiEntry12* e12 = &this->field_0x38[entry->field_0x00];
            DCZeroRange(spColiSeenBits, ((e12->field_0x02 >> 5) + 1) * 4);
            sColiQueryState.embeddedMtx[0][0] = entry->m[0][0];
            sColiQueryState.embeddedMtx[0][1] = entry->m[0][1];
            sColiQueryState.embeddedMtx[0][2] = entry->m[0][2];
            sColiQueryState.embeddedMtx[1][0] = entry->m[1][0];
            sColiQueryState.embeddedMtx[1][1] = entry->m[1][1];
            sColiQueryState.embeddedMtx[1][2] = entry->m[1][2];
            sColiQueryState.embeddedMtx[2][0] = entry->m[2][0];
            sColiQueryState.embeddedMtx[2][1] = entry->m[2][1];
            sColiQueryState.embeddedMtx[2][2] = entry->m[2][2];
            this->field_0x30 = (CColiMover*)(this->field_0x14 + e12->field_0x08);
            sColiQueryState.srcMtxPtr = &entry->m;
            sColiQueryState.secondMtxPtr = entry->field_0x34;
            ml::CVec3 pos;
            ml::CMat34 volMtx;
            PSMTXMultVec(entry->field_0x34, center, pos);
            PSMTXConcat(sColiQueryState.secondMtxPtr, mtx.mtx, volMtx.mtx);
            this->makeObbPlanes(pos, volMtx, sx * entry->field_0x7C, sy * entry->field_0x7C,
                                sz * entry->field_0x7C);
            this->queryOrientBox(sColiQueryState.obbPlaneNormals, pos, sx * entry->field_0x7C,
                                 sy * entry->field_0x7C, sz * entry->field_0x7C,
                                 e12->field_0x04);
            if (ctx == 0 && sColiHitCount != 0) {
                this->field_0x30 = this->field_0x2C;
                return;
            }
        }
    }
    this->field_0x30 = this->field_0x2C;
}

// launchRayScan - refresh the manager's reference vector (0x00) from `a` and
// direction vector (0x0C) from the delta `b - a`, 0.0f the word window just
// below the shared bit-table (its base is stored in spColiZeroWindow), then
// delegate to ColiQueryBoxBvh.
bool CColiMoverState::launchRayScan(const ml::CVec3& a, const ml::CVec3& b) {
    sColiQueryState.rayOrigin = a;
    sColiQueryState.rayDir = b - a;
    s32 v = this->field_0x74;
    spColiZeroWindow = (u32*)&sColiWorkArea[0x2000 - ((v >> 5) + 1) * 4];
    DCZeroRange(spColiZeroWindow, ((v >> 5) + 1) * 4);
    return this->queryBoxBvh(a, b);
}

// scanVertQuery - move a collision query along a vertical ray: copy `src` into
// the manager's reference position, record the Y bounds and
// registration filters, install the per-stage matrix config from the default
// table, then walk every mover-state entry whose flag bit 1 is set: register
// the volume and cast the saved inverse matrix along the ray.  When the pass
// registered anything, the last entry's displacement (src - scene-resource
// header, in its own matrix space) is written to `dst` and, when `angle` is
// non-null, the heading computed from the saved/current matrix Z columns.
u32 CColiMoverState::scanVertQuery(ml::CVec3& src, ml::CVec3& dst, f32* angle,
                  u32 flagsA, u32 flagsB, f32 yOff, f32 yRange) {
    if (this->hasTriTree() != 0 && this->field_0x78 != 0) {
        sColiQueryState.refPos = src;
        this->field_0x64 = yRange;
        this->field_0x68 = -yRange;
        sColiQueryState.excludeFilterFlags = flagsA;
        sColiQueryState.includeFilterFlags = flagsB;
        if (flagsB != 0) {
            this->field_0xAC = &CColiMoverState::regSeenListC2;
        } else {
            this->field_0xAC = &CColiMoverState::regSeenListCb;
        }
        sColiHitCount = 0;
        sColiHitMask = 0;
        sSceneResRegMaskCounts = 0;
        OSSetGQR5(OS_GQR_TYPE_S16, 14);
        this->field_0x7C = &CColiMoverState::sampleCastRay;
        this->field_0x94 = &CColiMoverState::Coli_XformNotifyA_6C48;
        this->field_0xA0 = &CColiMoverState::regScnHitVert;
        this->field_0xB8 = &CColiMoverState::Coli_IsHeightInRange_7044;
        ml::CVec3 start(src);
        ml::CVec3 end(src.x, src.y + yOff, src.z);
        if (yOff < 0.0f) {
            sColiQueryState.aabbMax.set(src.x, src.y, src.z);
            sColiQueryState.aabbMin.set(src.x, src.y + yOff, src.z);
        } else {
            sColiQueryState.aabbMax.set(src.x, src.y + yOff, src.z);
            sColiQueryState.aabbMin.set(src.x, src.y, src.z);
        }
        CColiOutEntry* out = this->field_0x60;
        CColiInEntry* in = this->field_0x44;
        for (int i = 0; i < (s32)this->field_0x78; i++, out++, in++) {
            if ((out->field_0x00 & 2) != 0 && this->regColiVolume(out, in, i) != 0) {
                ml::CVec3 localEnd;
                PSMTXMultVec(out->savedInv.m, start, sColiQueryState.rayOrigin);
                PSMTXMultVec(out->savedInv.m, end, localEnd);
                sColiQueryState.rayDir = localEnd - sColiQueryState.rayOrigin;
                sColiQueryState.srcMtxPtr = &out->savedMtx.m;
                sColiQueryState.secondMtxPtr = out->savedInv.m;
                this->querySegmentSweep(sColiQueryState.rayOrigin, localEnd,
                                        this->field_0x38[in->field_0x00].field_0x04);
            }
        }
        this->field_0x30 = this->field_0x2C;
        OSSetGQR5(OS_GQR_TYPE_S16, 0);
        if (sColiHitCount != 0) {
            int volume = sColiHitList[0].field_0x20 - 1;
            CColiOutEntry* last = &this->field_0x60[volume];
            ml::CVec3 local;
            PSMTXMultVec(last->savedInv.m, sColiHitList[0].head, local);
            PSMTXMultVec(last->mtx.m, local, src);
            dst = src - sColiHitList[0].head;
            if (angle != 0) {
                ml::CVec3 oldDir(0.0f, 0.0f, -1.0f);
                ml::CVec3 newDir(0.0f, 0.0f, -1.0f);
                PSMTXMultVec(last->savedMtx.m, oldDir, oldDir);
                PSMTXMultVec(last->mtx.m, newDir, newDir);
                oldDir.set(oldDir.x - last->savedMtx.m[0][3], oldDir.y - last->savedMtx.m[1][3],
                           oldDir.z - last->savedMtx.m[2][3]);
                newDir.set(newDir.x - last->mtx.m[0][3], newDir.y - last->mtx.m[1][3],
                           newDir.z - last->mtx.m[2][3]);
                if ((oldDir.x || oldDir.z) && (newDir.x || newDir.z)) {
                    f32 oldYaw = nw4r::math::Atan2Rad(oldDir.x, oldDir.z);
                    *angle = nw4r::math::Atan2Rad(newDir.x, newDir.z) - oldYaw;
                } else {
                    *angle = 0.0f;
                }
            }
            return 1;
        }
    }
    return 0;
}

u32 CColiMoverState::hasRayTable() { return this->field_0x5C != 0; }

// ===== Dissolved monolibdata2 (blob surgery): retail data owned by this TU =====

// [.sdata] 0x80663AC8-0x80663AD8: the seen-bit base and zeroing-window
// base (both the start of sColiWorkArea), then the scene-collision cull
// margins read by CScnColiHandle::render.
u32* spColiSeenBits = (u32*)sColiWorkArea;
u32* spColiZeroWindow = (u32*)sColiWorkArea;
f32 sScnCullMarginA = 50.0f;
f32 sScnCullMarginB = 20.0f;

// [.bss] 0x8065D1A0-0x8065F32C (0x218C = 8588B): zero-fill collision
// registration workspace (the 0x2000-byte table region + bit-table + manager
// + index list live at the sub-symbol offsets above).  The typed object has
// the retail 0x2180 size/alignment; the trailing dtor-registration block is a
// compiler's destructor-chain block for sColiMoverState at +0x2180.

// [.bss] 0x8065F32C-0x8065F3F0 (0xC4): the collision mover state.
CColiMoverState sColiMoverState;
