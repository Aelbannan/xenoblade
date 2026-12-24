#pragma once

#include <types.h>
#include "libs/monolib/src/scn/CScn_80496B0C.hpp"
#include <revolution/MEM.h>
#include <nw4r/math.h>
#include "libs/monolib/src/scn/CScnItemModel.hpp"
#include "libs/monolib/src/scn/CMdlAnmEye.hpp"
#include "libs/monolib/src/scn/CMdlMouth.hpp"
#include "libs/monolib/src/scn/CMdlAnmUV.hpp"
#include "monolib/scn/code_804BF59C.hpp"  // CScnEnvLgtData + ScnEnvLgt_ApplyFalloff
#include "monolib/scn/CMdlDynamics.hpp"
#include "monolib/scn/CMdlMaterial.hpp"
#include "libs/monolib/src/scn/IScnPolyShadow.hpp"
#include "libs/monolib/src/scn/CScnEffectActNw4r.hpp"
#include <monolib/scn/CScn.hpp>
#include <nw4r/g3d/g3d_calcworld.h>
#include <nw4r/g3d/g3d_scnobj.h>
#include <nw4r/g3d/g3d_scnmdlsmpl.h>
#include <nw4r/g3d/g3d_scnmdl.h>
#include <nw4r/g3d/g3d_anmscn.h>
#include <nw4r/g3d/g3d_anmclr.h>
#include <nw4r/g3d/g3d_anmtexsrt.h>
#include <nw4r/g3d/g3d_anmtexpat.h>

class CScnVirtualLight;  // full definition in CScnVirtualLight.hpp (scnVlUpdate arg)
struct CScnEnvLgtCtrlResList;  // env-controller list owner (CScnEnvLgtCtrl.hpp)
class CMdlLook;

// nw4r g3d types used as pointers only here (complete definitions are pulled
// in by the .cpp where members are dereferenced).
namespace nw4r {
namespace g3d {
class ScnObj;
class ScnGroup;
class ScnMdlExpand;
class ResTev;
struct ResMdlData;
}
} // namespace nw4r

// Forward declarations for cross-TU callees (defined in CScnRootNw4r.cpp;
// only the call-site types are needed here).
#include "monolib/scn/CScnRootNw4r.hpp"
#include "monolib/scn/CScnNw4r.hpp"
class CScn;
class CScnItemModelNw4r;

// 0x20-byte shadow-node entry at CScnItemModelNw4r+0x17DC (two entries;
// scnImN4SetShadowNd fills/clears one from a named resource node).
struct CScnItemModelNw4rShadowNode {
    ml::CVec3 vecA;     // +0x00 (zeroed when set)
    ml::CVec3 vecB;     // +0x0C (zeroed when set)
    u16 field_0x18;     // +0x18 (set to 0xA)
    u16 field_0x1A;     // +0x1A (set to 0x5A)
    s16 id;             // +0x1C (resource node id, -1 = free)
    u16 field_0x1E;     // +0x1E flags (1: start again at the node; cleared when set)

    // Stores the two step rates as percentages (read back as 0.01f * rate).
    // Out of line in retail: dead-stripped after being auto-inlined into
    // scnImN4StampShadNd, but its 100.0f keeps its .sdata2 slot right after
    // the ctor's constants.
    void setRates(f32 rateA, f32 rateB);
};

