// Auto-scaffolded catalog TU for monolib/src/scn/CMdlDynamics
// Replace stubs with high-level C/C++ during decomp.

#include "monolib/scn/CScn.hpp"
#include "monolib/util/flagword.hpp"
#include <harness_catalog.h>

#include <nw4r/math/math_types.h>
#include <nw4r/db/db_assert.h>
#include <nw4r/g3d/res/g3d_resdict.h>
#include <nw4r/g3d/res/g3d_resuser.h>

#include <nw4r/math/math_arithmetic.h>
#include <nw4r/math/math_triangular.h>
#include <nw4r/g3d/res/g3d_resmdl.h>
#include <nw4r/g3d/res/g3d_resanmchr.h>

#include <math.h>
#include <new>
#include <monolib/util/MemManager.hpp>
#include <monolib/math/CVec3.hpp>
#include <monolib/core/code_804E36DC.hpp> // CScn::getFrameDelta frame-delta query (C ABI)
#include "libs/monolib/src/scn/CScnItemModel.hpp"
#include "monolib/scn/CMdlDynamics.hpp"
#include "libs/monolib/src/scn/CScnItemModelNw4r.hpp"

// --- FSqrt-style normalize warnings (MdlDyn_NormalizeMtx) and asin-domain warning
// --- (MdlDyn_QuatToEuler); rodata strings addressed via lis/addi.

// --- Cross-TU math/scene helpers invoked by MdlDyn_Update ---
extern "C" void noopAnimVec3(nw4r::math::VEC3* p);
extern "C" void noopAnimQuat(void* p);
extern "C" void cfCam_nopCtorSlot(nw4r::math::MTX34* p);
extern "C" void cfCam_zeroVec3(void* p);
extern "C" void* copyVec3Words(void* dst, const void* src);
extern "C" void cfCam_multMtxVec(void* out, const Mtx m, const nw4r::math::VEC3* v);
extern "C" void subVec3f(nw4r::math::VEC3* out, const nw4r::math::VEC3* a,
                              const nw4r::math::VEC3* b);
extern "C" nw4r::math::VEC3* scaleVec3f(nw4r::math::VEC3* out,
                                           const nw4r::math::VEC3* in, f32 s);
extern "C" void addVec3f(void* a, const void* b);
extern "C" void copyVec3f(void* out, const void* v);
extern "C" void* writeVec3f(nw4r::math::VEC3* out, f32 a, f32 b, f32 c);
extern "C" f32 cfCam_vecLength(const nw4r::math::VEC3* v);
extern "C" f32 cfCam_psScaleVec(nw4r::math::VEC3* v, f32 s);
extern "C" f32 cfCam_vecLenSq(const nw4r::math::VEC3* v);
extern "C" f32 safeFSqrt(f32 x);
extern "C" void cfCam_psAddVec3(nw4r::math::VEC3* out, const nw4r::math::VEC3* a,
                              const nw4r::math::VEC3* b);
extern "C" void quatFromToVec(void* out, const void* a, const void* b);
extern "C" void cfCam_extractTrans(void* out, const Mtx m);
extern "C" void cfCam_copyBlock48(nw4r::math::MTX34* out, const nw4r::math::MTX34* m);
extern "C" s32 cfCam_isVecNear0(void* vecData);
extern "C" void normVec3(void* vecData);

// --- Cross-TU imports used by MdlDyn_BuildElem ---
float scaleByGlobal(float val);
void ScnFilterMan_setFlags(u32* flagsPtr, u32 flags); // OR flag bits
// Anchor-node tag names scanned by MdlDyn_BuildElem.
static const char sAnchorTagBalance[6] = "DCbal";
static const char sAnchorTagPlay[6] = "DCpla";
static const char sAnchorTagCycle[6] = "DCcyl";
const char* sMdlAnchorTagNames[3] = { sAnchorTagBalance, sAnchorTagPlay, sAnchorTagCycle };

// nw4r g3d ResCommon data-pointer check (g3d_rescommon_ac.h line 0x8f).
// Its literals are emitted after the vtable, at the end of the .data section.
inline void ResCommonCheckData(const void* mpData) {
    if (mpData == NULL) {
        nw4r::db::Panic("g3d_rescommon_ac.h", 0x8f, "NW4R:Pointer must not be NULL (mpData)");
    }
}

// Element-array allocator used by MdlDyn_ScanShapes.
void* scnImN4PoolAlloc(void* heap, u32 size);


// Retail nw4r math kernels (PS-asm bodies in nw4r/src/math/math_types.cpp;
// math_types.h only declares the inline PSMTXConcat-based MTX34Mult overload).
namespace nw4r {
namespace math {
MTX34* MTX34Add(MTX34* pOut, const MTX34* pA, const MTX34* pB);
MTX34* MTX34Mult(MTX34* pOut, const MTX34* pIn, f32 factor);
}
}

// operator delete (retail symbol __dl__FPv) is invoked via ::operator delete
// below so MWCC emits the correct already-mangled name.

CMdlDynamics::CMdlDynamics() : field_0x4(0), buf08(mtl::INVALID_HANDLE), buf18(mtl::INVALID_HANDLE) {}


CMdlDynamics::~CMdlDynamics() {}

// Model resource accessor (retail keeps it out of line).
u32 MdlDyn_GetResMdlData(CScnItemModelNw4r* model) { return (u32)model->field_0x146C; }

void MdlDyn_StoreResRef(u8* dstData, const void* src) { *(u32*)dstData = *(const u32*)src; }

u32 MdlDyn_GetListCount(u8* bufData) { return ((resvector<CMdlDynElem>*)bufData)->mCount; }

u32 MdlDyn_GetListBase(u8* bufData) { return (u32)((resvector<CMdlDynList*>*)bufData)->mArray; }

u8* MdlDyn_GetListEnd(u8* bufData) { return (u8*)*(void**)bufData + (*(u32*)(bufData + 4) << 2); }


// Sub-object reachable from the holder's field_0x0 (getters below).
struct CMdlDynSub {
    u8 field_0x0[0x4];   // 0x0..0x3
    u32 field_0x4;       // 0x4 (offset to sub-data)
    u32 field_0x8;       // 0x8
    u32 field_0xC;       // 0xC
    u32 field_0x10;      // 0x10
    u8 field_0x14[0x24]; // 0x14..0x37
    u8 field_0x38;       // 0x38
    u8 field_0x39[0x23]; // 0x39..0x5B
    u32 field_0x5C;      // 0x5C (offset to sub-data)
};

struct CMdlDynHolder {
    CMdlDynSub* field_0x0; // 0x0

    u32 GetMatrixIndex() const;
    u8* GetShapeOffset() const;
    u32 GetShapeKind() const;
    u8* ResolveSubData();
};

bool MdlDyn_HasDictEntry(const nw4r::g3d::ResUserDataItem* item) { return item->IsValid(); }

// 0x98-stride dynamic-model element driven by MdlDyn_SolveElem.
struct CMdlDynElem98 {
    u32 field_0x0;                 // 0x0 resource id
    nw4r::math::MTX34 field_0x4;   // 0x4 local matrix
    nw4r::math::MTX34 field_0x34;  // 0x34 world matrix
    nw4r::math::MTX34 field_0x64;  // 0x64 view matrix
    u8 field_0x94;                 // 0x94 update kind (1/2/3)
};

// Dynamics shape-node header fields read during the scan.
struct DynShapeNode {
    u8 pad[0x8];
    u32 dataOff; // 0x8 relative offset; typed payload starts at node+off-4
    u32 id;      // 0xC id fetched via the asserted getter
};

// Typed payload header: kind word (>= 5) plus "WC"-prefixed 3-char shape tag
// ("Bal"/"Pla"/"Cyl" -> kinds 1/2/3).
struct DynShapeData {
    u32 kind;    // 0x0
    char sig[5]; // 0x4 'W','C',shape[3]
};

