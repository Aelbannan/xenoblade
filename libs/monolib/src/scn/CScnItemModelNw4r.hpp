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
class CScnRootNw4r;
struct CScnCamLayout;
class CScn;
class CScnItemModelNw4r;

// Opaque sub-object at CScnItemModelNw4r+0x16C8 (the CMdlMaterial instance,
// 0x38 bytes; see CMdlMaterial.hpp). Kept opaque so the virtual-dtor member
// type does not drag dtor/vtable codegen into this TU.
struct CScnItemModelNw4rSub16C8 {
    u8 data[0x38];
};

// 12-byte block at CScnItemModelNw4r+0x76C: an 8-byte value pair plus a
// 4-byte tail. scnImN4CopyBlk76C copies it as u64-pair + u32-tail (OSLaunch
// titleId pattern: loads w0,w1 then stores w1(+4),w0(+0)).
struct CScnItemModelNw4rBlock76C {
    u64 pair;   // 0x76C..0x774
    u32 tail;   // 0x774..0x778
};

// Frame-output slot written by scnImN4FeedLook: a u16 value at +6 (the
// current frame-table entry, fed to the CMdlLook handle). Only the +6
// member is known.
struct CScnItemModelNw4rFrameOut {
    u8 _00[0x6];
    u16 field_6;   // 0x06
};

// Owner/scene-object handle (prefix mirrors CScnItemModelOwner's layout).
// +0x5C is the virtual-light object fed by scnImN4UpdateBounds (scnVlUpdate
// arg); +0x7C is the light-env handle read by scnImN4LgtModeSw; +0x8C is the
// scene-root handle passed to the camera-hookup helpers RootNw4r_DetachCamChild /
// RootNw4r_AttachCamOne by scnImN4SyncVisFlg / scnImN4SyncCamFlg.
struct CScnItemModelNw4rOwner {
    u8 _00[0x5C];                   // 0x00..0x5C
    CScnVirtualLight* field_0x5C;   // 0x5C (scnVlUpdate arg, scnImN4UpdateBounds)
    u8 _60[0x18];                   // 0x60..0x78
    u8* field_0x78;                 // 0x78 (fog manager, FogManCopyFogParams arg in the ctor)
    CScnEnvLgtCtrlResList* field_7C;  // 0x7C (env-controller list owner, scnImN4LgtModeSw)
    u8 _80[0x4];                    // 0x80..0x84
    // Fade-control sub-object at +0x84 (f32 fade value at +8, read by
    // scnImN4UpdateVis's fade state machine).
    struct {
        u8 _00[0x8];
        f32 value8;   // +0x08
    }* field_0x84;                  // 0x84
    u8 _88[0x4];                    // 0x88..0x8C
    CScnRootNw4r* field_0x8C;       // 0x8C (scene root, RootNw4r_DetachCamChild arg)
    u8 _90[0x24];                   // 0x90..0xB4
    u8* field_0xB4;                 // 0xB4 (distance-check object, scnImN4UpdateXform)
    u8 _B8[0x32C];                  // 0xB8..0x3E4
    u8 field_0x3E4;                 // 0x3E4 (busy flag read by scnImN4UnlinkOth)
};

// Opaque env-light sub-object at CScnItemModelNw4r+0x31C (0x420 bytes; the
// real type is CScnItemModelEnvLight from CScnItemModel.hpp). The busy byte
// at abs 0x3E4 is read by scnImN4CreateModel before building a new model.
struct CScnItemModelNw4rEnvLight {
    u8 data[0xC8];              // 0x31C..0x3E4
    u8 field_0x3E4;             // abs 0x3E4 (busy flag, scnImN4CreateModel)
    u8 data2[0xC7];             // 0x3E5..0x4AC
    u32 field_0x4AC;            // abs 0x4AC (scnImN4GetWord4AC)
    u8 data3[0x28C];            // 0x4B0..0x73C
};

// Scale-source object at CScnItemModelNw4r+0x14AC: a 4x3 matrix view.
// +0x00 is a Vec (PSVECMag input in scnImN4UpdateBounds); the translation column
// at +0xC / +0x1C / +0x2C is copied to the +0x310 triple by scnImN4SyncScale
// and to the +0x2DC bounding vec by scnImN4UpdateBounds. The whole first 0x30
// bytes are copied into the act-data mMtx1 by scnImN4UpdateBounds.
struct CScnItemModelNw4r14AC {
    nw4r::math::VEC3 vec0;  // +0x00 (PSVECMag input, scnImN4UpdateBounds)
    f32 f0xC;    // 0x0C
    u8 _10[0xC];
    f32 f0x1C;   // 0x1C
    u8 _20[0xC];
    f32 f0x2C;   // 0x2C
};

// Opaque view of the g3d scene object's scale slot (ScnObj is 0xDC bytes;
// ScnLeaf::mScale lands at +0xDC). scnImN4PushXform calls SetMtx through the
// real ScnObj type and writes the scale through this view.
struct CScnItemModelNw4rScnScale {
    u8 _00[0xDC];
    f32 mScale[3];   // 0xDC..0xE8
};