// The g3d callback interfaces are private bases: retail's RTTI base list
// (after the vtable) names only CScnItemModel and CScnItem.
class CScnItemModelNw4r : public CScnItemModel,
                          nw4r::g3d::ICalcWorldCallback,
                          nw4r::g3d::IScnObjCallback {
public:
    CScnItemModelNw4r(CScn* pParent, nw4r::g3d::ResMdl mdl, nw4r::g3d::ResFileData* resFileData,
                      u32 param, u32 flags);
    virtual ~CScnItemModelNw4r();

    // CScnItem / CScnItemModel slots (retail vtable order).
    virtual void update();                                          // 0x0C
    virtual void apply();                                           // 0x14
    virtual const char* getName();                                  // 0x18
    virtual u32 vfunc20();                                          // 0x20
    virtual const char* vfunc24(u32 index) const;                   // 0x24
    virtual void vfunc28(const char* name, u32 flag);               // 0x28
    virtual int vfunc2C(const char* name);                          // 0x2C
    virtual void vfunc30(u32 index, u32 value);                     // 0x30
    virtual int vfunc34(u32 index);                                 // 0x34
    virtual int vfunc38(const char* name) const;                    // 0x38
    virtual nw4r::math::MTX34* vfunc3C(const char* name);           // 0x3C
    virtual nw4r::math::MTX34* vfunc40(u32 index);                  // 0x40
    virtual int vfunc44(const char* name) const;                    // 0x44
    virtual void vfunc48(float f);                                  // 0x48
    virtual void vfunc50(u32 mode);                                 // 0x50
    virtual int vfunc54();                                          // 0x54
    virtual void vfunc58(int mode, int reset);                                       // 0x58
    virtual void vfunc5C(f32 val);                                       // 0x5C
    virtual u32 vfunc60();                                          // 0x60
    virtual void vfunc64(u32 param);                                // 0x64
    virtual int vfunc68();                                          // 0x68
    virtual void vfunc6C(const ml::CVec3* target);                  // 0x6C
    virtual void vfunc70(f32 a, f32 b);                             // 0x70
    virtual u32 vfunc74();                                          // 0x74
    virtual void vfunc78(CScnItemModel* parent);                    // 0x78
    virtual void vfunc7C();                                         // 0x7C
    virtual void vfunc80(u32 enable);                               // 0x80
    virtual void vfunc84(u32 enable);                               // 0x84
    virtual void vfunc88(int enable);                               // 0x88
    virtual void vfunc8C(const f32* rgb);                           // 0x8C
    virtual int vfunc90(const f32* rgb, s32 lightSet);              // 0x90
    virtual void vfunc94(const ml::CVec3* color);                   // 0x94
    virtual void vfunc98();                                         // 0x98
    virtual void vfunc9C(u32 defaultMode, u32 keepState);                       // 0x9C
    virtual void vfuncA0();                                         // 0xA0
    virtual void vfuncA4(u32 param);                                // 0xA4
    virtual IEffectAct* vfuncA8();                                  // 0xA8
    virtual int vfuncAC(CScnItemModel* node);                       // 0xAC
    virtual int vfuncB0(CScnItemModel* node);                       // 0xB0
    virtual void vfuncB4(u32 enable);                               // 0xB4
    virtual void vfuncB8();                                         // 0xB8
    virtual int vfuncC0(CScnItemModel* other, u32 priority, const ml::CMat34* mtx);   // 0xC0
    virtual int vfuncC4(CScnItemModel* other, const char* name, const ml::CMat34* mtx); // 0xC4
    virtual int vfuncC8(CScnItemModel* other);                      // 0xC8
    virtual void vfuncCC();                                         // 0xCC
    virtual void vfuncD0();                                         // 0xD0
    virtual void vfuncD4(CScnItemModel* parent);                    // 0xD4
    virtual void vfuncD8(CScnItemModel* node);                      // 0xD8

    // nw4r::g3d::ICalcWorldCallback (chr pose, look feed, world-mtx sync).
    virtual void ExecCallbackA(nw4r::g3d::ChrAnmResult* pResult, nw4r::g3d::ResMdl mdl,
                               nw4r::g3d::FuncObjCalcWorld* pFuncObj);
    virtual void ExecCallbackB(nw4r::g3d::WorldMtxManip* pManip, nw4r::g3d::ResMdl mdl,
                               nw4r::g3d::FuncObjCalcWorld* pFuncObj);
    virtual void ExecCallbackC(nw4r::math::MTX34* pMtxArray, nw4r::g3d::ResMdl mdl,
                               nw4r::g3d::FuncObjCalcWorld* pFuncObj);
    // nw4r::g3d::IScnObjCallback (bounds refresh, light-env hooks).
    virtual void ExecCallback_CALC_WORLD(nw4r::g3d::ScnObj::Timing timing,
                                         nw4r::g3d::ScnObj* pObj, u32 param, void* pInfo);
    virtual void ExecCallback_DRAW_OPA(nw4r::g3d::ScnObj::Timing timing,
                                       nw4r::g3d::ScnObj* pObj, u32 param, void* pInfo);
    virtual void ExecCallback_DRAW_XLU(nw4r::g3d::ScnObj::Timing timing,
                                       nw4r::g3d::ScnObj* pObj, u32 param, void* pInfo);

    nw4r::g3d::ResMdl getResMdl() const { return field_0x146C; }

    // Non-virtual helpers defined in CScnItemModelNw4r.cpp.
    void syncCamHookup();                                     // inline (retail Func80487EE0 tail)
    void scanUserData();
    void updateShadowMtx(nw4r::math::MTX34* worldMtxBase);
    void updateShadowPos();
    void updateBoundFromBox();
    void updateCulled();

    // 0x1464 ICalcWorldCallback vptr, 0x1468 IScnObjCallback vptr.
    /* 0x146C */ nw4r::g3d::ResMdl field_0x146C; // model resource data (name at +0x48)
    /* 0x1470 */ nw4r::g3d::ScnGroup* field_0x1470;  // parent scene group (Remove children by vfuncCC)
    /* 0x1474 */ nw4r::g3d::ScnGroup* field_0x1474;  // scene group receiving inserted scene objects (Insert)
    /* 0x1478 */ nw4r::g3d::ScnGroup* field_0x1478;  // second scene group (Insert at Size by vfuncB0)
    /* 0x147C */ nw4r::g3d::ScnMdl* field_0x147C;    // g3d scene model (ScnMdl::Construct)
    /* 0x1480 */ nw4r::g3d::ScnMdlExpand* field_0x1480;  // expand group (ScnMdlExpand::Construct)
    /* 0x1484 */ nw4r::g3d::AnmScnRes* field_0x1484;       // scene animation (set on / removed from the ScnRoot)
    /* 0x1488 */ nw4r::g3d::AnmObjTexSrtRes* field_0x1488; // tex-srt animation bound to the ScnMdl
    /* 0x148C */ nw4r::g3d::AnmObjTexPatRes* field_0x148C; // tex-pattern animation bound to the ScnMdl
    /* 0x1490 */ nw4r::g3d::AnmObjMatClrRes* field_0x1490; // material-colour animation bound to the ScnMdl
    /* 0x1494 */ nw4r::math::MTX34** field_0x1494;   // pairs (parent node matrix, own node matrix), pool or heap
    /* 0x1498 */ nw4r::math::MTX34** field_0x1498;   // the same for the coupled model
    /* 0x149C */ u16 field_0x149C;                    // cleared by the ctor
    /* 0x149E */ u16 field_0x149E;                    // u16 flag cleared by vfuncB8
    /* 0x14A0 */ u32 field_0x14A0;                    // node index compared by ExecCallbackA
    /* 0x14A4 */ u8 _pad_0x14A4[0x4];                 // to 0x14A8
    /* 0x14A8 */ u32 field_0x14A8;                    // link id (-1 = unlinked, vfuncC8)
    /* 0x14AC */ ml::CMat34* field_0x14AC;   // bound node's world matrix (ScnMdl world-mtx array)
    /* 0x14B0 */ nw4r::math::MTX34* field_0x14B0;   // parent node matrix written by vfuncC0
    /* 0x14B4 */ nw4r::math::VEC3 field_0x14B4;      // translate result (GetTranslate by ExecCallbackA)
    /* 0x14C0 */ IEffectAct* field_0x14C0;          // &mEffectAct (set after model build)
    /* 0x14C4 */ CScnEffectActNw4r mEffectAct;       // effect-act sub-object
    /* 0x1650 */ CScnMaruShadowNw4r mMaruShadow;     // round-shadow sub-object
    /* 0x16A4 */ MEMAllocatorFuncs mAllocFuncs;      // allocator funcs (scnImN4AllocFromBuf / scnImN4AllocFree)
    /* 0x16AC */ MEMAllocator allocator;             // nw4r MEMAllocator (funcs=&field_0x16A4, heap=0, heapParam1=this)
    /* 0x16BC */ f32 field_0x16BC;                   // fade latch (update state machine)
    /* 0x16C0 */ s16 field_0x16C0;                   // param u16 (ctor; -1 default -> 7)
    /* 0x16C2 */ u16 field_0x16C2;                   // u16 flag cleared by apply
    /* 0x16C4 */ u16 field_0x16C4;                   // frame counter (u16, advanced by ExecCallbackB)
    /* 0x16C8 */ CMdlMaterial mMaterial;             // material sub-object (0x38 bytes)
    /* 0x1700 */ CMdlMouth field_0x1700;             // mouth-animation sub-object
    /* 0x1730 */ CMdlAnmUV field_0x1730;             // UV-animation sub-object
    /* 0x1770 */ CMdlAnmEye field_0x1770;            // eye-anim state machine (0x30 bytes)
    /* 0x17A0 */ CMdlDynamics mDynamics;             // dynamics sub-object
    /* 0x17C8 */ CMdlLook* field_0x17C8;             // look-at controller (vfunc6C / vfunc70)
    /* 0x17CC */ resvector<u32> mFrameTbl; // frame-id table (released by the dtor)
    /* 0x17DC */ CScnItemModelNw4rShadowNode shadowNodes[2];  // 0x17DC..0x181C (shadow nodes, scnImN4SetShadowNd)
    // Push the act-data transform and scale into the g3d scene object.
    void pushXform();
    // Whether `size` more bytes fit in the pool.
    bool hasPoolSpace(u32 size) const;
    // Carves `size` bytes from the pool; null when they do not fit.
    void* allocPool(u32 size);
    // Material group cull toggle forwarded to mMaterial.
    void applyMatCull(int show, u32 subIdx);
};

