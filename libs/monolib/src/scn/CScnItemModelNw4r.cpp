// Auto-scaffolded catalog TU for monolib/src/scn/CScnItemModelNw4r
// Replace stubs with high-level C/C++ during decomp.

#include <harness_catalog.h>
#include "monolib/scn/CScnItemPool.hpp"
#include "monolib/scn/CScn.hpp"
#include <monolib/scn/CScn.hpp>

#include <string.h>
#include <revolution/GX.h>

#include <nw4r/db/db_assert.h>
#include <nw4r/g3d/g3d_anmclr.h>
#include <nw4r/g3d/g3d_anmobj.h>
#include <nw4r/g3d/g3d_anmscn.h>
#include <nw4r/g3d/g3d_anmtexpat.h>
#include <nw4r/g3d/g3d_anmtexsrt.h>
#include <nw4r/g3d/g3d_fog.h>
#include <nw4r/g3d/g3d_scnmdl.h>
#include <nw4r/g3d/g3d_scnmdlsmpl.h>
#include <nw4r/g3d/g3d_scnobj.h>
#include <nw4r/g3d/g3d_scnroot.h>
#include <nw4r/g3d/res/g3d_resfile.h>
#include <nw4r/g3d/res/g3d_resmdl.h>
#include <nw4r/g3d/res/g3d_resanmchr.h>
#include <nw4r/g3d/res/g3d_resuserdata.h>

#include "monolib/util/MemManager.hpp"

#include "libs/monolib/src/scn/CScnItemModel.hpp"
#include "libs/monolib/src/scn/CScnFrame.hpp"
#include "libs/monolib/src/scn/CScnItemModelNw4r.hpp"
#include "libs/monolib/src/scn/CMdlMouth.hpp"
#include "libs/monolib/src/scn/CMdlAnmUV.hpp"
#include <monolib/scn/CScnItemCameraNw4r.hpp>

// 2^52) via the union trick, so the ctor's float compare emits no local
// .sdata2 pool.
union F64Conv_A8F0 {
    f64 d;
    u32 w[2];
};
static inline f32 u32ToF_A8F0(u32 v) {
    F64Conv_A8F0 c;
    c.w[0] = 0x43300000u;
    c.w[1] = v;
    return (f32)(c.d - lbl_eu_8066A8F0);
}

// Frame-slot pair for the same trick: the ctor keeps two of these in its
// stack frame (hi words initialized in the prologue), overwriting only the
// low word per conversion.
struct DblCvtSlots {
    u32 hi;
    u32 lo;
};
static inline f32 cvtToF_A8F0(DblCvtSlots& s) {
    f64 d = *(const f64*)&s;
    return (f32)(d - lbl_eu_8066A8F0);
}


// Defined later in this TU (retail text order puts the ctor first).
void* scnImN4AllocFromBuf(u8* self, unsigned int size);
void scnImN4AllocFree(void);
void scnImN4ScanUserData(CScnItemModelNw4r* self);
void scnImN4UpdateShadowPos(CScnItemModelNw4r* self);

// ===========================================================================
// __ct__CScnItemModelNw4r: CScnItemModelNw4r constructor (0x8048A0DC).
// Fragment-function form (the retail symbol is a bare fragment name, like the
// base __ct__CScnItemModel). Builds the base model, installs the three vtable
// anchors (+0x0 / +0x1464 / +0x1468), constructs the seven sub-objects
// (effect-act, maru-shadow, material, mouth, UV-anim, eye-anim, dynamics),
// then builds the g3d scene tree: the MEMAllocator adapter at +0x16A4, the
// ScnMdl and its groups, the frame table carved from the +0x864 pool, the anm
// scene (policy + fog), the per-material tev rewrite, the node tables and the
// CMdlLook handle.
// ===========================================================================
CScnItemModelNw4r::CScnItemModelNw4r(CScn* pParent, nw4r::g3d::ResMdl mdl,
                                     void* resFileData, u32 param, u32 flags)
    : CScnItemModel(pParent, (u32)resFileData),
      field_0x146C(mdl.ptr()),
      field_0x1470(0),
      field_0x1474(0),
      field_0x1478(0),
      field_0x147C(0),
      field_0x1480(0),
      field_0x1484(0),
      field_0x1488(0),
      field_0x148C(0),
      field_0x1490(0),
      field_0x1494(0),
      field_0x1498(0),
      field_0x149C(0),
      field_0x149E(0),
      field_0x14A0(-1),
      field_0x14A8(-1),
      field_0x14AC(0),
      field_0x14B0(0),
      field_0x14B4(0.0f, 0.0f, 0.0f),
      field_0x14C0(0),
      field_0x16BC(0.0f),
      field_0x16C0(param),
      field_0x16C4(0),
      field_0x17C8(0) {
    // Magic-double converters; MWCC hoists the hi-word stores (0x4330)
    // into the prologue ahead of the base-class call.
    DblCvtSlots cvtA, cvtB;
    cvtA.hi = 0x43300000u;
    cvtB.hi = 0x43300000u;

    if (this->field_0x16C0 == -1) {
        this->field_0x16C0 = 7;
    }

    // ResFile wrapper (alignment-panics on the raw data pointer).
    nw4r::g3d::ResFile resFile(resFileData);
    if ((u32)resFile.ptr() & 0x1F) {
        nw4r::db::Panic(lbl_eu_8052637C, 0x3C, lbl_eu_80526354);
    }

    // MEMAllocator adapter at +0x16A4: an 8-byte funcs table (alloc/free)
    // followed by the nw4r MEMAllocator whose funcs point back at the table
    // and whose heapParam1 carries the model (scnImN4AllocFromBuf reads
    // allocator+8 == this, then this->field_860).
    this->field_0x16A4 = (void*)&scnImN4AllocFromBuf;
    this->field_0x16A8 = (void*)&scnImN4AllocFree;
    this->allocator.funcs = (const MEMAllocatorFuncs*)&this->field_0x16A4;
    this->allocator.heap = 0;
    this->allocator.heapParam1 = (u32)this;
    this->allocator.heapParam2 = 0;

    // ScnMdl buffer-option bits from the anm resources present in the file.
    u32 bufferOption = 0;
    if (resFile.HasResAnmTexPat()) bufferOption |= 0x3;
    if (resFile.HasResAnmTexSrt()) bufferOption |= 0x204;
    if (resFile.HasResAnmClr()) bufferOption |= 0x108;
    if (resFile.HasResAnmShp()) bufferOption |= 0x7000;
    bufferOption |= 0x9DC;

    // Scene model: the first model built in the session uses the
    // getScnRoot49C allocator path, later ones getScnRoot44C (the .sbss byte
    // is a one-shot switch cleared right after the read).
    u32 scnMdlSize;
    if (gScnImN4AllocPathFlag != 0) {
        nw4r::g3d::ResMdl resMdl(this->field_0x146C);
        this->field_0x147C = nw4r::g3d::ScnMdl::Construct(
            (MEMAllocator*)getScnRoot49C(pParent), &scnMdlSize, resMdl,
            bufferOption, 2);
    } else {
        nw4r::g3d::ResMdl resMdl(this->field_0x146C);
        this->field_0x147C = nw4r::g3d::ScnMdl::Construct(
            (MEMAllocator*)getScnRoot44C(pParent), &scnMdlSize, resMdl,
            bufferOption, 2);
    }
    gScnImN4AllocPathFlag = 0;

    // Optional group tree (bit-0) and the camera hookup (RootNw4r_AttachCamOne).
    if (flags & 1) {
        if (!(flags & 0x10)) {
            this->field_0x1470 = nw4r::g3d::ScnGroup::Construct(
                &this->allocator, 0, 3);
            this->field_0x1480 =
                Construct__Q34nw4r3g3d12ScnMdlExpandFP12MEMAllocatorPUlUlPQ34nw4r3g3d12ScnMdlSimple(
                    &this->allocator, 0, 4,
                    (nw4r::g3d::ScnMdlSimple*)this->field_0x147C);
            this->field_0x1478 = nw4r::g3d::ScnGroup::Construct(
                &this->allocator, 0, 1);
            this->field_0x1470->Insert(this->field_0x1470->Size(),
                                       this->field_0x1478);
            this->field_0x1470->Insert(this->field_0x1470->Size(),
                                       this->field_0x1480);
            this->field_0x1474 = nw4r::g3d::ScnGroup::Construct(
                &this->allocator, 0, 4);
            this->field_0x1470->Insert(this->field_0x1470->Size(),
                                       this->field_0x1474);
        }
        if (RootNw4r_AttachCamOne(
                (CScnRootNw4r*)(uintptr_t)getScnRootPtr(pParent),
                (CScnCamLayout*)this) != 0) {
            this->flags7A4 |= 0x1000;
        } else {
            this->flags7A4 &= ~0x1000;
        }
    }

    // Scene-object callbacks: the +0x1468 anchor (or this when null) is the
    // callback object; timing/exec-op masks are raised.
    void* cbExec = (u8*)this + ((this != 0) ? 0x1468 : 0);
    ((CScnItemModelNw4rScnObjD4*)this->field_0x147C)->field_0xD4 = cbExec;
    ((nw4r::g3d::ScnObj*)this->field_0x147C)->EnableScnObjCallbackTiming(
        nw4r::g3d::ScnObj::CALLBACK_TIMING_A);
    ((nw4r::g3d::ScnObj*)this->field_0x147C)->EnableScnObjCallbackTiming(
        (nw4r::g3d::ScnObj::Timing)4);
    ((nw4r::g3d::ScnObj*)this->field_0x147C)->EnableScnObjCallbackExecOp(
        nw4r::g3d::ScnObj::EXECOP_DRAW_OPA);
    ((nw4r::g3d::ScnObj*)this->field_0x147C)->EnableScnObjCallbackExecOp(
        nw4r::g3d::ScnObj::EXECOP_DRAW_XLU);
    ((nw4r::g3d::ScnObj*)this->field_0x147C)->EnableScnObjCallbackExecOp(
        nw4r::g3d::ScnObj::EXECOP_CALC_WORLD);

    // Frame table carved from the +0x864 pool (0x20 bytes), then the model
    // callback anchor (+0x1464 or this) and its timing/options.
    this->mFrameTbl.data = (u32*)((u8*)this + this->field_860 + 0x864);
    this->mFrameTbl.count = 0;
    this->mFrameTbl.cap = 8;
    this->field_860 += 0x20;
    void* mdlCb = (u8*)this + ((this != 0) ? 0x1464 : 0);
    ((CScnItemModelNw4rScnMdl11C*)this->field_0x147C)->field_0x11C = mdlCb;
    ((nw4r::g3d::ScnMdlSimple*)this->field_0x147C)->EnableScnMdlCallbackTiming(
        (nw4r::g3d::ScnObj::Timing)1);
    ((nw4r::g3d::ScnMdlSimple*)this->field_0x147C)->EnableScnMdlCallbackTiming(
        (nw4r::g3d::ScnObj::Timing)2);
    ((nw4r::g3d::ScnMdlSimple*)this->field_0x147C)->EnableScnMdlCallbackTiming(
        (nw4r::g3d::ScnObj::Timing)4);
    ((nw4r::g3d::ScnMdl*)this->field_0x147C)->SetScnObjOption(
        nw4r::g3d::ScnMdl::OPTID_VISBUFFER_REFRESH_NEEDED, 0);
    ((nw4r::g3d::ScnMdl*)this->field_0x147C)->SetScnObjOption(
        nw4r::g3d::ScnObj::OPTID_ENABLE_CULLING, 0);

    // Sub-object init hooks gated on the flag bits; both shadow-node ids
    // start free (-1).
    if (flags & 0x2) {
        MdlDyn_BuildLists(&this->mDynamics, this);
    }
    this->shadowNodes[0].id = -1;
    this->shadowNodes[1].id = -1;
    if (flags & 0x20) {
        setupFromModel(&this->mMaterial, this);
    }
    if (flags & 0x40) {
        scn80496SetupChildren(&this->mChrAnim, pParent, (CScnModel80496B0C*)this, 2);
    }

    // Anm-scene: bind the first scene animation, construct the AnmScnRes,
    // force the loop play policy (address-range checked), attach it to the
    // scene root and push its fog into the fog manager.
    if (resFile.HasResAnmScn()) {
        nw4r::g3d::ResAnmScn resAnmScn = resFile.GetResAnmScn(0);
        nw4r::g3d::ResAnmScn bound = resAnmScn;
        bound.Bind(resAnmScn);
        u32 anmSize;
        nw4r::g3d::AnmScnRes* anmScnRes = nw4r::g3d::AnmScnRes::Construct(
            (MEMAllocator*)getScnRoot44C(pParent), &anmSize, bound, 0);
        this->field_0x1484 = anmScnRes;
        u32 policyAddr = (u32)(void*)&nw4r::g3d::PlayPolicy_Loop;
        if (!((policyAddr & 0xFF000000) == 0x80000000 ||
              (policyAddr & 0xFF800000) == 0x81000000 ||
              (policyAddr & 0xF8000000) == 0x90000000 ||
              (policyAddr & 0xFF000000) == 0x40000000 ||
              (policyAddr & 0xFF800000) == 0x41000000 ||
              (policyAddr & 0xF8000000) == 0x50000000 ||
              (policyAddr & 0xFFFFC000) == 0x60000000)) {
            nw4r::db::Panic(lbl_eu_8056E03C, 0x5F, lbl_eu_8056E008,
                            &nw4r::g3d::PlayPolicy_Loop);
        }
        ((nw4r::g3d::FrameCtrl*)((u8*)anmScnRes + 0xC))
            ->SetPlayPolicy(nw4r::g3d::PlayPolicy_Loop);
        nw4r::g3d::ScnRoot* root =
            (nw4r::g3d::ScnRoot*)(uintptr_t)getScnRootSlot10(pParent);
        if (((CScnItemModelNw4rRoot2888*)root)->field_0x2888 != 0) {
            root->RemoveAnmScn();
        }
        root->SetAnmScn((nw4r::g3d::AnmScn*)this->field_0x1484);
        if (anmScnRes->GetNumFog() != 0) {
            nw4r::g3d::FogData fogData;
            nw4r::g3d::Fog fog(&fogData);
            anmScnRes->GetFog(fog, 0);
            GXFogType fogType;
            f32 startz, endz, nearz, farz;
            GXColor fogColor;
            fog.GetFog(&fogType, &startz, &endz, &nearz, &farz, &fogColor);
            if (fogType != 0) {
                // RGBA bytes / 255 via the frame-slot 0x4330 double magic,
                // stored in reverse member order (a, b, g, r slots).
                f32 vec[4];
                cvtA.lo = fogColor.a;
                cvtB.lo = fogColor.b;
                vec[3] = cvtToF_A8F0(cvtA);
                cvtA.lo = fogColor.g;
                vec[2] = cvtToF_A8F0(cvtB);
                vec[1] = cvtToF_A8F0(cvtA);
                cvtB.lo = fogColor.r;
                vec[0] = cvtToF_A8F0(cvtB);
                FogManCopyFogParams(this->mParent->unk78, (u32)fogType, vec,
                              startz, endz, nearz, farz);
            }
        }
    }

    // Per-animation-type construction: material colour, tex-srt, tex-pattern.
    // Each binds into the ScnMdl (SetAnmObj with the not-specified type).
    if (resFile.HasResAnmClr()) {
        nw4r::g3d::ResMdl resMdl(mdl.ptr());
        nw4r::g3d::ResAnmClr resClr = resFile.GetResAnmClr(0);
        u32 clrSize;
        nw4r::g3d::AnmObjMatClrRes* obj = nw4r::g3d::AnmObjMatClrRes::Construct(
            (MEMAllocator*)getScnRootSel46C(pParent), &clrSize, resClr,
            resMdl, 0);
        this->field_0x1490 = obj;
        nw4r::g3d::ResMdl bindMdl(mdl.ptr());
        obj->Bind(bindMdl);
        ((nw4r::g3d::ScnMdl*)this->field_0x147C)->SetAnmObj(
            (nw4r::g3d::AnmObj*)obj,
            (nw4r::g3d::ScnMdlSimple::AnmObjType)6);
    }
    if (resFile.HasResAnmTexSrt()) {
        nw4r::g3d::ResMdl resMdl(mdl.ptr());
        nw4r::g3d::ResAnmTexSrt resSrt = resFile.GetResAnmTexSrt(0);
        u32 srtSize;
        nw4r::g3d::AnmObjTexSrtRes* obj = nw4r::g3d::AnmObjTexSrtRes::Construct(
            (MEMAllocator*)getScnRootSel46C(pParent), &srtSize, resSrt,
            resMdl, 0);
        this->field_0x1488 = obj;
        if (obj != 0) {
            nw4r::g3d::ResMdl bindMdl(mdl.ptr());
            obj->Bind(bindMdl);
            ((nw4r::g3d::ScnMdl*)this->field_0x147C)->SetAnmObj(
                (nw4r::g3d::AnmObj*)obj,
                (nw4r::g3d::ScnMdlSimple::AnmObjType)6);
        }
    }
    if (resFile.HasResAnmTexPat()) {
        nw4r::g3d::ResMdl resMdl(mdl.ptr());
        nw4r::g3d::ResAnmTexPat resPat = resFile.GetResAnmTexPat(0);
        u32 patSize;
        nw4r::g3d::AnmObjTexPatRes* obj = nw4r::g3d::AnmObjTexPatRes::Construct(
            (MEMAllocator*)getScnRoot44C(pParent), &patSize, resPat,
            resMdl, 0);
        this->field_0x148C = obj;
        if (obj != 0) {
            nw4r::g3d::ResMdl bindMdl(mdl.ptr());
            obj->Bind(bindMdl);
            ((nw4r::g3d::ScnMdl*)this->field_0x147C)->SetAnmObj(
                (nw4r::g3d::AnmObj*)obj,
                (nw4r::g3d::ScnMdlSimple::AnmObjType)6);
        }
    }

    // Node table: count the non-degenerate nodes under the root node, then
    // store their ids as (id, 0xD) pairs. Small tables are carved from the
    // +0x864 pool; larger ones come from the owner's heap.
    {
        nw4r::g3d::ResMdl resMdl(this->field_0x146C);
        nw4r::g3d::ResNode node = resMdl.GetResNode(0);
        int nodeCount = TexMan_CountRootNodes(&node);
        if (nodeCount != 0) {
            u32 bytes = (u32)nodeCount * 4;
            if (bytes < 0xC00u - this->field_860) {
                this->member824.field_4 = 0;
                this->member824.field_0 =
                    (u8*)this + this->field_860 + 0x864;
                this->member824.field_C = (u32)nodeCount;
                this->field_860 += bytes;
            } else {
                u32 handle =
                    Scn_CallUnk8C_V8(pParent);
                this->member824.field_8 = (u8*)(uintptr_t)handle;
                this->member824.field_0 = (u8*)mtl::MemManager::allocate_head(
                    handle, bytes, 4);
                this->member824.field_4 = 0;
                this->member824.field_C = (u32)nodeCount;
            }
            // Collect the node ids into a temp list, mirroring each entry to
            // a local pair while it is written.
            CScnItemModelNw4rNodeIdList list;
            list.array = 0;
            list.count = 0;
            u32 handle =
                Scn_CallUnk8C_V8(pParent);
            list.array = (u32*)mtl::MemManager::allocate_head(handle, bytes, 4);
            list.count = 0;
            u32 nodeId = (u32)nodeCount;
            {
                nw4r::g3d::ResMdl resMdl2(this->field_0x146C);
                nw4r::g3d::ResNode node2 = resMdl2.GetResNode(0);
                TexMan_CollectNodeIds(node2, &list);
            }
            // Mirror pair kept alive (retail stores it to the +0x38 stack
            // slots every iteration; volatile prevents the DCE that would
            // otherwise shrink the loop body below the unroller's threshold).
            volatile u16 curId = 0;
            volatile u16 curFlags = 0;
            for (u32 i = 0; i < (u32)nodeCount; i++) {
                u32 entryId = list.array[i];
                curId = (u16)entryId;
                curFlags = 0xD;
                u32 idx = this->member824.field_4;
                this->member824.field_4 = idx + 1;
                CScnItemModel824Entry* e =
                    &((CScnItemModel824Entry*)this->member824.field_0)[idx];
                e->field_0 = (u16)entryId;
                e->flags = 0xD;
            }
            list.count = 0;
            if (handle != 0xFFFFFFFF && list.array != 0) {
                mtl::MemManager::deallocate(list.array);
                list.array = 0;
            }
            list.array = 0;
            nodeId = 0;
            handle = 0xFFFFFFFF;
        }
    }

    // Node-name lookup: resolve the frame-table node, register its id and
    // stash its world-matrix slot for the material sub-object.
    {
        nw4r::g3d::ResMdl resMdl(this->field_0x146C);
        nw4r::g3d::ResNode node = resMdl.GetResNode(spScnImN4NodeName);
        if (node.ptr() != 0) {
            this->field_0x14A0 = node.GetID();
            scnImN4AddFrameId(this, this->field_0x14A0);
            nw4r::math::MTX34* worldMtx =
                ((nw4r::g3d::ScnMdlSimple*)this->field_0x147C)->GetWldMtxArray() +
                node.GetMtxID();
            this->field_0x14AC = (CScnItemModelNw4r14AC*)worldMtx;
            nw4r::g3d::ResNode nodeCopy = node;
            scanNodeUserData(&this->mMaterial, &nodeCopy, worldMtx);
        }
    }

    MdlMouthBindModel(&this->field_0x1700, (CMdlOwnerCtx*)this);

    // CMdlLook: carve 0x74 bytes from the +0x864 pool when it fits, else
    // allocate from the scene root's MemManager handle. The placement-new
    // carries retail's exception frame (catch-all __throw).
    if (flags & 0x4) {
        void* buf = 0;
        if (0xC00u - this->field_860 > 0x74) {
            buf = (u8*)this + this->field_860 + 0x864;
            this->field_860 += 0x74;
        }
        if (buf != 0) {
            try {
                __ct__CMdlLook(buf);
            } catch (...) {
                __throw(0, 0, 0);
            }
            this->field_0x17C8 = (s32)(uintptr_t)buf;
            this->field_85C |= 0x2;
        } else {
            u32 handle = ((CScnItemModelNw4rRootHandle*)(uintptr_t)
                              getScnRootPtr(pParent))
                              ->v09();
            void* p = mtl::MemManager::allocate(0x74, handle);
            if (p != 0) {
                __ct__CMdlLook(p);
            }
            this->field_0x17C8 = (s32)(uintptr_t)p;
        }
        buildMdlLookMatrices((void*)(uintptr_t)this->field_0x17C8, this);
    }

    UVAnm_RegisterPairs(&this->field_0x1730, this);
    EyeAnm_RegisterMats(&this->field_0x1770, this);
    scnImN4ScanUserData(this);

    // Per-material tev rewrite: materials with a subtract/logic blend get the
    // k-color path, the others the plain path; both force stage 0 config.
    {
        nw4r::g3d::ResMdl resMdl(mdl.ptr());
        u32 numMats = resMdl.GetResMatNumEntries();
        for (u32 i = 0; i < numMats; i++) {
            nw4r::g3d::ScnMdl::CopiedMatAccess access(
                (nw4r::g3d::ScnMdl*)this->field_0x147C, i);
            const nw4r::g3d::ResMat mat = resMdl.GetResMat(i);
            nw4r::g3d::ResTev tev = resMdl.GetResTev(i);
            bool kColorPath = true;
            nw4r::g3d::ResMatPix pix = mat.GetResMatPix();
            if (((u32)pix.ptr() & 0x1F) != 0) {
                nw4r::db::Panic(lbl_eu_8056E0A0, 0x154, (const char*)lbl_eu_8056E078);
            }
            _GXBlendMode blendMode;
            _GXBlendFactor srcFac, dstFac;
            _GXLogicOp logicOp;
            pix.GXGetBlendMode(&blendMode, &srcFac, &dstFac, &logicOp);
            if (blendMode == (_GXBlendMode)2 || blendMode == (_GXBlendMode)3) {
                kColorPath = false;
            }
            nw4r::g3d::ResTev tevEx = access.GetResTevEx();
            if (tev.ptr() == 0) {
                nw4r::db::Panic(lbl_eu_8056E0D0, 0x25, lbl_eu_8056E0B0,
                                &lbl_eu_806638F4, &lbl_eu_806638FC);
            }
            nw4r::g3d::ResTev tevExCopy = tevEx;
            u8 numStages = ((const u8*)tev.ptr())[0xC];
            tevExCopy.SetNumTevStages(numStages + 1);
            if (kColorPath) {
                tevExCopy.GXSetTevColorOp((GXTevStageID)0, (GXTevOp)0,
                                          (GXTevBias)0, (GXTevScale)0, 1,
                                          (GXTevRegID)0);
                tevExCopy.GXSetTevColorIn((GXTevStageID)0,
                                          (GXTevColorArg)0xF,
                                          (GXTevColorArg)0xF,
                                          (GXTevColorArg)0xF,
                                          (GXTevColorArg)0);
                tevExCopy.GXSetTevAlphaOp((GXTevStageID)0, (GXTevOp)0,
                                          (GXTevBias)0, (GXTevScale)0, 1,
                                          (GXTevRegID)0);
                tevExCopy.GXSetTevAlphaIn((GXTevStageID)0,
                                          (GXTevAlphaArg)7,
                                          (GXTevAlphaArg)0,
                                          (GXTevAlphaArg)1,
                                          (GXTevAlphaArg)7);
            } else {
                tevExCopy.GXSetTevColorOp((GXTevStageID)0, (GXTevOp)0,
                                          (GXTevBias)0, (GXTevScale)0, 1,
                                          (GXTevRegID)0);
                tevExCopy.GXSetTevColorIn((GXTevStageID)0,
                                          (GXTevColorArg)0xF,
                                          (GXTevColorArg)0xE,
                                          (GXTevColorArg)0,
                                          (GXTevColorArg)0xF);
                tevExCopy.GXSetTevAlphaOp((GXTevStageID)0, (GXTevOp)0,
                                          (GXTevBias)0, (GXTevScale)0, 1,
                                          (GXTevRegID)0);
                tevExCopy.GXSetTevAlphaIn((GXTevStageID)0,
                                          (GXTevAlphaArg)7,
                                          (GXTevAlphaArg)6,
                                          (GXTevAlphaArg)0,
                                          (GXTevAlphaArg)7);
                tevExCopy.GXSetTevKColorSel((GXTevStageID)0,
                                            (GXTevKColorSel)0x1F);
                tevExCopy.GXSetTevKAlphaSel((GXTevStageID)0,
                                            (GXTevKAlphaSel)0x1F);
            }
            tevExCopy.DCStore(false);
        }
    }

    // Effect-act manager registration + per-frame flags.
    this->field_0x14C0 = (u32)&this->mEffectAct;
    EffectActNw4rInitModel(&this->mEffectAct, this);
    simSetFlag2OnTree((CScnItemModel*)this, 1);
    scnImN4UpdateShadowPos(this);
    // Direct float compare against the shared .sdata2 constant (retail
    // keeps no conversion here).
    if (this->value7AC >= lbl_eu_8066A8E8) {
        this->flags7A4 |= 0x40000000;
    }
    u32 shadowOut;
    MaruShadowBuildScaleTable(&this->mMaruShadow, &shadowOut, this);
    if (shadowOut != 0) {
        if (shadowOut & 0x4) {
            ScnEnvLgt_EnableFlag80(&this->mEnvLight, 1);
        } else if (shadowOut & 0x8) {
            ScnEnvLgt_EnableFlag100(&this->mEnvLight, 1);
        }
        if (shadowOut & 0x10) {
            this->flags7A8 |= 0x10;
        } else if (shadowOut & 0x20) {
            this->flags7A8 |= 0x20;
        } else if (shadowOut & 0x40) {
            this->flags7A8 |= 0x40;
        }
    }
}