// Opaque view of the g3d scene model's per-node world-matrix array slot
// (ScnMdlSimple::mpWorldMtxArray lands at +0xEC). scnImN4MtxByIdx /
// scnImN4MtxByName index it by the node's mtxID (stride 0x30 = sizeof MTX34).
struct CScnItemModelNw4rScnMdlView {
    u8 _00[0xEC];
    nw4r::math::MTX34* mpWorldMtxArray;   // 0xEC
};

// Virtual-dispatch view for the vtable-0x74 slot of the model's primary
// vtable (declared virtual N lands at 8+4*N, so v27 -> 0x74). Used by
// scnImN4PoseHook to query the model's own "handled" state; the real virtual
// is CScnItemModel::vfunc74 (declared void in the shared header, so a local
// int-returning view is required for the call-site test).
struct CScnItemModelNw4rV74 {
    virtual void v00() = 0;
    virtual void v01() = 0;
    virtual void v02() = 0;
    virtual void v03() = 0;
    virtual void v04() = 0;
    virtual void v05() = 0;
    virtual void v06() = 0;
    virtual void v07() = 0;
    virtual void v08() = 0;
    virtual void v09() = 0;
    virtual void v10() = 0;
    virtual void v11() = 0;
    virtual void v12() = 0;
    virtual void v13() = 0;
    virtual void v14() = 0;
    virtual void v15() = 0;
    virtual void v16() = 0;
    virtual void v17() = 0;
    virtual void v18() = 0;
    virtual void v19() = 0;
    virtual void v20() = 0;
    virtual void v21() = 0;
    virtual void v22() = 0;
    virtual void v23() = 0;
    virtual void v24() = 0;
    virtual void v25() = 0;
    virtual void v26() = 0;
    virtual int v27() = 0;   // vtable 0x74
};

// Virtual-dispatch views for the anim-object handles at +0x1484 / +0x1488 /
// +0x148C: vtable-0x24 (f32 arg) on the +0x1484 handle and vtable-0x28 on
// the +0x1488/+0x148C handles, used by scnImN4UpdateVis's fade push.
struct CScnItemModelNw4rAnimV24 {
    virtual void v00() = 0;
    virtual void v01() = 0;
    virtual void v02() = 0;
    virtual void v03() = 0;
    virtual void v04() = 0;
    virtual void v05() = 0;
    virtual void v06() = 0;
    virtual void v07(f32 f) = 0;   // vtable 0x24
};

struct CScnItemModelNw4rAnimV28 {
    virtual void v00() = 0;
    virtual void v01() = 0;
    virtual void v02() = 0;
    virtual void v03() = 0;
    virtual void v04() = 0;
    virtual void v05() = 0;
    virtual void v06() = 0;
    virtual void v07() = 0;
    virtual void v08(f32 f) = 0;   // vtable 0x28
};

// Opaque view of the g3d scene object's +0x122 u16 slot (frame-table entry
// copy by scnImN4UpdateVis).
struct CScnItemModelNw4rScnObj122 {
    u8 _00[0x122];
    u16 field_0x122;   // +0x122
};

// Opaque views of the g3d scene object's callback-handle slots: +0xD4
// (ScnObj::mpFuncObjExec) and +0x11C (ScnMdlSimple::mpCalcWorldCallback), set
// by the ctor to the sub-object vtable anchors (+0x1468 / +0x1464).
struct CScnItemModelNw4rScnObjD4 {
    u8 _00[0xD4];
    void* field_0xD4;   // +0xD4 (mpFuncObjExec)
};

struct CScnItemModelNw4rScnMdl11C {
    u8 _00[0x11C];
    void* field_0x11C;  // +0x11C (mpCalcWorldCallback)
};

// Virtual-dispatch view for the scene-root handle returned by getScnRootPtr:
// the vtable-0x2C slot returns the MemManager handle used for the CMdlLook
// fallback allocation (declared virtual N lands at 8+4*N, so v09 -> 0x2C).
struct CScnItemModelNw4rRootHandle {
    virtual void v00() = 0;
    virtual void v01() = 0;
    virtual void v02() = 0;
    virtual void v03() = 0;
    virtual void v04() = 0;
    virtual void v05() = 0;
    virtual void v06() = 0;
    virtual void v07() = 0;
    virtual void v08() = 0;
    virtual u32 v09() = 0;   // vtable 0x2C (MemManager handle)
};

// Node-id collection list passed to TexMan_CollectNodeIds (mirrors
// CScnTexWorkManNodeIdList: array at +0x0, count at +0x4).
struct CScnItemModelNw4rNodeIdList {
    u32* array;   // +0x0
    u32 count;    // +0x4
};

// Minimal view of the anim sub-object at CScnItemModelNw4r+0xC (the retail
// CScn80496B0C from CScn_80496B0C.cpp; only the +0x0 owner pointer is
// checked by scnImN4PoseHook before passing the object to scn80496RefreshTRS).
struct CScnItemModelNw4rAnimC {
    void* field_0x0;   // +0x00 owner (CScn*)
};

