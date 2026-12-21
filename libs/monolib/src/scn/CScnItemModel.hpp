#pragma once

class CScnItemAnim;

#include <types.h>
#include <monolib/scn/CScnItem.hpp>
#include "libs/monolib/src/scn/IScnPolyShadow.hpp"
#include "libs/monolib/src/scn/IEffectAct.hpp"
#include "libs/monolib/src/scn/CScn_80496B0C.hpp"
#include "monolib/math/CAttrTransform.hpp"
#include "monolib/scn/code_804BF59C.hpp"
#include <nw4r/g3d/res/g3d_resfile.h>


// Scene item pool (defined in CScnItemPool.cpp; only used opaquely here).
class CScnItemPool;

class CScnItemModel;

class CScnItemModelNw4r;

// Overlay view of the model reference-slot run at CScnItemModel+0x08. The
// slots[4] array lands at absolute offsets 0x7B4..0x7C0. simClearNodeRefs
// clears slots matching a node; retail folds the first two slots to direct
// offsets and keeps the self+8 base for the last two (0x7B4/0x7B8 offsets).
struct CScnItemModelRefs {
    u8 _00[0x7AC];               // 0x00..0x7AC
    CScnItemModel* slots[4];     // 0x7AC (abs 0x7B4) .. 0x7B8 (abs 0x7C0)
};

// Sub-object at CScnItemModel+0x824 (0x10 bytes): owns a MemManager-backed
// node-entry buffer (mEntries) guarded by an ownership sentinel (mCapacity ==
// 0xFFFFFFFF means the buffer is not owned). mCount is the buffer's element
// count (walked by simSyncBuf824Flags); mHeap is cleared on destroy. The dtor is
// defined in CScnItemModel.cpp right after the model ctor (retail
// 0x8048268C) and auto-inlined into ~CScnItemModel.
struct CScnItemModel824Entry {
    u16 field_0;  // 0x00
    u16 flags;    // 0x02
};

struct CScnItemModel824 {
    CScnItemModel824() : mEntries(0), mCount(0), mCapacity(-1) {}
    ~CScnItemModel824();

    CScnItemModel824Entry* mEntries; // 0x00 node-entry buffer (released when owned)
    u32 mCount;                      // 0x04 entries in use
    u32 mHeap;                       // 0x08 heap handle of an allocated buffer
    u32 mCapacity;                   // 0x0C capacity (0xFFFFFFFF = buffer not owned)
};

// 4-byte buffer element owned by CScnItemModel824; simSyncBuf824Flags toggles
// the u16 flag at offset 2.
// 12-byte block at CScnItemModel+0x76C (inside mEnvLight): an 8-byte value
// pair plus a 4-byte tail, copied by the 0x94 slot (u64-pair + u32-tail).
struct CScnItemModelBlock76C {
    u64 pair;   // 0x76C..0x774
    u32 tail;   // 0x774..0x778
};


/**
 * CScnItemModel - scene model item (kind 1): the common base of the nw4r
 * model items. Vtable __vt__13CScnItemModel (0xDC bytes, emitted in
 * CScnItemModel.cpp: ~CScnItemModel is the key function).
 *
 * Slot map (retail order; names are still slot placeholders where no
 * behaviour name is known):
 *  - 0x08 dtor, 0x0C update (act-distance refresh), 0x10/0x14 CScnItem
 *    defaults, 0x18 getName (pure), 0x1C getResData (mResFileData).
 *  - Pure: 0x20, 0x24, 0x38-0x44, 0x58-0x74, 0xA0-0xA8, 0xB8.
 *  - Inline (weak copies emitted at the end of this TU, in reverse slot
 *    order): 0x1C, 0x54, 0x7C, 0xBC, 0xC0.
 *  - 0x78, 0xC4 and 0xC8 are trivial bodies whose retail copies live in
 *    kyoshin TUs (CREvtModelObj.cpp / CModelDisp.cpp, mid-text). They are
 *    declared out-of-line here and defined at those retail positions.
 */
class CScnItemModel : public CScnItem {
public:
    CScnItemModel(CScn* pParent, nw4r::g3d::ResFileData* resData);
    virtual ~CScnItemModel();                                    // 0x08