// Multiple targets map to the same function - single definition
u32 scnImN4GetWord4AC(u8* self) {
    return ((CScnItemModelNw4rEnvLight*)&((CScnItemModelNw4r*)self)->mEnvLight)->field_0x4AC;
}

// CScnItemModelNw4rFrameTbl::~CScnItemModelNw4rFrameTbl (retail 0x804871B0):
// releases the owned frame-id table (id != 0xFFFFFFFF) and resets the fields.
// Defined ahead of the model dtor, so MWCC inlines it there and keeps this copy.
CScnItemModelNw4rFrameTbl::~CScnItemModelNw4rFrameTbl() {
    count = 0;
    if (id != 0xFFFFFFFF) {
        if (data != nullptr) {
            mtl::MemManager::deallocate(data);
            data = nullptr;
        }
    }
    data = nullptr;
    cap = 0;
    id = -1;
}

// ~CScnItemModelNw4r: destroys the g3d scene object; the members (frame
// table, dynamics, eye/UV/mouth anims, material, round shadow, effect act)
// and the CScnItemModel base destroy themselves.
CScnItemModelNw4r::~CScnItemModelNw4r() {
    field_0x147C->Destroy();
}

u32 CScnItemModelNw4r::vfuncA8() { return this->field_0x14C0; }

extern "C" void scnImN4SetShadFlg(u8* self) {
    CScnItemModelNw4r* m = (CScnItemModelNw4r*)self;
    m->shadowNodes[0].field_0x1E |= 1;
    m->shadowNodes[1].field_0x1E |= 1;
}

extern "C" void scnImN4DynStart(u8* self) { MdlDyn_MarkAllDynamic(reinterpret_cast<CMdlDynSet*>(&((CScnItemModelNw4r*)self)->mDynamics)); }

void MdlDyn_AddVecAll(u8* self);
extern "C" void scnImN4DynStop(u8* self) { ((void(*)(void*))MdlDyn_AddVecAll)(&((CScnItemModelNw4r*)self)->mDynamics); }

// scnImN4RefreshVis: refresh per-node visibility for this model's node table.
// The +0x7A4 bit-30 (with bit-16 clear) enables the pass, further gated on
// bit-15; each table entry's scene-node visibility is set when `param` is
// non-zero, the gate is armed, and the entry's flags byte has bits 0/3/2 set
// (0x1/0x8/0x4).
void CScnItemModelNw4r::vfuncA4(u32 param) {
    u32 enabled = 0;
    u32 gate = 0;
    u32 flags = this->flags7A4;
    if ((flags & 2) != 0 && (flags & 0x8000) == 0) {
        enabled = 1;
    }
    if (enabled != 0 && (flags & 0x10000) == 0) {
        gate = 1;
    }
    if (this->member824.field_4 != 0) {
        CScnItemModel824Entry* it = (CScnItemModel824Entry*)this->member824.field_0;
        // End recomputed each iteration (retail reloads both fields).
        while (it != (CScnItemModel824Entry*)this->member824.field_0 +
                               this->member824.field_4) {
            nw4r::g3d::ScnMdl::CopiedVisAccess access(
                (nw4r::g3d::ScnMdl*)this->field_0x147C, it->field_0);
            access.SetVisibilityEx(param != 0 && gate != 0 &&
                                   (it->flags & 1) != 0 &&
                                   (it->flags & 8) != 0 &&
                                   (it->flags & 4) != 0);
            it++;
        }
    }
}

// scnImN4SetTevSwap: for every material in the model, rewrite the four GX
// tev-swap-mode tables so the R/G/B/A channels are reordered: identity
// (0,1,2,3) when `enable` is clear, or a red-mono mapping (0,0,0,3) when
// set. The +0x7A4 bit-4 flag mirrors `enable`; the reference chain is
// notified last (simNotifyVfuncB4).
void CScnItemModelNw4r::vfuncB4(u32 enable) {
    if (enable != 0) {
        this->flags7A4 |= 0x10;
    } else {
        this->flags7A4 &= ~0x10;
    }
    u32 c0, c1, c2, c3;
    if (enable != 0) {
        c0 = 0;
        c1 = 0;
        c2 = 0;
        c3 = 3;
    } else {
        c0 = 0;
        c1 = 1;
        c2 = 2;
        c3 = 3;
    }
    for (u32 i = 0;
         i < nw4r::g3d::ResMdl(this->field_0x146C).GetResMatNumEntries();
         i++) {
        nw4r::g3d::ScnMdl::CopiedMatAccess access(
            (nw4r::g3d::ScnMdl*)this->field_0x147C, i);
        // Declared before `tev` to match retail's stack slot order.
        GXTevColorChan chan;
        nw4r::g3d::ResTev tev = access.GetResTevEx();
        // Retail keeps the four swap-table slots fully unrolled.
        if (tev.GXGetTevSwapModeTable((GXTevSwapSel)0, &chan, &chan,
                                      &chan, &chan)) {
            tev.GXSetTevSwapModeTable((GXTevSwapSel)0,
                                      (GXTevColorChan)c0,
                                      (GXTevColorChan)c1,
                                      (GXTevColorChan)c2,
                                      (GXTevColorChan)c3);
        }
        if (tev.GXGetTevSwapModeTable((GXTevSwapSel)1, &chan, &chan,
                                      &chan, &chan)) {
            tev.GXSetTevSwapModeTable((GXTevSwapSel)1,
                                      (GXTevColorChan)c0,
                                      (GXTevColorChan)c1,
                                      (GXTevColorChan)c2,
                                      (GXTevColorChan)c3);
        }
        if (tev.GXGetTevSwapModeTable((GXTevSwapSel)2, &chan, &chan,
                                      &chan, &chan)) {
            tev.GXSetTevSwapModeTable((GXTevSwapSel)2,
                                      (GXTevColorChan)c0,
                                      (GXTevColorChan)c1,
                                      (GXTevColorChan)c2,
                                      (GXTevColorChan)c3);
        }
        if (tev.GXGetTevSwapModeTable((GXTevSwapSel)3, &chan, &chan,
                                      &chan, &chan)) {
            tev.GXSetTevSwapModeTable((GXTevSwapSel)3,
                                      (GXTevColorChan)c0,
                                      (GXTevColorChan)c1,
                                      (GXTevColorChan)c2,
                                      (GXTevColorChan)c3);
        }
    }
    ((CScnItemModel*)this)->CScnItemModel::vfuncB4(enable);
}

// Called through the vtable with r4/r5 live: the retail tail-branch passes
// them straight to the mouth helpers, so use a one-argument function-pointer
// view of the canonical C-linkage declarations in CMdlMouth.hpp.
void CScnItemModelNw4r::vfunc58() { ((void(*)(void*))MdlMouthSetMode)(&this->field_0x1700); }
void CScnItemModelNw4r::vfunc5C() { ((void(*)(void*))MdlMouthSetValue)(&this->field_0x1700); }

u32 CScnItemModelNw4r::vfunc60() { return (u32)this->field_0x1700.field_0x08; }

// scnImN4FwdEyeAnim: forward `param` to the chain-last node's vtable-0x64
// handler (when linked), then to the +0x1770 eye-anim state machine.
void CScnItemModelNw4r::vfunc64(u32 param) {
    CScnItemModel* node = this->field_0x7C4;
    if (node != 0) {
        node->vfunc64(param);
    }
    EyeAnm_SetState(&this->field_0x1770, param);
}

// Virtual dispatch target: v_i at vtable offset 8+4*i (MWCC RTTI header).
struct VTarget {
    virtual void v0() = 0;
    virtual void v1() = 0;
    virtual void v2() = 0;
    virtual void v3() = 0;
    virtual void v4() = 0;
    virtual void v5() = 0;
    virtual void v6() = 0;
    virtual void v7() = 0;
    virtual void v8() = 0;
    virtual void v9() = 0;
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
    virtual void* v24() = 0;
    virtual ~VTarget() {}
};

void* CScnItemModelNw4r::vfunc68() {
    void* obj = this->field_0x7C4;
    if (obj != 0) return ((VTarget*)obj)->v24();
    return (void*)this->field_0x1770.value2C;
}