// Virtual-dispatch view for the vtable-0x20 slot of the Scn_FindCamItem result
// (declared virtual N lands at 8+4*N, so v06 -> 0x20). Used by scnImN4UpdateXform
// to query the owner's node at the -1 index.
struct CScnItemModelNw4rV20 {
    virtual void v00() = 0;
    virtual void v01() = 0;
    virtual void v02() = 0;
    virtual void v03() = 0;
    virtual void v04() = 0;
    virtual void v05() = 0;
    virtual u32 v06(void* arg) = 0;   // vtable 0x20 (scnImN4UpdateXform distance check)
    virtual void v07() = 0;
};

// Virtual-dispatch view for the vtable-0x10 slot of the owner's +0xB4
// distance-check object (v02 -> 0x10). scnImN4UpdateXform passes the +0x2DC vec
// and the +0x2E8 radius; a non-zero return re-hides the model (bit 16).
struct CScnItemModelNw4rB4V10 {
    virtual void v00() = 0;
    virtual void v01() = 0;
    virtual u32 v02(void* arg, f32 f) = 0;   // vtable 0x10
    virtual void v03() = 0;
};

// View of the getScnRootSlot10 scene-root result: only the +0x2888 slot that
// scnImN4Teardown compares against the +0x1484 anm-scene object is known.
struct CScnItemModelNw4rRoot2888 {
    u8 _00[0x2888];     // 0x00..0x2888
    u32 field_0x2888;   // 0x2888
};

// 4-byte node-name handle returned by the scnImN4SetNodeHid name-resolve helper
// (mirrors the nw4r ResName wrapper shape: a single const char*).
struct CScnItemModelNw4rName {
    const char* p;
};

// Virtual-dispatch view for the CScnItemModelNw4r primary vtable (declared
// virtual N lands at 8+4*N, MWCC RTTI header). Only the slots used by this
// TU's call sites are declared with their observed return types; the
// pure-virtual chain keeps the offsets exact.
struct CScnItemModelNw4rVtbl {
    virtual void v00() = 0;
    virtual void v01() = 0;
    virtual void v02() = 0;
    virtual void v03() = 0;
    virtual u32 v04() = 0;   // vtable 0x18 (scnImN4CreateModel: returns list id)
    virtual void v05() = 0;
    virtual void v06() = 0;
    virtual void v07() = 0;
    virtual void v08() = 0;
    virtual void v09() = 0;
    virtual void v10() = 0;
    virtual void v11() = 0;
    virtual void v12() = 0;
    virtual void v13() = 0;
    virtual u32 v14(u32 arg) = 0;   // vtable 0x40 (scnImN4LinkList2: takes priority, returns link id)
    virtual void v15() = 0;
    virtual void v16() = 0;  // vtable 0x48 (scnImN4LinkList2)
    virtual void v17() = 0;  // vtable 0x4C (scnImN4LinkList2)
    virtual void v18() = 0;
    virtual void v19() = 0;
    virtual void v20() = 0;
    virtual void v21() = 0;
    virtual void v22() = 0;
    virtual void v23() = 0;
    virtual void v24() = 0;
    virtual void v25() = 0;
    virtual void v26() = 0;
    virtual void v27() = 0;
    virtual void v28() = 0;
    virtual void v29() = 0;
    virtual void v30() = 0;
    virtual void v31() = 0;
    virtual void v32() = 0;
    virtual void v33() = 0;
    virtual void v34() = 0;
    virtual void v35() = 0;
    virtual void v36() = 0;
    virtual void v37() = 0;
    virtual void v38() = 0;
    virtual void v39() = 0;
    virtual void* v40() = 0;  // vtable 0xA8 (scnImN4CreateModel tail call; retail re-uses its r3 result as the return value)
    virtual void v41() = 0;
    virtual void v42() = 0;
    virtual void v43() = 0;
    virtual void v44() = 0;  // vtable 0xB8 (scnImN4Teardown)
    virtual void v45() = 0;
    virtual u32 v46(u32 param, u32 nodeVal, u32 arg6) = 0;  // vtable 0xC0 (scnImN4FwdByName tail)
};

// Virtual-dispatch view for the +0x7F0 hook-table entries (vtable-0xC slot
// called with the model as the sole arg by scnImN4UpdateBounds).
struct CScnItemModelNw4rHookV0C {
    virtual void v00() = 0;
    virtual void v01() = 0;
    virtual void v02(CScnItemModelNw4r* self) = 0;   // vtable 0xC
};

// Virtual-dispatch view for the CMdlLook handle at CScnItemModelNw4r+0x17C8.
// The vtable-0x8 slot is the first virtual (the dtor) called with the delete
// flag by scnImN4Teardown.
struct CScnItemModelNw4rLook {
    virtual void v00(int deleting) = 0;   // vtable 0x8 (dtor)
    // Inlined release path: the redundant this-null-check survives inlining
    // (retail keeps the dead second beq).
    void ReleaseChecked() {
        if (this != 0) {
            v00(1);
        }
    }
};