// us-804ea284: builds the dynamics element array for the holder's model.
// Pass 1 scans every res node for a dynamics shape payload ("Bal"/"Pla"/
// "Cyl" tag behind the "WC" signature) and records the matched node ids;
// pass 2 allocates a 0x98-stride element array and fills each element with
// the node pointer, the node's animated matrix and its inverse, and the
// shape kind byte (ball shapes skip the animation solve).
// Retail symbol is the unmangled C name.
void CMdlDynamics::scanShapes() {
    u32 ids[16];
    u32 count = 0;

    // Pass 1: collect shape-node ids.
    for (u32 i = 0;
         i < nw4r::g3d::ResMdl(
                 (void*)(unsigned long)this->field_0x4->field_0x146C)
                 .GetResNodeNumEntries();
         i++) {
        nw4r::g3d::ResMdl mdl(
            (void*)(unsigned long)this->field_0x4->field_0x146C);
        const nw4r::g3d::ResNode resNode = mdl.GetResNode(i);
        DynShapeNode* node = (DynShapeNode*)&resNode.ref();
        // Retail asserts the node twice before touching the payload.
        resNode.ref();

        DynShapeData* d;
        if (node->dataOff != 0) {
            d = (DynShapeData*)((u8*)node + node->dataOff - 4);
        } else {
            d = NULL;
        }
        ResCommonCheckData(d);

        s32 shape = 0;
        if (d->kind >= 5u) {
            // Signature half: "WC", each byte re-validated through the
            // checked accessor (null-checked per read, like retail).
            ResCommonCheckData(d);
            if (d->sig[0] == 'W') {
                ResCommonCheckData(d);
                if (d->sig[1] == 'C') {
                    // Second accessor pass over the same node.
                    resNode.ref();
                    DynShapeData* d2;
                    if (node->dataOff != 0) {
                        d2 = (DynShapeData*)((u8*)node + node->dataOff - 4);
                    } else {
                        d2 = NULL;
                    }
                    ResCommonCheckData(d2);
                    if (d2->kind >= 5u) {
                        ResCommonCheckData(d2);
                        if (d2->sig[2] == 'B') {
                            ResCommonCheckData(d2);
                            if (d2->sig[3] == 'a') {
                                ResCommonCheckData(d2);
                                if (d2->sig[4] == 'l') {
                                    ResCommonCheckData(d2);
                                    shape = 1;
                                }
                            }
                        }
                        if (d2->sig[2] == 'P') {
                            ResCommonCheckData(d2);
                            if (d2->sig[3] == 'l') {
                                ResCommonCheckData(d2);
                                if (d2->sig[4] == 'a') {
                                    ResCommonCheckData(d2);
                                    shape = 2;
                                }
                            }
                        }
                        if (d2->sig[2] == 'C') {
                            ResCommonCheckData(d2);
                            if (d2->sig[3] == 'y') {
                                ResCommonCheckData(d2);
                                if (d2->sig[4] == 'l') {
                                    ResCommonCheckData(d2);
                                    shape = 3;
                                }
                            }
                        }
                    }
                }
            }
        }

        if (shape != 0) {
            CMdlDynHolder wrap;
            wrap.field_0x0 = (CMdlDynSub*)node;
            ids[count] = wrap.GetShapeKind();
            count++;
        }
    }

    if (count != 0) {
        this->buf18.attach(
            scnImN4PoolAlloc(this->field_0x4, count * sizeof(CMdlDynElem98)),
            count);

        const u32* idIt = ids;
        for (u32 k = 0; k < count; k++) {
            nw4r::g3d::ResMdl mdl(
                (void*)(unsigned long)this->field_0x4->field_0x146C);
            const nw4r::g3d::ResNode resNode = mdl.GetResNode(idIt[k]);
            DynShapeNode* node = (DynShapeNode*)&resNode.ref();

            DynShapeData* d;
            if (node->dataOff != 0) {
                d = (DynShapeData*)((u8*)node + node->dataOff - 4);
            } else {
                d = NULL;
            }
            ResCommonCheckData(d);

            s32 shape = 0;
            if (d->kind >= 5u) {
                // Tag dispatch only (no "WC" gate in this pass).
                ResCommonCheckData(d);
                if (d->sig[2] == 'B') {
                    ResCommonCheckData(d);
                    if (d->sig[3] == 'a') {
                        ResCommonCheckData(d);
                        if (d->sig[4] == 'l') {
                            ResCommonCheckData(d);
                            shape = 1;
                        }
                    }
                }
                if (d->sig[2] == 'P') {
                    ResCommonCheckData(d);
                    if (d->sig[3] == 'l') {
                        ResCommonCheckData(d);
                        if (d->sig[4] == 'a') {
                            ResCommonCheckData(d);
                            shape = 2;
                        }
                    }
                }
                if (d->sig[2] == 'C') {
                    ResCommonCheckData(d);
                    if (d->sig[3] == 'y') {
                        ResCommonCheckData(d);
                        if (d->sig[4] == 'l') {
                            ResCommonCheckData(d);
                            shape = 3;
                        }
                    }
                }
            }

            // Ball shapes keep no animated pose; plane/cylinder shapes store
            // the node's animated matrix and its inverse. The local matrix
            // is left for update() to fill.
            CMdlDynElem98 elem;
            elem.field_0x0 = idIt[k];
            elem.field_0x94 = (u8)shape;
            if (elem.field_0x94 != 1) {
                nw4r::g3d::ChrAnmResult res;
                resNode.CalcChrAnmResult(&res);
                res.GetMtx(&elem.field_0x34);
                PSMTXInverse(elem.field_0x34.mtx, elem.field_0x64.mtx);
            }
            this->buf18.push_back(elem);
        }
    }
}

// Thin wrappers over the SDK matrix functions (header-declared via <revolution/MTX.h>).
// Thin SDK wrapper; the retail `bl MdlDyn_InvertMatrix` call sites stay
// out-of-line under -ipa file.
void MdlDyn_InvertMatrix(const Mtx a, Mtx b) {
    PSMTXInverse(a, b);
}

void MdlDyn_NoopChrResult(nw4r::g3d::ChrAnmResult* chrResult) {}



// Per-axis euler clamp range; each bound is enabled by its own flag bit.
struct CMdlDynRotLimit {
    f32 minX; // 0x0
    f32 maxX; // 0x4
    f32 minY; // 0x8
    f32 maxY; // 0xC
    f32 minZ; // 0x10
    f32 maxZ; // 0x14
};

struct CMdlDynElem;

// Distance link ("Dlink"/"Dllen"): res-node id, rest length and the element
// the id resolves to (NULL when the node is not a dynamics element).
struct CMdlDynLink {
    u32 id;              // 0x0
    f32 length;          // 0x4
    CMdlDynElem* target; // 0x8
};

// 0xB0-byte element of a dynamic-model array (same stride as MdlDyn_GetDynElem).
struct CMdlDynElem {
    u32 field_0x0;               // 0x0 res-node id
    f32 field_0x4;               // 0x4 gravity applied to vel.y
    f32 field_0x8;               // 0x8 velocity relax scale
    f32 field_0xC;               // 0xC physics blend weight (0 skips)
    f32 field_0x10;              // 0x10 position lerp factor
    CMdlDynRotLimit lim;         // 0x14 euler clamp range (Dlrx/Dlry/Dlrz)
    nw4r::math::MTX34 field_0x2C; // 0x2C local offset matrix
    nw4r::math::VEC3 field_0x5C; // 0x5C..0x67
    nw4r::math::VEC3 field_0x68; // 0x68..0x73
    nw4r::math::VEC3 field_0x74; // 0x74..0x7F accumulated velocity
    nw4r::math::VEC3 field_0x80; // 0x80..0x8B
    u32 field_0x8C;              // 0x8C (dynamic flag bits)
    resvector<u32> buf90;        // 0x90 indices of the touching shapes (buf18)
    resvector<CMdlDynLink> bufA0; // 0xA0 distance links to other nodes

    CMdlDynElem();
};

// Chain of dynamics elements hanging off one root joint (buf08 entries).
class CMdlDynList : public resvector<CMdlDynElem> {
public:
    CMdlDynList(mtl::ALLOC_HANDLE handle) : resvector<CMdlDynElem>(handle) {}
    // Out of line in retail: buildElem inlines nothing (see below).
    void AppendElem(const CMdlDynElem& elem);
};


// Resolved dictionary-entry scratch wrapper used while reading the shape
// user-data dictionaries (entry pointer + typed accessors).
bool MdlDyn_IsDictPresent(const nw4r::g3d::ResUserData* userData);
nw4r::g3d::ResUserDataItem* MdlDyn_InitDictHolder(nw4r::g3d::ResUserDataItem* item, void* p);
nw4r::g3d::ResUserDataItem MdlDyn_FindDictEntry(const nw4r::g3d::ResUserData* userData, const char* name);
f32* MdlDyn_GetEntryData(nw4r::g3d::ResUserDataItem* item);
s32* MdlDyn_GetEntryDataUnchecked(nw4r::g3d::ResUserDataItem* item);
u32 MdlDyn_GetEntryCount(const nw4r::g3d::ResUserDataItem* item);
void MdlDyn_StoreDictHolder(nw4r::g3d::ResUserData* dst, const nw4r::g3d::ResUserData* src);
void MdlDyn_StoreEntryPtr(nw4r::g3d::ResUserDataItem* dst, const nw4r::g3d::ResUserDataItem* src);
// Out-of-line resvector members: buildElem (like update) inlines nothing in
// retail, not even the empty VEC3/MTX34/ChrAnmResult constructors.
u32 MdlDyn_InitIdBuffer(resvector<u32>* ids, void* buffer, u32 count);
void MdlDyn_AppendWord(resvector<u32>* ids, const u32& id);
u32 MdlDyn_InitLinkBuffer(resvector<CMdlDynLink>* links, void* buffer, u32 count);
void MdlDyn_AppendRec(resvector<CMdlDynLink>* links, const CMdlDynLink& link);
u8* MdlDyn_GetAnchorElem(u8* listData, u32 idx);
u32 MdlDyn_GetAnchorCount(u8* bufData);
u8* MdlDyn_GetDynElem(u8* listData, u32 idx);
void MdlDyn_StoreLensHolder(u8* lensData, const void* src);