    virtual void update();                                       // 0x0C
    virtual void* getResData() { return mResFileData; }          // 0x1C
    virtual u32 vfunc20() = 0;                 // 0x20 Nw4r: node-table count
    virtual const char* vfunc24(u32 index) const = 0; // 0x24 Nw4r: node name by index
    virtual void vfunc28(const char* name, u32 flag);  // 0x28 set node hidden by name, propagated down the chain
    virtual int vfunc2C(const char* name); // 0x2C hidden-by-name probe, propagated (Nw4r: scnImN4GetHidByNm)
    virtual void vfunc30(u32 a, u32 b);  // 0x30 (2-arg notify, propagated down the chain)
    virtual int vfunc34(u32 param);      // 0x34 (1-arg probe, non-zero = handled)
    virtual int vfunc38(const char* name) const = 0;    // 0x38 Nw4r: node id by name
    virtual nw4r::math::MTX34* vfunc3C(const char* name) = 0;  // 0x3C Nw4r: scnImN4MtxByName (named node mtx)
    virtual nw4r::math::MTX34* vfunc40(u32 index) = 0;  // 0x40 Nw4r: node mtx by index
    virtual int vfunc44(const char* name) const = 0;    // 0x44 Nw4r: node id by name (const)
    virtual void vfunc48(float f);       // 0x48 store rate 0x858 and propagate
    virtual float vfunc4C();             // 0x4C rate 0x858
    virtual void vfunc50(u32 a);         // 0x50 no-op default
    virtual int vfunc54() { return 0; }  // 0x54
    virtual void vfunc58(int mode, int reset) = 0;
    virtual void vfunc5C(f32 val) = 0;
    virtual u32 vfunc60() = 0;           // 0x60 Nw4r: mouth state word
    virtual void vfunc64(u32 a) = 0;     // 0x64 (1-arg notify, see simAttachModel)
    virtual int vfunc68() = 0;           // 0x68 Nw4r: eye-anim state (CMdlAnmEye value2C)
    virtual void vfunc6C(const ml::CVec3* target) = 0; // 0x6C Nw4r: CMdlLook target
    virtual void vfunc70(f32 a, f32 b) = 0;            // 0x70 Nw4r: CMdlLook angles
    virtual u32 vfunc74() = 0;           // 0x74 Nw4r: has attached model
    virtual void vfunc78(CScnItemModel* parent);  // 0x78 bind parent model; no-op default (CfRes model sync)
    virtual void vfunc7C() {}            // 0x7C
    virtual void vfunc80(u32 enable);    // 0x80 flag 0x100 at 0x7A8
    virtual void vfunc84(u32 enable);    // 0x84 flag 0x200000 at 0x7A4
    virtual void vfunc88(int enable);    // 0x88 flag 0x8000000 at 0x7A4
    virtual void vfunc8C(const f32* rgb); // 0x8C ambient colour, propagated down the chain
    virtual int vfunc90(const f32* rgb, s32 lightSet); // 0x90 per-light-set ambient colour, propagated
    virtual void vfunc94(const CScnItemModelBlock76C* src);  // 0x94 copy the env-light block, propagated down the chain
    virtual void vfunc98();              // 0x98 ready notify, propagated (Nw4r: scnImN4OnMatAct)
    virtual void vfunc9C(u32 defaultMode, u32 keepState);  // 0x9C (2-arg notify, propagated down the chain)
    virtual void vfuncA0() = 0;          // 0xA0 Nw4r: scnImN4ResetAnims (post-attach notify)
    virtual void vfuncA4(u32 a) = 0;     // 0xA4 (1-arg notify, see simSetFlag2OnTree)
    virtual IEffectAct* vfuncA8() = 0;   // 0xA8 effect-act table (Nw4r: &mEffectAct)
    virtual int vfuncAC(CScnItemModel* node);  // 0xAC link node into the 0x7B4 slot list
    virtual int vfuncB0(CScnItemModel* node);  // 0xB0 link node at 0x7C4
    virtual void vfuncB4(u32 a);         // 0xB4 (1-arg notify, propagated down the chain)
    virtual void vfuncB8() = 0;
    virtual int vfuncBC() { return 1; }  // 0xBC
    // 0xC0 link a model into the second slot list at a priority (Nw4r: scnImN4LinkList2)
    virtual int vfuncC0(CScnItemModel* other, u32 priority, const ml::CMat34* mtx) { return 0; }
    // 0xC4 link a model at a named node (Nw4r: scnImN4FwdByName); returns 0
    virtual int vfuncC4(CScnItemModel* other, const char* name, const ml::CMat34* mtx);
    virtual int vfuncC8(CScnItemModel* other);  // 0xC8 unlink a model (returns 0)
    virtual void vfuncCC();              // 0xCC remove self from the parent pool's references
    virtual void vfuncD0();              // 0xD0 fade-chain refresh
    virtual void vfuncD4(CScnItemModel* parent);  // 0xD4 slot-list link notify (called on the node)
    virtual void vfuncD8(CScnItemModel* node);    // 0xD8 model-link notify