// 0x20-byte shadow-node entry at CScnItemModelNw4r+0x17DC (two entries;
// scnImN4SetShadowNd fills/clears one from a named resource node).
struct CScnItemModelNw4rShadowNode {
    ml::CVec3 vecA;     // +0x00 (zeroed when set)
    ml::CVec3 vecB;     // +0x0C (zeroed when set)
    u16 field_0x18;     // +0x18 (set to 0xA)
    u16 field_0x1A;     // +0x1A (set to 0x5A)
    s16 id;             // +0x1C (resource node id, -1 = free)
    u16 field_0x1E;     // +0x1E (cleared when set)
};

// Frame-id table at CScnItemModelNw4r+0x17CC: same buffer-holder shape as
// CScnItemModel824 (owned u32 array, count, capacity, ownership sentinel).
// Its non-inline dtor sits right after the model ctor (retail 0x804871B0)
// and is auto-inlined into ~CScnItemModelNw4r.
struct CScnItemModelNw4rFrameTbl {
    CScnItemModelNw4rFrameTbl() : data(0), count(0), id(-1) {}
    ~CScnItemModelNw4rFrameTbl();

    u32* data;   // 0x00 frame ids (carved from the +0x864 pool)
    u32 count;   // 0x04
    u32 cap;     // 0x08
    u32 id;      // 0x0C ownership sentinel (0xFFFFFFFF = not owned)
};

// The g3d callback interfaces are private bases: retail's RTTI base list
// (after the vtable) names only CScnItemModel and CScnItem.
class CScnItemModelNw4r : public CScnItemModel,
                          nw4r::g3d::ICalcWorldCallback,
                          nw4r::g3d::IScnObjCallback {
public:
    CScnItemModelNw4r(CScn* pParent, nw4r::g3d::ResMdl mdl, void* resFileData,
                      u32 param, u32 flags);
    virtual ~CScnItemModelNw4r();

    // CScnItem / CScnItemModel slots (retail vtable order).
    virtual void update();                                          // 0x0C
    virtual void apply();                                           // 0x14
    virtual const char* getName();                                  // 0x18
    virtual u32 vfunc20();                                          // 0x20
    virtual const char* vfunc24(u32 index);                         // 0x24
    virtual void vfunc28(const char* name, u32 flag);               // 0x28
    virtual int vfunc2C(const char* name);                          // 0x2C
    virtual void vfunc30(u32 index, u32 value);                     // 0x30
    virtual int vfunc34(u32 index);                                 // 0x34
    virtual int vfunc38(const char* name);                          // 0x38
    virtual nw4r::math::MTX34* vfunc3C(const char* name);           // 0x3C
    virtual nw4r::math::MTX34* vfunc40(u32 index);                  // 0x40
    virtual int vfunc44(const char* name) const;                    // 0x44
    virtual void vfunc48(float f);                                  // 0x48
    virtual void vfunc50(u32 mode);                                 // 0x50
    virtual int vfunc54();                                          // 0x54
    virtual void vfunc58();                                         // 0x58
    virtual void vfunc5C();                                         // 0x5C
    virtual u32 vfunc60();                                          // 0x60
    virtual void vfunc64(u32 param);                                // 0x64
    virtual void* vfunc68();                                        // 0x68
    virtual void vfunc6C(u32 param);                                // 0x6C
    virtual void vfunc70();                                         // 0x70
    virtual u32 vfunc74();                                          // 0x74
    virtual void vfunc78(CScnItemModel* parent);                    // 0x78
    virtual void vfunc7C();                                         // 0x7C
    virtual void vfunc80(u32 enable);                               // 0x80
    virtual void vfunc84(u32 enable);                               // 0x84
    virtual void vfunc88(int enable);                               // 0x88
    virtual void vfunc8C(u32 param);                                // 0x8C
    virtual int vfunc90(const void* vec, u32 flags);                // 0x90
    virtual void vfunc94(const CScnItemModelBlock76C* src);         // 0x94
    virtual void vfunc98();                                         // 0x98
    virtual void vfunc9C(u32 mode, u32 arg);                        // 0x9C
    virtual void vfuncA0();                                         // 0xA0
    virtual void vfuncA4(u32 param);                                // 0xA4
    virtual u32 vfuncA8();                                          // 0xA8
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

    // 0x1464 ICalcWorldCallback vptr, 0x1468 IScnObjCallback vptr.
    /* 0x146C */ nw4r::g3d::ResMdlData* field_0x146C; // model resource data (name at +0x48)
    /* 0x1470 */ nw4r::g3d::ScnGroup* field_0x1470;  // parent scene group (Remove children by vfuncCC)
    /* 0x1474 */ nw4r::g3d::ScnGroup* field_0x1474;  // scene group receiving inserted scene objects (Insert)
    /* 0x1478 */ nw4r::g3d::ScnGroup* field_0x1478;  // second scene group (Insert at Size by vfuncB0)
    /* 0x147C */ nw4r::g3d::ScnObj* field_0x147C;    // g3d scene object (SetMtx + scale slot)
    /* 0x1480 */ nw4r::g3d::ScnGroup* field_0x1480;  // scene group (Remove by vfuncC8)
    /* 0x1484 */ void* field_0x1484;                 // G3dObj (anm scene; released via ScnRoot::RemoveAnmScn)
    /* 0x1488 */ void* field_0x1488;                 // G3dObj (anm obj; removed from ScnMdl + Destroy)
    /* 0x148C */ void* field_0x148C;                 // G3dObj (anm obj; removed from ScnMdl + Destroy)
    /* 0x1490 */ void* field_0x1490;                 // G3dObj (Destroy by vfuncCC)
    /* 0x1494 */ void* field_0x1494;                 // node table buffer (static pool or heap)
    /* 0x1498 */ void* field_0x1498;                 // second node table buffer (static pool or heap)
    /* 0x149C */ u16 field_0x149C;                    // cleared by the ctor
    /* 0x149E */ u16 field_0x149E;                    // u16 flag cleared by vfuncB8
    /* 0x14A0 */ u32 field_0x14A0;                    // node index compared by ExecCallbackA
    /* 0x14A4 */ u8 _pad_0x14A4[0x4];                 // to 0x14A8
    /* 0x14A8 */ u32 field_0x14A8;                    // link id (-1 = unlinked, vfuncC8)
    /* 0x14AC */ CScnItemModelNw4r14AC* field_0x14AC; // scale-source object (floats at +0xC/+0x1C/+0x2C)
    /* 0x14B0 */ u32 field_0x14B0;                   // link id written by vfuncC0
    /* 0x14B4 */ nw4r::math::VEC3 field_0x14B4;      // translate result (GetTranslate by ExecCallbackA)
    /* 0x14C0 */ u32 field_0x14C0;                  // pointer to mEffectAct (set after model build)
    /* 0x14C4 */ CScnEffectActNw4r mEffectAct;       // effect-act sub-object
    /* 0x1650 */ CScnMaruShadowNw4r mMaruShadow;     // round-shadow sub-object
    /* 0x16A4 */ void* field_0x16A4;                 // allocator alloc fn (scnImN4AllocFromBuf, ctor)
    /* 0x16A8 */ void* field_0x16A8;                 // allocator free fn (scnImN4AllocFree, ctor)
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
    /* 0x17C8 */ s32 field_0x17C8;                   // CMdlLook handle (vfunc6C / vfunc70)
    /* 0x17CC */ CScnItemModelNw4rFrameTbl mFrameTbl; // frame-id table (released by the dtor)
    /* 0x17DC */ CScnItemModelNw4rShadowNode shadowNodes[2];  // 0x17DC..0x181C (shadow nodes, scnImN4SetShadowNd)
};