// us-804eeed4: builds one 0xB0 dynamic-model element from the shape node's
// user-data dictionaries and appends it to the list.
// - dictA (node user data) carries scalar tags Dwet/Ddmp/Dsta/Dbld plus the
//   DCbal/DCpla/DCcyl anchor-node tag lists and Dlink/Dllen link tables.
// - dictB (sub-node user data) carries axis tags Dlrx/Dlry/Dlrz, each a
//   4-float record whose first two entries are enable flags (bits accumulated
//   in elem.field_0x8C) and whose last two are bounds kept ordered x <= y.
void CMdlDynamics::buildElem(CMdlDynList* list, u32 index) {
    nw4r::g3d::ResMdl mdl(
        (void*)(unsigned long)MdlDyn_GetResMdlData(this->field_0x4));
    unsigned long nodeIdx =
        (unsigned long)mdl.GetResNode((u32)index).ptr();
    nw4r::g3d::ResNode resNode;
    MdlDyn_StoreResRef((u8*)&resNode, &nodeIdx);

    CMdlDynHolder holderNode;
    MdlDyn_StoreResRef((u8*)&holderNode, &resNode);
    u8* subData = holderNode.ResolveSubData();
    nw4r::g3d::ResNode subNode;
    MdlDyn_StoreResRef((u8*)&subNode, &subData);

    nw4r::g3d::ResUserData udA = resNode.GetResUserData();
    nw4r::g3d::ResUserData dictA;
    MdlDyn_StoreDictHolder(&dictA, &udA);
    nw4r::g3d::ResUserData udB = subNode.GetResUserData();
    nw4r::g3d::ResUserData dictB;
    MdlDyn_StoreDictHolder(&dictB, &udB);

    if (!MdlDyn_IsDictPresent(&dictA)) {
        return;
    }

    CMdlDynElem elem;
    nw4r::g3d::ResUserDataItem entry;
    MdlDyn_InitDictHolder(&entry, NULL);
    zeroFirstWord(&elem.field_0x8C);
    elem.field_0x0 = holderNode.GetShapeKind();

    // Scalar tags from the node dictionary; absent entries read 0.
    nw4r::g3d::ResUserDataItem found = MdlDyn_FindDictEntry(&dictA, "Dwet");
    MdlDyn_StoreEntryPtr(&entry, &found);
    f32 val;
    if (MdlDyn_HasDictEntry(&entry)) {
        val = *MdlDyn_GetEntryData(&entry);
    } else {
        val = 0.0f;
    }
    elem.field_0x4 = val;

    found = MdlDyn_FindDictEntry(&dictA, "Ddmp");
    MdlDyn_StoreEntryPtr(&entry, &found);
    if (MdlDyn_HasDictEntry(&entry)) {
        val = *MdlDyn_GetEntryData(&entry);
    } else {
        val = 0.0f;
    }
    elem.field_0x8 = val;

    found = MdlDyn_FindDictEntry(&dictA, "Dsta");
    MdlDyn_StoreEntryPtr(&entry, &found);
    if (MdlDyn_HasDictEntry(&entry)) {
        val = *MdlDyn_GetEntryData(&entry);
    } else {
        val = 0.0f;
    }
    elem.field_0xC = val;

    found = MdlDyn_FindDictEntry(&dictA, "Dbld");
    MdlDyn_StoreEntryPtr(&entry, &found);
    if (MdlDyn_HasDictEntry(&entry)) {
        val = *MdlDyn_GetEntryData(&entry);
    } else {
        val = 0.0f;
    }
    elem.field_0x10 = val;
    // Blend weight saturates at 1.
    if (elem.field_0x10 > 1.0f) {
        elem.field_0x10 = 1.0f;
    }

    // Axis records from the sub-node dictionary (Dlrx/Dlry/Dlrz): each is a
    // 4-float record {flagX, flagY, boundX, boundY}. Non-zero flags set bits
    // in the element's flag word; when both flags of an axis are set the two
    // bounds are swapped so the smaller one comes first.
    if (MdlDyn_IsDictPresent(&dictB)) {
        f32* d;
        f32 sx;
        f32 sy;

        found = MdlDyn_FindDictEntry(&dictB, "Dlrx");
        MdlDyn_StoreEntryPtr(&entry, &found);
        if (MdlDyn_HasDictEntry(&entry)) {
            d = MdlDyn_GetEntryData(&entry);
            if (d[0]) {
                ScnFilterMan_setFlags(&elem.field_0x8C, 0x1);
            }
            d = MdlDyn_GetEntryData(&entry);
            if (d[1]) {
                ScnFilterMan_setFlags(&elem.field_0x8C, 0x2);
            }
            sx = scaleByGlobal((MdlDyn_GetEntryData(&entry))[2]);
            sy = scaleByGlobal((MdlDyn_GetEntryData(&entry))[3]);
            elem.lim.minX = sx;
            elem.lim.maxX = sy;
            if (testFlagMask(&elem.field_0x8C, 0x1) != 0 &&
                testFlagMask(&elem.field_0x8C, 0x2) != 0 && sx > sy) {
                elem.lim.minX = sy;
                elem.lim.maxX = sx;
            }
        }

        found = MdlDyn_FindDictEntry(&dictB, "Dlry");
        MdlDyn_StoreEntryPtr(&entry, &found);
        if (MdlDyn_HasDictEntry(&entry)) {
            d = MdlDyn_GetEntryData(&entry);
            if (d[0]) {
                ScnFilterMan_setFlags(&elem.field_0x8C, 0x4);
            }
            d = MdlDyn_GetEntryData(&entry);
            if (d[1]) {
                ScnFilterMan_setFlags(&elem.field_0x8C, 0x8);
            }
            sx = scaleByGlobal((MdlDyn_GetEntryData(&entry))[2]);
            sy = scaleByGlobal((MdlDyn_GetEntryData(&entry))[3]);
            elem.lim.minY = sx;
            elem.lim.maxY = sy;
            if (testFlagMask(&elem.field_0x8C, 0x4) != 0 &&
                testFlagMask(&elem.field_0x8C, 0x8) != 0 && sx > sy) {
                elem.lim.minY = sy;
                elem.lim.maxY = sx;
            }
        }

        found = MdlDyn_FindDictEntry(&dictB, "Dlrz");
        MdlDyn_StoreEntryPtr(&entry, &found);
        if (MdlDyn_HasDictEntry(&entry)) {
            d = MdlDyn_GetEntryData(&entry);
            if (d[0]) {
                ScnFilterMan_setFlags(&elem.field_0x8C, 0x10);
            }
            d = MdlDyn_GetEntryData(&entry);
            if (d[1]) {
                ScnFilterMan_setFlags(&elem.field_0x8C, 0x20);
            }
            sx = scaleByGlobal((MdlDyn_GetEntryData(&entry))[2]);
            sy = scaleByGlobal((MdlDyn_GetEntryData(&entry))[3]);
            elem.lim.minZ = sx;
            elem.lim.maxZ = sy;
            if (testFlagMask(&elem.field_0x8C, 0x10) != 0 &&
                testFlagMask(&elem.field_0x8C, 0x20) != 0 && sx > sy) {
                elem.lim.minZ = sy;
                elem.lim.maxZ = sx;
            }
        }
    }

    // Animate the shape node and stash its matrix into the element copy.
    nw4r::g3d::ChrAnmResult chrRes;
    MdlDyn_NoopChrResult(&chrRes);
    resNode.CalcChrAnmResult(&chrRes);
    nw4r::math::MTX34 mtx;
    chrRes.GetMtx(&mtx);
    nw4r::math::VEC3 v164;
    cfCam_zeroVec3(&v164);
    nw4r::math::VEC3 v170;
    cfCam_zeroVec3(&v170);
    nw4r::math::VEC3 v188;
    cfCam_zeroVec3(&v188);
    nw4r::math::VEC3 v17c;
    cfCam_zeroVec3(&v17c);
    list->AppendElem(elem);

    // Anchor-tag scan: for each of "DCbal"/"DCpla"/"DCcyl" present in the
    // dictionary, match every listed id against the model's 0x98-stride
    // elements and collect the matched element indices.
    u32 ids[36];
    u32 matchCount = 0;
    for (u32 j = 0; j < 3; j++) {
        const char* tagName = sMdlAnchorTagNames[j];
        found = MdlDyn_FindDictEntry(&dictA, tagName);
        MdlDyn_StoreEntryPtr(&entry, &found);
        if (!MdlDyn_HasDictEntry(&entry)) {
            continue;
        }
        u32 a = 0;
        u32 off = 0;
        while (a < MdlDyn_GetEntryCount(&entry)) {
            for (u32 i = 0;
                 i < MdlDyn_GetAnchorCount((u8*)&this->buf18); i++) {
                u8* e98 = MdlDyn_GetAnchorElem((u8*)&this->buf18, i);
                u32 elemId = *(u32*)e98;
                u8* data = (u8*)MdlDyn_GetEntryDataUnchecked(&entry);
                if (*(u32*)(data + off) == elemId) {
                    ids[matchCount++] = i;
                }
            }
            off += 4;
            a++;
        }
    }

    if (matchCount != 0) {
        // Append every matched anchor node id to the newest list element's
        // id buffer (buf90).
        u32 lastIdx = MdlDyn_GetListCount((u8*)list);
        CMdlDynElem* last =
            (CMdlDynElem*)MdlDyn_GetDynElem((u8*)list, lastIdx - 1);
        MdlDyn_InitIdBuffer(&last->buf90,
                            scnImN4PoolAlloc(this->field_0x4, matchCount << 2),
                            matchCount);
        for (u32 k = 0; k < matchCount; k++) {
            nw4r::g3d::ResMdl mdl2(
                (void*)(unsigned long)MdlDyn_GetResMdlData(this->field_0x4));
            u8* e98 = MdlDyn_GetAnchorElem((u8*)&this->buf18, ids[k]);
            unsigned long nid =
                (unsigned long)mdl2.GetResNode((u32)*(u32*)e98).ptr();
            nw4r::g3d::ResNode nres;
            MdlDyn_StoreResRef((u8*)&nres, &nid);
            MdlDyn_AppendWord(&last->buf90, ids[k]);
        }
    }

    // Link table ("Dlink" + "Dllen"): append {id, weight} pairs from the
    // dictionary to the newest element's link buffer (bufA0), recording the
    // destination buffer header for the append helper.
    found = MdlDyn_FindDictEntry(&dictA, "Dlink");
    MdlDyn_StoreEntryPtr(&entry, &found);
    if (MdlDyn_HasDictEntry(&entry) && MdlDyn_GetEntryCount(&entry) != 0) {
        u32 lastIdx = MdlDyn_GetListCount((u8*)list);
        CMdlDynElem* last =
            (CMdlDynElem*)MdlDyn_GetDynElem((u8*)list, lastIdx - 1);
        u32 cnt = MdlDyn_GetEntryCount(&entry);
        MdlDyn_InitLinkBuffer(
            &last->bufA0,
            scnImN4PoolAlloc(this->field_0x4,
                             MdlDyn_GetEntryCount(&entry) * sizeof(CMdlDynLink)),
            cnt);

        found = MdlDyn_FindDictEntry(&dictA, "Dllen");
        nw4r::g3d::ResUserDataItem lens;
        MdlDyn_StoreLensHolder((u8*)&lens, &found);
        for (u32 i = 0; i < MdlDyn_GetEntryCount(&entry); i++) {
            CMdlDynLink link;
            link.id = MdlDyn_GetEntryDataUnchecked(&entry)[i];
            link.length = MdlDyn_GetEntryData(&lens)[i];
            link.target = NULL;
            MdlDyn_AppendRec(&last->bufA0, link);
        }
    }
}

bool MdlDyn_IsDictPresent(const nw4r::g3d::ResUserData* userData) { return userData->IsValid(); }

// The ResUserData/ResUserDataItem accessors below are the nw4r header inlines;
// retail keeps the calls to them out of line in this TU, so each body is the
// header inline itself.
nw4r::g3d::ResUserDataItem* MdlDyn_InitDictHolder(nw4r::g3d::ResUserDataItem* item, void* p) {
    *item = nw4r::g3d::ResUserDataItem(p);
    return item;
}

nw4r::g3d::ResUserDataItem MdlDyn_FindDictEntry(const nw4r::g3d::ResUserData* userData, const char* name) {
    return userData->GetResUserDataItem(name);
}

f32* MdlDyn_GetEntryData(nw4r::g3d::ResUserDataItem* item) {
    return item->GetValueF32Array();
}

s32* MdlDyn_GetEntryDataUnchecked(nw4r::g3d::ResUserDataItem* item) {
    return item->GetValueS32Array();
}

u32 MdlDyn_GetEntryCount(const nw4r::g3d::ResUserDataItem* item) {
    return item->GetNumData();
}

void MdlDyn_StoreDictHolder(nw4r::g3d::ResUserData* dst, const nw4r::g3d::ResUserData* src) { *dst = *src; }

CMdlDynElem::CMdlDynElem()
    : field_0x8C(0), buf90(mtl::INVALID_HANDLE), bufA0(mtl::INVALID_HANDLE) {}

void MdlDyn_StoreEntryPtr(nw4r::g3d::ResUserDataItem* dst, const nw4r::g3d::ResUserDataItem* src) { *dst = *src; }

void CMdlDynList::AppendElem(const CMdlDynElem& elem) { push_back(elem); }

// Returns a pointer to element idx of a 0x98-byte-stride array stored at listData+0.
u8* MdlDyn_GetAnchorElem(u8* listData, u32 idx) {
    CMdlDynElem98* base = *(CMdlDynElem98**)listData;
    return (u8*)&base[idx];
}