// Shared tail of scnImN4UpdateVis's flag-dispatch (retail inlines it three times):
// syncs the camera-hookup bit trio (+0x7A4 bit-21 / bit-25, +0x7A8 bit-8)
// against the +0x7A4 bit-25 busy state, arming/clearing the bits, then
// refreshes the hookup via RootNw4r_DetachCamChild (when the +0x7A4 bit-25 flag is
// set) or RootNw4r_AttachCamOne, gated on the +0x1000 flag.
static inline void Func80487EE0Tail(CScnItemModelNw4r* self) {
    u32 flags = self->flags7A4;
    u32 comb = ((flags & 0x00200000) ? 1 : 0) |
               ((flags & 0x04000000) ? 1 : 0) |
               ((self->flags7A8 & 0x100) ? 1 : 0);
    u32 busy = (flags & 0x04000000) ? 1 : 0;
    if (busy == comb) {
        return;
    }
    if (comb != 0) {
        self->flags7A4 |= 0x04000000;
    } else {
        // Retail clears bits 25 and 24 at once.
        self->flags7A4 &= ~0x06000000;
    }
    flags = self->flags7A4;
    if (flags & 0x04000000) {
        if (!(flags & 0x1000)) {
            return;
        }
        if (RootNw4r_DetachCamChild((CScnRootNw4r*)self->mParent->mUnk8C,
                          (CScnCamLayout*)self) != 0) {
            self->flags7A4 |= 0x1000;
        } else {
            // Retail clears bits 12 and 11 at once.
            self->flags7A4 &= ~0x3000;
        }
    } else {
        if (flags & 0x1000) {
            return;
        }
        if (RootNw4r_AttachCamOne((CScnRootNw4r*)self->mParent->mUnk8C,
                          (CScnCamLayout*)self) != 0) {
            self->flags7A4 |= 0x1000;
        } else {
            self->flags7A4 &= ~0x3000;
        }
    }
}

// scnImN4UpdateVis: per-frame visibility/fade update. Copies the first
// frame-table entry (low u16) into the scene object's +0x122 slot, resets
// the +0x16C4 frame counter and refreshes the fade: the fade value comes
// from the owner's fade-control object (+0x84 sub, +8 float), combined with
// the fade-walk result (simGetLeafDist7B0, forced to 1.0 by the +0x7A8 bit-2
// flag) through the +0x16BC latch, then pushed to the +0x1484 (vtable-0x24)
// / +0x1488 / +0x148C (vtable-0x28) anim handles. The +0x7A4 bit-16 hidden
// flag is then re-evaluated from the owner's node-list distance checks, and
// the bit-4/bit-5 camera-hookup latches are advanced (RootNw4r_DetachCamChild /
// RootNw4r_AttachCamOne gated by the +0x1000 flag).
void CScnItemModelNw4r::update() {
    // Dead initializer: births oldBit's web before the this-copy so MWCC
    // colors it r31 (retail order); the store itself folds away.
    u32 oldBit = 0;
    if (this->mFrameTbl.count != 0) {
        // Retail loads the full word and stores the low half.
        ((CScnItemModelNw4rScnObj122*)this->field_0x147C)->field_0x122 =
            (u16)*this->mFrameTbl.data;
    }
    this->field_0x16C4 = 0;
    ((CScnItemModel*)this)->CScnItemModel::update();
    if (this->flags7A4 & 0x1000) {
        EyeAnm_TickBlink(&this->field_0x1770);
        MdlMouthTeardown(&this->field_0x1700);
        f32 fade = this->mParent->mFrame84->mElapsed;
        f32 f = simGetLeafDist7B0((CScnItemModel*)this);
        if (this->flags7A8 & 4) {
            f = 1.0f;
        }
        if (this->field_0x1484 != 0) {
            ((CScnItemModelNw4rAnimV24*)this->field_0x1484)->v07(fade);
        }
        // Fade-latch state machine: when the fade walks (non-zero) while the
        // base value f is held at zero, remember it; otherwise fold a
        // remembered latch back in once and clear it.
        if (0.0f != fade && 0.0f == f) {
            this->field_0x16BC = fade;
        } else {
            if (0.0f != this->field_0x16BC) {
                if (0.0f != f) {
                    fade = this->field_0x16BC;
                }
                this->field_0x16BC = 0.0f;
            }
        }
        f = fade * f;
        if (f < 0.001f) {
            f = 0.0f;
        }
        if (0.0f != f && !(this->flags7A8 & 0x200)) {
            f = 1.0f;
        }
        if (this->field_0x1488 != 0) {
            ((CScnItemModelNw4rAnimV28*)this->field_0x1488)->v08(f);
        }
        if (this->field_0x148C != 0) {
            ((CScnItemModelNw4rAnimV28*)this->field_0x148C)->v08(f);
        }
    }
    if (!(this->flags7A4 & 0x20) && this->field_854 == 0) {
        this->field_0x147C->SetMtx(nw4r::g3d::ScnObj::MTX_LOCAL,
                                   *(const nw4r::math::MTX34*)&this->mTransform.mLocalMat);
    }
    ((CScnItemModelNw4rScnScale*)this->field_0x147C)->mScale[0] =
        this->value304;
    ((CScnItemModelNw4rScnScale*)this->field_0x147C)->mScale[1] =
        this->value308;
    ((CScnItemModelNw4rScnScale*)this->field_0x147C)->mScale[2] =
        this->value30C;
    if (this->flags7A4 & 0x1000) {
        MdlDyn_UpdateAnimSpeed(reinterpret_cast<CMdlDynModelRef*>(&this->mDynamics));
    }
    if (!(this->flags7A4 & 0x1000)) {
        if (((CScnItemModelNw4rV74*)this)->v27() == 0 &&
            !(simGetLeafFlagBit9(this) != 0 && simQueryLeafAnim(this) != 0)) {
            // Re-evaluate the +0x7A4 bit-16 hidden flag from the owner's
            // nodelist distance checks and notify on change.
            oldBit = (this->flags7A4 & 0x10000) ? 1 : 0;
            if (this->flags7A8 & 0x80) {
                this->flags7A4 &= ~0x10000;
            } else {
                void* obj = Scn_FindCamItem(this->mParent, -1);
                if (((CScnItemModelNw4rV20*)obj)
                        ->v06(&this->value2DC) == 0) {
                    this->flags7A4 |= 0x10000;
                } else {
                    this->flags7A4 &= ~0x10000;
                }
                u32 flags = this->flags7A4;
                if (!(flags & 0x400000) && !(flags & 0x10000)) {
                    CScnItemModelNw4rB4V10* b4 =
                        (CScnItemModelNw4rB4V10*)this->mParent->unkB4;
                    if (b4 != 0) {
                        if (b4->v02(&this->value2DC,
                                    this->value2E8) != 0) {
                            this->flags7A4 |= 0x10000;
                        } else {
                            this->flags7A4 &= ~0x10000;
                        }
                    }
                }
            }
            if (oldBit != ((this->flags7A4 & 0x10000) ? 1 : 0)) {
                ((CScnItemModel*)this)->vfuncA4(1);
            }
            this->flags7A8 |= 0x400;
        }
    }
    // Flag dispatch: the busy/hookup bit combos decide whether the flag
    // setter runs with enable=1 or enable=0 before the shared tail.
    u32 flags = this->flags7A4;
    if (flags & 0x08000000) {
        u32 hidden = (flags & 0x10000) ? 1 : 0;
        u32 hook = (flags & 0x04000000) ? 1 : 0;
        if (hidden != 0) {
            if (hook == 0) {
                simSetFlag2000000(this, 1);
                Func80487EE0Tail(this);
            }
        } else if (hook != 0) {
            simSetFlag2000000(this, 0);
            Func80487EE0Tail(this);
        }
    } else if (flags & 0x04000000) {
        simSetFlag2000000(this, 0);
        Func80487EE0Tail(this);
    }
}

// scnImN4SyncScale: fade refresh (simRefreshFadeChain), then set the +0x310 scale
// triple: from the +0x14AC model object's floats when present, else
// bit-copy the act-data transform's previous position (mPrevPos x/y/z) into
// the +0x310/+0x314/+0x318 slots.
void CScnItemModelNw4r::vfuncD0() {
    ((CScnItemModel*)this)->CScnItemModel::vfuncD0();
    CScnItemModelNw4r14AC* src = this->field_0x14AC;
    if (src != 0) {
        this->value310 = src->f0xC;
        this->value314 = src->f0x1C;
        this->value318 = src->f0x2C;
    } else {
        ml::CAttrTransform* t = (ml::CAttrTransform*)simGetLeafActData(this);
        // Two u32 copies with the +4 store first (retail's exact order and
        // register colors: x->r4, y->r0, then stores 0x314, 0x310).
        u32 lo = *(u32*)&t->mPrevPos.x;
        u32 hi = *(u32*)&t->mPrevPos.y;
        *(u32*)&this->value314 = hi;
        *(u32*)&this->value310 = lo;
        *(u32*)&this->value318 = *(u32*)&t->mPrevPos.z;
    }
}

// scnImN4PushXform: model transform refresh - update the act-data transform,
// push the +0x240 matrix into the g3d scene object (SetMtx), then copy the
// +0x304 scale triple into its ScnLeaf scale slot.
extern "C" void scnImN4PushXform(CScnItemModelNw4r* self) {
    ((ml::CAttrTransform*)simGetLeafActData(self))->update();
    self->field_0x147C->SetMtx(nw4r::g3d::ScnObj::MTX_LOCAL,
                               *(const nw4r::math::MTX34*)&self->mTransform.mLocalMat);
    CScnItemModelNw4rScnScale* scn = (CScnItemModelNw4rScnScale*)self->field_0x147C;
    scn->mScale[0] = self->value304;
    scn->mScale[1] = self->value308;
    scn->mScale[2] = self->value30C;
}

u32 CScnItemModelNw4r::vfunc74() {
    u32 r = 0;
    if (this->field_0x7C8 != 0 || this->field_854 != 0 || (this->flags7A8 & 0x800)) {
        r = 1;
    }
    return r;
}

// scnImN4UpdateXform: per-frame model transform refresh. Clears the +0x16C2 u16
// flag; when the bit-26 busy flag is set, rebuilds the +0x2DC bounding vec
// (from the +0x14AC source object's translate when present, else from the
// summed +0x2EC/+0x2F8 box extents halved and scaled by the +0x304 scale
// triple, with +0x2E8 = +0x7AC radius * max(scale)), then rotates it by the
// act-data mLocalMat. While the +0x824 node table is populated and the
// +0x7A8 bit-10 flag is clear, re-evaluates the +0x7A4 bit-16 hidden flag
// via the owner's nodelist (vtable-0x20) and the +0xB4 distance check
// (vtable-0x10), notifying via the vtable-0xA4 virtual when it changes.
// Finally updates the +0x7A0/+0x17A0 sub-object state gated on the
// +0x7A4/+0x7A8 flag combos.
void CScnItemModelNw4r::apply() {
    this->field_0x16C2 = 0;
    if (this->flags7A4 & 0x04000000) {
        if (this->field_0x14AC != 0) {
            this->value2DC = this->field_0x14B4.x;
            this->value2E0 = this->field_0x14B4.y;
            this->value2E4 = this->field_0x14B4.z;
            PSMTXMultVec(((ml::CAttrTransform*)simGetLeafActData(this))->mLocalMat.m,
                         (const Vec*)&this->value2DC,
                         (Vec*)&this->value2DC);
        } else {
            // Halve the summed bbox extents, scale by the per-axis scale
            // triple, then track the max scale for the radius.
            f32 X = this->value304 *
                    (0.5f * (this->value2F8 + this->value2EC));
            f32 Y = this->value308 *
                    (0.5f * (this->value2FC + this->value2F0));
            f32 Z = this->value30C *
                    (0.5f * (this->value300 + this->value2F4));
            this->value2DC = X;
            this->value2E0 = Y;
            this->value2E4 = Z;
            f32 mx = this->value308 > this->value304 ? this->value308
                                                            : this->value304;
            if (this->value30C > mx) {
                mx = this->value30C;
            }
            this->value2E8 = this->value7AC * mx;
            PSMTXMultVec(((ml::CAttrTransform*)simGetLeafActData(this))->mLocalMat.m,
                         (const Vec*)&this->value2DC,
                         (Vec*)&this->value2DC);
        }
    }
    // Pre-read of the +0x7A4 bit-16 hidden state for the change-notify below.
    u32 oldBit16 = (this->flags7A4 >> 16) & 1;
    if (this->member824.field_4 != 0) {
        if (!(this->flags7A8 & 0x400)) {
            if (!(this->flags7A8 & 0x80)) {
                if (!((CScnItemModelNw4rV20*)Scn_FindCamItem(this->mParent, -1))
                          ->v06(&this->value2DC)) {
                    this->flags7A4 |= 0x10000;
                } else {
                    this->flags7A4 &= ~0x10000;
                }
                u32 f3 = this->flags7A4;
                if (!(f3 & 0x400000) && !(f3 & 0x10000)) {
                    CScnItemModelNw4rB4V10* b4 =
                        (CScnItemModelNw4rB4V10*)this->mParent->unkB4;
                    if (b4 != 0) {
                        if (b4->v02(&this->value2DC, this->value2E8) != 0) {
                            this->flags7A4 |= 0x10000;
                        } else {
                            this->flags7A4 &= ~0x10000;
                        }
                    }
                }
            } else {
                this->flags7A4 &= ~0x10000;
            }
            if (oldBit16 != ((this->flags7A4 >> 16) & 1)) {
                ((CScnItemModel*)this)->vfuncA4(1);
            }
            this->flags7A8 |= 0x400;
        }
        this->flags7A8 &= ~0x400;
    }
    // Flag dispatch: bit-26 busy or the all-set combo skips the refresh.
    u32 f4 = this->flags7A4;
    int skip = 0;
    if (!(f4 & 0x04000000)) {
        if ((f4 & 2) && !(f4 & 0x8000) && !(f4 & 0x10000)) {
            skip = 1;
        }
    }
    if (skip == 0) {
        if ((f4 & 1) && (f4 & 0x01000000) && !(f4 & 0x20) && this->field_854 == 0) {
            this->mEnvLight.mFlags &= ~2;
        }
        if (!(this->flags7A8 & 0x1000)) {
            MdlDyn_MarkAllDynamic(reinterpret_cast<CMdlDynSet*>(&this->mDynamics));
        }
    }
}

void scnImN4NotifyMat(CScnItemModelNw4r* self, u32 param, CScnItemModelNw4r* other);

// scnImN4LinkGrpA: after linking `other` into this model's reference list
// (simLinkSlot7B4), append other's scene object to the +0x1474 ScnGroup
// (Insert at mNumScnObj), then forward to scnImN4NotifyMat. The forward call
// goes through a cast pointer so the empty stub is not auto-inlined away.
int CScnItemModelNw4r::vfuncAC(CScnItemModel* node) {
    CScnItemModelNw4r* other = static_cast<CScnItemModelNw4r*>(node);
    if (CScnItemModel::vfuncAC(node)) {
        nw4r::g3d::ScnGroup* group = this->field_0x1474;
        u32 r = group->Insert(group->Size(), other->field_0x147C);
        ((void (*)(CScnItemModelNw4r*, u32, CScnItemModelNw4r*))scnImN4NotifyMat)(
            this, 0, other);
        return r;
    }
    return 0;
}

// scnImN4PoolHasSpc: buffer space check for the +0x860 pool. Returns whether
// `amount` more bytes fit in the 0xC00-byte region starting at +0x864.
// Unsigned `>` selects MWCC's branchless cntlzw compare idiom (xor/cntlzw/
// slw/srwi 31 - the high differing bit of (free ^ amount) is tested in free).
extern "C" u32 scnImN4PoolHasSpc(CScnItemModelNw4r* self, u32 amount) {
    u32 free = 0xC00 - self->field_860;
    return free > amount;
}

// Buffer sub-allocation from the +0x860 counter: check amount < 0xC00 - used,
// return a pointer into the +0x864 region, bump the counter.
struct CScnItemModelNw4rAlloc {
    u8 _pad[0x860];
    volatile u32 used;    // 0x860
    u8 data[0x864];       // buffer base 0x864 (1-byte member to anchor offset)
};

#pragma push
#pragma optimization_level 1
void* scnImN4PoolAlloc(void* self, u32 amount) {
    CScnItemModelNw4rAlloc* buf = (CScnItemModelNw4rAlloc*)self;
    // The +0x860 counter is read again inside the success path (retail
    // reloads it: the check and the update are separate volatile reads).
    if (amount < 0xC00u - buf->used) goto success;
    return 0;
success:
    u32 used = buf->used;
    u8* p = (u8*)buf + used;
    buf->used = used + amount;
    return p + 0x864;
}
#pragma pop

// scnImN4BuildNodeA: (re)build the +0x1494 node table. Sets the model's
// working param (simSetFlag20Link), then sizes the table from the resource's
// node count (8 bytes per node). When it fits in the +0x864 static pool,
// carve it out of the +0x860 counter and flag it (0x85C bit 2); otherwise
// allocate from the owner's heap. The +0x860 reads are volatile (retail
// reloads the counter for the check and for the carve).
void CScnItemModelNw4r::vfuncD4(CScnItemModel* parent) {
    CScnItemModel::vfuncD4(parent);
    u32 size = nw4r::g3d::ResMdl(this->field_0x146C).GetResNodeNumEntries() * 8;
    CScnItemModelNw4rAlloc* pool = (CScnItemModelNw4rAlloc*)this;
    // Exact-fit leaves the table NULL but still raises the pool flag; the
    // counter is re-read inside the carve (retail reloads it).
    void* p;
    u32 freeBytes = 0xC00u - pool->used;
    if (size >= freeBytes)
        goto alloc_path;
    if (size < freeBytes)
        goto carve_path;
    p = NULL;
    goto store_path;
carve_path : {
    u32 used = pool->used;
    p = pool->data + used;
    pool->used = used + size;
}
store_path:
    this->field_0x1494 = p;
    this->field_85C |= 4;
    return;
alloc_path:
    this->field_0x1494 = mtl::MemManager::allocate_head(
        Scn_CallUnk8C_V8(this->mParent), size, 4);
}

// scnImN4LinkGrpB: link `other` into this model's reference list
// (simLinkModel7C4), append other's scene object to the +0x1478 ScnGroup
// (Insert at its Size), then forward to scnImN4NotifyMat. Returns the Insert
// result; 0 when the link was rejected.
int CScnItemModelNw4r::vfuncB0(CScnItemModel* node) {
    CScnItemModelNw4r* other = static_cast<CScnItemModelNw4r*>(node);
    // Retail shape: body inside the taken branch, zero-return falls through
    // to the epilogue path.
    if (CScnItemModel::vfuncB0(node) != 0) {
        nw4r::g3d::ScnGroup* group = this->field_0x1478;
        u32 r = group->Insert(group->Size(), other->field_0x147C);
        ((void (*)(CScnItemModelNw4r*, u32, CScnItemModelNw4r*))scnImN4NotifyMat)(
            this, 0, other);
        return r;
    }
    return 0;
}