// Cross-TU C-linkage placeholders (retail symbols are unmangled func_* names
// until symbol recovery renames them; keep the C linkage to match relocs).
namespace ml { class CVec3; }
// Defined in monolib/src/scn/CMdlLook.cpp with C++ linkage.
void setMdlLookTarget(CMdlLook* look, const ml::CVec3* target);
extern "C" void setMdlLookAngles(s32 v);
extern "C" int applyAmbientArray(CMdlMaterial* sub);
extern "C" int applyAmbientAll(CMdlMaterial* sub);

// scnImN4CheckMat / scnImN4LinkGrpA cross-TU imports (defined in CMdlMaterial.cpp
// / CScnItemModel.cpp). extern "C" keeps the retail func_* names verbatim
// (MWCC mangles class-typed params). scnImN4SyncMatCol passes a zero-color vec
// and a mode flag as the trailing args; scnImN4CheckMat forwards its own
// (vec, flags) pair unchanged (retail emits no argument setup at that call).
extern "C" int applyAmbientByLight(CMdlMaterial* sub, ml::CVec3* vec,
                             u32 param);
// Model-link registration (defined in CScnItemModel.cpp; rejects an
// already-linked node). extern "C" keeps the retail func_* name verbatim.
// Chain-wide 1-arg query (defined in CScnItemModel.cpp; vtable-0x34 on the
// reference-list models).
// CMdlLook handle feed (defined in CMdlLook.cpp): (handle, model, frame,
// param).
// Defined in monolib/src/scn/CMdlLook.cpp with C++ linkage.
void syncMdlLookSlots(CMdlLook* look, u8* unk, u32 frame, u32 param);
extern "C" void simSetFlag1MTree(CScnItemModelNw4r* self, u32 param);

// Cross-TU imports used by scnImN4UnlinkChain / scnImN4SetNodeVis / scnImN4NotifyMat:
// model release (defined in CScn.cpp), chain-wide 2-arg notify (defined in
// CScnItemModel.cpp), material sub-object notify (defined in CMdlMaterial.cpp).
extern "C" void notifyGroupChain(CMdlMaterial* sub, u32 param,
                              CScnItemModelNw4r* obj);