u32 MdlDyn_GetAnchorCount(u8* bufData) { return ((resvector<CMdlDynElem98>*)bufData)->mCount; }

// Returns a pointer to element idx of a 0xB0-byte-stride array stored at listData+0.
u8* MdlDyn_GetDynElem(u8* listData, u32 idx) {
    CMdlDynList* list = (CMdlDynList*)listData;
    return (u8*)&list->mArray[idx];
}

u32 MdlDyn_InitIdBuffer(resvector<u32>* ids, void* buffer, u32 count) {
    return ids->attach(buffer, count);
}

void MdlDyn_AppendWord(resvector<u32>* ids, const u32& id) { ids->push_back(id); }

u32 MdlDyn_InitLinkBuffer(resvector<CMdlDynLink>* links, void* buffer, u32 count) {
    return links->attach(buffer, count);
}

void MdlDyn_StoreLensHolder(u8* lensData, const void* src) { *(u32*)lensData = *(const u32*)src; }

void MdlDyn_AppendRec(resvector<CMdlDynLink>* links, const CMdlDynLink& link) {
    links->push_back(link);
}

// Sets the dynamic flag (0x40) on every element of every list.
void CMdlDynamics::markAllDynamic() {
    CMdlDynList** it = this->buf08.begin();
    while (it != this->buf08.end()) {
        u32 i = 0;
        while (i != (*it)->size()) {
            (**it)[i++].field_0x8C |= 0x40;
        }
        it++;
    }
}

// Adds the given vector to the three embedded vectors (0x5C/0x68/0x80) of
// every element of every list owned by the set (dynamic-model update).
// Uses the nw4r VEC3Add kernel so the adds lower to retail's paired-single
// sequence instead of scalar lfs/fadds. The list slot is re-read through the
// iterator in the inner bound test, exactly as retail reloads it every
// iteration (the element stores may alias the list array).
void CMdlDynamics::addVecAll(const nw4r::math::VEC3* src) {
    CMdlDynList** it = this->buf08.begin();
    while (it != this->buf08.end()) {
        for (u32 i = 0; i != (*it)->size(); i++) {
            CMdlDynElem* e = &(**it)[i];
            nw4r::math::VEC3Add(&e->field_0x5C, &e->field_0x5C,
                                (nw4r::math::VEC3*)src);
            nw4r::math::VEC3Add(&e->field_0x68, &e->field_0x68,
                                (nw4r::math::VEC3*)src);
            nw4r::math::VEC3Add(&e->field_0x80, &e->field_0x80,
                                (nw4r::math::VEC3*)src);
        }
        it++;
    }
}

// us-804efd5c: full teardown of the dynamic-model holder: releases both
// buffers of every element of every chain, destroys the elements and the
// chain arrays, then the chain list and the shape array.
void CMdlDynamics::freeAll() {
    if (this->buf08.size() != 0) {
        for (CMdlDynList** it = this->buf08.begin(); it != this->buf08.end(); it++) {
            for (CMdlDynElem* e = (*it)->begin(); e != (*it)->end(); e++) {
                e->buf90.destroy();
                e->bufA0.destroy();
            }
            (*it)->clear();
        }
        this->buf08.destroy();
    }
    this->buf18.destroy();
}


// Chain-tail distance query (retail C-ABI, defined in CScnItemModel.cpp).
// Local declaration only - CScnItemModel.hpp is outside this session's
// writable scope; move it there when headers become writable.

// us-804effa4: anim-speed update. Reads the chain-tail distance (scale) of
// the referenced model, forces scale to 1 when either model flag bit
// (0x4/0x8) is set, multiplies by the frame delta, and flips model flag
// 0x20000 when the scaled delta is zero and the 0x7E8 counter is 1; clears
// model flag 0x8 afterwards.
void CMdlDynamics::updateAnimSpeed() {
    if (this->field_0x4 == 0) {
        return;
    }
    f32 scale = this->field_0x4->getLeafDist7B0();
    if ((this->field_0x4->flags7A8 & 0x4) != 0 || (this->field_0x4->flags7A8 & 0x8) != 0) {
        scale = 1.0f;
    }
    s32 flag = 0;
    f32 t = scale * this->field_0x4->mParent->getFrameDelta();
    // retail compares the counter as signed (cmpi) here
    if (!t && (s32)this->field_0x4->value7E8 == 1) {
        flag = 1;
    }
    // one dominant base load feeding both arms (retail +88)
    u32* flags7A4p = &this->field_0x4->flags7A4;
    if (flag != 0) {
        *flags7A4p |= 0x20000;
    } else {
        *flags7A4p &= ~0x20000;
    }
    this->field_0x4->flags7A8 &= ~0x8;
}

u32 MdlDyn_GetFrameCount(CScnItemModel* model) { return model->value7E8; }

// --- Types shared by the dynamic-model collision helpers (targets 4/5) ---

// Resolved dictionary-entry scratch wrapper used while reading the shape
// user-data dictionaries (entry pointer + typed accessors below).



// Raw g3d ResNode fields read by the helpers: entry count at 0x10 (used to
// index a 0x30-stride matrix array) and bounding-sphere radius at 0x20.
struct MdlResNodeRaw {
    u8 field_0x0[0x10];
    u32 field_0x10;
    u8 field_0x14[0xC];
    f32 field_0x20;
};

// Update target owning the accumulated world position and velocities.

// Forward declarations (linkage matches each definition below).
void MdlDyn_ConcatMatrix(nw4r::math::MTX34* out, const nw4r::math::MTX34* a,
                   const nw4r::math::MTX34* b);
s32 MdlDyn_QuatToEuler(const Quaternion* q, nw4r::math::VEC3* out);
nw4r::math::MTX34* MdlDyn_SetRotXYZ(nw4r::math::MTX34* mtx, const f32* v);
void MdlDyn_AddMatrix(nw4r::math::MTX34* out, const nw4r::math::MTX34* a,
                   const nw4r::math::MTX34* b);
void MdlDyn_ScaleMatrix(nw4r::math::MTX34* out, const nw4r::math::MTX34* a, f32 f);
void MdlDyn_NormalizeMtx(nw4r::math::MTX34* m);
// (memberized: MdlDyn_SolveContacts -> CMdlDynamics::Dyn_SolveContacts; declaration moved into class CMdlDynamics)
CMdlDynElem98* MdlDyn_GetAnchorBase(resvector<CMdlDynElem98>* shapes);
u8* MdlDyn_GetAnchorEnd(u8* bufData);
u32 MdlDyn_IsEnabled(CScnItemModel* model);
u32 MdlDyn_IsSuspended(CScnItemModel* model);
u32 MdlDyn_IsAnimHeldA(CScnItemModel* model);
u32 MdlDyn_IsAnimHeldB(CScnItemModel* model);
u32 MdlDyn_IsPoseFrozen(CScnItemModel* model);
void MdlDyn_FetchVec3(u8* mtxData, nw4r::math::VEC3* out);
void MdlDyn_SetVec3(u8* vecData, float a, float b, float c);
void MdlDyn_CopyVec3(nw4r::math::VEC3* dstData, const nw4r::math::VEC3* src);
void MdlDyn_QuatToMatrix(Mtx a, const Quaternion* b);