    // Same-arity caller aliases (non-virtual inline): MWCC inlines into the
    // identical virtual dispatch. Used by CfObjectModel.cpp so call sites
    // spell behavior / retail func ids, not vfunc pads.
    const char* getModelNameStr() { return getName(); }          // +0x18
    int attachModelParent(u32 param) { return vfunc2C((const char*)param); } // +0x2C
    void* getNamedNodeMtx(const char* name) { return vfunc3C(name); } // +0x3C
    void setModelFloatRate(float f) { vfunc48(f); }             // +0x48
    void setLookTarget(const ml::CVec3* target) { vfunc6C(target); } // +0x6C
    int probeModelVec(const f32* rgb, s32 lightSet) { return vfunc90(rgb, lightSet); } // +0x90
    void notifyModelReady() { vfunc98(); }                      // +0x98
    void notifyModelAttached() { vfuncA0(); }                   // +0xA0
    IEffectAct* getEffectActOwner() { return vfuncA8(); }       // +0xA8

    // Leaf / chain walkers (CScnItemModel.cpp): descend the 0x7C4 / 0x7C8
    // link chain to the leaf model and query or update it.
    u32 QueryLeafAnim();
    u32 GetLeafFlagBit9();
    int SyncBuf824Flags(u32 param);
    float GetLeafAnimDist3();
    u32 GetLeafAnimStatus();
    void PropagateEnvLgt(CScnEnvLgtData* param);
    void ClearNodeRefs(CScnItemModel* node);
    void SetFlag2000000(u32 enable);
    void SetFlag1MTree(u32 enable);

    CScn80496B0C mChrAnim;         // 0x0C..0x1F8 chr-anim binding root (scn80496* helpers)
    ml::CAttrTransform mTransform; // 0x1F8..0x2DC (act-data base returned by simGetLeafActData)
    f32 value2DC;                  // 0x2DC
    f32 value2E0;                  // 0x2E0
    f32 value2E4;                  // 0x2E4
    f32 value2E8;                  // 0x2E8 (value7AC * mScale.x, see update)
    f32 value2EC;                  // 0x2EC
    f32 value2F0;                  // 0x2F0
    f32 value2F4;                  // 0x2F4
    f32 value2F8;                  // 0x2F8
    f32 value2FC;                  // 0x2FC
    f32 value300;                  // 0x300
    ml::CVec3 mScale;              // 0x304
    ml::CVec3 mPos;                // 0x310 (translation; vfuncD0 refreshes it)
    CScnEnvLgtData mEnvLight;      // 0x31C..0x7A4 light environment
    u32 flags7A4;                  // 0x7A4
    u32 flags7A8;                  // 0x7A8
    f32 value7AC;                  // 0x7AC
    f32 value7B0;                  // 0x7B0
    CScnItemModel* slots7B4[4];    // 0x7B4..0x7C4 (reference list, iterated by simNotifyVfunc28/98/84C84)
    CScnItemModel* field_0x7C4;    // 0x7C4
    CScnItemModel* field_0x7C8;    // 0x7C8
    ml::CVec3 mDeltaTrans;         // 0x7CC per-frame root translation (scn80496RefreshTRS)
    ml::CVec3 mDeltaRot;           // 0x7D8 per-frame root rotation (scn80496RefreshTRS)
    nw4r::g3d::ResFileData* mResFileData; // 0x7E4 - the .brres this model was built from
    u32 value7E8;                  // 0x7E8
    IScnPolyShadow* mPolyShadow;   // 0x7EC shadow (CScnItemModelNw4r::vfunc50 points it at mMaruShadow)
    u32 field_0x7F0[0xC];          // 0x7F0..0x820
    int count820;                  // 0x820 (signed: retail cmpw/cmpwi compares)
    CScnItemModel824 member824;    // 0x824..0x834 (buffer holder)
    CScnItemModel* slots834[4];    // 0x834..0x844 (second reference list, iterated by simNotifyReadyTree)
    nw4r::math::MTX34* field_844[4]; // 0x844..0x854 per-slot parent node matrices (parallel to slots834)
    u32 field_854;                 // 0x854
    f32 value858;                  // 0x858
    u32 field_85C;                 // 0x85C
    u32 field_860;                 // 0x860 bytes carved from pool
    u8 pool[0xC00];                // 0x864..0x1464 node-table pool (Nw4r carves node tables from it)
};