// scnImN4BuildNodeB: like scnImN4BuildNodeA, but for the +0x1498 node table
// (simSetFlag100Link setup, 0x85C bit 3 flag). Three-way size/free compare
// (retail keeps the unreachable exact-fit NULL case); the +0x860 counter is
// re-read inside the carve (retail reloads it).
void CScnItemModelNw4r::vfuncD8(CScnItemModel* node) {
    CScnItemModel::vfuncD8(node);
    u32 size = nw4r::g3d::ResMdl(this->field_0x146C).GetResNodeNumEntries() * 8;
    CScnItemModelNw4rAlloc* pool = (CScnItemModelNw4rAlloc*)this;
    void* p;
    u32 freeBytes = 0xC00u - pool->used;
    if (size >= freeBytes)
        goto alloc_path;
    if (size < freeBytes)
        goto carve_path;
    p = NULL;
    goto store_path;
carve_path : {
    u32 used = pool->used;
    p = pool->data + used;
    pool->used = used + size;
}
store_path:
    this->field_0x1498 = p;
    this->field_85C |= 8;
    return;
alloc_path:
    this->field_0x1498 = mtl::MemManager::allocate_head(
        Scn_CallUnk8C_V8(this->mParent), size, 4);
}

// scnImN4UnlinkChain: unlink the +0x7C4 chain model. Notify the material chain
// (scnImN4NotifyMat), drop the chain model's scene object from the +0x1478
// group, release the chain model (Scn_IsAnimActiveOrNull), clear the link, free the
// +0x1498 node table unless the +0x85C bit-3 pool flag is set, and clear the
// +0x7A4 bit-0x80 visibility flag. The scnImN4NotifyMat call goes through a cast
// pointer (C-linkage forward decl above) so the reloc keeps the unmangled
// name, matching the other call sites.
void CScnItemModelNw4r::vfuncB8() {
    if (this->field_0x7C4 != 0) {
        ((void (*)(CScnItemModelNw4r*, u32, CScnItemModelNw4r*))scnImN4NotifyMat)(
            this, 1, (CScnItemModelNw4r*)this->field_0x7C4);
        this->field_0x1478->Remove(
            ((CScnItemModelNw4r*)this->field_0x7C4)->field_0x147C);
        Scn_IsAnimActiveOrNull(this->field_0x7C4);
        this->field_0x7C4 = 0;
        if ((this->field_85C & 8) == 0) {
            if (this->field_0x1498 != 0) {
                mtl::MemManager::deallocate(this->field_0x1498);
                this->field_0x1498 = 0;
            }
        } else {
            this->field_0x1498 = 0;
        }
        this->flags7A4 &= ~0x100;
        this->field_0x149E = 0;
    }
}

// scnImN4Teardown: teardown of a CScnItemModelNw4r (see retail flow).
void CScnItemModelNw4r::vfuncCC() {
    scn80496ReleaseChildren(&this->mChrAnim);
    ((CScnItemModel*)this)->CScnItemModel::vfuncCC();

    this->member824.field_4 = 0;
    if (this->member824.field_C != 0xFFFFFFFF) {
        if (this->member824.field_0 != 0) {
            mtl::MemManager::deallocate(this->member824.field_0);
            this->member824.field_0 = 0;
        }
    }
    this->member824.field_0 = 0;
    this->member824.field_8 = 0;
    this->member824.field_C = -1;
    this->mFrameTbl.count = 0;
    if (this->mFrameTbl.id != 0xFFFFFFFF) {
        if (this->mFrameTbl.data != 0) {
            mtl::MemManager::deallocate(this->mFrameTbl.data);
            this->mFrameTbl.data = 0;
        }
    }
    this->mFrameTbl.data = 0;
    this->mFrameTbl.cap = 0;
    this->mFrameTbl.id = -1;
    __dt__804E5DE0(&this->mMaterial);
    if (!(this->field_85C & 4)) {
        if (this->field_0x1494 != 0) {
            mtl::MemManager::deallocate(this->field_0x1494);
            this->field_0x1494 = 0;
        }
    } else {
        this->field_0x1494 = 0;
    }
    // Retail re-reads each slot from memory for every step of the unlink.
    for (u16 i = 0; i < 4; i++) {
        if (this->slots7B4[i] != 0) {
            ((void (*)(CScnItemModelNw4r*, u32,
                       CScnItemModelNw4r*))scnImN4NotifyMat)(this, 1,
                                                          static_cast<CScnItemModelNw4r*>(this->slots7B4[i]));
            this->field_0x1474->Remove(static_cast<CScnItemModelNw4r*>(this->slots7B4[i])->field_0x147C);
            Scn_IsAnimActiveOrNull((CScnItemModel*)this->slots7B4[i]);
            this->slots7B4[i] = 0;
        }
    }
    ((CScnItemModelNw4rVtbl*)this)->v44();
    if (this->field_0x1490 != 0) {
        ((nw4r::g3d::G3dObj*)this->field_0x1490)->Destroy();
        this->field_0x1490 = 0;
    }
    if (this->field_0x1488 != 0) {
        ((nw4r::g3d::ScnMdl*)this->field_0x147C)->RemoveAnmObj(
            (nw4r::g3d::AnmObj*)this->field_0x1488);
        ((nw4r::g3d::G3dObj*)this->field_0x1488)->Destroy();
    }
    if (this->field_0x148C != 0) {
        ((nw4r::g3d::ScnMdl*)this->field_0x147C)->RemoveAnmObj(
            (nw4r::g3d::AnmObj*)this->field_0x148C);
        ((nw4r::g3d::G3dObj*)this->field_0x148C)->Destroy();
    }
    // Owner handle kept in a local (retail r28) across both getScnRootSlot10
    // calls.
    CScn* owner = this->mParent;
    if (this->field_0x1484 != 0) {
        CScnItemModelNw4rRoot2888* root =
            (CScnItemModelNw4rRoot2888*)getScnRootSlot10(owner);
        if (root->field_0x2888 == (u32)this->field_0x1484) {
            static_cast<nw4r::g3d::ScnRoot*>(getScnRootSlot10(owner))->RemoveAnmScn();
        }
        ((nw4r::g3d::G3dObj*)this->field_0x1484)->Destroy();
    }
    if (!(this->field_85C & 2)) {
        if (this->field_0x17C8 != 0) {
            // Inlined ReleaseChecked keeps retail's dead second null-test.
            ((CScnItemModelNw4rLook*)this->field_0x17C8)->ReleaseChecked();
            this->field_0x17C8 = 0;
        }
    }
    MdlDyn_FreeAll(&this->mDynamics);
    u32 f = this->flags7A4;
    if (!(f & 0x20) && !(f & 0x100) && !(f & 0x04000000)) {
        RootNw4r_DetachCamChild((CScnRootNw4r*)this->mParent->mUnk8C, (CScnCamLayout*)this);
    }
    if (this->field_0x1470 != 0) {
        this->field_0x1470->Remove((nw4r::g3d::ScnObj*)this->field_0x1474);
        this->field_0x1470->Remove((nw4r::g3d::ScnObj*)this->field_0x1478);
        this->field_0x1470->Remove((nw4r::g3d::ScnObj*)this->field_0x1480);
        ((nw4r::g3d::G3dObj*)this->field_0x1480)->Destroy();
        this->field_0x1480 = 0;
        ((nw4r::g3d::G3dObj*)this->field_0x1474)->Destroy();
        this->field_0x1474 = 0;
        ((nw4r::g3d::G3dObj*)this->field_0x1478)->Destroy();
        this->field_0x1478 = 0;
        ((nw4r::g3d::G3dObj*)this->field_0x1470)->Destroy();
        this->field_0x1470 = 0;
    }
}

// scnImN4NotifyMat: notify the +0x16C8 material sub-object of every live model
// in the +0x7B4 reference list and the +0x7C4 link (skipping `other`), then
// notify this model and `other` themselves. notifyGroupChain propagates the
// (param, model) pair to each sub-object.
void scnImN4NotifyMat(CScnItemModelNw4r* self, u32 param, CScnItemModelNw4r* other) {
    for (u32 i = 0; i < 4; i++) {
        CScnItemModelNw4r* m = static_cast<CScnItemModelNw4r*>(self->slots7B4[i]);
        if (m != 0 && other != m) {
            notifyGroupChain(&m->mMaterial, param, other);
            notifyGroupChain(&other->mMaterial, param, m);
        }
    }
    CScnItemModelNw4r* link = (CScnItemModelNw4r*)self->field_0x7C4;
    if (link != 0 && other != link) {
        notifyGroupChain(&link->mMaterial, param, other);
        notifyGroupChain(&other->mMaterial, param, link);
    }
    notifyGroupChain(&self->mMaterial, param, other);
    notifyGroupChain(&other->mMaterial, param, self);
}

extern "C" void applyCullByGroup(u8* self);
extern "C" void scnImN4MatFn(u8* self) { ((void(*)(void*))applyCullByGroup)((u8*)&((CScnItemModelNw4r*)self)->mMaterial); }

// scnImN4OnMatArg: like scnImN4OnMatAct, but the chain notify carries an argument.
void CScnItemModelNw4r::vfunc8C(u32 param) {
    if (applyAmbientAll(&this->mMaterial)) {
        ((CScnItemModel*)this)->CScnItemModel::vfunc8C(param);
    }
}

// scnImN4CheckMat: when the material sub-object reports activity, OR its
// status with the chain-wide 2-arg query and return whether either is
// non-zero (bool-ized via retail's neg/or/srwi setnz).
int CScnItemModelNw4r::vfunc90(const void* a, u32 b) {
    int v = applyAmbientByLight(&this->mMaterial, (ml::CVec3*)a, b);
    if (v != 0) {
        v = (v | ((CScnItemModel*)this)->CScnItemModel::vfunc90((const void*)a, b)) != 0;
    }
    return v;
}

// scnImN4CopyBlk76C: copy the 12-byte block at src onto self+0x76C, then
// propagate to linked models (tail call). The pair is loaded as two words
// and stored reversed (w1 at +4, w0 at +0); `#pragma scheduling off` is
// required to stop the -O4 scheduler hoisting the tail load above the pair
// stores (retail keeps lwz r5,0; lwz r0,4; stw; stw; lwz r0,8; stw).
#pragma push
#pragma scheduling off
void CScnItemModelNw4r::vfunc94(const CScnItemModelBlock76C* src) {
    const u32* words = reinterpret_cast<const u32*>(src);
    u32* dst = reinterpret_cast<u32*>(mEnvLight.mAmbColor);
    u32 w0 = words[0];
    u32 w1 = words[1];
    dst[1] = w1;
    dst[0] = w0;
    dst[2] = words[2];
    CScnItemModel::vfunc94(src);
}
#pragma pop

// scnImN4OnMatAct: when the material sub-object reports activity
// (applyAmbientArray), notify the whole model chain (simNotifyReadyTree walks the
// reference lists calling the vtable-0x98 virtual).
void CScnItemModelNw4r::vfunc98() {
    if (applyAmbientArray(&this->mMaterial)) {
        ((CScnItemModel*)this)->CScnItemModel::vfunc98();
    }
}

// Material colour rows (4 groups of r,g,b) selected by scnImN4SyncMatCol from
// the +0x7A8 mode. Retail .data starts with it, right before the vtable (the
// jp split already puts it in this TU).
float sMatColorTable[12] = {
    0.7f, 0.5f, 0.5f,
    0.75f, 1.0f, 1.0f,
    0.7f, 0.3f, 0.3f,
    0.3f, 0.7f, 0.7f,
};

// scnImN4SyncMatCol: when the material sub-object reports activity
// (applyAmbientByLight with a zero color vector), reset the anim helpers and
// update the +0x78C..0x798 color quadruple from the 12-float table at
// sMatColorTable (4 groups of 3), selecting the row by the +0x7A8 mode
// bits 0x10/0x20/0x40 (falling back to `arg2`). The vtable-0x9C chain
// notify (simNotifyVfunc9C) is always issued at the end.
void CScnItemModelNw4r::vfunc9C(u32 arg2, u32 arg3) {
    const float* tbl = sMatColorTable;
    u32 mode = arg2;
    ml::CVec3 vec;
    vec.x = 1.0f;
    vec.y = 1.0f;
    vec.z = 1.0f;
    if (applyAmbientByLight(&this->mMaterial, &vec, 0) != 0) {
        if (arg3 == 0) {
            simSetFlag1Tree((CScnItemModel*)this, 1);
            simSetFlag1MTree(this, 1);
            this->mEnvLight.mFlags |= 8;
        }
        u32 flags = this->flags7A8;
        if (flags & 0x10) {
            mode = 0;
        } else if (flags & 0x20) {
            mode = 1;
        } else if (flags & 0x40) {
            mode = 2;
        }
        switch (mode) {
        case 3:
            this->mEnvLight.mFlags |= 0x10;
            // fall through
        case 0:
            this->mEnvLight.mDirColor[1] = tbl[0];
            this->mEnvLight.mDirColor[0] = tbl[6];
            this->mEnvLight.mDirColorA = tbl[3];
            this->mEnvLight.mDirColor[2] = tbl[9];
            break;
        case 1:
            this->mEnvLight.mDirColor[1] = tbl[1];
            this->mEnvLight.mDirColor[0] = tbl[7];
            this->mEnvLight.mDirColorA = tbl[4];
            this->mEnvLight.mDirColor[2] = tbl[10];
            break;
        case 2:
            this->mEnvLight.mDirColor[1] = tbl[2];
            this->mEnvLight.mDirColor[0] = tbl[8];
            this->mEnvLight.mDirColorA = tbl[5];
            this->mEnvLight.mDirColor[2] = tbl[11];
            break;
        }
    }
    ((CScnItemModel*)this)->CScnItemModel::vfunc9C(mode, 1);
}

// scnImN4ResetAnims: reset both material/anim helpers to 0, then invoke the
// no-arg vtable-0x98 notify (CScnItemModel::vfunc98) on the model.
void CScnItemModelNw4r::vfuncA0() {
    simSetFlag1Tree((CScnItemModel*)this, 0);
    simSetFlag1MTree(this, 0);
    ((CScnItemModel*)this)->vfunc98();
}

// scnImN4AddFrameId: add `value` to the +0x17CC u32 frame table when absent
// (linear scan), then bubble-sort the table ascending (adjacent swaps,
// repeat while a pass changed anything).
extern "C" void scnImN4AddFrameId(CScnItemModelNw4r* self, u32 value) {
    u32* p = *(u32**)&self->mFrameTbl.data;
    u32* const end = p + self->mFrameTbl.count;
    while (p != end && *p != value) {
        p++;
    }
    if (p != end) {
        return;
    }
    // Append via post-increment: one count read feeds both the index and
    // the updated count (retail's exact dataflow).
    self->mFrameTbl.data[self->mFrameTbl.count++] = value;

    bool swapped;
    do {
        swapped = false;
        u32* q = self->mFrameTbl.data;
        // Table base/count are member expressions, re-evaluated by the
        // condition on every pass (retail reloads both words).
        while (q != self->mFrameTbl.data + self->mFrameTbl.count) {
            if (q + 1 == self->mFrameTbl.data + self->mFrameTbl.count) break;
            u32 next = q[1];
            u32 cur = q[0];
            if (cur > next) {
                q[1] = cur;
                swapped = true;
                q[0] = next;
            }
            q++;
        }
    } while (swapped);
}

void CScnItemModelNw4r::vfunc6C(u32 param) {
    s32 v = this->field_0x17C8;
    if (v == 0) return;
    setMdlLookTarget((CMdlLook*)v, (const ml::CVec3*)param);
}

void CScnItemModelNw4r::vfunc70() {
    s32 v = this->field_0x17C8;
    if (v == 0) return;
    setMdlLookAngles(v);
}



// scnImN4FeedLook: feed the CMdlLook handle (+0x17C8) with the current frame
// value (retail keeps the u16 slot at out+6), then advance the +0x16C4 u16
// frame counter; while it stays under the +0x17D0 table count, write the
// table entry (+0x17CC, u32) into the caller's u16 slot at +6.
void CScnItemModelNw4r::ExecCallbackB(nw4r::g3d::WorldMtxManip* pManip, nw4r::g3d::ResMdl mdl,
                                      nw4r::g3d::FuncObjCalcWorld* out) {
    if (this->field_0x17C8 != 0) {
        syncMdlLookSlots((CMdlLook*)this->field_0x17C8, (u8*)this, out->GetCallbackNodeID(), (u32)pManip);
    }
    u32 next = this->field_0x16C4 + 1;
    u32 limit = this->mFrameTbl.count;
    this->field_0x16C4 = (u16)next;
    if ((u16)next < limit) {
        out->SetCallbackNodeID(this->mFrameTbl.data[(u16)next]);
    }
}