// Act-data base getter (walks the chain-last node, returns node+0x1F8;
// defined in CScnItemModel.cpp with the canonical void*(void*) ABI).
// Env-light propagation (defined in CScnItemModel.cpp): with a null env,
// self's own +0x31C env data is pushed to every linked model.
void simPropagateEnvLgt(CScnItemModel* self, CScnEnvLgtData* param);
// Per-frame virtual-light update (defined in CScnVirtualLight.cpp). Declared
// here with the 5-arg retail shape (like CScnVirtualLight.hpp re-declares
// scnVlUpdateShape over the code_804BF59C.hpp 4-arg stub; the two headers
// cannot both be included because of that conflict).
void scnVlUpdate(CScnVirtualLight* self, CScnEnvLgtData* data,
                              const ml::CVec3* vec, int mode, f32 f1);
// Fade-distance refresh (defined in CScnItemModel.cpp).
// Eye-anim state setter (defined in CMdlAnmEye.cpp).
void EyeAnm_SetState(CMdlAnmEye* self, u32 val);
// Light-env init / clear (defined in CScnEnvLgtCtrl.cpp).
void scnLgtDeactLightMan(CScnEnvLgtCtrlResList* self, CScnItemModelNw4rEnvLight* lgt);
extern "C" void scnLgtRefreshLightMan(CScnEnvLgtCtrlResList* self);

// Cross-TU sub-object hooks (defined in CMdlDynamics.cpp; retail names are
// unmangled func_* symbols).
extern "C" void MdlDyn_AddVecAll(u8* self);

// scnImN4Teardown cross-TU imports: anim sub-object teardown (defined in
// CScn_80496B0C.cpp), pool deregistration (CScnItemModel.cpp), CMdlDynamics
// release (CMdlDynamics.cpp), the scene root anm-scene removal (g3d_scnroot)
// and the +0x16C8 sub-object destructor fragment.

// CMdlDynamics world-matrix sync (defined in CMdlDynamics.cpp), called by
// scnImN4SyncShadow after the shadow-matrix copy pass.
extern "C" void MdlDyn_Update(void* self, nw4r::math::MTX34* mtxs);
// Shadow-matrix propagation tail of scnImN4SyncShadow (defined later in this TU).
void scnImN4UpdateShadowMtx(CScnItemModelNw4r* self, nw4r::math::MTX34* worldMtxBase);
extern "C" void* getScnRootSlot10(void* self);
extern "C" void* __dt__804E5DE0(void* self);

// .sbss byte: one-shot allocator-path switch read/cleared by the ctor (the
// first constructed model uses the getScnRoot49C path, later ones
// getScnRoot44C). Owned by monolibdata2.o.
extern u8 gScnImN4AllocPathFlag;

#include <monolib/scn/MaruShadowData.hpp>

// .sdata2 constants used by the ctor: 30.0f (radius flag threshold) and the
// 2^52 u32->double conversion magic.
extern const f32 lbl_eu_8066A8E8;
extern const f64 lbl_eu_8066A8F0;

// PlayPolicy assert strings (.data): file / format for the
// AnmScnRes::SetPlayPolicy address-range check.
extern char lbl_eu_8056E03C[];
extern char lbl_eu_8056E008[];

// Node-name pointer (.sdata) the ctor resolves with ResMdl::GetResNode(PCc)
// for the +0x14A0 node index / frame-table setup.
extern const char* spScnImN4NodeName;

// Cross-TU callees used by the flag-sync functions (scnImN4SyncVisFlg /
// scnImN4SyncCamFlg): bit-21/bit-8 flag setters (CScnItemModel.cpp) and the
// camera-hookup helpers (CScnRootNw4r.cpp).
bool RootNw4r_DetachCamChild(CScnRootNw4r* self, CScnCamLayout* cam);
s32 RootNw4r_AttachCamOne(CScnRootNw4r* self, CScnCamLayout* cam);

// Reference-list notify (defined in CScnItemModel.cpp): vtable-0x28 on every
// live model in the 4-slot list and the +0x7C4 link.

// Anim sub-object helpers used by scnImN4PoseHook (defined in
// CScn_80496B0C.cpp / CMdlAnmUV.cpp / CMdlMouth.cpp).
extern "C" int UVAnm_PushPairSRT(void* self, u32 arg2, void* res);


// scnImN4UpdateVis per-frame anim helpers (defined in CMdlAnmEye.cpp /
// CMdlMouth.cpp): eye-anim / mouth-anim refresh.
extern "C" void EyeAnm_TickBlink(void* self);

// Fade refresh (defined in CScnItemModel.cpp).
// Handled-state queries (defined in CScnItemModel.cpp).
extern "C" int simGetLeafFlagBit9(CScnItemModelNw4r* self);
extern "C" int simQueryLeafAnim(CScnItemModelNw4r* self);
// Flag-bit setter for scnImN4UpdateVis (defined in CScnItemModel.cpp).
extern "C" void simSetFlag2000000(CScnItemModelNw4r* self, u32 enable);
// Material fade apply (defined in CScnItemModel.cpp), scnImN4UpdateMatFade tail.
// CMdlDynamics per-frame refresh (defined in CMdlDynamics.cpp), scnImN4UpdateVis
// +0x17A0 hook.