// Cross-TU C-linkage placeholders (retail symbols are unmangled func_* names
// until symbol recovery renames them; keep the C linkage to match relocs).
namespace ml { struct CVec3; }
// Defined in monolib/src/scn/CMdlLook.cpp with C++ linkage.

// scnImN4CheckMat / scnImN4LinkGrpA cross-TU imports (defined in CMdlMaterial.cpp
// / CScnItemModel.cpp). extern "C" keeps the retail func_* names verbatim
// (MWCC mangles class-typed params). scnImN4SyncMatCol passes a zero-color vec
// and a mode flag as the trailing args; scnImN4CheckMat forwards its own
// (vec, flags) pair unchanged (retail emits no argument setup at that call).
// Model-link registration (defined in CScnItemModel.cpp; rejects an
// already-linked node). extern "C" keeps the retail func_* name verbatim.
// Chain-wide 1-arg query (defined in CScnItemModel.cpp; vtable-0x34 on the
// reference-list models).
// CMdlLook handle feed (defined in CMdlLook.cpp): (handle, model, frame,
// param).
// Defined in monolib/src/scn/CMdlLook.cpp with C++ linkage.

// Cross-TU imports used by scnImN4UnlinkChain / scnImN4SetNodeVis / scnImN4NotifyMat:
// model release (defined in CScn.cpp), chain-wide 2-arg notify (defined in
// CScnItemModel.cpp), material sub-object notify (defined in CMdlMaterial.cpp).