// scnImN4SyncShadow: shadow/world-matrix sync. When a chain link (+0x7C4) or a
// secondary model (+0x7C8) is attached, build its paired matrix-pointer table
// once (counter == 0) into +0x149E/+0x1498 resp. +0x149C/+0x1494, then copy
// each pair (PSMTXCopy from the linked model's world matrix into the caller's
// matrix). Finally refresh the dynamics sub-object with mtxs (MdlDyn_Update)
// and propagate (scnImN4UpdateShadowMtx).
// scnImN4SyncShadow: shadow/world-matrix sync (both builds fully inlined, see
// retail). When a chain link (+0x7C4) or secondary model (+0x7C8) is
// attached, build its paired matrix-pointer table once (counter == 0):
// per node index, resolve the same-named node in the other model's resource
// and append the pair (its ScnMdl world matrix at mtxID, &mtxs[mtxID]) to
// the table (+0x1498 resp. +0x1494), bumping the u16 counter (+0x149E /
// +0x149C) after each store. Then PSMTXCopy each pair. Finally refresh the
// dynamics sub-object (+0x17A0) and propagate. The doubled null checks and
// re-loaded temporaries mirror retail's inlined nw4r assertion macros.
void CScnItemModelNw4r::ExecCallbackC(nw4r::math::MTX34* mtxs, nw4r::g3d::ResMdl mdl,
                                      nw4r::g3d::FuncObjCalcWorld* pFuncObj) {
    if (this->field_0x7C4 != NULL) {
        if (this->field_0x149E == 0) {
            CScnItemModelNw4r* link = (CScnItemModelNw4r*)this->field_0x7C4;
            u32 count =
                nw4r::g3d::ResMdl(this->field_0x146C).GetResNodeNumEntries();
            nw4r::g3d::ResMdl srcMdl(link->field_0x146C);
            // Source model's per-node world-matrix array (ScnMdlSimple +0xEC).
            nw4r::math::MTX34* srcArray =
                ((nw4r::g3d::ScnMdlSimple*)link->field_0x147C)->GetWldMtxArray();
            for (u32 i = 0; i < count; i++) {
                nw4r::g3d::ResNode node =
                    nw4r::g3d::ResMdl(this->field_0x146C).GetResNode(i);
                nw4r::g3d::ResNode srcNode = srcMdl.GetResNode(node.GetName());
                if (!srcNode.IsValid()) continue;
                // Even slot: source model's live world matrix; odd slot:
                // caller's output matrix at the same mtxID. The counter is
                // re-read between the two stores (retail dataflow).
                u16 n = this->field_0x149E;
                ((nw4r::math::MTX34**)this->field_0x1498)[n] =
                    &srcArray[srcNode.GetMtxID()];
                this->field_0x149E = n + 1;

                n = this->field_0x149E;
                ((nw4r::math::MTX34**)this->field_0x1498)[n] = &mtxs[node.GetMtxID()];
                this->field_0x149E = n + 1;
            }
        }
        for (u16 i = 0; i < this->field_0x149E; i += 2) {
            nw4r::math::MTX34** table =
                (nw4r::math::MTX34**)this->field_0x1498;
            PSMTXCopy(table[i]->m, table[i + 1]->m);
        }
    }
    MdlDyn_Update(&this->mDynamics, mtxs);
    scnImN4UpdateShadowMtx(this, mtxs);
    if (this->field_0x7C4 == NULL && this->field_0x7C8 != NULL) {
        if (this->field_0x149C == 0) {
            CScnItemModelNw4r* other =
                    (CScnItemModelNw4r*)this->field_0x7C8;
                u32 count = nw4r::g3d::ResMdl(this->field_0x146C)
                                .GetResNodeNumEntries();
                nw4r::g3d::ResMdl srcMdl(other->field_0x146C);
                nw4r::math::MTX34* srcArray =
                    static_cast<nw4r::g3d::ScnMdlSimple*>(other->field_0x147C)
                        ->GetWldMtxArray();
                for (u32 i = 0; i < count; i++) {
                    nw4r::g3d::ResNode node =
                        nw4r::g3d::ResMdl(this->field_0x146C).GetResNode(i);
                    nw4r::g3d::ResNode srcNode = srcMdl.GetResNode(node.GetName());
                    if (!srcNode.IsValid()) continue;
                    u16 n = this->field_0x149C;
                    ((nw4r::math::MTX34**)this->field_0x1494)[n] =
                        &srcArray[srcNode.GetMtxID()];
                    this->field_0x149C = n + 1;

                    n = this->field_0x149C;
                    ((nw4r::math::MTX34**)this->field_0x1494)[n] =
                        &mtxs[node.GetMtxID()];
                    this->field_0x149C = n + 1;
                }
            }
            for (u16 i = 0; i < this->field_0x149C; i += 2) {
                nw4r::math::MTX34** table =
                    (nw4r::math::MTX34**)this->field_0x1494;
                PSMTXCopy(table[i]->m, table[i + 1]->m);
            }
    }
}

// scnImN4UpdateBounds: per-frame transform/bounding refresh for the Nw4r model,
// invoked with mode == 4. When the +0x7A4 bit-30 flag is set, normalize the
// 3x3 rotation columns of each +0x844 matrix (nw4r FSqrt-style guarded
// inverse-length with the inlined Warning; zero-length columns skipped),
// then run every +0x7F0 hook with this model as the arg. The +0x2DC
// bounding vec is refreshed from the +0x14AC source (translation column +
// radius * |row0|, plus a copy of the source matrix into the act-data mMtx1
// with the FLAG_0 raise and update when linked) or from the halved
// bounding-box sums scaled by the +0x304/+0x308/+0x30C scale triple (max
// scale * radius), rotated by mLocalMat. Finally the light-env is updated
// through the owner's virtual light (scnVlUpdate), propagated
// (simPropagateEnvLgt) and refreshed (ScnEnvLgt_ApplyFalloff) when the visibility flags
// allow.
void CScnItemModelNw4r::ExecCallback_CALC_WORLD(nw4r::g3d::ScnObj::Timing param,
                                                nw4r::g3d::ScnObj* pObj, u32 arg, void* pInfo) {
    if (param != 4) {
        return;
    }
    if (this->flags7A4 & 0x40000000) {
        nw4r::math::VEC3 v;                 // single stack slot reused by all 12 columns
        const f32 zero = 0.0f;
        const f32 one = 1.0f;
        for (int i = 0; i < 4; i++) {
            nw4r::math::MTX34* mtx = (nw4r::math::MTX34*)this->field_844[i];
            if (mtx == 0) continue;
            for (int j = 0; j < 3; j++) {
                v.x = mtx->m[0][j];
                v.y = mtx->m[1][j];
                v.z = mtx->m[2][j];
                f32 len2 = nw4r::math::VEC3LenSq(&v);
                if (len2 == zero) continue;
                // inlined nw4r::math::FSqrt (domain assert + FrSqrt), using
                // the pooled assert strings rather than fresh literals
                if (!(len2 >= zero)) {
                    nw4r::db::Warning(lbl_eu_80526324, 0x273, lbl_eu_80526300);
                }
                // inlined nw4r::math::FSqrt tail (guarded FrSqrt)
                f32 len;
                if (len2 <= zero) {
                    len = zero;
                } else {
                    len = len2 * nw4r::math::FrSqrt(len2);
                }
                f32 scale = one / len;
                nw4r::math::VEC3Scale(&v, &v, scale);
                mtx->m[0][j] = v.x;
                mtx->m[1][j] = v.y;
                mtx->m[2][j] = v.z;
            }
        }
    }
    // Retail keeps a byte-stepping pointer (r25) alongside the counter (r23)
    // across the virtual call, so both must stay live here.
    CScnItemModelNw4rHookV0C** hook = (CScnItemModelNw4rHookV0C**)&this->field_0x7F0[0];
    for (int i = 0; i < this->count820; i++) {
        (*hook)->v02(this);
        hook++;
    }
    CScnItemModelNw4r14AC* src = this->field_0x14AC;
    if (src != 0) {
        this->value2DC = src->f0xC;
        this->value2E0 = src->f0x1C;
        this->value2E4 = src->f0x2C;
        f32 mag = PSVECMag((const Vec*)src);
        this->value2E8 = this->value7AC * mag;
        if (this->field_854 != 0) {
            ml::CAttrTransform* t = (ml::CAttrTransform*)simGetLeafActData(this);
            t->mMtx1 = *(const ml::CMat34*)src;
            t->mFlags |= ml::CAttrTransform::FLAG_0;
            ((ml::CAttrTransform*)simGetLeafActData(this))->update();
        }
    } else {
        this->value2DC =
            this->value304 *
            (0.5f * (this->value2F8 + this->value2EC));
        this->value2E0 =
            this->value308 *
            (0.5f * (this->value2FC + this->value2F0));
        this->value2E4 =
            this->value30C *
            (0.5f * (this->value300 + this->value2F4));
        f32 mx = this->value304;
        if (this->value308 > mx) {
            mx = this->value308;
        }
        if (this->value30C > mx) {
            mx = this->value30C;
        }
        this->value2E8 = this->value7AC * mx;
        ml::CAttrTransform* t = (ml::CAttrTransform*)simGetLeafActData(this);
        PSMTXMultVec(t->mLocalMat.m, (const Vec*)&this->value2DC,
                     (Vec*)&this->value2DC);
    }
    u32 newf = this->flags7A4 | 0x80000000;
    this->flags7A4 = newf;
    if ((newf & 1) && (newf & 0x01000000) && !(newf & 0x20) &&
        this->field_854 == 0) {
        int mode = ((newf & 2) && !(newf & 0x10000)) ? 1 : 0;
        ml::CVec3 pos;
        pos.x = this->value2DC;
        pos.y = this->value2E0;
        pos.z = this->value2E4;
        scnVlUpdate((CScnVirtualLight*)this->mParent->unk5C,
                      &this->mEnvLight, &pos, mode,
                      this->value2E8);
        simPropagateEnvLgt((CScnItemModel*)this, 0);
        ScnEnvLgt_ApplyFalloff(&this->mEnvLight);
    }
}

// scnImN4PoseHook: per-frame model pose hook - resolve the node selected by
// `frame`'s +6 id against the +0x14A0 node index; when they match, refresh
// the two +0x7CC/+0x7D8 translate outputs from the anim sub-object at +0xC
// (scn80496RefreshTRS), rotate them by the act transform's local matrix, fold
// them into the transform's position, then (unless the bit-5 busy flag or a
// link id is set) refresh the transform and push it into the scene object.
// Otherwise fall back to the UV/mouth anim helpers (UVAnm_PushPairSRT /
// MdlMouthPollAnim) gated on the vtable-0x74 handled query.
void CScnItemModelNw4r::ExecCallbackA(nw4r::g3d::ChrAnmResult* out, nw4r::g3d::ResMdl mdl,
                                      nw4r::g3d::FuncObjCalcWorld* frame) {
    if (this->field_0x14A0 == frame->GetCallbackNodeID()) {
        if (this->mChrAnim.field_0x0 != 0) {
            nw4r::math::VEC3 v;
            scn80496RefreshTRS(&this->mChrAnim, (ml::CVec3*)&this->value7CC,
                          (ml::CVec3*)&this->value7D8, (ml::CVec3*)&v,
                          this->field_0x14A0);

            {
                const nw4r::math::MTX34* mtx =
                    (const nw4r::math::MTX34*)&((ml::CAttrTransform*)simGetLeafActData(this))->mLocalMat;
                nw4r::math::VEC3TransformNormal((nw4r::math::VEC3*)&this->value7CC, mtx,
                                                (nw4r::math::VEC3*)&this->value7CC);
            }
            {
                const nw4r::math::MTX34* mtx =
                    (const nw4r::math::MTX34*)&((ml::CAttrTransform*)simGetLeafActData(this))->mLocalMat;
                nw4r::math::VEC3TransformNormal((nw4r::math::VEC3*)&this->value7D8, mtx,
                                                (nw4r::math::VEC3*)&this->value7D8);
            }
            {
            ml::CAttrTransform* t = (ml::CAttrTransform*)simGetLeafActData(this);
            nw4r::math::VEC3Add((nw4r::math::VEC3*)&t->mPos,
                                (nw4r::math::VEC3*)&t->mPos,
                                (nw4r::math::VEC3*)&this->value7CC);
            }
        }
        if ((this->flags7A4 & 0x20) == 0 && this->field_854 == 0) {
            ml::CAttrTransform* t = (ml::CAttrTransform*)simGetLeafActData(this);
            t->update();
            t = (ml::CAttrTransform*)simGetLeafActData(this);
            this->field_0x147C->SetMtx(
                nw4r::g3d::ScnObj::MTX_LOCAL,
                *(const nw4r::math::MTX34*)&t->mLocalMat);
        }
        out->GetTranslate(&this->field_0x14B4);
        return;
    }
    if (UVAnm_PushPairSRT(&this->field_0x1730, frame->GetCallbackNodeID(), out) == 0) {
        if (((CScnItemModelNw4rV74*)this)->v27() == 0) {
            MdlMouthPollAnim(&this->field_0x1700, frame->GetCallbackNodeID(), out);
        }
    }
}

// Virtual-dispatch view for scnImN4LgtRefresh's r5 callback object: the
// vtable-0xC slot fires as notify(obj, 6, arg6, arg7).
struct CScnItemModelNw4rNotifyV0C {
    virtual void v00() = 0;
    virtual void v01(u32 kind, u32 a, u32 b) = 0;   // retail vtable 0xC
};

// scnImN4LgtRefresh: light-env refresh hook (mode-gated). On mode 1, refresh the
// env light from the +0x31C sub-object when the +0x7A4 bit-0 flag is set,
// else refresh the scene light manager outright; then - when the +0x7A4
// bit-11 latch is armed and the +0x16C2 s16 counter is still zero - bump the
// counter and fire the r5 callback object's vtable-0xC notify (kind 6)
// between GX color-update disable/enable.
void CScnItemModelNw4r::ExecCallback_DRAW_OPA(nw4r::g3d::ScnObj::Timing mode,
                                              nw4r::g3d::ScnObj* obj, u32 arg6, void* arg7) {
    if (mode != 1) {
        return;
    }
    if (this->flags7A4 & 1) {
        scnLgtDeactLightMan(this->mParent->mLgtCtrl, (CScnItemModelNw4rEnvLight*)&this->mEnvLight);
    } else {
        scnLgtRefreshLightMan(this->mParent->mLgtCtrl);
    }
    if (!(this->flags7A4 & 0x800)) {
        return;
    }
    s16 count = (s16)this->field_0x16C2;
    if (count == 0) {
        this->field_0x16C2 = count + 1;
        GXSetColorUpdate(GX_FALSE);
        obj->G3dProc(6, arg6, arg7);
        GXSetColorUpdate(GX_TRUE);
    }
}

// scnImN4LgtModeSw: light-env mode switch - on mode 1, init the env light from
// the +0x31C sub-object when the +0x7A4 bit-0 flag is set, else clear it;
// then reset the +0x7A4 0x80/0x200 bits (mask ~0x280).
void CScnItemModelNw4r::ExecCallback_DRAW_XLU(nw4r::g3d::ScnObj::Timing mode,
                                              nw4r::g3d::ScnObj* pObj, u32 param, void* pInfo) {
    if (mode == 1) {
        if (this->flags7A4 & 1) {
            scnLgtDeactLightMan(this->mParent->mLgtCtrl, (CScnItemModelNw4rEnvLight*)&this->mEnvLight);
        } else {
            scnLgtRefreshLightMan(this->mParent->mLgtCtrl);
        }
    }
    this->flags7A4 &= ~0x280;
}

// scnImN4BuildByIdx: build a new CScnItemModelNw4r from the `index`-th model of
// the given ResFile (must be 32-byte aligned) and register it in this
// model's scene-item pool. When the owner's memory region cannot hold a
// 0x181C-byte block, fall back to a tail allocation from the MEM2 region
// (align 0x20). The +0x7A4 0x800000 flag mirrors the ResFile bind result.
// Returns the new model, or 0 when busy / out of pool space / the file is
// invalid.
extern "C" CScnItemModelNw4r* scnImN4BuildByIdx(CScn* self,
                                 nw4r::g3d::ResFileData* resFileData,
                                 u32 param, u32 enable, int index, u32 flags) {
    bool bound;
    mtl::ALLOC_HANDLE handle;
    u8* pool;
    CScnItemModelNw4r* model;
    if (self->unk_3E4 != 0) {
        return 0;
    }
    if (CScnItemPool_hasFreeSlot((u8*)self->mItemPool, 1) == 0) {
        return 0;
    }
    nw4r::g3d::ResFile resFile(resFileData);
    if ((u32)resFile.ptr() & 0x1F) {
        nw4r::db::Panic(lbl_eu_8052637C, 0x3C, lbl_eu_80526354);
    }
    if (resFile.ptr() == 0) {
        return 0;
    }
    if (!resFile.CheckRevision()) {
        return 0;
    }
    if (resFile.GetResMdlNumEntries() == 0) {
        return 0;
    }
    resFile.Init();
    bound = resFile.Bind();
    if (resFile.GetResMdl(index).ptr() == 0) {
        return 0;
    }
    if (enable != 0) {
        flags |= 1;
    }
    handle = self->getAllocHandle();
    if (mtl::MemManager::getMaxAllocSize(handle) < 0x3038) {
        model = new (-0x20, mtl::MemManager::getHandleMEM2())
            CScnItemModelNw4r(self, resFile.GetResMdl(index), resFileData, param, flags);
    } else {
        model = new (handle)
            CScnItemModelNw4r(self, resFile.GetResMdl(index), resFileData, param, flags);
    }
    if (model == 0) {
        return 0;
    }
    pool = (u8*)self->mItemPool;  // retail loads the pool before the vtable call
    u32 listId = ((CScnItemModelNw4rVtbl*)model)->v04();
    ((u32 (*)(u8*, void*, u32))CScnItemPool_registerOtherList)((u8*)pool, model, listId);
    if (!bound) {
        model->flags7A4 |= 0x800000;
    } else {
        model->flags7A4 &= ~0x800000;
    }
    return model;
}

// scnImN4CreateModel: build a new CScnItemModelNw4r from the first model of the
// given ResFile (must be 32-byte aligned) and register it in this model's
// scene-item pool. The +0x7A4 0x800000 flag mirrors the ResFile bind result;
// +0x7A8 bit 9 is raised on the new model. Returns the new model, or 0 when
// busy / out of pool space / the file is invalid.
extern "C" CScnItemModelNw4r* scnImN4CreateModel(CScn* self,
                                 nw4r::g3d::ResFileData* resFileData,
                                 u32 param) {
    CScnItemModelNw4r* model;
    if (self->unk_3E4 != 0) {
        return 0;
    }
    if (CScnItemPool_hasFreeSlot((u8*)self->mItemPool, 1) == 0) {
        return 0;
    }
    nw4r::g3d::ResFile resFile(resFileData);
    if ((u32)resFileData & 0x1F) {
        nw4r::db::Panic(lbl_eu_8052637C, 0x3C, lbl_eu_80526354);
    }
    if (resFile.ptr() == 0) {
        return 0;
    }
    if (resFile.GetResMdlNumEntries() == 0) {
        return 0;
    }
    if (!resFile.CheckRevision()) {
        return 0;
    }
    resFile.Init();
    u32 bound = resFile.Bind();
    if (resFile.GetResMdl(0).ptr() == 0) {
        return 0;
    }
    mtl::ALLOC_HANDLE handle = self->getAllocHandle();
    if (mtl::MemManager::getMaxAllocSize(handle) < 0x3038) {
        return 0;
    }
    model = new (handle) CScnItemModelNw4r(self, resFile.GetResMdl(0), resFileData, param, 0x11);
    if (model == 0) {
        return 0;
    }
    u8* pool = (u8*)self->mItemPool;  // retail loads the pool before the vtable call
    u32 listId = ((CScnItemModelNw4rVtbl*)model)->v04();
    ((u32 (*)(u8*, void*, u32))CScnItemPool_registerOtherList)((u8*)pool, model, listId);
    if (!bound) {
        model->flags7A4 |= 0x800000;
    } else {
        model->flags7A4 &= ~0x800000;
    }
    model->flags7A8 |= 0x200;
    // Tail vtable call: retail returns the callee's r3 directly (the slot
    // behaves as returning `this`).
    return (CScnItemModelNw4r*)((CScnItemModelNw4rVtbl*)model)->v40();
}