// Opaque light-environment sub-object at CScnItemModel+0x31C (inside the
// act-data region). Its destructor (__dt__804BF6F4) is defined in
// code_804BF59C.cpp; this TU only needs a typed handle to destroy it.
struct CScnItemModelEnvLight {
    u8 data[0x420]; /* 0x00 */
};

// Cross-TU imports (retail C-ABI free functions defined in
// CScn_80496B0C.cpp). extern "C" keeps the call reloc names verbatim
// (reloc-site gate; MWCC would otherwise mangle C++ linkage names).

// Model factories. The CScnItemModel TU forwards to the Nw4r creators
// (defined in CScnItemModelNw4r.cpp): BuildByIdx builds model `index` of the
// ResFile with draw `param` and model `flags` (bit 0 = enable); CreateModel
// builds model 0 with fixed flags 0x11.
CScnItemModelNw4r* scnImN4BuildByIdx(CScn* scene, nw4r::g3d::ResFileData* resFileData, u32 param,
                                     u32 enable, int index, u32 flags);
CScnItemModelNw4r* scnImN4CreateModel(CScn* scene, nw4r::g3d::ResFileData* resFileData, u32 param);
// Shadow-node helpers (CScnItemModelNw4r.cpp): set / stamp the shadow node named `name`.
void scnImN4SetShadowNd(CScnItemModelNw4r* model, const char* name, u32 enable);
void scnImN4StampShadNd(CScnItemModelNw4r* model, const char* name, f32 scaleA, f32 scaleB);
// Attach / couple a sub-model built from `data` to `itemModel` (CScnItemModel.cpp).
extern "C" u32 simAttachModel(CScnItemModel* itemModel, nw4r::g3d::ResFileData* data);
extern "C" u32 simBindChrAnim(CScnItemModel* itemModel, CScnItemAnim* anim, int index, u32 c,
                              s32 f, u32 g, u32 h);
extern "C" u32 simBindChrAnimChain(CScnItemModel* itemModel, CScnItemAnim* anim, int index,
                                   u32 c, s32 f);
u32 simCoupleModel(CScnItemModel* itemModel, nw4r::g3d::ResFileData* data);

ml::CAttrTransform* simGetLeafActData(CScnItemModel* object);

// Pool broadcasts (CScnItemPool::forEachSetLeafAnimTag / forEachClearNodeRefs):
// drop the bindings of a dying anim item / the references to a dying model.
void simSetLeafAnimTag(CScnItemModel* itemModel, CScnItemAnim* tag);

// CScnItemModel helpers still known only by their retail placeholder names
// (plain C symbols; defined in CScnItemModel.cpp). One declaration for every
// caller.
extern "C" {
void simSetFlag1Tree(CScnItemModel* self, u32 enable);
void simPushWordToBuf(CScnItemModel* self, u32 value);
void simRemoveWordFromBuf(CScnItemModel* self, u32 value);
void simSetFlag2OnTree(CScnItemModel* self, u32 enable);
void simSetLeafDist7B0(CScnItemModel* self, f32 value);
f32 simGetLeafDist7B0(CScnItemModel* self);
float simGetLeafAnimDist(CScnItemModel* itemModel);
float simGetLeafAnimDist2(CScnItemModel* itemModel);
void simRefreshFlag8(CScnItemModel* itemModel, float value);
f32 simGetLeafAnimDist4(CScnItemModel* itemModel);
bool simRefreshFadeDist(CScnItemModel* itemModel);
bool simRefreshFadeDist2(CScnItemModel* itemModel);
void simSetValue7E8(CScnItemModel* itemModel, u32 val);
}

// View of the act-data region at CScnItemModel+0x1F8 (0x5AC bytes) as the
// CScnItemModelNw4r overlay still sees it (until it derives from
// CScnItemModel). Only cast into, never constructed.
struct CScnItemModelActData {
    ml::CAttrTransform transform;     // 0x1F8..0x2DC
    f32 f2DC[3];                     // 0x2DC..0x2E8
    f32 value2E8;                    // 0x2E8
    f32 f2EC[6];                     // 0x2EC..0x304
    f32 value304;                    // 0x304
    f32 f308[5];                     // 0x308..0x31C
    CScnItemModelEnvLight envLight;  // 0x31C..0x73C (destroyed by the model dtor)
    u8 _73C[0x68];                   // 0x73C..0x7A4
};

// EU TV-format float constants (.sdata2). const: MWCC hoists/schedules the
// sdata2 loads like retail (MWCC_CASES §174-184); a plain extern float
// forces reloads per use and can swap the assigned FPRs.