// us-804f0088: main dynamic-model update driver. First inverts every anchor
// matrix into the model's 0x98-stride elements (kind==1), then walks
// frame-count x lists x 0xB0-stride elements relaxing positions/velocities
// toward the anchor nodes and re-blending the anchor world matrices through
// each element's local offset.
void CMdlDynamics::update(nw4r::math::MTX34* matrices) {
    if (this->field_0x4 == 0) {
        return;
    }
    if (!MdlDyn_IsEnabled(this->field_0x4)) {
        return;
    }
    if (MdlDyn_IsSuspended(this->field_0x4)) {
        return;
    }

    // Pass 1: matrices[slot n]^-1 -> element local matrix, for kind-1 elements
    // of the dynamics' own 0x98-stride anchor array (buf18).
    CMdlDynElem98* it98 = MdlDyn_GetAnchorBase(&this->buf18);
    while (it98 != (CMdlDynElem98*)MdlDyn_GetAnchorEnd((u8*)&this->buf18)) {
        if (it98->field_0x94 == 1) {
            nw4r::g3d::ResMdl mdl(
                (void*)(unsigned long)MdlDyn_GetResMdlData(this->field_0x4));
            unsigned long node =
                (unsigned long)mdl.GetResNode(it98->field_0x0).ptr();
            CMdlDynHolder wrapNode;
            MdlDyn_StoreResRef((u8*)&wrapNode, &node);
            CMdlDynHolder wrapData;
            wrapData.field_0x0 = (CMdlDynSub*)wrapNode.ResolveSubData();
            u32 n = wrapData.GetMatrixIndex();
            MdlDyn_InvertMatrix(matrices[n].mtx, it98->field_0x4.mtx);
        }
        it98++;
    }

    // Anim-hold combination flag (bits 20/7 plus a model-level query).
    s32 flag = 0;
    if (MdlDyn_IsAnimHeldA(this->field_0x4) != 0 &&
        MdlDyn_IsAnimHeldB(this->field_0x4) != 0 &&
        this->field_0x4->QueryLeafAnim() != 0) {
        flag = 1;
    }

    f32 one = 1.0f;
    u32 frame = 0;
    f32 zero = 0.0f;
    f32 eps = 0.36f;
    while (frame < (u32)MdlDyn_GetFrameCount(this->field_0x4)) {
        CMdlDynList** lstIt = (CMdlDynList**)MdlDyn_GetListBase((u8*)&this->buf08);
        while (lstIt != (CMdlDynList**)MdlDyn_GetListEnd((u8*)&this->buf08)) {
            u32 idx = 0;
            while (idx != MdlDyn_GetListCount((u8*)*lstIt)) {
                CMdlDynElem* e = (CMdlDynElem*)MdlDyn_GetDynElem((u8*)*lstIt, idx);

                // Resolve the element's res node (wrapper hop) and its data
                // (second hop); the two holders yield two matrix indices.
                nw4r::g3d::ResMdl mdl(
                    (void*)(unsigned long)MdlDyn_GetResMdlData(this->field_0x4));
                unsigned long node =
                    (unsigned long)mdl.GetResNode((u32)e->field_0x0).ptr();
                CMdlDynHolder wrapNode; // node wrapper
                MdlDyn_StoreResRef((u8*)&wrapNode, &node);
                CMdlDynHolder wrapData;
                wrapData.field_0x0 = (CMdlDynSub*)wrapNode.ResolveSubData();
                u32 nD = wrapData.GetMatrixIndex();
                nw4r::math::MTX34* mD = &matrices[nD];
                u32 nN = wrapNode.GetMatrixIndex();
                nw4r::math::MTX34* mN = &matrices[nN];

                s32 dynOk = 1;
                if (flag == 0 && testFlagMask(&e->field_0x8C, 0x40) == 0) {
                    dynOk = 0;
                }

                if (MdlDyn_IsPoseFrozen(this->field_0x4) == 0) {
                    if (dynOk != 0 && frame == 0) {
                        // Seed the element pose from the anchor translation.
                        MdlDyn_FetchVec3((u8*)mD->mtx, &e->field_0x68);
                        nw4r::math::VEC3* p = (nw4r::math::VEC3*)copyVec3Words(&e->field_0x5C, &e->field_0x68);
                        copyVec3Words(&e->field_0x80, p);
                        cfCam_zeroVec3(&e->field_0x74);
                    }
                    if (e->field_0xC != zero) {
                        nw4r::math::VEC3 v130;
                        noopAnimVec3(&v130);
                        nw4r::math::VEC3 vC8;
                        MdlDyn_CopyVec3(&vC8,
                                      (const nw4r::math::VEC3*)wrapNode.GetShapeOffset());
                        nw4r::math::VEC3 vD4;
                        cfCam_multMtxVec(&vD4, mD->mtx, &vC8);
                        copyVec3Words(&v130, &vD4);
                        nw4r::math::VEC3 vB0;
                        subVec3f(&vB0, &v130, &e->field_0x80);
                        nw4r::math::VEC3 vBC;
                        addVec3f(&e->field_0x74,
                                      scaleVec3f(&vBC, &vB0, e->field_0xC));
                        nw4r::math::VEC3 v124;
                        subVec3f(&v124, &e->field_0x80, &v130);
                        nw4r::math::VEC3 v98;
                        writeVec3f(&v98, e->field_0xC, mD->m[1][3],
                                      e->field_0xC);
                        nw4r::math::VEC3 vA4;
                        subVec3f(&vA4, &v130, &v98);
                        f32 mag = cfCam_vecLength(&vA4);
                        f32 lenSq = cfCam_vecLenSq(&v124);
                        if (!(mag * mag >= lenSq)) {
                            if (lenSq != zero) {
                                cfCam_psScaleVec(&v124,
                                              one / safeFSqrt(lenSq));
                            } else {
                                MdlDyn_SetVec3((u8*)&v124, zero, zero, one);
                            }
                            scaleVec3f(&e->field_0x80, &v124, mag);
                            nw4r::math::VEC3 v8Ct;
                            cfCam_psAddVec3(&v8Ct, &e->field_0x80, &v130);
                            copyVec3Words(&e->field_0x80, &v8Ct);
                        }
                    }
                    // Common tail: gravity on vel.y, relaxed velocity blend.
                    if (e->field_0x4 != zero) {
                        e->field_0x74.y -= e->field_0x4;
                    }
                    nw4r::math::VEC3 v68t;
                    subVec3f(&v68t, &e->field_0x68, &e->field_0x5C);
                    nw4r::math::VEC3 v74t;
                    addVec3f(&e->field_0x74,
                                  scaleVec3f(&v74t, &v68t, e->field_0x8));
                    copyVec3Words(&e->field_0x5C, &e->field_0x68);
                    nw4r::math::VEC3 v118;
                    copyVec3f(&v118, &e->field_0x74);
                    f32 lsq = cfCam_vecLenSq(&v118);
                    if (lsq < eps) {
                        cfCam_psScaleVec(&v118, one / sqrtf(lsq));
                        cfCam_psScaleVec(&v118, 0.6f);
                    }
                    addVec3f(&e->field_0x68, &v118);
                    addVec3f(&e->field_0x80, &v118);
                    cfCam_psScaleVec(&e->field_0x74, 0.4f);
                }

                // Pose solve: inverse anchor -> local space, quat blending.
                nw4r::math::MTX34 v2F0;
                cfCam_nopCtorSlot(&v2F0);
                nw4r::math::VEC3 v10C;
                noopAnimVec3(&v10C);
                nw4r::math::VEC3 v100;
                noopAnimVec3(&v100);
                MdlDyn_InvertMatrix(mD->mtx, v2F0.mtx);
                nw4r::math::VEC3 v5Ct;
                cfCam_multMtxVec(&v5Ct, v2F0.mtx, &e->field_0x68);
                copyVec3Words(&v100, &v5Ct);
                if (cfCam_isVecNear0(&v100) != 0) {
                    MdlDyn_SetVec3((u8*)&v100, zero, zero, one);
                }
                normVec3(&v100);
                nw4r::math::VEC3 v50;
                MdlDyn_CopyVec3(&v50,
                              (const nw4r::math::VEC3*)wrapNode.GetShapeOffset());
                copyVec3Words(&v10C, &v50);
                normVec3(&v10C);
                Quaternion vF0;
                noopAnimQuat(&vF0);
                nw4r::math::MTX34 v2C0;
                cfCam_nopCtorSlot(&v2C0);
                nw4r::math::VEC3 vE0;
                noopAnimVec3(&vE0);

                if (MdlDyn_IsPoseFrozen(this->field_0x4) == 0) {
                    quatFromToVec(&vF0, &v10C, &v100);
                    MdlDyn_QuatToMatrix(v2C0.mtx, &vF0);
                    nw4r::math::MTX34 v260;
                    MdlDyn_ConcatMatrix(&v260, mD, &v2C0);
                    nw4r::math::MTX34 v290;
                    MdlDyn_ConcatMatrix(&v290, &v260, &e->field_0x2C);
                    cfCam_copyBlock48(&v2C0, &v290);
                    nw4r::math::MTX34 v44;
                    cfCam_extractTrans(&v44, v2C0.mtx);
                    copyVec3Words(&e->field_0x68, &v44);
                    this->solveElem(e, matrices);
                }

                nw4r::math::VEC3 v38;
                cfCam_multMtxVec(&v38, v2F0.mtx, &e->field_0x68);
                copyVec3Words(&v100, &v38);
                if (cfCam_isVecNear0(&v100) != 0) {
                    MdlDyn_SetVec3((u8*)&v100, zero, zero, one);
                }
                normVec3(&v100);
                quatFromToVec(&vF0, &v10C, &v100);
                MdlDyn_QuatToEuler(&vF0, &vE0);
                this->clampToBounds(&vE0, e);
                MdlDyn_SetRotXYZ(&v2C0, (const f32*)&vE0);

                if (e->field_0x10 == zero) {
                    nw4r::math::MTX34 v230;
                    MdlDyn_ConcatMatrix(&v230, mD, &v2C0);
                    cfCam_copyBlock48(mD, &v230);
                } else {
                    nw4r::math::MTX34 v200;
                    MdlDyn_ConcatMatrix(&v200, mD, &v2C0);
                    cfCam_copyBlock48(&v2C0, &v200);
                    nw4r::math::MTX34 v170;
                    MdlDyn_ScaleMatrix(&v170, mD, e->field_0x10);
                    nw4r::math::MTX34 v1A0;
                    MdlDyn_ScaleMatrix(&v1A0, &v2C0, one - e->field_0x10);
                    nw4r::math::MTX34 v1D0;
                    MdlDyn_AddMatrix(&v1D0, &v1A0, &v170);
                    cfCam_copyBlock48(mD, &v1D0);
                    MdlDyn_NormalizeMtx(mD);
                }
                nw4r::math::MTX34 v140;
                MdlDyn_ConcatMatrix(&v140, mD, &e->field_0x2C);
                cfCam_copyBlock48(mN, &v140);

                if (MdlDyn_IsPoseFrozen(this->field_0x4) == 0) {
                    nw4r::math::MTX34 v2Ct;
                    cfCam_extractTrans(&v2Ct, mN->mtx);
                    nw4r::math::VEC3* q = (nw4r::math::VEC3*)copyVec3Words(&e->field_0x68, &v2Ct);
                    copyVec3Words(&e->field_0x80, q);
                    clearFlagMask(&e->field_0x8C, 0x40);
                }

                if (dynOk != 0) {
                    // On the final frame, drop the accumulated velocity and
                    // re-seed the previous-position shadow.
                    if ((u32)(frame - 1) ==
                        (u32)MdlDyn_GetFrameCount(this->field_0x4)) {
                        cfCam_zeroVec3(&e->field_0x74);
                        copyVec3Words(&e->field_0x5C, &e->field_0x68);
                    }
                }
                idx++;
            }
            lstIt++;
        }
        if (MdlDyn_IsPoseFrozen(this->field_0x4) == 0) {
            this->Dyn_SolveContacts(matrices);
        }
        frame++;
    }
    this->field_0x4->setValue7E8(1);
}

u32 MdlDyn_IsEnabled(CScnItemModel* model) { return (model->flags7A4 >> 3) & 1; }

u32 MdlDyn_IsSuspended(CScnItemModel* model) { return (model->flags7A4 >> 19) & 1; }

// Out-of-line copy of nw4r::g3d::ResNode::GetMtxID.
u32 CMdlDynHolder::GetMatrixIndex() const {
    return reinterpret_cast<const nw4r::g3d::ResNode*>(this)->GetMtxID();
}

u32 MdlDyn_IsAnimHeldA(CScnItemModel* model) { return (model->flags7A4 >> 20) & 1; }

u32 MdlDyn_IsAnimHeldB(CScnItemModel* model) { return (model->flags7A4 >> 7) & 1; }

u32 MdlDyn_IsPoseFrozen(CScnItemModel* model) { return (model->flags7A4 >> 17) & 1; }

void MdlDyn_FetchVec3(u8* mtxData, nw4r::math::VEC3* out) {
    // Declared x/y/z ascending so the FPR colours are f0/f1/f2; the
    // assignments run z,y,x to reproduce retail's load-descending order.
    float a, b, c;
    nw4r::math::MTX34* m = (nw4r::math::MTX34*)mtxData;
    c = m->_23;
    b = m->_13;
    a = m->_03;
    out->x = a;
    out->y = b;
    out->z = c;
}

void MdlDyn_SetVec3(u8* vecData, float a, float b, float c) {
    nw4r::math::VEC3* vec = (nw4r::math::VEC3*)vecData;
    vec->x = a;
    vec->y = b;
    vec->z = c;
}

void MdlDyn_CopyVec3(nw4r::math::VEC3* dstData, const nw4r::math::VEC3* src) {
    dstData->x = src->x;
    dstData->y = src->y;
    dstData->z = src->z;
}