// Act-data base getter (walks the chain-last node, returns node+0x1F8;
// defined in CScnItemModel.cpp with the canonical void*(void*) ABI).
// Env-light propagation (defined in CScnItemModel.cpp): with a null env,
// self's own +0x31C env data is pushed to every linked model.
// Fade-distance refresh (defined in CScnItemModel.cpp).
// Eye-anim state setter (defined in CMdlAnmEye.cpp).
// Light-env init / clear (defined in CScnEnvLgtCtrl.cpp).

// Dynamics start/stop relays (CScnItemModelNw4r.cpp); DynStop forwards the
// caller's vector to MdlDyn_AddVecAll.
void scnImN4DynStart(CScnItemModelNw4r* model);
void scnImN4SetShadFlg(CScnItemModelNw4r* model);
void scnImN4DynStop(CScnItemModelNw4r* model, const ml::CVec3& offset);

// scnImN4Teardown cross-TU imports: anim sub-object teardown (defined in
// CScn_80496B0C.cpp), pool deregistration (CScnItemModel.cpp), CMdlDynamics
// release (CMdlDynamics.cpp), the scene root anm-scene removal (g3d_scnroot)
// and the +0x16C8 sub-object destructor fragment.

// CMdlDynamics world-matrix sync (defined in CMdlDynamics.cpp), called by
// scnImN4SyncShadow after the shadow-matrix copy pass.

// .sbss byte: one-shot allocator-path switch read/cleared by the ctor (the
// first constructed model uses the getScnRoot49C path, later ones
// getScnRoot44C). Owned by monolibdata2.o.
extern u8 gScnImN4AllocPathFlag;


// .sdata2 constants used by the ctor: 30.0f (radius flag threshold) and the
// 2^52 u32->double conversion magic.

// Node-name pointer (.sdata) the ctor resolves with ResMdl::GetResNode(PCc)
// for the +0x14A0 node index / frame-table setup.