// Sub-object destructors invoked by the model dtor (retail fragment symbols;
// defined in their own TUs).
extern "C" void* __dt__12CMdlDynamicsFv(void* self, int deleting);
// CMdlAnmEye / CMdlAnmUV / CMdlMouth dtors are real members declared in
// their own headers; the owning .cpp calls them with normal C++ syntax.
//
extern "C" void* __dt__12CMdlMaterialFv(void* self, int deleting);
extern "C" void* __dt__18CScnMaruShadowNw4rFv(void* self, int deleting);
extern "C" void* __dt__17CScnEffectActNw4rFv(void* self, int deleting);
extern "C" CScnItemModel* __dt__13CScnItemModelFv(CScnItemModel* self,
                                                  int deleting);

// scnImN4UpdateMatFade material/tev assert strings (.data) + varargs (.sdata) and
// the 255.0f alpha constant (.sdata2).
extern char lbl_eu_8056E0D0[];   // tev null assert file
 extern char lbl_eu_8056E0B0[];
 extern char lbl_eu_8056E0A0[];  // pix misaligned assert file
 extern "C" u32 lbl_eu_8056E078[];
extern char lbl_eu_806638F4;     // tev null vararg (.sdata)
 extern char lbl_eu_806638FC;
extern const float lbl_eu_8066A8E4;   // 255.0f (scnImN4UpdateMatFade alpha scale)
// scnImN4UpdateVis fade clamp minimum (.sdata2).
extern const float lbl_eu_8066A900;
extern char lbl_eu_8056E130[];   // panic file path (.data)
extern char lbl_eu_8056E110[];   // panic format string (.data)
extern char lbl_eu_80663900;     // panic vararg string (.sdata, @sda21)
extern char lbl_eu_80663908;     // panic vararg string (.sdata, @sda21)

extern char lbl_eu_8066390C;     // panic vararg string (.sdata, @sda21)


// scnImN4ScanUserData nw4r ResUserData accessor assert strings (.data) + varargs
// (.sdata, @sda21) + the searched name pointer (.sdata).
extern char lbl_eu_80530D18[];   // user-data null assert file
 extern char lbl_eu_80530CFC[];
 extern char lbl_eu_80530CF0[];
extern char lbl_eu_8066391C;     // user-data null assert vararg
 extern char lbl_eu_80530F08[];   // dic misaligned assert file
 extern char lbl_eu_80530EE0[];
extern char lbl_eu_8056E43C[];   // dic null assert file (bounds path)
 extern char lbl_eu_8056E420[];
extern char lbl_eu_80663928;     // dic null assert vararg
 extern char lbl_eu_80663930;
extern char lbl_eu_8056E3D0[];   // idx-out-of-range assert file
 extern char lbl_eu_8056E398[];
extern char lbl_eu_80530D54[];   // item misaligned assert file (0x26)
 extern char lbl_eu_80530D2C[];
extern char lbl_eu_80530DC4[];   // item null assert file #1
 extern char lbl_eu_80530DA8[];
 extern char lbl_eu_80530D68[];
extern char lbl_eu_80663924;     // item null assert vararg #1
 extern char lbl_eu_80530E1C[];   // valueType assert file (0x36)
 extern char lbl_eu_80530DD8[];
extern char lbl_eu_80530D94[];   // item null assert file #2
 extern char lbl_eu_80530D78[];
extern char lbl_eu_80663920;     // item null assert vararg #2
// scnImN4ScanUserData searched user-data item name (.sdata pointer; the string it
// points to is .data). Loaded with lwz @sda21, passed to strcmp.
extern const char* spScnImN4UserDataItemName;

// Node-buffer setup / owner-memory helpers (defined in CScnItemModel.cpp /
// CScn.cpp): set the model's working param, resolve the owner's memory
// handle.
extern "C" u32 Scn_CallUnk8C_V8(CScn* owner);
// Flag-bit setter for the ctor's effect-act registration (defined in
// CScnItemModel.cpp): syncs the +0x7A4 bit-30 flag to `param`.
// Node lookup by name (defined in CScnTexWorkMan.cpp; returns the model
// resource's ResNode).
extern "C" nw4r::g3d::ResNode TexMan_FindNode_0AF4(void* self, const char* name);

// scnImN4LinkList2 / scnImN4SyncMatCol / scnImN4SetTevSwap / scnImN4CreateModel cross-TU
// imports (defined in CScnItemModel.cpp / CScn.cpp / CScnItemPool.cpp).



// CopiedMatAccess's retail "Ex" accessors are real members (declared in the
// shared g3d_scnmdl.h).
extern "C" bool PushBack__Q34nw4r3g3d12ScnMdlExpandFPQ34nw4r3g3d6ScnObjUl(
    nw4r::g3d::ScnMdlExpand* group, nw4r::g3d::ScnObj* obj, u32 nodeID);

// scnImN4SyncMatCol's .sdata2 constant (the mode/color table is defined in
// CScnItemModelNw4r.cpp, first in its .data).
extern const float lbl_eu_8066A8FC;   // 1.0f (scnImN4UpdateBounds scale denominator)