// Out-of-line copy of nw4r::g3d::ResNode::GetTranslate.
u8* CMdlDynHolder::GetShapeOffset() const {
    return (u8*)&reinterpret_cast<const nw4r::g3d::ResNode*>(this)->GetTranslate();
}

void MdlDyn_QuatToMatrix(Mtx a, const Quaternion* b) {
    PSMTXQuat(a, b);
}

// us-804f0938: out = a * b. PSMTXConcat writes into a stack temp, then the
// 48-byte result is copied to *out (retail reads the copy back from r1+8).
void MdlDyn_ConcatMatrix(nw4r::math::MTX34* out, const nw4r::math::MTX34* a,
                              const nw4r::math::MTX34* b) {
    nw4r::math::MTX34 tmp;
    PSMTXConcat(a->mtx, b->mtx, tmp.mtx);
    *out = tmp;
}

// us-804f09d0: quaternion-to-Euler conversion with a pitch singularity split
// at +/- ml::halfpi. out->y takes the asin pitch, out->x/out->z the two
// Atan2FIdx angles. Returns 1 on the regular branch, 0 at the singularity.
s32 MdlDyn_QuatToEuler(const Quaternion* q, nw4r::math::VEC3* out) {
    f32 x2 = q->x + q->x;
    f32 y2 = q->y + q->y;
    f32 z2 = q->z + q->z;
    f32 xz2 = q->x * z2;
    f32 wy2 = q->w * y2;
    f32 t = xz2 - wy2;
    f32 s = -t;
    // Double defensive clamp plus a NaN-only domain warning, all against the
    // shared-pool bound floats (never literals); same shape as the
    // aimMdlLook pitch clamp.
    if (s >= 1.0f) {
        if (s > 1.0f) {
            s = -1.0f;
        }
    } else {
        s = 1.0f;
    }
    if (s < -1.0f) {
        s = -1.0f;
    } else if (s > 1.0f) {
        s = 1.0f;
    }
    f32 pitch = nw4r::math::AsinRad(s);
    out->y = pitch;
    // Only the four products shared by every branch are computed up front;
    // bb/bc/ad live inside the regular branch.
    f32 aa = q->x * x2; // 2x^2
    f32 xy = q->x * y2; // 2xy
    f32 cc = q->z * z2; // 2z^2
    f32 cd = q->w * z2; // 2wz
    s32 ret;
    if (pitch >= ml::halfpi) {
        // High singularity: yaw is well-defined, roll collapses.
        f32 ang = nw4r::math::Atan2FIdx(xy - cd, 1.0f - (aa + cc));
        out->x = 0.024543693f * ang;
        out->z = 0.0f;
        ret = 0;
    } else if (pitch <= -ml::halfpi) {
        // Low singularity: same angle, negated roll.
        f32 ang = nw4r::math::Atan2FIdx(xy - cd, 1.0f - (aa + cc));
        out->z = 0.0f;
        out->x = -(0.024543693f * ang);
        ret = 0;
    } else {
        f32 bb = q->y * y2; // 2y^2
        f32 bc = q->y * z2; // 2yz
        f32 ad = q->w * x2; // 2wx
        f32 angY = nw4r::math::Atan2FIdx(bc + ad, 1.0f - (aa + bb));
        out->x = 0.024543693f * angY;
        f32 angZ = nw4r::math::Atan2FIdx(xy + cd, 1.0f - (bb + cc));
        out->z = 0.024543693f * angZ;
        ret = 1;
    }
    return ret;
}

// Converts a radian rotation vector to rotation indices and builds the XYZ
// rotation matrix (retail tail-call; 128/pi scale is a compiler literal).
nw4r::math::MTX34* MdlDyn_SetRotXYZ(nw4r::math::MTX34* mtx, const f32* v) {
    // k is born first (f0) but loaded after z: declare it first, assign it
    // after z's load, so the SDA21 scale-factor load lands on slot 1 like
    // retail. x/y/z declared ascending (f1/f2/f3) with the assignments run
    // z,y,x reproduces retail's right-to-left argument evaluation.
    f32 k;
    f32 x, y, z;
    z = v[2];
    k = 40.743664f;
    y = v[1];
    x = v[0];
    return nw4r::math::MTX34RotXYZFIdx(mtx, k * x, k * y, k * z);
}

// us-804f0c48: out = a + b (nw4r MTX34Add into a stack temp, then copy out
// via the returned pointer - retail reads the copy back from r3).
void MdlDyn_AddMatrix(nw4r::math::MTX34* out, const nw4r::math::MTX34* a,
                              const nw4r::math::MTX34* b) {
    nw4r::math::MTX34 tmp;
    *out = *nw4r::math::MTX34Add(&tmp, a, b);
}

// us-804f0cd8: out = a * factor (nw4r MTX34Mult scalar-factor kernel, copy
// via the returned pointer).
void MdlDyn_ScaleMatrix(nw4r::math::MTX34* out, const nw4r::math::MTX34* a,
                              f32 f) {
    nw4r::math::MTX34 tmp;
    *out = *nw4r::math::MTX34Mult(&tmp, a, f);
}

// us-804f0d68: normalizes each basis column of the matrix (components read
// with a 4-byte stride down the three rows). Zero-length columns are left
// untouched; negative/NaN lengths raise the nw4r math warning.
void MdlDyn_NormalizeMtx(nw4r::math::MTX34* m) {
    for (s32 i = 0; i < 3; i++) {
        nw4r::math::VEC3 v;
        v.x = m->m[0][i];
        v.y = m->m[1][i];
        v.z = m->m[2][i];
        f32 lenSq = nw4r::math::VEC3LenSq(&v);
        if (lenSq == 0.0f) {
            continue;
        }
        f32 len = nw4r::math::FSqrt(lenSq);
        nw4r::math::VEC3Scale(&v, &v, 1.0f / len);
        m->m[0][i] = v.x;
        m->m[1][i] = v.y;
        m->m[2][i] = v.z;
    }
}

CMdlDynElem98* MdlDyn_GetAnchorBase(resvector<CMdlDynElem98>* shapes) { return shapes->mArray; }

u8* MdlDyn_GetAnchorEnd(u8* bufData) { return (u8*)*(void**)bufData + *(u32*)(bufData + 4) * 0x98; }

// Clamps the vector into the element's AABB; each axis is clamped only
// when its flag bit is set in field_0x8C (bit0=minX, bit1=maxX, bit2=minY,
// bit3=maxY, bit4=minZ, bit5=maxZ). The first parameter is unused by the
// body (retail keeps it in r3; caller passes the owning object).
void CMdlDynamics::clampToBounds(nw4r::math::VEC3* vec, CMdlDynElem* elem) {
    if (elem->field_0x8C & 0x1) {
        if (vec->x < elem->lim.minX) vec->x = elem->lim.minX;
    }
    if (elem->field_0x8C & 0x2) {
        if (vec->x > elem->lim.maxX) vec->x = elem->lim.maxX;
    }
    if (elem->field_0x8C & 0x4) {
        if (vec->y < elem->lim.minY) vec->y = elem->lim.minY;
    }
    if (elem->field_0x8C & 0x8) {
        if (vec->y > elem->lim.maxY) vec->y = elem->lim.maxY;
    }
    if (elem->field_0x8C & 0x10) {
        if (vec->z < elem->lim.minZ) vec->z = elem->lim.minZ;
    }
    if (elem->field_0x8C & 0x20) {
        if (vec->z > elem->lim.maxZ) vec->z = elem->lim.maxZ;
    }
}

// us-804f1370: sphere push-out against the bounding sphere of res node
// *idxPtr: projects the position radially onto the node's bounding sphere
// (direction from the matrix-array anchor to the point), writes the surface
// point into *pos and the (scaled) penetration vector into *out. Returns 0
// when the point is outside/on the sphere or degenerate, else 1.
s32 CMdlDynamics::pushSphere(nw4r::math::VEC3* pos, nw4r::math::VEC3* out,
                  u32* idxPtr, nw4r::math::MTX34* matrices) {
    u32 idx = *idxPtr;
    CScnItemModelNw4r* root = this->field_0x4;
    nw4r::g3d::ResMdl mdl(root->field_0x146C);
    const nw4r::g3d::ResNode node = mdl.GetResNode(idx);
    u32 n = node.GetMtxID();

    // Translation column of the n-th matrix in the array.
    ml::CVec3 center(matrices[n].m[0][3], matrices[n].m[1][3],
                     matrices[n].m[2][3]);
    ml::CVec3 diff = *(ml::CVec3*)pos - center;

    f32 radius = node.ref().scale.x;
    f32 lenSq = nw4r::math::VEC3LenSq((nw4r::math::VEC3*)&diff);
    // Inverted select: `<` with the hit body first lowers to fcmpo+bge
    // (naive `>=` gives fcmpo+cror+bne).
    if (lenSq < radius * radius) {
        f32 len = sqrt(lenSq); // frsp on assignment
        if (len) {
            diff *= 1.0f / len;

            ml::CVec3 orig;
            orig = *(ml::CVec3*)pos;
            // Project radially onto the sphere surface and store through pos.
            *(ml::CVec3*)pos = *(ml::CVec3*)pos + diff * radius;

            *(ml::CVec3*)out =
                (*(ml::CVec3*)pos - orig) * 0.7f;
            return 1;
        }
    }
    return 0;
}