// Act-data transform at +0x1F8 viewed by scnImN4LinkList2 (CScnItemModel's
// field_0x1F8; CScnItemModelNw4r only mirrors that prefix, so the slot is
// addressed through this view instead of the base member).
struct CScnItemModelNw4rActView {
    u8 _00[0x1F8];
    ml::CAttrTransform act;  // 0x1F8
};

// scnImN4LinkList2: link `other` into this model's second reference list
// (slots834) and push its scene object into the +0x1480 ScnMdlExpand group
// at `priority`. When `mtx` is present, its matrix is copied into the
// linked model's act-data transform (mMtx1) and the transform's FLAG_0 is
// raised; otherwise the transform is cleared. Returns the PushBack result.
int CScnItemModelNw4r::vfuncC0(CScnItemModel* node, u32 priority, const ml::CMat34* mtx) {
    if (this->mParent->unk_3E4 != 0) {
        return false;
    }
    if (this->field_0x1480 == 0) {
        return false;
    }
    CScnItemModelNw4r* other = static_cast<CScnItemModelNw4r*>(node);
    nw4r::g3d::ScnObj* scnObj = other->field_0x147C;
    ((CScnItemModelNw4rVtbl*)this)->v17();
    ((CScnItemModelNw4rVtbl*)other)->v16();
    bool pushed = PushBack__Q34nw4r3g3d12ScnMdlExpandFPQ34nw4r3g3d6ScnObjUl(
        (nw4r::g3d::ScnMdlExpand*)this->field_0x1480, scnObj, priority);
    if (pushed) {
        if (mtx != 0) {
            ml::CAttrTransform* act = &((CScnItemModel*)other)->mTransform;
            act->mMtx1 = *mtx;
            act->mFlags |= ml::CAttrTransform::FLAG_0;
        } else {
            ((CScnItemModel*)other)->mTransform.clear();
        }
        for (u32 i = 0; i < 4; i++) {
            if (this->slots834[i] == 0) {
                this->slots834[i] = other;
                other->field_854 = (u32)this;
                other->field_0x14A8 = priority;
                u32 linkId = ((CScnItemModelNw4rVtbl*)this)->v14(priority);
                other->field_0x14B0 = linkId;
                this->field_844[i] = linkId;
                break;
            }
        }
    }
    return pushed;
}

// scnImN4FwdByName: resolve `name` in the model resource and forward the
// node's +0xC value to the owner vtable-0xC0 slot (param, nodeVal, arg6);
// 0 when the owner's +0x3E4 busy flag is set or the node is absent. The
// second null test is ResNode::GetID's own validity assert.
int CScnItemModelNw4r::vfuncC4(CScnItemModel* other, const char* name, const ml::CMat34* mtx) {
    if (this->mParent->unk_3E4 != 0) {
        return 0;
    }
    nw4r::g3d::ResNode node =
        nw4r::g3d::ResMdl(this->field_0x146C).GetResNode(name);
    if (node.ptr() == 0) {
        return 0;
    }
    return vfuncC0(other, node.GetID(), mtx);
}

// scnImN4UnlinkOth: unlink `other` from this model. Returns false while the
// owner's busy byte (+0x3E4) is set or the +0x1480 group is absent;
// otherwise remove other's scene object from the group and, when the removal
// succeeds, clear the matching +0x834/+0x844 slot pair and other's
// +0x854/+0x14A8 link fields. The raw removal result is returned (retail
// never reloads r3 after the virtual call).
int CScnItemModelNw4r::vfuncC8(CScnItemModel* node) {
    CScnItemModelNw4r* other = static_cast<CScnItemModelNw4r*>(node);
    if (this->mParent->unk_3E4 != 0) {
        return false;
    }
    nw4r::g3d::ScnGroup* group = this->field_0x1480;
    if (group == 0) {
        return false;
    }
    // Scan the reference list by index: MWCC keeps the induction pointer at
    // this+i*4 and folds the 0x834/0x844 displacements into the loads/stores
    // (retail's exact addressing).
    bool removed = group->Remove(other->field_0x147C);
    if (removed) {
        for (u32 i = 0; i < 4; i++) {
            if (this->slots834[i] == other) {
                this->slots834[i] = 0;
                this->field_844[i] = 0;
                other->field_854 = 0;
                other->field_0x14A8 = -1;
                break;
            }
        }
    }
    return removed;
}

// ResUserData layouts now come from the canonical nw4r g3d header;
// the last-arg panic strings below remain this call site's own (.sdata) labels.
// GetNumData(): null + alignment asserts, then the item count.
// Called in the loop condition (retail re-runs the asserts each iteration).
static inline u32 ResUserDataNumData(const void* ud, ResUserDataDic* dic) {
    if (ud == NULL) {
        nw4r::db::Panic(lbl_eu_80530D18, 0x57, lbl_eu_80530CFC,
                        lbl_eu_80530CF0, &lbl_eu_8066391C);
    }
    if (reinterpret_cast<u32>(dic) & 3) {
        nw4r::db::Panic(lbl_eu_80530F08, 0x54, lbl_eu_80530EE0);
    }
    return (dic != NULL) ? dic->numData : 0;
}

// operator[](int): leading asserts, then a dic-null nest with the bounds
// check; retail keeps THREE redundant dic-null panics inside the nest plus
// the outer early-out to a NULL item.
static inline ResUserDataItem* ResUserDataItemAt(const void* ud,
                                                  ResUserDataDic* dic,
                                                  s32 idx) {
    if (ud == NULL) {
        nw4r::db::Panic(lbl_eu_80530D18, 0x57, lbl_eu_80530CFC,
                        lbl_eu_80530CF0, &lbl_eu_8066391C);
    }
    if (reinterpret_cast<u32>(dic) & 3) {
        nw4r::db::Panic(lbl_eu_80530F08, 0x54, lbl_eu_80530EE0);
    }

    ResUserDataItem* item = NULL;

    if (dic != NULL) {
        s32 valid = 0;
        if (idx >= 0) {
            if (dic == NULL) {
                nw4r::db::Panic(lbl_eu_8056E43C, 0x54, lbl_eu_8056E420,
                                &lbl_eu_80663928, &lbl_eu_80663930);
            }
            if (idx <= (s32)dic->numData - 1) {
                valid = 1;
            }
        }
        if (valid == 0) {
            if (dic == NULL) {
                nw4r::db::Panic(lbl_eu_8056E43C, 0x54, lbl_eu_8056E420,
                                &lbl_eu_80663928, &lbl_eu_80663930);
            }
            nw4r::db::Panic(lbl_eu_8056E3D0, 0x2A, lbl_eu_8056E398, idx, 0,
                            (s32)dic->numData - 1);
        }
        if (dic == NULL) {
            nw4r::db::Panic(lbl_eu_8056E43C, 0x54, lbl_eu_8056E420,
                            &lbl_eu_80663928, &lbl_eu_80663930);
        }
        s32 refOff = dic->refs[idx].dataOffset;
        item = (refOff != 0)
                   ? reinterpret_cast<ResUserDataItem*>(
                         reinterpret_cast<u8*>(dic) + refOff)
                   : NULL;
    }

    return item;
}


// scnImN4ScanUserData: scan the +0x824 node table (walked by 4-byte entries against
// a reloaded base+count*4 end, retail keeps the reloads). For every node, open
// its nw4r ResUserData and scan the named items: an item whose name matches
// the global spScnImN4UserDataItemName target raises the entry's +2 flag bit 1; when its
// data slot (item+dataOffset) holds a non-zero first word, the +0x7A4 bit-2
// flag is raised on the model.
void scnImN4ScanUserData(CScnItemModelNw4r* self) {
    for (CScnItemModel824Entry* entry =
             (CScnItemModel824Entry*)self->member824.field_0;
         entry != (CScnItemModel824Entry*)((u8*)self->member824.field_0 +
                                           self->member824.field_4 * 4);
         entry++) {
        // Retail keeps the ResMdl as a temporary argument (slot sp+8) and
        // the ResNode result local (slot sp+12).
        nw4r::g3d::ResNode node =
            nw4r::g3d::ResMdl(self->field_0x146C)
                .GetResNode((u32)entry->field_0);
        void* ud = node.GetResUserData();
        if (ud == NULL) continue;

        // The accessor base sits 4 bytes into the user-data block.
        ResUserDataDic* dic =
            (ResUserDataDic*)(reinterpret_cast<u32>(ud) + 4);
        // Count re-evaluated every iteration through the asserting getter
        // (retail re-runs the asserts in the condition).
        for (s32 i = 0; i < (s32)ResUserDataNumData(ud, dic); i++) {
            ResUserDataItem* item = ResUserDataItemAt(ud, dic, i);
            // GetName(): alignment assert, null assert, then the name.
            if ((reinterpret_cast<u32>(item) & 3) != 0) {
                nw4r::db::Panic(lbl_eu_80530D54, 0x26, lbl_eu_80530D2C);
            }
            if (item == NULL) {
                nw4r::db::Panic(lbl_eu_80530DC4, 0x26, lbl_eu_80530DA8,
                                lbl_eu_80530D68, &lbl_eu_80663924);
            }
            const char* name = (item->nameOffset != 0)
                                   ? (const char*)item + item->nameOffset
                                   : NULL;

            if (strcmp(name, spScnImN4UserDataItemName) == 0) {
                // GetData() is fully inlined TWICE by retail: once to pick
                // the entry flag, once to dereference the value word.
                if (item == NULL) {
                    nw4r::db::Panic(lbl_eu_80530DC4, 0x26, lbl_eu_80530DA8,
                                    lbl_eu_80530D68, &lbl_eu_80663924);
                }
                if (item->valueType != 0) {
                    nw4r::db::Panic(lbl_eu_80530E1C, 0x36, lbl_eu_80530DD8);
                }
                if (item == NULL) {
                    nw4r::db::Panic(lbl_eu_80530D94, 0x26, lbl_eu_80530D78,
                                    lbl_eu_80530D68, &lbl_eu_80663920);
                }
                void* data = (item->dataOffset != 0)
                                 ? (u8*)item + item->dataOffset
                                 : NULL;
                if (data != NULL) {
                    entry->flags |= 2;
                } else {
                    entry->flags &= ~2;
                }

                if (item == NULL) {
                    nw4r::db::Panic(lbl_eu_80530DC4, 0x26, lbl_eu_80530DA8,
                                    lbl_eu_80530D68, &lbl_eu_80663924);
                }
                if (item->valueType != 0) {
                    nw4r::db::Panic(lbl_eu_80530E1C, 0x36, lbl_eu_80530DD8);
                }
                if (item == NULL) {
                    nw4r::db::Panic(lbl_eu_80530D94, 0x26, lbl_eu_80530D78,
                                    lbl_eu_80530D68, &lbl_eu_80663920);
                }
                void* data2 = (item->dataOffset != 0)
                                  ? (u8*)item + item->dataOffset
                                  : NULL;
                if (*(const u32*)data2 != 0) {
                    self->flags7A4 |= 4;
                }
            }
        }
    }
}

// scnImN4UpdateMatFade: material fade/colour refresh for the Nw4r model, called with
// a fade `param`. When field_0x858 already equals param nothing happens.
// param == 0: when the +0x7A4 bit-10 flag is set, reset every material's
// blend/alpha state from the copied resource (GX blend + alpha compare), then
// clear the +0x7A4 bits 0x300000/0x10000 and notify via vtable-0xA4.
// param >= 1: set the +0x7A4 0x8000 flag and notify. 0 < param < 1: run the
// material fade loop - per material, re-copy the GX state and write a tev
// color (or a k-color when the per-material count exceeds 1) computed from
// param; the +0x7A4 0xC00 bits are raised and bit 0x10000 cleared before the
// notify. The model's material chain is refreshed with param at the end
// (simSetAndPropRate).
void CScnItemModelNw4r::vfunc48(float param) {
    if (this->value858 == param) {
        return;
    }
    if (param == 0.0f) {
        // param == 0: restore every material's original blend/alpha state.
        if (this->flags7A4 & 0x400) {
            u32 numMats = nw4r::g3d::ResMdl(this->field_0x146C)
                              .GetResMatNumEntries();
            for (u32 i = 0; i < numMats; i++) {
                nw4r::g3d::ScnMdl::CopiedMatAccess access(
                    (nw4r::g3d::ScnMdl*)this->field_0x147C, i);
                const nw4r::g3d::ResMat mat =
                    nw4r::g3d::ResMdl(this->field_0x146C).GetResMat(i);
                nw4r::g3d::ResTev tev =
                    nw4r::g3d::ResMdl(this->field_0x146C).GetResTev(i);
                nw4r::g3d::ResGenMode genMode = access.GetResGenMode(false);
                if (tev.ptr() == NULL) {
                    nw4r::db::Panic(lbl_eu_8056E0D0, 0x25, lbl_eu_8056E0B0,
                                    &lbl_eu_806638F4, &lbl_eu_806638FC);
                }
                genMode.GXSetNumTevStages(tev.GetNumTevStages());
                nw4r::g3d::ResMatPix pix =
                    access.GetResMatIndMtxAndScaleEx();
                nw4r::g3d::ResMatPix resPix = mat.GetResMatPix();
                if (((u32)resPix.ptr() & 0x1F) != 0) {
                    nw4r::db::Panic(lbl_eu_8056E0A0, 0x154, (const char*)lbl_eu_8056E078);
                }
                GXBlendMode blendMode;
                GXBlendFactor srcFactor, dstFactor;
                GXLogicOp logicOp;
                resPix.GXGetBlendMode(&blendMode, &srcFactor, &dstFactor,
                                      &logicOp);
                GXCompare comp0;
                u8 ref0;
                GXAlphaOp alphaOp;
                GXCompare comp1;
                u8 ref1;
                resPix.GXGetAlphaCompare(&comp0, &ref0, &alphaOp, &comp1,
                                         &ref1);
                pix.GXSetBlendMode(blendMode, srcFactor, dstFactor, logicOp);
                pix.GXSetAlphaCompare(comp0, ref0, alphaOp, comp1, ref1);
                pix.DCStore(false);
            }
            this->flags7A4 &= ~0x300000;
        }
        this->flags7A4 &= ~0x10000;
        ((CScnItemModel*)this)->vfuncA4(1);
    } else if (param >= lbl_eu_8066A8FC) {
        // Fully faded in: arm the restore flag and notify.
        this->flags7A4 |= 0x8000;
        ((CScnItemModel*)this)->vfuncA4(1);
    } else {
        // Fade loop: rewrite each material's GX state for the fade.
        u32 numMats =
            nw4r::g3d::ResMdl(this->field_0x146C).GetResMatNumEntries();
        for (u32 i = 0; i < numMats; i++) {
            nw4r::g3d::ScnMdl::CopiedMatAccess access(
                (nw4r::g3d::ScnMdl*)this->field_0x147C, i);
            const nw4r::g3d::ResMat mat =
                nw4r::g3d::ResMdl(this->field_0x146C).GetResMat(i);
            nw4r::g3d::ResTev tev =
                nw4r::g3d::ResMdl(this->field_0x146C).GetResTev(i);
            // Live DL pix block; retail asserts its 32-byte alignment.
            nw4r::g3d::ResMatPix pix = mat.GetResMatPix();
            if (((u32)pix.ptr() & 0x1F) != 0) {
                nw4r::db::Panic(lbl_eu_8056E0A0, 0x154, (const char*)lbl_eu_8056E078);
            }
            // Read the material's current blend state back.
            GXBlendMode blendMode;
            GXBlendFactor srcFactor, dstFactor;
            GXLogicOp logicOp;
            pix.GXGetBlendMode(&blendMode, &srcFactor, &dstFactor, &logicOp);
            if (!(this->flags7A4 & 0x400)) {
                // Reset the copied-gen-mode stage count (+1 fade stage) and
                // force the standard translucent blend setup.
                nw4r::g3d::ResGenMode genMode = access.GetResGenMode(false);
                if (tev.ptr() == NULL) {
                    nw4r::db::Panic(lbl_eu_8056E0D0, 0x25, lbl_eu_8056E0B0,
                                    &lbl_eu_806638F4, &lbl_eu_806638FC);
                }
                genMode.GXSetNumTevStages(tev.GetNumTevStages() + 1);
                nw4r::g3d::ResMatPix pix2 =
                    access.GetResMatIndMtxAndScaleEx();
                if (blendMode == GX_BM_NONE) {
                    pix2.GXSetBlendMode((GXBlendMode)1, (GXBlendFactor)4,
                                        (GXBlendFactor)5, (GXLogicOp)0);
                } else {
                    pix2.GXSetBlendMode(blendMode, srcFactor, dstFactor,
                                        logicOp);
                }
                pix2.GXSetAlphaCompare((GXCompare)4, 0, (GXAlphaOp)0,
                                       (GXCompare)4, 0);
                pix2.DCStore(false);
            }
            nw4r::g3d::ResMatTevColor tevColor =
                access.GetResMatTexCoordGenEx();
            // Simple blend modes fade via TEV register color, others via
            // the konstant color. Separate locals: retail gives each branch
            // its own staging slot.
            if ((u32)blendMode <= 1) {
                GXColor color;
                color.r = 0xFF;
                color.g = 0xFF;
                color.b = 0xFF;
                color.a = (u8)(lbl_eu_8066A8E4 * (lbl_eu_8066A8FC - param));
                tevColor.GXSetTevColor((GXTevRegID)1, color);
            } else {
                GXColor color;
                color.r = (u8)(lbl_eu_8066A8E4 * 0.0f);
                color.g = (u8)(lbl_eu_8066A8E4 * 0.0f);
                color.b = (u8)(lbl_eu_8066A8E4 * 0.0f);
                color.a = (u8)(lbl_eu_8066A8E4 * (lbl_eu_8066A8FC - param));
                tevColor.GXSetTevKColor((GXTevKColorID)3, color);
            }
            tevColor.DCStore(false);
        }
        this->flags7A4 = (this->flags7A4 | 0xC00) & ~0x10000u;
        ((CScnItemModel*)this)->vfuncA4(1);
    }
    ((CScnItemModel*)this)->CScnItemModel::vfunc48(param);
}