// Cross-TU callees used by the flag-sync functions (scnImN4SyncVisFlg /
// scnImN4SyncCamFlg): bit-21/bit-8 flag setters (CScnItemModel.cpp) and the
// camera-hookup helpers (CScnRootNw4r.cpp).

// Reference-list notify (defined in CScnItemModel.cpp): vtable-0x28 on every
// live model in the 4-slot list and the +0x7C4 link.

// Anim sub-object helpers used by scnImN4PoseHook (defined in
// CScn_80496B0C.cpp / CMdlAnmUV.cpp / CMdlMouth.cpp).


// Fade refresh (defined in CScnItemModel.cpp).
// Handled-state queries (defined in CScnItemModel.cpp).
// Flag-bit setter for scnImN4UpdateVis (defined in CScnItemModel.cpp).
// Material fade apply (defined in CScnItemModel.cpp), scnImN4UpdateMatFade tail.
// CMdlDynamics per-frame refresh (defined in CMdlDynamics.cpp), scnImN4UpdateVis
// +0x17A0 hook.

// scnImN4ScanUserData searched user-data item name (.sdata pointer; the string it
// points to is .data). Loaded with lwz @sda21, passed to strcmp.

// Node-buffer setup / owner-memory helpers (defined in CScnItemModel.cpp /
// CScn.cpp): set the model's working param, resolve the owner's memory
// handle.
// Flag-bit setter for the ctor's effect-act registration (defined in
// CScnItemModel.cpp): syncs the +0x7A4 bit-30 flag to `param`.
// Node lookup by name (defined in CScnUtilNw4r.cpp; returns the model
// resource's ResNode).
// Adds a node id to the model's sorted frame table (CScnItemModelNw4r.cpp).
extern "C" void scnImN4AddFrameId(CScnItemModelNw4r* model, u32 value);
extern "C" nw4r::g3d::ResNode TexMan_FindNode_0AF4(CScnItemModelNw4r* model, const char* name);

// scnImN4LinkList2 / scnImN4SyncMatCol / scnImN4SetTevSwap / scnImN4CreateModel cross-TU
// imports (defined in CScnItemModel.cpp / CScn.cpp / CScnItemPool.cpp).



// CopiedMatAccess's retail "Ex" accessors are real members (declared in the
// shared g3d_scnmdl.h).

// scnImN4SyncMatCol's .sdata2 constant (the mode/color table is defined in
// CScnItemModelNw4r.cpp, first in its .data).

// scnImN4UpdateXform half-scale constant (.sdata2, 0.5f) used to halve the summed
// bounding-box extents before scaling by the model scale.

// nw4r FSqrt assert source-file + message (.data) used by scnImN4UpdateBounds's
// column-normalize Warning (retail file/line of the inlined FSqrt helper).

// Owner memory/nodelist lookup (defined in CScn.cpp): resolve the owner's
// node at `idx` (-1 = default). scnImN4UpdateXform calls vtable-0x20 on the
// result.
// Owner scale getter (defined in CScn.cpp), scnImN4UpdateShadowMtx fade scale input.

// scnImN4UpdateShadowMtx shadow-math constants (.sdata2).

// ===========================================================================
// Constructor cross-TU callees. extern "C" keeps the call-site reloc names
// verbatim.
// ===========================================================================

// Sub-object init hooks (retail unmangled fragment names): CMdlDynamics
// (MdlDyn_BuildLists), CMdlMaterial (setupFromModel / scanNodeUserData), CMdlMouth
// (MdlMouthBindModel), CMdlAnmUV (UVAnm_RegisterPairs), CMdlAnmEye (EyeAnm_RegisterMats),
// CMdlLook (buildMdlLookMatrices), CScnMaruShadowNw4r (MaruShadowBuildScaleTable),
// CScnEffectActNw4r (EffectActNw4rInitModel), anim sub-object (scn80496SetupChildren).

// Node-table helpers (defined in CScnUtilNw4r.cpp): count the non-degenerate
// nodes under a ResNode and collect their ids into a node-id list.
int TexMan_CountRootNodes(nw4r::g3d::ResNode node);
extern "C" void TexMan_CollectNodeIds(nw4r::g3d::ResNode node,
                              resvector<u32>* pList);



// Runtime throw helper (NMWException.h is not included; noreturn elides the
// __end__catch epilogue of the ctor's catch-all handler).
extern "C" __declspec(noreturn) void __throw(char* throwtype, void* location,
                                              void* dtor);