// us-804f1648: capsule-style projection helper. Transforms the position into
// element space (local then view matrix), projects it onto the unit sphere
// around the +/-Y poles, resolves the element's res node and finally pushes
// the position back through the world/matrix chain, reporting the penetration
// vector scaled by 0.7f. Returns 0 when the point misses.
s32 CMdlDynamics::pushPole(nw4r::math::VEC3* pos, nw4r::math::VEC3* out,
                  CMdlDynElem98* elem, nw4r::math::MTX34* matrices) {
    // Unit-sphere pole anchor, starting at the origin.
    ml::CVec3 axis(0.0f, 0.0f, 0.0f);
    nw4r::math::VEC3 ret1;
    nw4r::math::VEC3 ret2;
    nw4r::math::VEC3 ret3;
    nw4r::math::VEC3 ret4;
    f32 one = 1.0f;

    // world = view * (local * pos)
    PSMTXMultVec(elem->field_0x4.mtx, (const Vec*)pos, (Vec*)&ret1);
    ml::CVec3 world;
    world = ml::CVec3(*(ml::CVec3*)&ret1);
    PSMTXMultVec(elem->field_0x64.mtx, (const Vec*)(nw4r::math::VEC3*)world, (Vec*)&ret2);
    world = ml::CVec3(*(ml::CVec3*)&ret2);

    // Project onto the unit sphere around both Y poles.
    f32 radius = 1.0f;
    f32 zero = 0.0f;
    for (s32 i = 0; i < 2; i++) {
        axis.y = (i == 0) ? one : -one;

        ml::CVec3 d = world - axis;

        if (d.x < one && d.y < one && d.z < one) {
            f32 lenSq = nw4r::math::VEC3LenSq((const nw4r::math::VEC3*)&d);
            if (lenSq < one * one) {
                f32 len = sqrt(lenSq);
                if (len == zero) {
                    continue;
                }
                f32 inv = radius / len;
                d.x *= inv;
                d.y *= inv;
                d.z *= inv;
                // Scale by one; expanded so VEC3Scale writes the return
                // object directly (no scale() temp), then copy-constructs
                // dir, matching retail's two-slot staging.
                ml::CVec3 dirRet;
                nw4r::math::VEC3Scale((nw4r::math::VEC3*)&dirRet,
                                      (const nw4r::math::VEC3*)&d, one);
                ml::CVec3 dir(dirRet);
                world = ml::CVec3(dir + axis);
            }
        }
    }

    // Final point must sit on the unit circle in XZ and |y| <= 1.
    if (nw4r::math::FAbs(world.y) >= one) {
        return 0;
    }
    f32 radSq = world.x * world.x + world.z * world.z;
    if (radSq < one * one) {
        if (radSq != 0.0f) {
            // Resolve the element's res node (offset at 0x5C, 4-aligned).
            CScnItemModelNw4r* root = this->field_0x4;
            nw4r::g3d::ResMdl mdl(root->field_0x146C);
            nw4r::math::MTX34* anchor =
                &matrices[mdl.GetResNode((u32)elem->field_0x0).GetParentNode().GetMtxID()];

            // Project the XZ point onto the unit circle.
            f32 len = sqrt(radSq);
            f32 inv = 1.0f / len;
            world.x = world.x * inv * one;
            world.z = world.z * inv * one;

            // Push the position back out through the matrix chain.
            ml::CVec3 orig = *(ml::CVec3*)pos;
            PSMTXMultVec(elem->field_0x34.mtx, (const Vec*)(nw4r::math::VEC3*)world, (Vec*)&ret3);
            world = ml::CVec3(*(ml::CVec3*)&ret3);
            PSMTXMultVec(anchor->mtx, (const Vec*)(nw4r::math::VEC3*)world, (Vec*)&ret4);

            s32 ret = 1;
            *(ml::CVec3*)pos = ml::CVec3(*(ml::CVec3*)&ret4);
            *(ml::CVec3*)out = (*(ml::CVec3*)pos - orig) * 0.7f;
            return ret;
        }
    }
    return 0;
}

// us-804f0f80: per-element dynamics update. Walks the target's element-id
// list and dispatches on each element's update kind: kinds 1/3 run a sphere/
// ray helper (MdlDyn_PushSphere / MdlDyn_PushPole) accumulating its output vector
// into both target velocities; kind 2 transforms the target position through
// the element's local/view/world matrices and accumulates the (negated)
// delta scaled by 0.7f when view-space y is in front of the camera.
void CMdlDynamics::solveElem(CMdlDynElem* tgt, nw4r::math::MTX34* matrices) {
    for (u32* it = tgt->buf90.begin(); it != tgt->buf90.end(); it++) {
        CMdlDynElem98* e = &this->buf18[*it];
        switch (e->field_0x94) {
        case 1: {
            // Sphere push-out helper; accumulate its output into the velocity.
            ml::CVec3 delta;
            if (!this->pushSphere(&tgt->field_0x68, delta, &e->field_0x0, matrices)) {
                break;
            }
            nw4r::math::VEC3Add(&tgt->field_0x74, &tgt->field_0x74, delta);
            break;
        }
        case 2: {
            s32 hit = 0;
            ml::CVec3 delta;
            // world = view * (local * pos); proceed only when the view-space
            // point is on the camera side (y > 0).
            ml::CVec3 tmp;
            PSMTXMultVec(e->field_0x4.mtx, *(ml::CVec3*)&tgt->field_0x68, tmp);
            ml::CVec3 world = tmp;
            ml::CVec3 view;
            PSMTXMultVec(e->field_0x64.mtx, world, view);
            world = view;
            if (world.y > 0.0f) {
                CScnItemModelNw4r* root = this->field_0x4;
                nw4r::g3d::ResMdl mdl(root->field_0x146C);
                u32 n = mdl.GetResNode((u32)e->field_0x0).GetParentNode().GetMtxID();

                // Project onto the anchor plane: flatten view-space y, push
                // back through the element world matrix then the anchor matrix.
                world.y = 0.0f;
                ml::CVec3 p1;
                PSMTXMultVec(e->field_0x34.mtx, world, p1);
                world = p1;
                ml::CVec3 p2;
                PSMTXMultVec(matrices[n].mtx, world, p2);
                world = p2;
                hit = 1;

                delta = (*(ml::CVec3*)&tgt->field_0x68 - world) * 0.7f;
                *(ml::CVec3*)&tgt->field_0x68 = world;
            }
            if (hit) {
                nw4r::math::VEC3Add(&tgt->field_0x74, &tgt->field_0x74, delta);
            }
            break;
        }
        case 3: {
            // Capsule projection helper; accumulate its output into the velocity.
            ml::CVec3 delta;
            if (!this->pushPole(&tgt->field_0x68, delta, e, matrices)) {
                break;
            }
            nw4r::math::VEC3Add(&tgt->field_0x74, &tgt->field_0x74, delta);
            break;
        }
        default:
            break;
        }
    }
}

// us-804f1b38: dynamics driver. Walks every list/element owned by dynamics,
// relaxes each element's position/velocity toward the anchor matrix columns
// referenced by its entry array, then dispatches the per-element update kinds
// accumulating into both the element and a stack-local accumulator element.
void CMdlDynamics::Dyn_SolveContacts(nw4r::math::MTX34* matrices) {
    // Shared scratch vectors; MWCC pins their addresses to the non-volatile
    // registers across the nested loops (retail r14-r25/r30/r31).
    ml::CVec3 vSum;  // kind-1 position sum
    ml::CVec3 dOut1; // kind-1 helper delta out
    ml::CVec3 vFlat; // kind-2 flattened view vector
    ml::CVec3 diffC; // kind-2 diff copy
    ml::CVec3 diffV; // kind-2 difference vector
    ml::CVec3 dOut2; // kind-2 scaled delta
    ml::CVec3 push;  // kind-2 final push vector
    ml::CVec3 pc;    // blend point passed to the helpers
    ml::CVec3 dOut3; // kind-3 helper delta out

    // Scratch accumulator plus cached pointers/scales held live across the
    // nested loops.
    ml::CVec3* zeroVec = &ml::CVec3::zero;
    CMdlDynList** it = this->buf08.begin();

    while (it != this->buf08.end()) {
        u32 idx = 0;
        u32 off = 0;
        while (idx != (*it)->size()) {
            CMdlDynElem* tgt =
                (CMdlDynElem*)((u8*)(*it)->begin() + off);

            // Scratch accumulator element, rebuilt for every element.
            CMdlDynElem elem;
            CMdlDynElem* pAcc = &elem;

            // Entry-driven relaxation pass over the element's bufA0 records.
            CMdlDynLink* ent = tgt->bufA0.begin();
            while (ent != tgt->bufA0.end()) {
                CScnItemModelNw4r* root = this->field_0x4;
                nw4r::g3d::ResMdl mdl(root->field_0x146C);
                u32 n = mdl.GetResNode((u32)ent->id).GetMtxID();
                nw4r::math::MTX34* anchorMtx = matrices + n;

                // Translation column of the anchor matrix.
                ml::CVec3 anchor(anchorMtx->m[0][3], anchorMtx->m[1][3],
                                 anchorMtx->m[2][3]);
                ml::CVec3 dArg =
                    anchor - *(ml::CVec3*)&tgt->field_0x68;
                f32 mag = PSVECMag((const Vec*)&dArg);

                f32 k = 0.9f * (ent->length - mag);

                // Velocity relaxation step: vel -= d * k.
                ml::CVec3 vc = dArg * k;
                *(ml::CVec3*)&tgt->field_0x74 -= vc;

                // Position relaxation step: pos -= (d * k) * B3FC.
                *(ml::CVec3*)&tgt->field_0x68 -= dArg * k * 0.1f;

                if (ent->target == NULL) {
                    nw4r::math::VEC3 col(anchorMtx->m[0][3], anchorMtx->m[1][3],
                                         anchorMtx->m[2][3]);
                    pAcc->field_0x68 = col;
                    pAcc->field_0x74.x = zeroVec->x;
                    pAcc->field_0x74.y = zeroVec->y;
                    pAcc->field_0x74.z = zeroVec->z;
                }
                ent++;
            }

            // Kind dispatch over the element's update-id array.
            u32* kindIt = tgt->buf90.begin();
            while (kindIt != tgt->buf90.end()) {
                CMdlDynElem98* e = &this->buf18[*kindIt];
                switch (e->field_0x94) {
                case 1: {
                    vSum = *(ml::CVec3*)&pAcc->field_0x68 +
                           *(ml::CVec3*)&tgt->field_0x68;
                    pc = vSum * 0.5f;
                    if (this->pushSphere(
                                      (nw4r::math::VEC3*)&pc,
                                      (nw4r::math::VEC3*)&dOut1,
                                      &e->field_0x0, matrices)) {
                        tgt->field_0x68.x += dOut1.x;
                    tgt->field_0x68.y += dOut1.y;
                    tgt->field_0x68.z += dOut1.z;
                    tgt->field_0x74.x += dOut1.x;
                    tgt->field_0x74.y += dOut1.y;
                    tgt->field_0x74.z += dOut1.z;
                    elem.field_0x68.x += dOut1.x;
                    elem.field_0x68.y += dOut1.y;
                    elem.field_0x68.z += dOut1.z;
                    elem.field_0x74.x += dOut1.x;
                    elem.field_0x74.y += dOut1.y;
                    elem.field_0x74.z += dOut1.z;
                    }
                    break;
                }
                case 2: {
                    s32 hit = 0;
                    ml::CVec3 sum =
                        *(ml::CVec3*)&pAcc->field_0x68 +
                        *(ml::CVec3*)&tgt->field_0x68;
                    ml::CVec3 p = sum * 0.5f;
                    pc = p;
                    nw4r::math::VEC3 world;
                    PSMTXMultVec(e->field_0x4.mtx, (const Vec*)&pc, (Vec*)&world);
                    nw4r::math::VEC3 view;
                    PSMTXMultVec(e->field_0x64.mtx, (const Vec*)&world, (Vec*)&view);
                    vFlat = *(ml::CVec3*)&view;
                    if (vFlat.y > 0.0f) {
                        CScnItemModelNw4r* root = this->field_0x4;
                        nw4r::g3d::ResMdl mdl(root->field_0x146C);
                        u32 n = mdl.GetResNode((u32)e->field_0x0)
                                    .GetParentNode()
                                    .GetMtxID();

                        // Flatten view-space y, push through the world matrix
                        // and the anchor matrix; the penetration vector is
                        // (pc - flattened view) scaled by B3F4.
                        vFlat.y = 0.0f;
                        nw4r::math::VEC3 t1;
                        PSMTXMultVec(e->field_0x34.mtx, (const Vec*)&vFlat,
                                     (Vec*)&t1);
                        nw4r::math::VEC3 t1c = t1;
                        nw4r::math::MTX34* mtxN = matrices + n;
                        nw4r::math::VEC3 t2;
                        PSMTXMultVec(mtxN->mtx, (const Vec*)&vFlat,
                                     (Vec*)&t2);
                        nw4r::math::VEC3 t2c = t2;
                        hit = 1;
                        diffV.x = pc.x - vFlat.x;
                        diffV.y = pc.y - vFlat.y;
                        diffV.z = pc.z - vFlat.z;
                        diffC = diffV;
                        dOut2.x = diffC.x * 0.7f;
                        dOut2.y = diffC.y * 0.7f;
                        dOut2.z = diffC.z * 0.7f;
                        push = dOut2;
                        // Kept store even though unread: pc's address escaped
                        // into the transform calls above.
                        pc = *(ml::CVec3*)&t2c;
                    }
                    if (hit) {
                        tgt->field_0x68.x += push.x;
                        tgt->field_0x68.y += push.y;
                        tgt->field_0x68.z += push.z;
                        tgt->field_0x74.x += push.x;
                        tgt->field_0x74.y += push.y;
                        tgt->field_0x74.z += push.z;
                        elem.field_0x68.x += push.x;
                        elem.field_0x68.y += push.y;
                        elem.field_0x68.z += push.z;
                        elem.field_0x74.x += push.x;
                        elem.field_0x74.y += push.y;
                        elem.field_0x74.z += push.z;
                    }
                    break;
                }
                case 3: {
                    ml::CVec3 sum =
                        *(ml::CVec3*)&pAcc->field_0x68 +
                        *(ml::CVec3*)&tgt->field_0x68;
                    ml::CVec3 p = sum * 0.5f;
                    pc = p;
                    if (this->pushPole(
                                      (nw4r::math::VEC3*)&pc,
                                      (nw4r::math::VEC3*)&dOut3, e,
                                      matrices)) {
                        tgt->field_0x68.x += dOut3.x;
                    tgt->field_0x68.y += dOut3.y;
                    tgt->field_0x68.z += dOut3.z;
                    tgt->field_0x74.x += dOut3.x;
                    tgt->field_0x74.y += dOut3.y;
                    tgt->field_0x74.z += dOut3.z;
                    elem.field_0x68.x += dOut3.x;
                    elem.field_0x68.y += dOut3.y;
                    elem.field_0x68.z += dOut3.z;
                    elem.field_0x74.x += dOut3.x;
                    elem.field_0x74.y += dOut3.y;
                    elem.field_0x74.z += dOut3.z;
                    }
                    break;
                }
                default:
                    break;
                }
                kindIt++;
            }

            idx++;
            off += sizeof(CMdlDynElem);
        }
        it++;
    }
}