// vfunc50: publish (mode 1) or clear the +0x1650 maru-shadow sub-object in
// the base's +0x7EC slot.
void CScnItemModelNw4r::vfunc50(u32 mode) {
    if ((s32)mode == 1) {
        this->field_7EC = (u32)&this->mMaruShadow;
    } else {
        this->field_7EC = 0;
    }
}

// scnImN4UpdateShadowMtx: per-frame shadow-node world-matrix update. Gated on the
// +0x7A4 bit-28 flag; computes a fade scale (simGetLeafDist7B0 result forced to
// 1.0 by the +0x7A8 bit-2 flag, times the owner scale Scn_GetFrameDelta, capped
// at 1.0). For each of the two +0x17DC shadow nodes: resolve the resource
// node by id and its world-matrix slot; when the entry's flag bit 0 is set,
// reset the offset vec to zero and store the matrix translation; otherwise
// advance the stored offset toward the matrix translation (clamped step,
// rotated by the u16 angle converted through the 0x4330 double trick),
// rotate the world matrix around the up axis toward the offset direction
// (quaternion path via PSMTXQuat, identity fallback), and write the
// concatenated matrix back keeping the original translation column.
void scnImN4UpdateShadowMtx(CScnItemModelNw4r* self, nw4r::math::MTX34* worldMtxBase) {
    if (!(self->flags7A4 & 0x10000000)) {
        return;
    }
    f32 fade = simGetLeafDist7B0((CScnItemModel*)self);
    if (self->flags7A8 & 4) {
        fade = lbl_eu_8066A8FC;
    }
    f32 scale = fade * Scn_GetFrameDelta(self->mParent);
    if (scale > lbl_eu_8066A8FC) {
        scale = lbl_eu_8066A8FC;
    }
    nw4r::math::VEC3 tmpVec;   // shared slot: direction, then kept translation
    for (int i = 0; i < 2; i++) {
        CScnItemModelNw4rShadowNode* node = &self->shadowNodes[i];
        if (node->id == -1) {
            continue;
        }
        nw4r::g3d::ResNode rnode =
            nw4r::g3d::ResMdl(self->field_0x146C).GetResNode((u32)node->id);
        nw4r::math::MTX34* worldMtx = worldMtxBase + rnode.GetMtxID();
        if (node->field_0x1E & 1) {
            node->vecB = ml::CVec3::zero;
            node->vecA.x = worldMtx->m[0][3];
            node->vecA.y = worldMtx->m[1][3];
            node->vecA.z = worldMtx->m[2][3];
            node->field_0x1E = node->field_0x1E & ~1;
            continue;
        }
        nw4r::math::VEC3 tgt;
        tgt.x = worldMtx->m[0][3];
        tgt.y = worldMtx->m[1][3];
        tgt.z = worldMtx->m[2][3];
        // Advance the stored offset toward the target.
        nw4r::math::VEC3 delta;
        delta.x = tgt.x - node->vecA.x;
        delta.y = tgt.y - node->vecA.y;
        delta.z = tgt.z - node->vecA.z;
        nw4r::math::VEC3 adj = delta;
        // Horizontal length only (y excluded from the step clamp).
        f32 len2 = adj.x * adj.x + adj.z * adj.z;
        if (len2 >= lbl_eu_8066A908) {
            f32 inv =
                (lbl_eu_8066A8FC / sqrt(len2)) * lbl_eu_8066A90C;
            adj.x *= inv;
            adj.z *= inv;
            node->vecA.x = tgt.x - adj.x;
            node->vecA.z = tgt.z - adj.z;
        }
        // Vertical step clamped to +/-1 per frame.
        if (ml::math::abs(adj.y) > lbl_eu_8066A8FC) {
            f32 dirY = adj.y < 0.0f ? lbl_eu_8066A910
                                               : lbl_eu_8066A8FC;
            node->vecA.y = tgt.y - dirY;
        }
        // Rotate the horizontal step by angle0 (u16 -> rad via 0x4330 magic)
        // scaled by the fade factor, then slide the offset along it.
        F64Conv_A8F0 conv;
        conv.w[0] = 0x43300000u;
        conv.w[1] = node->field_0x18;
        f32 s = lbl_eu_8066A914 * (conv.d - lbl_eu_8066A8F0) * scale;
        adj.x *= s;
        adj.y *= s;
        adj.z *= s;
        node->vecB.x += adj.x;
        node->vecB.y += adj.y;
        node->vecB.z += adj.z;
        node->vecB.y += lbl_eu_8066A918 * scale;
        // Normalize the offset direction when long enough.
        f32 offLen = node->vecB.x * node->vecB.x + node->vecB.y * node->vecB.y +
                     node->vecB.z * node->vecB.z;
        if (offLen >= lbl_eu_8066A91C) {
            f32 inv = lbl_eu_8066A8FC / sqrt(offLen);
            node->vecB.x *= inv;
            node->vecB.y *= inv;
            node->vecB.z *= inv;
            node->vecB.x *= lbl_eu_8066A920;
            node->vecB.y *= lbl_eu_8066A920;
            node->vecB.z *= lbl_eu_8066A920;
        }
        if (scale != 0.0f) {
            node->vecA.x += node->vecB.x;
            node->vecA.y += node->vecB.y;
            node->vecA.z += node->vecB.z;
            // Rotate the remaining offset by angle1.
            F64Conv_A8F0 conv2;
            conv2.w[0] = 0x43300000u;
            conv2.w[1] = node->field_0x1A;
            f32 s2 =
                lbl_eu_8066A914 * (conv2.d - lbl_eu_8066A8F0) * scale;
            node->vecB.x *= s2;
            node->vecB.y *= s2;
            node->vecB.z *= s2;
        }
        nw4r::math::VEC3 diff;
        diff.x = node->vecA.x - tgt.x;
        diff.y = node->vecA.y - tgt.y;
        diff.z = node->vecA.z - tgt.z;
        nw4r::math::MTX34 rotMtx;
        if (diff.x != 0.0f || diff.z != 0.0f) {
            // Build a rotation tilting the -Y axis toward the horizontal
            // direction of the offset.
            nw4r::math::VEC3& dir = tmpVec;
            dir.x = diff.x;
            dir.z = diff.z;
            dir.y = lbl_eu_8066A910;
            f32 dlen = dir.y * dir.y + dir.x * dir.x + dir.z * dir.z;
            if (dlen == 0.0f) {
                dir = *(nw4r::math::VEC3*)&ml::CVec3::zero;
            } else {
                PSVECNormalize((const Vec*)&dir, (Vec*)&dir);
            }
            nw4r::math::VEC3 up;
            up.x = 0.0f;
            up.y = lbl_eu_8066A910;
            up.z = 0.0f;
            f32 dot = up.x * dir.x + up.y * dir.y + up.z * dir.z;
            nw4r::math::VEC3 quat;
            quat.x = 0.0f;
            quat.y = lbl_eu_8066A8FC;
            quat.z = 0.0f;
            f32 quatW = 0.0f;
            if (dot >= lbl_eu_8066A924) {
                nw4r::math::VEC3 cross;
                PSVECCrossProduct((const Vec*)&up, (const Vec*)&dir,
                                  (Vec*)&cross);
                f32 v = (lbl_eu_8066A8FC + dot) * lbl_eu_8066A928;
                if (!(v >= 0.0f)) {
                    nw4r::db::Warning(lbl_eu_80526324, 0x273,
                                      lbl_eu_80526300);
                }
                f32 sinH;
                if (((lbl_eu_8066A8FC + dot) * lbl_eu_8066A928) >
                    0.0f) {
                    sinH = (lbl_eu_8066A8FC + dot) * lbl_eu_8066A928 *
                           nw4r::math::FrSqrt((lbl_eu_8066A8FC + dot) *
                                              lbl_eu_8066A928);
                } else {
                    sinH = 0.0f;
                }
                f32 invSin = lbl_eu_8066A8FC / sinH;
                quat.x = cross.x * invSin;
                quat.y = cross.y * invSin;
                quat.z = cross.z * invSin;
                quatW = 0.5f * sinH;
            }
            // Quaternion -> rotation matrix (w kept separate, retail layout).
            Quaternion q;
            q.x = quat.x;
            q.y = quat.y;
            q.z = quat.z;
            q.w = quatW;
            PSMTXQuat(rotMtx.m, &q);
        } else {
            PSMTXIdentity(rotMtx.m);
        }
        nw4r::math::VEC3& keep = tmpVec;
        keep.x = worldMtx->m[0][3];
        keep.y = worldMtx->m[1][3];
        keep.z = worldMtx->m[2][3];
        nw4r::math::MTX34 out;
        PSMTXConcat(rotMtx.m, worldMtx->m, out.m);
        // Retail keeps a second stacked copy of the concatenated matrix.
        nw4r::math::MTX34 out2 = out;
        *worldMtx = out2;
        worldMtx->m[0][3] = keep.x;
        worldMtx->m[1][3] = keep.y;
        worldMtx->m[2][3] = keep.z;
    }
}


// simProbeVfunc2C: reference-chain busy query (defined in CScnItemModel.cpp).

// scnImN4GetHidByNm: scan the +0x824 entry table for the entry whose resource
// node (by id) has the string at node+8 matching `name`; return the entry's
// hidden flag (flags bit 3). Reports "handled" (1) when the reference chain
// answers the query first or no entry matches.
int CScnItemModelNw4r::vfunc2C(const char* name) {
    if (((CScnItemModel*)this)->CScnItemModel::vfunc2C(name) != 0) {
        return 1;
    }
    CScnItemModel824Entry* it = (CScnItemModel824Entry*)this->member824.field_0;
    // End recomputed each iteration (retail reloads both fields).
    while (it != (CScnItemModel824Entry*)this->member824.field_0 +
                   this->member824.field_4) {
        nw4r::g3d::ResNode node =
            nw4r::g3d::ResMdl(this->field_0x146C).GetResNode(it->field_0);
        if (node.ptr() != 0) {
            const char* nodeName = node.GetName();
            if (strcmp(nodeName, name) == 0) {
                return (it->flags >> 3) & 1;
            }
        }
        it++;
    }
    return 1;
}

// scnImN4FindNodeByName: scan the +0x824 node table (count at +0x828) for an entry
// whose resolved node name matches `name`. Always returns 1. The null assert
// after the null-continue is ResNode::GetName's ref() check.
int CScnItemModelNw4r::vfunc38(const char* name) {
    // End recomputed each iteration (retail reloads both fields).
    for (CScnItemModel824Entry* entry =
             (CScnItemModel824Entry*)this->member824.field_0;
         entry != (CScnItemModel824Entry*)this->member824.field_0 +
                        this->member824.field_4;
         ++entry) {
        nw4r::g3d::ResNode node = nw4r::g3d::ResMdl(this->field_0x146C)
                                      .GetResNode(entry->field_0);
        if (node.ptr() == 0) {
            continue;
        }
        if (strcmp(node.GetName(), name) == 0) {
            return 1;
        }
    }
    return 1;
}

u32 CScnItemModelNw4r::vfunc20() { return this->member824.field_4; }

// scnImN4GetNodeName: resolve the node named by the +0x824 entry table and
// return its name string (node data + this-relative +8 offset), or 0 when
// the node or its name offset is absent. A missing node panics first.
const char* CScnItemModelNw4r::vfunc24(u32 index) {
    CScnItemModel824Entry* entries = (CScnItemModel824Entry*)this->member824.field_0;
    CScnItemModel824Entry* sel = entries + index;
    nw4r::g3d::ResMdl mdl(this->field_0x146C);
    return mdl.GetResNode(sel->field_0).GetName();
}

// scnImN4SetNodeVis: set the visibility bit (entry flags bit 3) for the node at
// `index`. Propagates (index, value) to the chain first (simNotifyVfunc30);
// when the new value differs from the current flag (xor test), rewrite the
// flag and notify via the vtable-0xA4 virtual.
void CScnItemModelNw4r::vfunc30(u32 index, u32 value) {
    ((CScnItemModel*)this)->CScnItemModel::vfunc30(index, value);
    CScnItemModel824Entry* entries =
        (CScnItemModel824Entry*)this->member824.field_0;
    nw4r::g3d::ResNode node = nw4r::g3d::ResMdl(this->field_0x146C)
                                  .GetResNode(entries[index].field_0);
    if (node.ptr() != 0) {
        CScnItemModel824Entry* entry =
            ((CScnItemModel824Entry*)this->member824.field_0) + index;
        volatile u16* flagsPtr = &entry->flags;
        if (value ^ ((*flagsPtr >> 3) & 1)) {
            if (value != 0) {
                *flagsPtr = (u16)(*flagsPtr | 0x8);
            } else {
                *flagsPtr = (u16)(*flagsPtr & 0xFFF7);
            }
            ((CScnItemModel*)this)->vfuncA4(1);
        }
    }
}

// scnImN4GetHidByIx: if any model in the reference chain reports handled for
// the query (simProbeVfunc34), report "busy" (1). Otherwise resolve the node
// named by the +0x824 entry table and return its hidden flag (entry flags
// bit 3); 0 when the node is absent.
int CScnItemModelNw4r::vfunc34(u32 index) {
    if (((CScnItemModel*)this)->CScnItemModel::vfunc34(index) != 0) {
        return 1;
    }
    CScnItemModel824Entry* entry =
        ((CScnItemModel824Entry*)this->member824.field_0) + index;
    nw4r::g3d::ResNode node =
        nw4r::g3d::ResMdl(this->field_0x146C).GetResNode(entry->field_0);
    if (node.ptr() != 0) {
        return (((((CScnItemModel824Entry*)this->member824.field_0) + index)->flags >>
                3) &
               1);
    }
    return 0;
}

// scnImN4MtxByName: like scnImN4MtxByIdx, but the node is resolved by name via
// TexMan_FindNode_0AF4 (the model resource's ResMdl handle). Null name or absent
// node -> 0; the second null check is ResNode::GetMtxID's own assert.
nw4r::math::MTX34* CScnItemModelNw4r::vfunc3C(const char* name) {
    if (name == 0) {
        return 0;
    }
    nw4r::g3d::ResNode node = TexMan_FindNode_0AF4(this, name);
    if (node.ptr() == 0) {
        return 0;
    }
    u32 mtxID = node.GetMtxID();
    return ((nw4r::g3d::ScnMdlSimple*)this->field_0x147C)->GetWldMtxArray() + mtxID;
}

// scnImN4MtxByIdx: resolve the node at `index` in the model resource and
// return a pointer to its world-matrix slot in the scene object's
// per-node world-matrix array (indexed by the node's mtxID, 0x30 bytes
// each). Absent node -> 0; the second null check is ResNode::GetMtxID's
// own assert.
nw4r::math::MTX34* CScnItemModelNw4r::vfunc40(u32 index) {
    nw4r::g3d::ResNode node =
        nw4r::g3d::ResMdl(this->field_0x146C).GetResNode(index);
    if (node.ptr() == 0) {
        return 0;
    }
    u32 mtxID = node.GetMtxID();
    return ((nw4r::g3d::ScnMdlSimple*)this->field_0x147C)->GetWldMtxArray() + mtxID;
}

// Node/shadow assert + warning strings (.data).
extern char lbl_eu_8056E100[];
extern char lbl_eu_8056E0E0[];
extern char lbl_eu_8056E168[];
extern char lbl_eu_8056E140[];

// scnImN4UpdateShadowPos: shadow-node world-position refresh. Copies the six floats
// at ResMdlData+0x74 into the +0x2EC table (with null/alignment asserts),
// then fills the +0x2DC position either from the scale-source matrix view's
// node animation (GetResNode -> CalcChrAnmResult -> GetMtx translation) or
// by averaging the two copied vec3s, adds the transform's mPrevPos, scans 8
// mixed-component candidates tracking the max squared distance, and stores
// the distance/sqrt pair to +0x2E8 / +0x7AC.
void scnImN4UpdateShadowPos(CScnItemModelNw4r* self) {
    if (self->member824.field_4 == 0) {
        return;
    }
    const nw4r::g3d::ResMdlData* mdl = self->field_0x146C;
    if (mdl == 0) {
        nw4r::db::Panic(lbl_eu_8056E100, 0x78, lbl_eu_8056E0E0,
                        &lbl_eu_80663900, &lbl_eu_80663908);
    }
    const nw4r::g3d::ResMdlInfoData* info = &mdl->info;
    if ((u32)info & 3) {
        nw4r::db::Panic(lbl_eu_8056E168, 0x39, lbl_eu_8056E140);
    }
    self->value2EC = info->volume_min.x;
    self->value2F0 = info->volume_min.y;
    self->value2F4 = info->volume_min.z;
    self->value2F8 = info->volume_max.x;
    self->value2FC = info->volume_max.y;
    self->value300 = info->volume_max.z;
    if (self->field_0x14AC != 0) {
        nw4r::g3d::ResNode node =
            nw4r::g3d::ResMdl(self->field_0x146C).GetResNode(self->field_0x14A0);
        nw4r::g3d::ChrAnmResult result;
        node.CalcChrAnmResult(&result);
        nw4r::math::MTX34 mtx;
        result.GetMtx(&mtx);
        self->value2DC = mtx.m[0][3];
        self->value2E0 = mtx.m[1][3];
        self->value2E4 = mtx.m[2][3];
        self->value2E8 = 0.0f;
    } else {
        f32 c = 0.5f;
        self->value2DC =
            (self->value2F8 + self->value2EC) * c;
        self->value2E0 =
            (self->value2FC + self->value2F0) * c;
        self->value2E4 =
            (self->value300 + self->value2F4) * c;
        self->value2E8 = 0.0f;
    }
    ml::CAttrTransform* t = (ml::CAttrTransform*)simGetLeafActData(self);
    *(nw4r::math::VEC3*)&self->value2DC += *(nw4r::math::VEC3*)&t->mPrevPos;
    f32 maxDist = 0.0f;
    // Each candidate mixes components from the two stored vec3s: x from
    // tbl[(i>>2)&1], y from tbl[(i>>1)&1], z from tbl[i&1] (the 8 corners
    // of the min/max box).
    for (int i = 0; i < 8; i++) {
        nw4r::math::VEC3 v;
        v.x = ((const nw4r::math::VEC3*)&self->value2EC)[(i >> 2) & 1].x;
        v.y = ((const nw4r::math::VEC3*)&self->value2EC)[(i >> 1) & 1].y;
        v.z = ((const nw4r::math::VEC3*)&self->value2EC)[i & 1].z;
        nw4r::math::VEC3 d;
        d = *(const nw4r::math::VEC3*)&self->value2DC - v;
        f32 mag2 = d.x * d.x + d.y * d.y + d.z * d.z;
        if (maxDist < mag2) {
            maxDist = mag2;
        }
    }
    if (maxDist == 0.0f || maxDist > 0.0f) {
        // no warning
    } else {
        nw4r::db::Warning(lbl_eu_80526324, 0x273, lbl_eu_80526300);
    }
    f32 len;
    if (maxDist == 0.0f || maxDist < 0.0f) {
        len = 0.0f;
    } else {
        len = maxDist * nw4r::math::FrSqrt(maxDist);
    }
    self->value2E8 = len;
    self->value7AC = (f64)len;
}