// scnImN4UpdateXform half-scale constant (.sdata2, 0.5f) used to halve the summed
// bounding-box extents before scaling by the model scale.

// nw4r FSqrt assert source-file + message (.data) used by scnImN4UpdateBounds's
// column-normalize Warning (retail file/line of the inlined FSqrt helper).
extern const char lbl_eu_80526324[];
extern const char lbl_eu_80526300[];

// Owner memory/nodelist lookup (defined in CScn.cpp): resolve the owner's
// node at `idx` (-1 = default). scnImN4UpdateXform calls vtable-0x20 on the
// result.
extern "C" void* Scn_FindCamItem(void* rsrc, int idx);
// Owner scale getter (defined in CScn.cpp), scnImN4UpdateShadowMtx fade scale input.

// scnImN4UpdateShadowMtx shadow-math constants (.sdata2).
extern const float lbl_eu_8066A908;  // short-delta length-squared threshold
 extern const float lbl_eu_8066A90C;  // normalize extra scale
 extern const float lbl_eu_8066A910;  // -1.0f (Y clamp step)
extern const float lbl_eu_8066A914;  // u16 angle -> radians scale (scnImN4UpdateShadowMtx)
extern const float lbl_eu_8066A918;  // offset Y advance per frame scale
extern const float lbl_eu_8066A91C;  // offset normalization length-squared min
extern const float lbl_eu_8066A920;  // normalized offset magnitude cap
extern const float lbl_eu_8066A924;  // quaternion dot fallback threshold
extern const float lbl_eu_8066A928;  // half-angle scale for the quaternion w

// scnImN4CreateModel ResFile-alignment panic strings (.data).
extern char lbl_eu_8052637C[];
extern char lbl_eu_80526354[];

// ===========================================================================
// Constructor cross-TU callees. extern "C" keeps the call-site reloc names
// verbatim.
// ===========================================================================

// CMdlLook constructor (the class is still private to CMdlLook.cpp).
extern "C" void* __ct__CMdlLook(void* self);

// CScn allocator/root getters (defined in CScnMem.cpp): resolve the owner's
// MEMAllocator variants and the g3d scene root.
void* getScnRoot49C(CScn* self);
void* getScnRoot44C(CScn* self);
void* getScnRootSel46C(CScn* self);
u32 getScnRootPtr(CScn* self);

// Sub-object init hooks (retail unmangled fragment names): CMdlDynamics
// (MdlDyn_BuildLists), CMdlMaterial (setupFromModel / scanNodeUserData), CMdlMouth
// (MdlMouthBindModel), CMdlAnmUV (UVAnm_RegisterPairs), CMdlAnmEye (EyeAnm_RegisterMats),
// CMdlLook (buildMdlLookMatrices), CScnMaruShadowNw4r (MaruShadowBuildScaleTable),
// CScnEffectActNw4r (EffectActNw4rInitModel), anim sub-object (scn80496SetupChildren).
extern "C" void MdlDyn_BuildLists(void* self, void* model);
extern "C" void setupFromModel(void* self, void* model);
extern "C" void scanNodeUserData(void* self, void* node, void* mtx);
extern "C" void UVAnm_RegisterPairs(void* self, void* model);
extern "C" void EyeAnm_RegisterMats(void* self, void* model);
extern "C" void buildMdlLookMatrices(void* self, void* model);
extern "C" void MaruShadowBuildScaleTable(void* self, u32* out, void* model);
extern "C" void EffectActNw4rInitModel(void* self, void* mgr);
extern "C" void scn80496SetupChildren(void* self, CScn* scn, void* model, u16 slot);

// Node-table helpers (defined in CScnTexWorkMan.cpp): count the non-degenerate
// nodes under a ResNode and collect their ids into a node-id list.
int TexMan_CountRootNodes(nw4r::g3d::ResNode* pNode);
extern "C" void TexMan_CollectNodeIds(nw4r::g3d::ResNode node,
                              CScnItemModelNw4rNodeIdList* pList);

// Fog-manager param push (defined in CScnFogMan.cpp): (fogMan, fogType, color
// vec, near/far params).
extern "C" void FogManCopyFogParams(void* self, u32 value, const f32* src, f32 p0,
                              f32 p1, f32 p2, f32 p3);

// ScnMdlExpand construction (defined in g3d_scnmdlexpand.cpp; the shared
// header only declares the class).
extern "C" nw4r::g3d::ScnMdlExpand*
    Construct__Q34nw4r3g3d12ScnMdlExpandFP12MEMAllocatorPUlUlPQ34nw4r3g3d12ScnMdlSimple(
        MEMAllocator* pAllocator, u32* pSize, u32 maxNumChildren,
        nw4r::g3d::ScnMdlSimple* pMdl);

// Runtime throw helper (NMWException.h is not included; noreturn elides the
// __end__catch epilogue of the ctor's catch-all handler).
extern "C" __declspec(noreturn) void __throw(char* throwtype, void* location,
                                              void* dtor);