// us-804eda9c: builds the per-model dynamic collision lists.
// Scans the model's res nodes for "DJ"-tagged dynamics payloads; each match
// opens a new list whose elements are collected from the following run of
// matching sub-nodes. Kept lists are registered in the owner's list array,
// cross-links are resolved, and a final pass flags every live element.
void CMdlDynamics::buildLists(CScnItemModelNw4r* root) {
    this->field_0x4 = root;
    this->scanShapes();

    CMdlDynList* kept[16];
    u32 ids[16];
    u32 keptCount = 0;

    u32 i = 0;
    while (i < nw4r::g3d::ResMdl(root->field_0x146C)
                      .GetResNodeNumEntries()) {
        nw4r::g3d::ResMdl mdl(root->field_0x146C);
        const nw4r::g3d::ResNode resNode = mdl.GetResNode(i);
        DynShapeNode* node = (DynShapeNode*)&resNode.ref();
        DynShapeData* d;
        if (node->dataOff != 0) {
            d = (DynShapeData*)((u8*)node + node->dataOff - 4);
        } else {
            d = NULL;
        }
        ResCommonCheckData(d);

        // "DJ" dynamics-tag check (each tag byte re-validated through the
        // checked accessor, like retail).
        int shape = 0;
        if (d->kind >= 2u) {
            ResCommonCheckData(d);
            if (d->sig[0] == 'D') {
                ResCommonCheckData(d);
                if (d->sig[1] == 'J') {
                    shape = 1;
                }
            }
        }

        if (shape != 0) {
            CMdlDynList* list = new (scnImN4PoolAlloc(root, sizeof(CMdlDynList)))
                CMdlDynList(mtl::INVALID_HANDLE);

            // Collect ids of the consecutive run of matching sub-nodes that
            // follows this node; the run ends at the first non-matching one.
            u32 cnt = 0;
            u32 j = i + 1;
            while (j <
                   nw4r::g3d::ResMdl(root->field_0x146C)
                       .GetResNodeNumEntries()) {
                nw4r::g3d::ResMdl mdl2(
                    root->field_0x146C);
                nw4r::g3d::ResNode subNode = mdl2.GetResNode(j);
                DynShapeNode* nd = (DynShapeNode*)&((const nw4r::g3d::ResNode&)subNode).ref();
                DynShapeData* dd;
                if (nd->dataOff != 0) {
                    dd = (DynShapeData*)((u8*)nd + nd->dataOff - 4);
                } else {
                    dd = NULL;
                }
                ResCommonCheckData(dd);

                int m = 0;
                if (dd->kind >= 2u) {
                    ResCommonCheckData(dd);
                    if (dd->sig[0] == 'D') {
                        ResCommonCheckData(dd);
                        if (dd->sig[1] == 'J') {
                            m = 1;
                        }
                    }
                }
                if (m == 0) {
                    break;
                }

                // Resolve the sub-node's embedded data pointer through the
                // asserted offset accessor (inlined MdlDyn_ResolveSubData shape).
                const nw4r::g3d::ResNode parent = subNode.GetParentNode();
                u8* q = (u8*)&parent.ref();

                DynShapeData* d2;
                {
                    u32 off = *(u32*)(q + 8);
                    if (off != 0) {
                        d2 = (DynShapeData*)(q + off - 4);
                    } else {
                        d2 = NULL;
                    }
                }
                ResCommonCheckData(d2);

                int m2 = 0;
                if (d2->kind >= 2u) {
                    ResCommonCheckData(d2);
                    if (d2->sig[0] == 'D') {
                        ResCommonCheckData(d2);
                        if (d2->sig[1] == 'J') {
                            m2 = 1;
                        }
                    }
                }
                if (m2 == 0) {
                    break;
                }

                ids[cnt] = (nd != NULL) ? nd->id : 0;
                cnt++;
                j++;
            }

            // Allocate the element array for this list.
            u32 bytes = cnt * sizeof(CMdlDynElem);
            if (root->hasPoolSpace(bytes)) {
                list->attach(scnImN4PoolAlloc(root, bytes), cnt);
            } else {
                list->reserve(root->mParent->getGroupHandle(), cnt);
            }
            for (u32 k = 0; k < cnt; k++) {
                this->buildElem(list, ids[k]);
            }

            if (list->size() != 0) {
                kept[keptCount] = list;
                keptCount++;
            } else {
                list->clear();
            }
            // The whole consumed run counts as one step.
            i += cnt;
        }
        i++;
    }

    if (keptCount != 0) {
        this->buf08.reserve(root->mParent->getGroupHandle(), keptCount);
        for (u32 k = 0; k < keptCount; k++) {
            this->buf08.push_back(kept[k]);
        }
    }

    // Resolve every distance link to the element whose id it names.
    if (this->buf08.size() != 0) {
        root->flags7A4 |= 0x8;
        for (CMdlDynList** it = this->buf08.begin(); it != this->buf08.end(); it++) {
            for (CMdlDynElem* e = (*it)->begin(); e != (*it)->end(); e++) {
                for (CMdlDynLink* rec = e->bufA0.begin(); rec != e->bufA0.end();
                     rec++) {
                    // Retail assigns the id instead of comparing it, so the
                    // first element of the first chain takes it.
                    CMdlDynElem* found = NULL;
                    for (CMdlDynList** it2 = this->buf08.begin();
                         it2 != this->buf08.end(); it2++) {
                        for (CMdlDynElem* e2 = (*it2)->begin(); e2 != (*it2)->end();
                             e2++) {
                            if ((e2->field_0x0 = rec->id) != 0) {
                                found = e2;
                                goto done;
                            }
                        }
                    }
                done:
                    rec->target = found;
                }
            }
        }
    }

    this->field_0x4->markTree100000(0);
    for (CMdlDynList** it = this->buf08.begin(); it != this->buf08.end(); it++) {
        CMdlDynList* L = *it;
        for (u32 e = 0; e < L->size(); e++) {
            (*L)[e].field_0x8C |= 0x40;
        }
    }
}
// Out-of-line copy of nw4r::g3d::ResNode::GetID.
u32 CMdlDynHolder::GetShapeKind() const {
    return reinterpret_cast<const nw4r::g3d::ResNode*>(this)->GetID();
}

// Out-of-line copy of nw4r::g3d::ResNode::GetParentNode.
u8* CMdlDynHolder::ResolveSubData() {
    return (u8*)reinterpret_cast<nw4r::g3d::ResNode*>(this)->GetParentNode().ptr();
}



// ===== Dissolved monolibdata2 (blob surgery) data owned by this TU =====
// [.sdata] 0x80663CB0-0x80663CD0 (32B): RTTI locator + "ref" param strings.
// The first two "ref" strings are ResNode::ref()'s __FUNCTION__ (emitted by
// the compiler); the rest are still hand-placed.
extern char sRefParamString[4] = { 'r','e','f',0 };
extern char sRefStrMdlDyn[4] = { 'r','e','f',0 };
extern char sMdlDynamicsRefStr[4] = { 'r','e','f',0 };