// scnImN4NodeIdByNm: resolve a named node in the model resource and return its
// id. Absent node -> -1; ResNode::GetID then repeats its own validity assert.
int CScnItemModelNw4r::vfunc44(const char* name) const {
    nw4r::g3d::ResNode node = nw4r::g3d::ResMdl(this->field_0x146C).GetResNode(name);
    if (node.ptr() == 0) {
        return -1;
    }
    return node.GetID();
}

extern "C" void scn80496FindChrAnm(u8* self);
extern "C" void scnImN4AnimFn(u8* self) { ((void(*)(void*))scn80496FindChrAnm)(&((CScnItemModelNw4r*)self)->mChrAnim); }

// scnImN4SyncVisFlg: model-visible flag sync. Syncs the +0x7A4 bit-21 flag to
// `param` (simSetFlag200000), then - when the "action" combination (bit 21 |
// 0x7A8 bit 8 | bit 25) no longer matches the bit-26 latch - updates the
// latch (bit 26 when any action is set, else clears bit 5) and pokes the
// camera/effect helpers RootNw4r_DetachCamChild / RootNw4r_AttachCamOne guarded by the
// bit-5/bit-19 state.
void CScnItemModelNw4r::vfunc84(u32 param) {
    u32 bit21 = (this->flags7A4 >> 21) & 1;
    if (param == bit21) {
        return;
    }
    ((CScnItemModel*)this)->CScnItemModel::vfunc84(param);
    volatile u32* f7a4 = (volatile u32*)&this->flags7A4;
    u32 flags = *f7a4;
    u32 flags8 = this->flags7A8;
    u32 b21 = (flags & 0x200000) >> 21;
    u32 b25 = (flags & 0x02000000) >> 25;
    u32 b8 = (flags8 & 0x100) >> 8;
    u32 b26 = (flags & 0x04000000) >> 26;
    u32 comb = (b21 | b8) | b25;
    if ((b26 ^ comb) == 0) {
        return;
    }
    if (comb != 0) {
        *f7a4 |= 0x04000000;
    } else {
        *f7a4 &= ~0x04000000;
    }
    u32 f = *f7a4;
    if (f & 0x04000000) {
        if (!(f & 0x1000)) return;
        u32 cleared = (RootNw4r_DetachCamChild((CScnRootNw4r*)this->mParent->mUnk8C,
                                     (CScnCamLayout*)this) == 0);
        if (cleared) {
            *f7a4 |= 0x1000;
        } else {
            *f7a4 &= ~0x1000;
        }
    } else {
        if (f & 0x1000) return;
        if (RootNw4r_AttachCamOne((CScnRootNw4r*)this->mParent->mUnk8C, (CScnCamLayout*)this) != 0) {
            *f7a4 |= 0x1000;
        } else {
            *f7a4 &= ~0x1000;
        }
    }
}

// scnImN4SyncCamFlg: like scnImN4SyncVisFlg, but syncs the +0x7A8 bit-8 flag to
// `param` (simSetFlag7A8_100) before the same combination/latch logic.
void CScnItemModelNw4r::vfunc80(u32 param) {
    u32 bit8 = (this->flags7A8 >> 8) & 1;
    if (param == bit8) {
        return;
    }
    ((CScnItemModel*)this)->CScnItemModel::vfunc80(param);
    volatile u32* f7a4 = (volatile u32*)&this->flags7A4;
    u32 flags = *f7a4;
    u32 flags8 = this->flags7A8;
    u32 b21 = (flags & 0x200000) >> 21;
    u32 b25 = (flags & 0x02000000) >> 25;
    u32 b8 = (flags8 & 0x100) >> 8;
    u32 b26 = (flags & 0x04000000) >> 26;
    u32 comb = (b21 | b8) | b25;
    if ((b26 ^ comb) == 0) {
        return;
    }
    if (comb != 0) {
        *f7a4 |= 0x04000000;
    } else {
        *f7a4 &= ~0x04000000;
    }
    u32 f = *f7a4;
    if (f & 0x04000000) {
        if (!(f & 0x1000)) return;
        u32 cleared = (RootNw4r_DetachCamChild((CScnRootNw4r*)this->mParent->mUnk8C,
                                     (CScnCamLayout*)this) == 0);
        if (cleared) {
            *f7a4 |= 0x1000;
        } else {
            *f7a4 &= ~0x1000;
        }
    } else {
        if (f & 0x1000) return;
        if (RootNw4r_AttachCamOne((CScnRootNw4r*)this->mParent->mUnk8C, (CScnCamLayout*)this) != 0) {
            *f7a4 |= 0x1000;
        } else {
            *f7a4 &= ~0x1000;
        }
    }
}

// scnImN4SetNodeHid: set/clear the per-node "hidden" flag (entry flags bit 3)
// for the node whose name matches `name` in the +0x824 table. Notifies the
// reference chain (simNotifyVfunc28) first, then scans the table resolving each
// entry's node (the null assert after the null-continue is ResNode::GetName's
// ref() check); on a name match,
// syncs flag bit 3 to `flag` and notifies via the vtable-0xA4 virtual.
void CScnItemModelNw4r::vfunc28(const char* name, u32 flag) {
    ((CScnItemModel*)this)->CScnItemModel::vfunc28(name, flag);
    CScnItemModel824Entry* entry =
        (CScnItemModel824Entry*)this->member824.field_0;
    while (entry != (CScnItemModel824Entry*)this->member824.field_0 +
                        this->member824.field_4) {
        nw4r::g3d::ResNode node = nw4r::g3d::ResMdl(this->field_0x146C)
                                      .GetResNode(entry->field_0);
        if (node.ptr() != 0) {
            if (strcmp(node.GetName(), name) == 0) {
                volatile u16* flags = &entry->flags;
                if (flag ^ ((*flags >> 3) & 1)) {
                    if (flag != 0) {
                        *flags = (u16)(*flags | 0x8);
                    } else {
                        *flags = (u16)(*flags & 0xFFF7);
                    }
                    ((CScnItemModel*)this)->vfuncA4(1);
                }
                break;
            }
        }
        entry++;
    }
}

void CScnItemModelNw4r::vfunc88(int enable) {
    u32 v = (this->flags7A4 >> 27) & 1;
    if (enable == v) return;
    ((CScnItemModel*)this)->CScnItemModel::vfunc88(enable);
}

void* scnImN4AllocFromBuf(u8* self, unsigned int size) {
    void* buffer = *(void**)((char*)self + 8);
    CScnItemModelNw4rAlloc* alloc = (CScnItemModelNw4rAlloc*)buffer;
    if (size >= 0xC00 - alloc->used) return 0;
    unsigned int current = alloc->used;
    void* result = (char*)buffer + current + 0x864;
    alloc->used = current + size;
    return result;
}

void scnImN4AllocFree(void) {}


// scnImN4BindParent: adopt `other`'s model resource as this model's parent
// (GetParent on other's ResMdl, then Bind it into this model's ResMdl).
// Bind failure sets the +0x7A4 0x800000 flag; success clears it.
void CScnItemModelNw4r::vfunc78(CScnItemModel* parent) {
    bool failed = nw4r::g3d::ResMdl(this->field_0x146C)
                      .Bind(nw4r::g3d::ResMdl(static_cast<CScnItemModelNw4r*>(parent)->field_0x146C).GetParent()) ==
                  0;
    if (failed) {
        this->flags7A4 |= 0x800000;
    } else {
        this->flags7A4 &= ~0x800000;
    }
}
// scnImN4SetShadowNd: set/clear the shadow-node entry matching the resource node
// named by `name` (node id from ResNodeData.id). Setting fills the first
// free (id == -1) entry with the id, two zeroed vectors and the 0xA/0x5A
// pair; clearing resets the matching entry's id. The +0x7A4 0x10000000 flag
// reflects whether any entry is active (the set path re-checks `enable`,
// matching retail's kept redundant test).
extern "C" void scnImN4SetShadowNd(CScnItemModelNw4r* self, const char* name, u32 enable) {
    nw4r::g3d::ResNode node =
        nw4r::g3d::ResMdl(self->field_0x146C).GetResNode(name);
    if (node.ptr() == 0) {
        return;
    }
    s32 nodeId = node.GetID();
    if (enable != 0) {
        for (u32 i = 0; i < 2; i++) {
            if (self->shadowNodes[i].id == -1) {
                self->shadowNodes[i].id = nodeId;
                self->shadowNodes[i].field_0x1E = 0;
                self->shadowNodes[i].vecA = ml::CVec3::zero;
                self->shadowNodes[i].vecB = ml::CVec3::zero;
                self->shadowNodes[i].field_0x18 = 0xA;
                self->shadowNodes[i].field_0x1A = 0x5A;
                break;
            }
        }
        if (enable != 0) {
            self->flags7A4 |= 0x10000000;
        } else {
            self->flags7A4 &= ~0x10000000;
        }
    } else {
        for (u32 i = 0; i < 2; i++) {
            if (self->shadowNodes[i].id == (s32)(u32)nodeId) {
                self->shadowNodes[i].id = -1;
                break;
            }
        }
        s32 anyActive = 0;
        for (u32 i = 0; i < 2; i++) {
            if (self->shadowNodes[i].id != -1) {
                anyActive = 1;
                break;
            }
        }
        if (anyActive != 0) {
            self->flags7A4 |= 0x10000000;
        } else {
            self->flags7A4 &= ~0x10000000;
        }
    }
}
// Retail-named float constant (.sdata2) used by scnImN4StampShadNd's u16
// conversions.

// scnImN4StampShadNd: resolve `name` to a resource node and stamp its id into the
// matching +0x17DC shadow-node slot (2 entries), also writing two u16 values
// derived from the node via (u16)(100.0f * scaleA/B). No-op when
// the node is absent; the second null test is retail's redundant validity
// assert reusing the first compare's CR flags.
extern "C" void scnImN4StampShadNd(CScnItemModelNw4r* self, const char* name,
                              f32 scaleA, f32 scaleB) {
    nw4r::g3d::ResMdl mdl(self->field_0x146C);
    nw4r::g3d::ResNode node = mdl.GetResNode(name);
    if (node.ptr() == 0) {
        return;
    }
    s32 nodeId = node.GetID();
    for (int i = 0; i < 2; i++) {
        if (nodeId == (s16)self->shadowNodes[i].id) {
            f32 base = 100.0f;
            self->shadowNodes[i].field_0x18 = (u16)(base * scaleA);
            self->shadowNodes[i].field_0x1A = (u16)(base * scaleB);
            return;
        }
    }
}
// scnImN4RebindRes: release this model's nw4r resource, re-fetch the parent
// file, and re-bind it. Bind failure sets the +0x7A4 0x800000 flag.
void CScnItemModelNw4r::vfunc7C() {
    nw4r::g3d::ResMdl mdl(this->field_0x146C);
    mdl.Release();
    nw4r::g3d::ResFile parent = nw4r::g3d::ResMdl(this->field_0x146C).GetParent();
    nw4r::g3d::ResFile file(parent);
    if (file.Bind(parent) == 0) {
        this->flags7A4 |= 0x800000;
    } else {
        this->flags7A4 &= ~0x800000;
    }
}
// scnImN4GetResName: return the model resource's name string (ResMdlData plus
// its self-relative +0x48 name offset), or 0 when the resource data or its
// name offset is null.
const char* CScnItemModelNw4r::getName() {
    nw4r::g3d::ResMdlData* data = this->field_0x146C;
    if (data == 0) {
        nw4r::db::Panic(lbl_eu_8056E130, 0x78, lbl_eu_8056E110,
                        &lbl_eu_80663900, &lbl_eu_8066390C);
    }
    s32 name = data->name;
    if (name != 0) {
        return (const char*)data + name;
    }
    return 0;
}

// ===== Dissolved monolibdata2 (blob surgery) data owned by this TU =====
// [.data] 0x8056DE80-0x8056E488 (1544B): CScnItemModelNw4r vtable (98 words)
// followed by the nw4r assert file/fmt string pool (raw bytes).

// FrameCtrl::SetPlayPolicy's NW4R_ASSERT_PTR strings (g3d_anmobj.h), still
// hand data until the anmobj pointer check is real inline code.
char lbl_eu_8056E008[] = "NW4R:Pointer Error\nfunc(=%p) is not valid pointer.";
char lbl_eu_8056E03C[] = "g3d_anmobj.h";

// 0x8056E04C-0x8056E078 and 0x8056E178-0x8056E1E0 are the ResMat/ResNode
// accessor assertion strings, emitted by the compiler from g3d_resmat_ac.h /
// g3d_resnode_ac.h (weak, so they land at the end of this .data until the
// other g3d accessor checks below are real inline code too).
extern "C" u32 lbl_eu_8056E078[64] = {
    0x4E573452, 0x3A466169, 0x6C656420, 0x61737365, 0x7274696F, 0x6E202128,
    0x28753332, 0x29702026, 0x20307831, 0x66290000, 0x6733645F, 0x7265736D,
    0x61745F61, 0x632E6800, 0x25733A3A, 0x25733A20, 0x4F626A65, 0x6374206E,
    0x6F742076, 0x616C6964, 0x2E000000, 0x00000000, 0x6733645F, 0x72657374,
    0x65765F61, 0x632E6800, 0x25733A3A, 0x25733A20, 0x4F626A65, 0x6374206E,
    0x6F742076, 0x616C6964, 0x2E000000, 0x00000000, 0x6733645F, 0x7265736D,
    0x646C5F61, 0x632E6800, 0x25733A3A, 0x25733A20, 0x4F626A65, 0x6374206E,
    0x6F742076, 0x616C6964, 0x2E000000, 0x00000000, 0x6733645F, 0x7265736D,
    0x646C5F61, 0x632E6800, 0x4E573452, 0x3A466169, 0x6C656420, 0x61737365,
    0x7274696F, 0x6E202128, 0x28753332, 0x29702026, 0x20307833, 0x29000000,
    0x6733645F, 0x7265736D, 0x646C5F61, 0x632E6800,
};

extern "C" u32 lbl_eu_8056E1E0[170] = {
    0x4E573452, 0x3A466169, 0x6C656420, 0x61737365, 0x7274696F, 0x6E204973,
    0x56616C69, 0x64282900, 0x6733645F, 0x7265736E, 0x6F64655F, 0x61632E68,
    0x00000000, 0x52657355, 0x73657244, 0x61746100, 0x25733A3A, 0x25733A20,
    0x4F626A65, 0x6374206E, 0x6F742076, 0x616C6964, 0x2E000000, 0x6733645F,
    0x72657375, 0x7365725F, 0x61632E68, 0x00000000, 0x4E573452, 0x3A466169,
    0x6C656420, 0x61737365, 0x7274696F, 0x6E202128, 0x28753332, 0x29702026,
    0x20307833, 0x29000000, 0x6733645F, 0x72657375, 0x7365725F, 0x61632E68,
    0x00000000, 0x00000000, 0x52657355, 0x73657244, 0x61746149, 0x74656D00,
    0x25733A3A, 0x25733A20, 0x4F626A65, 0x6374206E, 0x6F742076, 0x616C6964,
    0x2E000000, 0x6733645F, 0x72657375, 0x7365725F, 0x61632E68, 0x00000000,
    0x25733A3A, 0x25733A20, 0x4F626A65, 0x6374206E, 0x6F742076, 0x616C6964,
    0x2E000000, 0x6733645F, 0x72657375, 0x7365725F, 0x61632E68, 0x00000000,
    0x4E573452, 0x3A466169, 0x6C656420, 0x61737365, 0x7274696F, 0x6E204765,
    0x7456616C, 0x75655479, 0x70652829, 0x203D3D20, 0x52657355, 0x73657244,
    0x61746149, 0x74656D44, 0x6174613A, 0x3A533332, 0x00000000, 0x6733645F,
    0x72657375, 0x7365725F, 0x61632E68, 0x00000000, 0x4E573452, 0x3A466169,
    0x6C656420, 0x61737365, 0x7274696F, 0x6E202128, 0x28753332, 0x29702026,
    0x20307831, 0x66290000, 0x6733645F, 0x72657366, 0x696C655F, 0x61632E68,
    0x00000000, 0x00000000, 0x69647820, 0x6973206F, 0x7574206F, 0x6620626F,
    0x756E6473, 0x28256429, 0x0A256420, 0x3C3D2069, 0x6478203C, 0x3D202564,
    0x206E6F74, 0x20736174, 0x69736669, 0x65642E00, 0x6733645F, 0x72657364,
    0x6963745F, 0x61632E68, 0x00000000, 0x4E573452, 0x3A466169, 0x6C656420,
    0x61737365, 0x7274696F, 0x6E202128, 0x28753332, 0x29702026, 0x20307833,
    0x29000000, 0x6733645F, 0x72657364, 0x6963745F, 0x61632E68, 0x00000000,
    0x25733A3A, 0x25733A20, 0x4F626A65, 0x6374206E, 0x6F742076, 0x616C6964,
    0x2E000000, 0x6733645F, 0x72657364, 0x6963745F, 0x61632E68, 0x00000000,
    0x46537172, 0x743A2049, 0x6E707574, 0x20697320, 0x6F757420, 0x6F662074,
    0x68652064, 0x6F6D6169, 0x6E2E0000, 0x61726974, 0x686D6574, 0x69632E68,
    0x00000000, 0x00000000,
};


// [.sbss] 0x806658D8-0x806658E8 (16B): one-shot allocator-switch byte
// (hpp: extern u8) + 7 pad bytes, then the second 8-byte zero-fill slot.
u8 gScnImN4AllocPathFlag;
u32 gScnImN4AllocPathFlag_pad;
f32 sMaruShadowDepthScale[2];