// Auto-scaffolded catalog TU for monolib/src/scn/CScnItemModelNw4r
// Replace stubs with high-level C/C++ during decomp.

#include "nw4r_g3d.mch"
#include "monolib/math/CQuat.hpp"
#include <harness_catalog.h>
#include "monolib/scn/CScnMem.hpp"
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
#include <nw4r/g3d/res/g3d_resuser.h>

#include "monolib/util/MemManager.hpp"

#include "libs/monolib/src/scn/CScnItemModel.hpp"
#include "libs/monolib/src/scn/CScnFrame.hpp"
#include "libs/monolib/src/scn/CScnItemModelNw4r.hpp"
#include "libs/monolib/src/scn/CScnFogMan.hpp"
#include "libs/monolib/src/scn/CMdlMouth.hpp"
#include "libs/monolib/src/scn/CMdlAnmUV.hpp"
#include "libs/monolib/src/scn/CMdlLook.hpp"
#include <new>
#include <monolib/scn/CScnItemCameraNw4r.hpp>
#include <monolib/scn/ICulling.hpp>
#include <nw4r/g3d/g3d_scnmdlexpand.hpp>
#include "monolib/scn/CScnVirtualLight.hpp"
#include "libs/monolib/src/scn/CScnEnvLgtCtrlResList.hpp"

// User-data entry that marks a node (scanUserData), and the node that carries the model's own motion.
const char* spScnImN4UserDataItemName = "bloom";
const char* spScnImN4NodeName = "move";

// Defined later in this TU (retail text order puts the ctor first).
void* scnImN4AllocFromBuf(MEMAllocator* allocator, u32 size);
void scnImN4AllocFree(MEMAllocator* allocator, void* block);
void scnImN4NotifyMat(CScnItemModelNw4r* model, u32 param, CScnItemModelNw4r* other);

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
                                     nw4r::g3d::ResFileData* resFileData, u32 param, u32 flags)
    : CScnItemModel(pParent, resFileData),
      field_0x146C(mdl),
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
    if (this->field_0x16C0 == -1) {
        this->field_0x16C0 = 7;
    }

    nw4r::g3d::ResFile resFile(resFileData);

    // MEMAllocator adapter at +0x16A4: an 8-byte funcs table (alloc/free)
    // followed by the nw4r MEMAllocator whose funcs point back at the table
    // and whose heapParam1 carries the model (scnImN4AllocFromBuf reads
    // allocator+8 == this, then this->field_860).
    this->mAllocFuncs.allocFunc = &scnImN4AllocFromBuf;
    this->mAllocFuncs.freeFunc = &scnImN4AllocFree;
    this->allocator.funcs = &this->mAllocFuncs;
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
        this->field_0x147C = nw4r::g3d::ScnMdl::Construct(
            getScnRoot49C(pParent), &scnMdlSize, getResMdl(),
            bufferOption, 2);
    } else {
        this->field_0x147C = nw4r::g3d::ScnMdl::Construct(
            getScnRoot44C(pParent), &scnMdlSize, getResMdl(),
            bufferOption, 2);
    }
    gScnImN4AllocPathFlag = 0;

    // Optional group tree (bit-0) and the camera hookup (RootNw4r_AttachCamOne).
    if (flags & 1) {
        if (!(flags & 0x10)) {
            this->field_0x1470 = nw4r::g3d::ScnGroup::Construct(
                &this->allocator, 0, 3);
            this->field_0x1480 =
                nw4r::g3d::ScnMdlExpand::Construct(&this->allocator, 0, 4,
                                                   this->field_0x147C);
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
        if (getScnRootPtr(pParent)->AttachCamOne(
                this) != 0) {
            this->flags7A4.set(0x1000);
        } else {
            this->flags7A4.reset(0x1000);
        }
    }

    // Scene-object callbacks: the +0x1468 anchor (or this when null) is the
    // callback object; timing/exec-op masks are raised.
    this->field_0x147C->SetScnObjCallback(this);
    this->field_0x147C->EnableScnObjCallbackTiming(
        nw4r::g3d::ScnObj::CALLBACK_TIMING_A);
    this->field_0x147C->EnableScnObjCallbackTiming(
        (nw4r::g3d::ScnObj::Timing)4);
    this->field_0x147C->EnableScnObjCallbackExecOp(
        nw4r::g3d::ScnObj::EXECOP_DRAW_OPA);
    this->field_0x147C->EnableScnObjCallbackExecOp(
        nw4r::g3d::ScnObj::EXECOP_DRAW_XLU);
    this->field_0x147C->EnableScnObjCallbackExecOp(
        nw4r::g3d::ScnObj::EXECOP_CALC_WORLD);

    // Frame table carved from the +0x864 pool (0x20 bytes), then the model
    // callback anchor (+0x1464 or this) and its timing/options.
    this->field_860 += this->mFrameTbl.attach(&this->pool[this->field_860], 8);
    this->field_0x147C->SetScnMdlCallback(this);
    this->field_0x147C->EnableScnMdlCallbackTiming(
        (nw4r::g3d::ScnObj::Timing)1);
    this->field_0x147C->EnableScnMdlCallbackTiming(
        (nw4r::g3d::ScnObj::Timing)2);
    this->field_0x147C->EnableScnMdlCallbackTiming(
        (nw4r::g3d::ScnObj::Timing)4);
    this->field_0x147C->SetScnObjOption(
        nw4r::g3d::ScnMdl::OPTID_VISBUFFER_REFRESH_NEEDED, 0);
    this->field_0x147C->SetScnObjOption(
        nw4r::g3d::ScnObj::OPTID_ENABLE_CULLING, 0);

    // Sub-object init hooks gated on the flag bits; both shadow-node ids
    // start free (-1).
    if (flags & 0x2) {
        this->mDynamics.buildLists(this);
    }
    this->shadowNodes[0].id = -1;
    this->shadowNodes[1].id = -1;
    if (flags & 0x20) {
        this->mMaterial.setupFromModel(this);
    }
    if (flags & 0x40) {
        this->mChrAnim.SetupChildren(pParent, this, 2);
    }

    // Anm-scene: bind the first scene animation, construct the AnmScnRes,
    // force the loop play policy (address-range checked), attach it to the
    // scene root and push its fog into the fog manager.
    if (resFile.HasResAnmScn()) {
        nw4r::g3d::ResAnmScn resAnmScn = resFile.GetResAnmScn(0);
        resAnmScn.Bind();
        u32 anmSize;
        this->field_0x1484 = nw4r::g3d::AnmScnRes::Construct(
            getScnRoot44C(pParent), &anmSize, resAnmScn, 0);
        this->field_0x1484->SetPlayPolicy(nw4r::g3d::PlayPolicy_Loop);
        if (getScnG3dRoot(pParent)->mpAnmScn != 0) {
            getScnG3dRoot(pParent)->RemoveAnmScn();
        }
        getScnG3dRoot(pParent)->SetAnmScn(this->field_0x1484);
        if (this->field_0x1484->GetNumFog() != 0) {
            nw4r::g3d::FogData fogData;
            nw4r::g3d::Fog fog(&fogData);
            this->field_0x1484->GetFog(fog, 0);
            GXFogType fogType;
            f32 startz, endz, nearz, farz;
            GXColor fogColor;
            fog.GetFog(&fogType, &startz, &endz, &nearz, &farz, &fogColor);
            if (fogType != 0) {
                FogManCopyFogParams(this->mParent->mFogMan, fogType,
                                    ml::CCol4(fogColor.r / 255.0f, fogColor.g / 255.0f,
                                              fogColor.b / 255.0f, fogColor.a / 255.0f),
                                    startz, endz, nearz, farz);
            }
        }
    }

    // Material colour, tex-srt and tex-pattern animations, each bound into the ScnMdl.
    if (resFile.HasResAnmClr()) {
        u32 clrSize;
        this->field_0x1490 = nw4r::g3d::AnmObjMatClrRes::Construct(
            getScnRootSel46C(pParent), &clrSize, resFile.GetResAnmClr(0), mdl, 0);
        this->field_0x1490->Bind(mdl);
        this->field_0x147C->SetAnmObj(this->field_0x1490,
                                      nw4r::g3d::ScnMdlSimple::ANMOBJTYPE_NOT_SPECIFIED);
    }
    if (resFile.HasResAnmTexSrt()) {
        u32 srtSize;
        this->field_0x1488 = nw4r::g3d::AnmObjTexSrtRes::Construct(
            getScnRootSel46C(pParent), &srtSize, resFile.GetResAnmTexSrt(0), mdl, 0);
        if (this->field_0x1488 != 0) {
            this->field_0x1488->Bind(mdl);
            this->field_0x147C->SetAnmObj(this->field_0x1488,
                                          nw4r::g3d::ScnMdlSimple::ANMOBJTYPE_NOT_SPECIFIED);
        }
    }
    if (resFile.HasResAnmTexPat()) {
        u32 patSize;
        this->field_0x148C = nw4r::g3d::AnmObjTexPatRes::Construct(
            getScnRoot44C(pParent), &patSize, resFile.GetResAnmTexPat(0), mdl, 0);
        if (this->field_0x148C != 0) {
            this->field_0x148C->Bind(mdl);
            this->field_0x147C->SetAnmObj(this->field_0x148C,
                                          nw4r::g3d::ScnMdlSimple::ANMOBJTYPE_NOT_SPECIFIED);
        }
    }

    // Node table: count the non-degenerate nodes under the root node, then
    // store their ids as (id, 0xD) pairs. Small tables are carved from the
    // +0x864 pool; larger ones come from the owner's heap.
    {
        int nodeCount = TexMan_CountRootNodes(getResMdl().GetResNode(0));
        if (nodeCount != 0) {
            if (hasPoolSpace(nodeCount * sizeof(CScnItemModelNode))) {
                this->field_860 += this->mNodes.attach(&this->pool[this->field_860], nodeCount);
            } else {
                this->mNodes.reserve(pParent->getGroupHandle(), nodeCount);
            }
            resvector<u32> ids;
            ids.reserve(pParent->getGroupHandle(), nodeCount);
            TexMan_CollectNodeIds(getResMdl().GetResNode(0), &ids);
            for (u32 i = 0; i < nodeCount; i++) {
                this->mNodes.push_back(CScnItemModelNode(ids[i], 0xD));
            }
        }
    }

    // Node-name lookup: resolve the frame-table node, register its id and
    // stash its world-matrix slot for the material sub-object.
    {
        nw4r::g3d::ResNode node = getResMdl().GetResNode(spScnImN4NodeName);
        if (node.IsValid()) {
            this->field_0x14A0 = node.GetID();
            scnImN4AddFrameId(this, this->field_0x14A0);
            this->field_0x14AC = reinterpret_cast<ml::CMat34*>(
                this->field_0x147C->GetWldMtxArray() + node.GetMtxID());
            this->mMaterial.scanNodeUserData(node, *this->field_0x14AC);
        }
    }

    this->field_0x1700.bindModel(this);

    // CMdlLook: carve 0x74 bytes from the +0x864 pool when it fits, else
    // allocate from the scene root's MemManager handle. The placement-new
    // carries retail's exception frame (catch-all __throw).
    if (flags & 0x4) {
        void* buf = allocPool(sizeof(CMdlLook));
        if (buf != 0) {
            this->field_0x17C8 = new (buf) CMdlLook();
            this->field_85C |= 0x2;
        } else {
            this->field_0x17C8 = new (getScnRootPtr(this->mParent)->getBaseHandle()) CMdlLook();
        }
        this->field_0x17C8->buildMatrices(this);
    }

    this->field_0x1730.RegisterPairs(this);
    this->field_0x1770.RegisterMats(this);
    scanUserData();

    // Append one tev stage to every material's copied tev block. It passes the previous
    // colour through and multiplies the alpha by A0; materials that blend by logic or
    // subtraction get the konst 3 alpha multiplied into both instead.
    u32 numMats = getResMdl().GetResMatNumEntries();
    for (u32 i = 0; i < numMats; i++) {
        nw4r::g3d::ScnMdl::CopiedMatAccess access(this->field_0x147C, i);
        const nw4r::g3d::ResMat mat = getResMdl().GetResMat(i);
        const nw4r::g3d::ResTev tev = getResMdl().GetResTev(i);
        bool fadeByAlpha = true;
        GXBlendMode blendMode;
        GXBlendFactor srcFactor, dstFactor;
        GXLogicOp logicOp;
        const nw4r::g3d::ResMatPix pix = mat.GetResMatPix();
        pix.GXGetBlendMode(&blendMode, &srcFactor, &dstFactor, &logicOp);
        if (blendMode == GX_BM_LOGIC || blendMode == GX_BM_SUBTRACT) {
            fadeByAlpha = false;
        }
        nw4r::g3d::ResTev tevEx = access.GetResTevEx();
        u8 stage = tev.GetNumTevStages();
        tevEx.SetNumTevStages(stage + 1);
        if (fadeByAlpha) {
            tevEx.GXSetTevColorOp((GXTevStageID)stage, GX_TEV_ADD, GX_TB_ZERO, GX_CS_SCALE_1, GX_TRUE,
                                  GX_TEVPREV);
            tevEx.GXSetTevColorIn((GXTevStageID)stage, GX_CC_ZERO, GX_CC_ZERO, GX_CC_ZERO, GX_CC_CPREV);
            tevEx.GXSetTevAlphaOp((GXTevStageID)stage, GX_TEV_ADD, GX_TB_ZERO, GX_CS_SCALE_1, GX_TRUE,
                                  GX_TEVPREV);
            tevEx.GXSetTevAlphaIn((GXTevStageID)stage, GX_CA_ZERO, GX_CA_APREV, GX_CA_A0, GX_CA_ZERO);
        } else {
            tevEx.GXSetTevColorOp((GXTevStageID)stage, GX_TEV_ADD, GX_TB_ZERO, GX_CS_SCALE_1, GX_TRUE,
                                  GX_TEVPREV);
            tevEx.GXSetTevColorIn((GXTevStageID)stage, GX_CC_ZERO, GX_CC_KONST, GX_CC_CPREV, GX_CC_ZERO);
            tevEx.GXSetTevAlphaOp((GXTevStageID)stage, GX_TEV_ADD, GX_TB_ZERO, GX_CS_SCALE_1, GX_TRUE,
                                  GX_TEVPREV);
            tevEx.GXSetTevAlphaIn((GXTevStageID)stage, GX_CA_ZERO, GX_CA_KONST, GX_CA_APREV, GX_CA_ZERO);
            tevEx.GXSetTevKColorSel((GXTevStageID)stage, GX_TEV_KCSEL_K3_A);
            tevEx.GXSetTevKAlphaSel((GXTevStageID)stage, GX_TEV_KASEL_K3_A);
        }
        tevEx.DCStore(false);
    }

    // Effect-act manager registration + per-frame flags.
    this->field_0x14C0 = &this->mEffectAct;
    EffectActNw4rInitModel(&this->mEffectAct, this);
    setFlag2OnTree(1);
    updateShadowPos();
    if (this->value7AC >= 30.0f) {
        this->flags7A4.set(0x400000);
    }
    u32 shadowOut;
    MaruShadowBuildScaleTable(&this->mMaruShadow, &shadowOut, this);
    if (shadowOut != 0) {
        if (shadowOut & 0x4) {
            this->mEnvLight.enableFlag80(1);
        } else if (shadowOut & 0x8) {
            this->mEnvLight.enableFlag100(1);
        }
        if (shadowOut & 0x10) {
            this->flags7A8.set(0x10);
        } else if (shadowOut & 0x20) {
            this->flags7A8.set(0x20);
        } else if (shadowOut & 0x40) {
            this->flags7A8.set(0x40);
        }
    }
}

// CScnRootNw4r::getBaseHandle() is emitted weakly right here by MWCC
// because __ct__17CScnItemModelNw4r calls it through CScnRootNw4r*.

void CScnItemModelNw4rShadowNode::setRates(f32 rateA, f32 rateB) {
    f32 base = 100.0f;
    field_0x18 = (u16)(base * rateA);
    field_0x1A = (u16)(base * rateB);
}

// ~CScnItemModelNw4r: destroys the g3d scene object; the members (frame
// table, dynamics, eye/UV/mouth anims, material, round shadow, effect act)
// and the CScnItemModel base destroy themselves.
CScnItemModelNw4r::~CScnItemModelNw4r() {
    field_0x147C->Destroy();
}

IEffectAct* CScnItemModelNw4r::vfuncA8() { return this->field_0x14C0; }

// scnImN4BindParent: adopt `other`'s model resource as this model's parent
// (GetParent on other's ResMdl, then Bind it into this model's ResMdl).
// Bind failure sets the +0x7A4 0x800000 flag; success clears it.
void CScnItemModelNw4r::vfunc78(CScnItemModel* parent) {
    bool failed = getResMdl()
                      .Bind(static_cast<CScnItemModelNw4r*>(parent)->getResMdl().GetParent()) ==
                  0;
    if (failed) {
        this->flags7A4.set(0x800000);
    } else {
        this->flags7A4.reset(0x800000);
    }
}

// scnImN4SetShadowNd: set/clear the shadow-node entry matching the resource node
// named by `name` (node id from ResNodeData.id). Setting fills the first
// free (id == -1) entry with the id, two zeroed vectors and the 0xA/0x5A
// pair; clearing resets the matching entry's id. The +0x7A4 0x10000000 flag
// reflects whether any entry is active (the set path re-checks `enable`,
// matching retail's kept redundant test).
void scnImN4SetShadowNd(CScnItemModelNw4r* model, const char* name, u32 enable) {
    nw4r::g3d::ResNode node =
        model->getResMdl().GetResNode(name);
    if (node.ptr() == 0) {
        return;
    }
    s32 nodeId = node.GetID();
    if (enable != 0) {
        for (u32 i = 0; i < 2; i++) {
            if (model->shadowNodes[i].id == -1) {
                model->shadowNodes[i].id = nodeId;
                model->shadowNodes[i].field_0x1E = 0;
                model->shadowNodes[i].vecA = ml::CVec3::zero;
                model->shadowNodes[i].vecB = ml::CVec3::zero;
                model->shadowNodes[i].field_0x18 = 0xA;
                model->shadowNodes[i].field_0x1A = 0x5A;
                break;
            }
        }
        if (enable != 0) {
            model->flags7A4.set(0x10000000);
        } else {
            model->flags7A4.reset(0x10000000);
        }
    } else {
        for (u32 i = 0; i < 2; i++) {
            if (model->shadowNodes[i].id == (s32)(u32)nodeId) {
                model->shadowNodes[i].id = -1;
                break;
            }
        }
        s32 anyActive = 0;
        for (u32 i = 0; i < 2; i++) {
            if (model->shadowNodes[i].id != -1) {
                anyActive = 1;
                break;
            }
        }
        if (anyActive != 0) {
            model->flags7A4.set(0x10000000);
        } else {
            model->flags7A4.reset(0x10000000);
        }
    }
}

// scnImN4StampShadNd: resolve `name` to a resource node and stamp its id into the
// matching +0x17DC shadow-node slot (2 entries), also writing two u16 values
// derived from the node via (u16)(100.0f * scaleA/B). No-op when
// the node is absent; the second null test is retail's redundant validity
// assert reusing the first compare's CR flags.
void scnImN4StampShadNd(CScnItemModelNw4r* model, const char* name,
                        f32 scaleA, f32 scaleB) {
    nw4r::g3d::ResMdl mdl = model->getResMdl();
    nw4r::g3d::ResNode node = mdl.GetResNode(name);
    if (node.ptr() == 0) {
        return;
    }
    s32 nodeId = node.GetID();
    for (int i = 0; i < 2; i++) {
        if (nodeId == (s16)model->shadowNodes[i].id) {
            model->shadowNodes[i].setRates(scaleA, scaleB);
            return;
        }
    }
}

void scnImN4SetShadFlg(CScnItemModelNw4r* model) {
    model->shadowNodes[0].field_0x1E |= 1;
    model->shadowNodes[1].field_0x1E |= 1;
}

void scnImN4DynStart(CScnItemModelNw4r* model) { model->mDynamics.markAllDynamic(); }

void scnImN4DynStop(CScnItemModelNw4r* model, const ml::CVec3& offset) { model->mDynamics.addVecAll(offset); }

// scnImN4RebindRes: release this model's nw4r resource, re-fetch the parent
// file, and re-bind it. Bind failure sets the +0x7A4 0x800000 flag.
void CScnItemModelNw4r::vfunc7C() {
    nw4r::g3d::ResMdl mdl = getResMdl();
    mdl.Release();
    nw4r::g3d::ResFile parent = getResMdl().GetParent();
    nw4r::g3d::ResFile file(parent);
    if (file.Bind(parent) == 0) {
        this->flags7A4.set(0x800000);
    } else {
        this->flags7A4.reset(0x800000);
    }
}

// scnImN4UnlinkChain: unlink the +0x7C4 chain model. Notify the material chain
// (scnImN4NotifyMat), drop the chain model's scene object from the +0x1478
// group, release the chain model (Scn_ReleaseItem), clear the link, free the
// +0x1498 node table unless the +0x85C bit-3 pool flag is set, and clear the
// +0x7A4 bit-0x80 visibility flag.
void CScnItemModelNw4r::vfuncB8() {
    if (this->field_0x7C4 != 0) {
        scnImN4NotifyMat(this, 1, (CScnItemModelNw4r*)this->field_0x7C4);
        this->field_0x1478->Remove(
            ((CScnItemModelNw4r*)this->field_0x7C4)->field_0x147C);
        Scn_ReleaseItem(this->field_0x7C4);
        this->field_0x7C4 = 0;
        if ((this->field_85C & 8) == 0) {
            if (this->field_0x1498 != 0) {
                mtl::MemManager::deallocate(this->field_0x1498);
                this->field_0x1498 = 0;
            }
        } else {
            this->field_0x1498 = 0;
        }
        this->flags7A4.reset(0x100);
        this->field_0x149E = 0;
    }
}

// scnImN4Teardown: teardown of a CScnItemModelNw4r (see retail flow).
void CScnItemModelNw4r::vfuncCC() {
    this->mChrAnim.ReleaseChildren();
    CScnItemModel::vfuncCC();

    this->mNodes.destroy();
    this->mFrameTbl.destroy();
    this->mMaterial.releaseBuffer();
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
            scnImN4NotifyMat(this, 1, static_cast<CScnItemModelNw4r*>(this->slots7B4[i]));
            this->field_0x1474->Remove(static_cast<CScnItemModelNw4r*>(this->slots7B4[i])->field_0x147C);
            Scn_ReleaseItem((CScnItem*)this->slots7B4[i]);
            this->slots7B4[i] = 0;
        }
    }
    vfuncB8();
    if (this->field_0x1490 != 0) {
        this->field_0x1490->Destroy();
        this->field_0x1490 = 0;
    }
    if (this->field_0x1488 != 0) {
        this->field_0x147C->RemoveAnmObj(
            this->field_0x1488);
        this->field_0x1488->Destroy();
    }
    if (this->field_0x148C != 0) {
        this->field_0x147C->RemoveAnmObj(
            this->field_0x148C);
        this->field_0x148C->Destroy();
    }
    // Owner handle kept in a local (retail r28) across both getScnG3dRoot
    // calls.
    CScn* owner = this->mParent;
    if (this->field_0x1484 != 0) {
        if (getScnG3dRoot(owner)->mpAnmScn == this->field_0x1484) {
            getScnG3dRoot(owner)->RemoveAnmScn();
        }
        this->field_0x1484->Destroy();
    }
    if (!(this->field_85C & 2)) {
        if (this->field_0x17C8 != 0) {
            delete this->field_0x17C8;
            this->field_0x17C8 = 0;
        }
    }
    this->mDynamics.freeAll();
    if (!flags7A4.test(0x20) && !flags7A4.test(0x100) && !flags7A4.test(0x04000000)) {
        ((CScnRootNw4r*)this->mParent->mRoot)->DetachCamChild(this);
    }
    if (this->field_0x1470 != 0) {
        this->field_0x1470->Remove((nw4r::g3d::ScnObj*)this->field_0x1474);
        this->field_0x1470->Remove((nw4r::g3d::ScnObj*)this->field_0x1478);
        this->field_0x1470->Remove(this->field_0x1480);
        this->field_0x1480->Destroy();
        this->field_0x1480 = 0;
        ((nw4r::g3d::G3dObj*)this->field_0x1474)->Destroy();
        this->field_0x1474 = 0;
        ((nw4r::g3d::G3dObj*)this->field_0x1478)->Destroy();
        this->field_0x1478 = 0;
        ((nw4r::g3d::G3dObj*)this->field_0x1470)->Destroy();
        this->field_0x1470 = 0;
    }
}

// scnImN4GetResName: return the model resource's name string (ResMdlData plus
// its self-relative +0x48 name offset), or 0 when the resource data or its
// name offset is null.
const char* CScnItemModelNw4r::getName() {
    return getResMdl().GetName();
}

// scnImN4RefreshVis: refresh per-node visibility for this model's node table.
// The +0x7A4 bit-30 (with bit-16 clear) enables the pass, further gated on
// bit-15; each table entry's scene-node visibility is set when `param` is
// non-zero, the gate is armed, and the entry's flags byte has bits 0/3/2 set
// (0x1/0x8/0x4).
void CScnItemModelNw4r::vfuncA4(u32 param) {
    u32 enabled = 0;
    u32 gate = 0;
    if (flags7A4.test(2) && !flags7A4.test(0x8000)) {
        enabled = 1;
    }
    if (enabled != 0 && !flags7A4.test(0x10000)) {
        gate = 1;
    }
    if (mNodes.size() != 0) {
        CScnItemModelNode* it = mNodes.begin();
        // End recomputed each iteration (retail reloads both fields).
        while (it != mNodes.end()) {
            nw4r::g3d::ScnMdl::CopiedVisAccess access(
                this->field_0x147C, it->id);
            access.SetVisibilityEx(param != 0 && gate != 0 &&
                                   it->flags.test(1) &&
                                   it->flags.test(8) &&
                                   it->flags.test(4));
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
    flags7A4.set(0x10, enable);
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
         i < getResMdl().GetResMatNumEntries();
         i++) {
        nw4r::g3d::ScnMdl::CopiedMatAccess access(
            this->field_0x147C, i);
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
    CScnItemModel::vfuncB4(enable);
}

// Mouth relays: forward the arguments to the +0x1700 CMdlMouth helpers.
void CScnItemModelNw4r::vfunc58(int mode, int reset) { this->field_0x1700.setMode(mode, reset); }
void CScnItemModelNw4r::vfunc5C(f32 val) { this->field_0x1700.setValue(val); }

u32 CScnItemModelNw4r::vfunc60() { return (u32)this->field_0x1700.field_0x08; }

// scnImN4FwdEyeAnim: forward `param` to the chain-last node's vtable-0x64
// handler (when linked), then to the +0x1770 eye-anim state machine.
void CScnItemModelNw4r::vfunc64(u32 param) {
    CScnItemModel* node = this->field_0x7C4;
    if (node != 0) {
        node->vfunc64(param);
    }
    this->field_0x1770.SetState(param);
}

int CScnItemModelNw4r::vfunc68() {
    CScnItemModel* node = this->field_0x7C4;
    if (node != 0) return node->vfunc68();
    return this->field_0x1770.value2C;
}

// Hides or shows the model's scene object when the hide requests (flags 0x200000 and
// 0x2000000, and 0x100 of flags7A8) no longer agree with the hidden state (0x4000000). Hiding
// takes the object out of the root's camera groups, showing puts it back; 0x1000 records that
// it is in them.
inline void CScnItemModelNw4r::syncCamHookup() {
    u32 hidden = flags7A4.test(0x04000000);
    u32 hide = flags7A4.test(0x200000) | flags7A8.test(0x100) | flags7A4.test(0x02000000);
    if (hidden ^ hide) {
        flags7A4.set(0x04000000, hide);
        if (flags7A4.test(0x04000000)) {
            if (flags7A4.test(0x1000)) {
                flags7A4.set(0x1000, ((CScnRootNw4r*)mParent->mRoot)->DetachCamChild(this) == 0);
            }
        } else {
            if (!flags7A4.test(0x1000)) {
                flags7A4.set(0x1000, ((CScnRootNw4r*)mParent->mRoot)->AttachCamOne(this));
            }
        }
    }
}

// Updates the 0x10000 (culled) flag from the camera's view and the occluders, and the node
// visibility when it changes.
inline void CScnItemModelNw4r::updateCulled() {
    u32 culled = flags7A4.bit(16);
    if (!flags7A8.test(0x80)) {
        flags7A4.set(0x10000, mParent->findCamera(-1)->testSphere(&mBoundCenter) == 0);
        if (!flags7A4.test(0x400000) && !flags7A4.test(0x10000)) {
            ICulling* culling = mParent->unkB4;
            if (culling != 0) {
                flags7A4.set(0x10000, culling->isOccluded(mBoundCenter, mBoundRadius));
            }
        }
    } else {
        flags7A4.reset(0x10000);
    }
    if (culled ^ flags7A4.bit(16)) {
        vfuncA4(1);
    }
}

// scnImN4UpdateVis: per-frame visibility/fade update. Copies the first
// frame-table entry (low u16) into the scene object's +0x122 slot, resets
// the +0x16C4 frame counter and refreshes the fade: the fade value comes
// from the owner's fade-control object (+0x84 sub, +8 float), combined with
// the fade-walk result (getLeafDist7B0, forced to 1.0 by the +0x7A8 bit-2
// flag) through the +0x16BC latch, then pushed to the +0x1484 (vtable-0x24)
// / +0x1488 / +0x148C (vtable-0x28) anim handles. The +0x7A4 bit-16 hidden
// flag is then re-evaluated from the owner's node-list distance checks, and
// the bit-4/bit-5 camera-hookup latches are advanced (RootNw4r_DetachCamChild /
// RootNw4r_AttachCamOne gated by the +0x1000 flag).
void CScnItemModelNw4r::update() {
    if (this->mFrameTbl.size() != 0) {
        // Retail loads the full word and stores the low half.
        this->field_0x147C->SetScnMdlCallbackNodeID(this->mFrameTbl[0]);
    }
    this->field_0x16C4 = 0;
    CScnItemModel::update();
    if (this->flags7A4.test(0x1000)) {
        this->field_0x1770.TickBlink();
        this->field_0x1700.teardown();
        f32 fade = this->mParent->mFrame84->mElapsed;
        f32 f = getLeafDist7B0();
        if (this->flags7A8.test(4)) {
            f = 1.0f;
        }
        if (this->field_0x1484 != 0) {
            this->field_0x1484->SetUpdateRate(fade);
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
        f32 rate = fade * f;
        if (rate < 0.001f) {
            rate = 0.0f;
        }
        if (0.0f != rate && !this->flags7A8.test(0x200)) {
            rate = 1.0f;
        }
        if (this->field_0x1488 != 0) {
            this->field_0x1488->SetUpdateRate(rate);
        }
        if (this->field_0x148C != 0) {
            this->field_0x148C->SetUpdateRate(rate);
        }
    }
    if (!this->flags7A4.test(0x20) && this->field_854 == 0) {
        this->field_0x147C->SetMtx(nw4r::g3d::ScnObj::MTX_LOCAL,
                                   *(const nw4r::math::MTX34*)&this->mTransform.mLocalMat);
    }
    this->field_0x147C->SetScale(*static_cast<const nw4r::math::VEC3*>(this->mScale));
    if (this->flags7A4.test(0x1000)) {
        this->mDynamics.updateAnimSpeed();
    }
    if (!this->flags7A4.test(0x1000)) {
        if (this->vfunc74() == 0 &&
            !(GetLeafFlagBit9() != 0 && QueryLeafAnim() != 0)) {
            updateCulled();
            this->flags7A8.set(0x400);
        }
    }
    if (flags7A4.test(0x08000000)) {
        if (flags7A4.test(0x10000) && !flags7A4.test(0x02000000)) {
            SetFlag2000000(1);
            syncCamHookup();
        } else if (!flags7A4.test(0x10000) && flags7A4.test(0x02000000)) {
            SetFlag2000000(0);
            syncCamHookup();
        }
    } else if (flags7A4.test(0x02000000)) {
        SetFlag2000000(0);
        syncCamHookup();
    }
}

// scnImN4SyncScale: fade refresh (simRefreshFadeChain), then set the +0x310 scale
// triple: from the +0x14AC model object's floats when present, else
// bit-copy the act-data transform's previous position (mPrevPos x/y/z) into
// the +0x310/+0x314/+0x318 slots.
void CScnItemModelNw4r::vfuncD0() {
    CScnItemModel::vfuncD0();
    ml::CMat34* src = this->field_0x14AC;
    if (src != 0) {
        this->mPos.x = src->m[0][3];
        this->mPos.y = src->m[1][3];
        this->mPos.z = src->m[2][3];
    } else {
        ml::CAttrTransform* t = getLeafActData();
        // Two u32 copies with the +4 store first (retail's exact order and
        // register colors: x->r4, y->r0, then stores 0x314, 0x310).
        u32 lo = *(u32*)&t->mPrevPos.x;
        u32 hi = *(u32*)&t->mPrevPos.y;
        *(u32*)&this->mPos.y = hi;
        *(u32*)&this->mPos.x = lo;
        *(u32*)&this->mPos.z = *(u32*)&t->mPrevPos.z;
    }
}

// scnImN4PushXform: model transform refresh - update the act-data transform,
// push the +0x240 matrix into the g3d scene object (SetMtx), then copy the
// +0x304 scale triple into its ScnLeaf scale slot.
void CScnItemModelNw4r::pushXform() {
    getLeafActData()->update();
    this->field_0x147C->SetMtx(nw4r::g3d::ScnObj::MTX_LOCAL,
                               *(const nw4r::math::MTX34*)&this->mTransform.mLocalMat);
    this->field_0x147C->SetScale(*static_cast<const nw4r::math::VEC3*>(this->mScale));
}

u32 CScnItemModelNw4r::vfunc74() {
    u32 r = 0;
    if (this->field_0x7C8 != 0 || this->field_854 != 0 || this->flags7A8.test(0x800)) {
        r = 1;
    }
    return r;
}

// Bounding sphere from the resource's box, scaled and moved by the model's transform.
inline void CScnItemModelNw4r::updateBoundFromBox() {
    const ml::CVec3& boxMin = mBox.mPoints[0];
    const ml::CVec3& boxMax = mBox.mPoints[1];
    mBoundCenter.x = mScale.x * (0.5f * (boxMax.x + boxMin.x));
    mBoundCenter.y = mScale.y * (0.5f * (boxMax.y + boxMin.y));
    mBoundCenter.z = mScale.z * (0.5f * (boxMax.z + boxMin.z));
    mBoundRadius = value7AC * mScale.getMax();
    PSMTXMultVec(getLeafActData()->mLocalMat.m, mBoundCenter, mBoundCenter);
}

// Per-frame refresh before drawing: rebuilds the bounding sphere (hidden models only), tests it
// against the camera and the occluders to update the 0x10000 (culled) flag, and lets the
// env light and the dynamics rest while the model is not drawn.
void CScnItemModelNw4r::apply() {
    this->field_0x16C2 = 0;
    if (this->flags7A4.test(0x04000000)) {
        if (this->field_0x14AC != 0) {
            mBoundCenter.x = field_0x14B4.x;
            mBoundCenter.y = field_0x14B4.y;
            mBoundCenter.z = field_0x14B4.z;
            PSMTXMultVec(getLeafActData()->mLocalMat.m, this->mBoundCenter, this->mBoundCenter);
        } else {
            updateBoundFromBox();
        }
    }
    if (mNodes.size() != 0) {
        if (!this->flags7A8.test(0x400)) {
            updateCulled();
            this->flags7A8.set(0x400);
        }
        this->flags7A8.reset(0x400);
    }
    if (flags7A4.test(0x04000000) || !isDrawn()) {
        if (this->flags7A4.test(1) && this->flags7A4.test(0x01000000) && !this->flags7A4.test(0x20) &&
            this->field_854 == 0) {
            this->mEnvLight.mFlags.reset(4);
        }
        if (!this->flags7A8.test(0x1000)) {
            this->mDynamics.markAllDynamic();
        }
    }
}


// scnImN4LinkGrpA: after linking `other` into this model's reference list
// (simLinkSlot7B4), append other's scene object to the +0x1474 ScnGroup
// (Insert at mNumScnObj), then forward to scnImN4NotifyMat.
int CScnItemModelNw4r::vfuncAC(CScnItemModel* node) {
    CScnItemModelNw4r* other = static_cast<CScnItemModelNw4r*>(node);
    if (CScnItemModel::vfuncAC(node)) {
        nw4r::g3d::ScnGroup* group = this->field_0x1474;
        u32 r = group->Insert(group->Size(), other->field_0x147C);
        scnImN4NotifyMat(this, 0, other);
        return r;
    }
    return 0;
}

// Whether `size` more bytes fit in the pool.
bool CScnItemModelNw4r::hasPoolSpace(u32 size) const {
    return size < sizeof(pool) - field_860;
}

// Carves `size` bytes from the pool; null when they do not fit.
void* CScnItemModelNw4r::allocPool(u32 size) {
    if (!hasPoolSpace(size)) {
        return 0;
    }
    void* p = &pool[field_860];
    field_860 += size;
    return p;
}

// scnImN4BuildNodeA: (re)build the +0x1494 node table. Sets the model's
// working param (simSetFlag20Link), then sizes the table from the resource's
// node count (8 bytes per node). When it fits in the +0x864 static pool,
// carve it out of the +0x860 counter and flag it (0x85C bit 2); otherwise
// allocate from the owner's heap. The +0x860 reads are volatile (retail
// reloads the counter for the check and for the carve).
void CScnItemModelNw4r::vfuncD4(CScnItemModel* parent) {
    CScnItemModel::vfuncD4(parent);
    u32 size = getResMdl().GetResNodeNumEntries() * 8;
    if (hasPoolSpace(size)) {
        this->field_0x1494 = static_cast<nw4r::math::MTX34**>(allocPool(size));
        this->field_85C |= 4;
    } else {
        this->field_0x1494 = static_cast<nw4r::math::MTX34**>(
            mtl::MemManager::allocate_head(this->mParent->getGroupHandle(), size, 4));
    }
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
        scnImN4NotifyMat(this, 0, other);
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
    u32 size = getResMdl().GetResNodeNumEntries() * 8;
    if (hasPoolSpace(size)) {
        this->field_0x1498 = static_cast<nw4r::math::MTX34**>(allocPool(size));
        this->field_85C |= 8;
    } else {
        this->field_0x1498 = static_cast<nw4r::math::MTX34**>(
            mtl::MemManager::allocate_head(this->mParent->getGroupHandle(), size, 4));
    }
}

// scnImN4NotifyMat: notify the +0x16C8 material sub-object of every live model
// in the +0x7B4 reference list and the +0x7C4 link (skipping `other`), then
// notify this model and `other` themselves. notifyGroupChain propagates the
// (param, model) pair to each sub-object.
void scnImN4NotifyMat(CScnItemModelNw4r* model, u32 param, CScnItemModelNw4r* other) {
    for (u32 i = 0; i < 4; i++) {
        CScnItemModelNw4r* m = static_cast<CScnItemModelNw4r*>(model->slots7B4[i]);
        if (m != 0 && other != m) {
            m->mMaterial.notifyGroupChain(param, other);
            other->mMaterial.notifyGroupChain(param, m);
        }
    }
    CScnItemModelNw4r* link = (CScnItemModelNw4r*)model->field_0x7C4;
    if (link != 0 && other != link) {
        link->mMaterial.notifyGroupChain(param, other);
        other->mMaterial.notifyGroupChain(param, link);
    }
    model->mMaterial.notifyGroupChain(param, other);
    other->mMaterial.notifyGroupChain(param, model);
}

void CScnItemModelNw4r::applyMatCull(int show, u32 subIdx) {
    this->mMaterial.applyCullByGroup(show, subIdx);
}

// scnImN4OnMatArg: like scnImN4OnMatAct, but the chain notify carries an argument.
void CScnItemModelNw4r::vfunc8C(const f32* rgb) {
    if (this->mMaterial.applyAmbientAll(rgb)) {
        CScnItemModel::vfunc8C(rgb);
    }
}

// scnImN4CheckMat: when the material sub-object reports activity, OR its
// status with the chain-wide 2-arg query and return whether either is
// non-zero (bool-ized via retail's neg/or/srwi setnz).
int CScnItemModelNw4r::vfunc90(const f32* rgb, s32 lightSet) {
    int v = this->mMaterial.applyAmbientByLight(rgb, lightSet);
    if (v != 0) {
        v = (v | CScnItemModel::vfunc90(rgb, lightSet)) != 0;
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
    u32* dst = reinterpret_cast<u32*>(&mEnvLight.mAmbColor);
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
    if (this->mMaterial.applyAmbientArray()) {
        CScnItemModel::vfunc98();
    }
}

// Colour of the env light's first directional light by material colour mode (0-2), one table per
// channel. Not const: retail keeps them in .data.
static float sMatColorG[3] = {0.7f, 0.5f, 0.5f};
static float sMatColorA[3] = {0.75f, 1.0f, 1.0f};
static float sMatColorR[3] = {0.7f, 0.3f, 0.3f};
static float sMatColorB[3] = {0.3f, 0.7f, 0.7f};

// Gives a model whose materials take the light's ambient colour a fixed light colour. The mode
// comes from flags 0x10/0x20/0x40 of flags7A8, else from `defaultMode` (3 is mode 0 with the
// light's flag 0x10 set). Passes the default mode on to the attached models.
void CScnItemModelNw4r::vfunc9C(u32 defaultMode, u32 keepState) {
    ml::CVec3 color(1.0f, 1.0f, 1.0f);
    if (mMaterial.applyAmbientByLight(&color.x, 0) != 0) {
        if (keepState == 0) {
            setFlag1Tree(1);
            SetFlag1MTree(1);
            mEnvLight.mFlags.set(8);
        }
        int mode = defaultMode;
        if (flags7A8.test(0x10)) {
            mode = 0;
        } else if (flags7A8.test(0x20)) {
            mode = 1;
        } else if (flags7A8.test(0x40)) {
            mode = 2;
        }
        switch (mode) {
        case 3:
            mEnvLight.mFlags.set(0x10);
            // fall through
        case 0:
            mEnvLight.mDirColor[1] = sMatColorG[0];
            mEnvLight.mDirColor[0] = sMatColorR[0];
            mEnvLight.mDirColorA = sMatColorA[0];
            mEnvLight.mDirColor[2] = sMatColorB[0];
            break;
        case 1:
            mEnvLight.mDirColor[1] = sMatColorG[1];
            mEnvLight.mDirColor[0] = sMatColorR[1];
            mEnvLight.mDirColorA = sMatColorA[1];
            mEnvLight.mDirColor[2] = sMatColorB[1];
            break;
        case 2:
            mEnvLight.mDirColor[1] = sMatColorG[2];
            mEnvLight.mDirColor[0] = sMatColorR[2];
            mEnvLight.mDirColorA = sMatColorA[2];
            mEnvLight.mDirColor[2] = sMatColorB[2];
            break;
        }
    }
    CScnItemModel::vfunc9C(defaultMode, 1);
}

// scnImN4ResetAnims: reset both material/anim helpers to 0, then invoke the
// no-arg vtable-0x98 notify (CScnItemModel::vfunc98) on the model.
void CScnItemModelNw4r::vfuncA0() {
    setFlag1Tree(0);
    SetFlag1MTree(0);
    vfunc98();
}

// scnImN4AddFrameId: add `value` to the +0x17CC u32 frame table when absent
// (linear scan), then bubble-sort the table ascending (adjacent swaps,
// repeat while a pass changed anything).
void scnImN4AddFrameId(CScnItemModelNw4r* model, u32 value) {
    if (std::find(model->mFrameTbl.begin(), model->mFrameTbl.end(), value) != model->mFrameTbl.end()) {
        return;
    }
    model->mFrameTbl.push_back(value);

    bool swapped;
    do {
        swapped = false;
        u32* q = model->mFrameTbl.begin();
        // Table base/count are member expressions, re-evaluated by the
        // condition on every pass (retail reloads both words).
        while (q != model->mFrameTbl.end()) {
            if (q + 1 == model->mFrameTbl.end()) break;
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

void CScnItemModelNw4r::vfunc6C(const ml::CVec3* target) {
    CMdlLook* look = this->field_0x17C8;
    if (look == 0) return;
    look->setTarget(target);
}

void CScnItemModelNw4r::vfunc70(f32 a, f32 b) {
    CMdlLook* look = this->field_0x17C8;
    if (look == 0) return;
    look->setAngles(a, b);
}

// scnImN4PoseHook: per-frame model pose hook - resolve the node selected by
// `frame`'s +6 id against the +0x14A0 node index; when they match, refresh
// the two +0x7CC/+0x7D8 translate outputs from the anim sub-object at +0xC
// (scn80496RefreshTRS), rotate them by the act transform's local matrix, fold
// them into the transform's position, then (unless the bit-5 busy flag or a
// link id is set) refresh the transform and push it into the scene object.
// Otherwise fall back to the UV/mouth anim helpers (CMdlAnmUV::PushPairSRT /
// MdlMouthPollAnim) gated on the vtable-0x74 handled query.
void CScnItemModelNw4r::ExecCallbackA(nw4r::g3d::ChrAnmResult* out, nw4r::g3d::ResMdl mdl,
                                      nw4r::g3d::FuncObjCalcWorld* frame) {
    if (this->field_0x14A0 == frame->GetCallbackNodeID()) {
        if (this->mChrAnim.field_0x0 != 0) {
            ml::CVec3 trans;
            this->mChrAnim.RefreshTRS(&this->mDeltaTrans, &this->mDeltaRot, &trans, this->field_0x14A0);
            out->SetTranslate(trans);
            nw4r::math::VEC3TransformNormal(this->mDeltaTrans, getLeafActData()->mLocalMat, this->mDeltaTrans);
            nw4r::math::VEC3TransformNormal(this->mDeltaRot, getLeafActData()->mLocalMat, this->mDeltaRot);
            ml::CVec3& pos = getLeafActData()->mPos;
            pos.add(pos, this->mDeltaTrans);
        }
        if (!this->flags7A4.test(0x20) && this->field_854 == 0) {
            ml::CAttrTransform* t = getLeafActData();
            t->update();
            t = getLeafActData();
            this->field_0x147C->SetMtx(
                nw4r::g3d::ScnObj::MTX_LOCAL,
                *(const nw4r::math::MTX34*)&t->mLocalMat);
        }
        out->GetTranslate(&this->field_0x14B4);
        return;
    }
    if (this->field_0x1730.PushPairSRT(frame->GetCallbackNodeID(), out) == 0) {
        if (this->vfunc74() == 0) {
            this->field_0x1700.pollAnim(frame->GetCallbackNodeID(), out);
        }
    }
}

// scnImN4FeedLook: feed the CMdlLook handle (+0x17C8) with the current frame
// value (retail keeps the u16 slot at out+6), then advance the +0x16C4 u16
// frame counter; while it stays under the +0x17D0 table count, write the
// table entry (+0x17CC, u32) into the caller's u16 slot at +6.
void CScnItemModelNw4r::ExecCallbackB(nw4r::g3d::WorldMtxManip* pManip, nw4r::g3d::ResMdl mdl,
                                      nw4r::g3d::FuncObjCalcWorld* out) {
    if (this->field_0x17C8 != 0) {
        this->field_0x17C8->syncSlots(this, out->GetCallbackNodeID(), pManip);
    }
    if (++this->field_0x16C4 < this->mFrameTbl.size()) {
        out->SetCallbackNodeID(this->mFrameTbl[this->field_0x16C4]);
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
    CScnItemModelNw4r* coupled = static_cast<CScnItemModelNw4r*>(field_0x7C4);
    if (coupled != NULL) {
        if (field_0x149E == 0) {
            u32 count = getResMdl().GetResNodeNumEntries();
            nw4r::g3d::ResMdl srcMdl = coupled->getResMdl();
            nw4r::math::MTX34* srcMtxs = coupled->field_0x147C->GetWldMtxArray();
            for (u32 i = 0; i < count; i++) {
                nw4r::g3d::ResNode node = getResMdl().GetResNode(i);
                nw4r::g3d::ResNode srcNode = srcMdl.GetResNode(node.GetName());
                if (srcNode.IsValid()) {
                    field_0x1498[field_0x149E++] = &srcMtxs[srcNode.GetMtxID()];
                    field_0x1498[field_0x149E++] = &mtxs[node.GetMtxID()];
                }
            }
        }
        for (u16 i = 0; i < field_0x149E; i += 2) {
            PSMTXCopy(field_0x1498[i]->m, field_0x1498[i + 1]->m);
        }
    }
    mDynamics.update((ml::CMat34*)mtxs);
    updateShadowMtx(mtxs);
    if (field_0x7C4 == NULL && field_0x7C8 != NULL) {
        if (field_0x149C == 0) {
            u32 count = getResMdl().GetResNodeNumEntries();
            CScnItemModelNw4r* parent = static_cast<CScnItemModelNw4r*>(field_0x7C8);
            nw4r::g3d::ResMdl srcMdl = parent->getResMdl();
            nw4r::g3d::ScnMdlSimple* srcObj = parent->field_0x147C;
            nw4r::math::MTX34* srcMtxs = srcObj->GetWldMtxArray();
            for (u32 i = 0; i < count; i++) {
                nw4r::g3d::ResNode node = getResMdl().GetResNode(i);
                nw4r::g3d::ResNode srcNode = srcMdl.GetResNode(node.GetName());
                if (srcNode.IsValid()) {
                    field_0x1494[field_0x149C++] = &srcMtxs[srcNode.GetMtxID()];
                    field_0x1494[field_0x149C++] = &mtxs[node.GetMtxID()];
                }
            }
        }
        for (u16 i = 0; i < field_0x149C; i += 2) {
            PSMTXCopy(field_0x1494[i]->m, field_0x1494[i + 1]->m);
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
// through the owner's virtual light (CScnVirtualLight::update), propagated
// (simPropagateEnvLgt) and refreshed (ScnEnvLgt_ApplyFalloff) when the visibility flags
// allow.
void CScnItemModelNw4r::ExecCallback_CALC_WORLD(nw4r::g3d::ScnObj::Timing param,
                                                nw4r::g3d::ScnObj* pObj, u32 arg, void* pInfo) {
    if (param != 4) {
        return;
    }
    if (this->flags7A4.test(0x40000000)) {
        for (int i = 0; i < 4; i++) {
            if (this->field_844[i] != 0) {
                this->field_844[i]->normalizeAxes();
            }
        }
    }
    for (int i = 0; i < this->mCallbackCount; i++) {
        this->mCallbacks[i]->execCallback(this);
    }
    if (this->field_0x14AC != 0) {
        ml::CMat34* src = this->field_0x14AC;
        this->mBoundCenter.x = src->m[0][3];
        this->mBoundCenter.y = src->m[1][3];
        this->mBoundCenter.z = src->m[2][3];
        this->mBoundRadius = this->value7AC * PSVECMag((const Vec*)src);
        if (this->field_854 != 0) {
            ml::CAttrTransform* t = getLeafActData();
            t->mMtx1 = *src;
            t->mFlags |= ml::CAttrTransform::FLAG_0;
            getLeafActData()->update();
        }
    } else {
        updateBoundFromBox();
    }
    this->flags7A4.set(0x40000000);
    if (this->flags7A4.test(1) && this->flags7A4.test(0x01000000) && !this->flags7A4.test(0x20) &&
        this->field_854 == 0) {
        int mode = (this->flags7A4.test(2) && !this->flags7A4.test(0x10000)) ? 1 : 0;
        ml::CVec3 pos = this->mBoundCenter;
        this->mParent->mVirtualLight->update(&this->mEnvLight, &pos, mode, this->mBoundRadius);
        PropagateEnvLgt(0);
        this->mEnvLight.applyFalloff();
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
                                              nw4r::g3d::ScnObj* obj, u32 param, void* info) {
    if (mode != 1) {
        return;
    }
    if (this->flags7A4.test(1)) {
        this->mParent->mLgtCtrl->scnLgtDeactLightMan(&this->mEnvLight);
    } else {
        this->mParent->mLgtCtrl->scnLgtRefreshLightMan();
    }
    if (!this->flags7A4.test(0x800)) {
        return;
    }
    s16 count = (s16)this->field_0x16C2;
    if (count == 0) {
        this->field_0x16C2 = count + 1;
        GXSetColorUpdate(GX_FALSE);
        obj->G3dProc(6, param, info);
        GXSetColorUpdate(GX_TRUE);
    }
}

// scnImN4LgtModeSw: light-env mode switch - on mode 1, init the env light from
// the +0x31C sub-object when the +0x7A4 bit-0 flag is set, else clear it;
// then reset the +0x7A4 0x80/0x200 bits (mask ~0x280).
void CScnItemModelNw4r::ExecCallback_DRAW_XLU(nw4r::g3d::ScnObj::Timing mode,
                                              nw4r::g3d::ScnObj* pObj, u32 param, void* pInfo) {
    if (mode == 1) {
        if (this->flags7A4.test(1)) {
            this->mParent->mLgtCtrl->scnLgtDeactLightMan(&this->mEnvLight);
        } else {
            this->mParent->mLgtCtrl->scnLgtRefreshLightMan();
        }
    }
    this->flags7A4.reset(0x280);
}

// scnImN4BuildByIdx: build a new CScnItemModelNw4r from the `index`-th model of
// the given ResFile (must be 32-byte aligned) and register it in this
// model's scene-item pool. When the owner's memory region cannot hold a
// 0x181C-byte block, fall back to a tail allocation from the MEM2 region
// (align 0x20). The +0x7A4 0x800000 flag mirrors the ResFile bind result.
// Returns the new model, or 0 when busy / out of pool space / the file is
// invalid.
CScnItemModelNw4r* scnImN4BuildByIdx(CScn* scn, nw4r::g3d::ResFileData* resFileData,
                                 u32 param, u32 enable, int index, u32 flags) {
    bool bound;
    mtl::ALLOC_HANDLE handle;
    CScnItemPool* pool;
    CScnItemModelNw4r* model;
    if (scn->unk_3E4 != 0) {
        return 0;
    }
    if (scn->mItemPool->hasFreeSlot(1) == 0) {
        return 0;
    }
    nw4r::g3d::ResFile resFile(resFileData);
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
    handle = scn->getBaseHandle();
    if (mtl::MemManager::getMaxAllocSize(handle) < 0x3038) {
        model = new (mtl::MemManager::getHandleMEM2(), -0x20)
            CScnItemModelNw4r(scn, resFile.GetResMdl(index), resFileData, param, flags);
    } else {
        model = new (handle)
            CScnItemModelNw4r(scn, resFile.GetResMdl(index), resFileData, param, flags);
    }
    if (model == 0) {
        return 0;
    }
    pool = scn->mItemPool;  // retail loads the pool before the vtable call
    const char* name = model->getName();
    pool->registerOtherList(model, name);
    if (!bound) {
        model->flags7A4.set(0x800000);
    } else {
        model->flags7A4.reset(0x800000);
    }
    return model;
}

// scnImN4CreateModel: build a new CScnItemModelNw4r from the first model of the
// given ResFile (must be 32-byte aligned) and register it in this model's
// scene-item pool. The +0x7A4 0x800000 flag mirrors the ResFile bind result;
// +0x7A8 bit 9 is raised on the new model. Returns the new model, or 0 when
// busy / out of pool space / the file is invalid.
CScnItemModelNw4r* scnImN4CreateModel(CScn* scn, nw4r::g3d::ResFileData* resFileData,
                                 u32 param) {
    bool bound;
    CScnItemPool* pool;
    mtl::ALLOC_HANDLE handle;
    CScnItemModelNw4r* model;
    if (scn->unk_3E4 != 0) {
        return 0;
    }
    if (scn->mItemPool->hasFreeSlot(1) == 0) {
        return 0;
    }
    nw4r::g3d::ResFile resFile(resFileData);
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
    bound = resFile.Bind();
    if (resFile.GetResMdl(0).ptr() == 0) {
        return 0;
    }
    handle = scn->getBaseHandle();
    if (mtl::MemManager::getMaxAllocSize(handle) < 0x3038) {
        return 0;
    }
    model = new (handle) CScnItemModelNw4r(scn, resFile.GetResMdl(0), resFileData, param, 0x11);
    if (model == 0) {
        return 0;
    }
    pool = scn->mItemPool;
    pool->registerOtherList(model, model->getName());
    model->flags7A4.set(0x800000, bound == 0);
    model->flags7A8.set(0x200);
    // Tail vtable call: retail returns the callee's r3 directly (the slot
    // behaves as returning `this`).
    return (CScnItemModelNw4r*)model->vfuncA8();
}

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
    other->vfunc48(this->vfunc4C());
    bool pushed = this->field_0x1480->PushBack(scnObj, priority);
    if (pushed) {
        if (mtx != 0) {
            ml::CAttrTransform* act = &other->mTransform;
            act->mMtx1 = *mtx;
            act->mFlags |= ml::CAttrTransform::FLAG_0;
        } else {
            other->mTransform.clear();
        }
        for (u32 i = 0; i < 4; i++) {
            if (this->slots834[i] == 0) {
                this->slots834[i] = other;
                other->field_854 = (u32)this;
                other->field_0x14A8 = priority;
                nw4r::math::MTX34* nodeMtx = this->vfunc40(priority);
                other->field_0x14B0 = nodeMtx;
                this->field_844[i] = reinterpret_cast<ml::CMat34*>(nodeMtx);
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
        getResMdl().GetResNode(name);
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

// scnImN4ScanUserData: scan the +0x824 node table (walked by 4-byte entries against
// a reloaded base+count*4 end, retail keeps the reloads). For every node, open
// its nw4r ResUserData and scan the named items: an item whose name matches
// the global spScnImN4UserDataItemName target raises the entry's +2 flag bit 1; when its
// first S32 value is non-zero, the +0x7A4 bit-2 flag is raised on the model.
void CScnItemModelNw4r::scanUserData() {
    for (CScnItemModelNode* entry =
             mNodes.begin();
         entry != mNodes.end();
         entry++) {
        nw4r::g3d::ResNode node =
            getResMdl()
                .GetResNode((u32)entry->id);
        nw4r::g3d::ResUserData userData = node.GetResUserData();
        if (!userData.IsValid()) continue;

        for (u32 i = 0; i < userData.GetNumData(); i++) {
            nw4r::g3d::ResUserDataItem item = userData.GetResUserDataItem(i);
            if (strcmp(item.GetName(), spScnImN4UserDataItemName) == 0) {
                if (item.GetValueS32Array() != NULL) {
                    entry->flags.set(2);
                } else {
                    entry->flags.reset(2);
                }
                if (item.GetValueS32Array()[0] != 0) {
                    flags7A4.set(4);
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
    if (value858 == param) {
        return;
    }
    if (!param) {
        // Back to opaque: restore every material's own stage count, blend mode and alpha test.
        if (flags7A4.test(0x400)) {
            u32 count = getResMdl().GetResMatNumEntries();
            for (u32 i = 0; i < count; i++) {
                nw4r::g3d::ScnMdl::CopiedMatAccess access(field_0x147C, i);
                const nw4r::g3d::ResMat mat = getResMdl().GetResMat(i);
                const nw4r::g3d::ResTev tev = getResMdl().GetResTev(i);
                nw4r::g3d::ResGenMode genMode = access.GetResGenMode(false);
                genMode.GXSetNumTevStages(tev.GetNumTevStages());
                nw4r::g3d::ResMatPix pix = access.GetResMatIndMtxAndScaleEx();
                const nw4r::g3d::ResMatPix resPix = mat.GetResMatPix();
                GXBlendMode blendMode;
                GXBlendFactor srcFactor;
                GXBlendFactor dstFactor;
                GXLogicOp logicOp;
                resPix.GXGetBlendMode(&blendMode, &srcFactor, &dstFactor, &logicOp);
                GXCompare comp0;
                u8 ref0;
                GXAlphaOp alphaOp;
                GXCompare comp1;
                u8 ref1;
                resPix.GXGetAlphaCompare(&comp0, &ref0, &alphaOp, &comp1, &ref1);
                pix.GXSetBlendMode(blendMode, srcFactor, dstFactor, logicOp);
                pix.GXSetAlphaCompare(comp0, ref0, alphaOp, comp1, ref1);
                pix.DCStore(false);
            }
            flags7A4.reset(0xC00);
        }
        flags7A4.reset(0x8000);
        vfuncA4(1);
    } else if (param >= 1.0f) {
        // Fully transparent: not drawn at all.
        flags7A4.set(0x8000);
        vfuncA4(1);
    } else {
        // Partly transparent: one more tev stage applies the fade, by a tev colour where the
        // material did not blend by subtraction and by a konst colour otherwise.
        u32 count = getResMdl().GetResMatNumEntries();
        for (u32 i = 0; i < count; i++) {
            nw4r::g3d::ScnMdl::CopiedMatAccess access(field_0x147C, i);
            const nw4r::g3d::ResMat mat = getResMdl().GetResMat(i);
            const nw4r::g3d::ResTev tev = getResMdl().GetResTev(i);
            GXBlendMode blendMode;
            GXBlendFactor srcFactor;
            GXBlendFactor dstFactor;
            GXLogicOp logicOp;
            const nw4r::g3d::ResMatPix resPix = mat.GetResMatPix();
            resPix.GXGetBlendMode(&blendMode, &srcFactor, &dstFactor, &logicOp);
            if (!flags7A4.test(0x400)) {
                nw4r::g3d::ResGenMode genMode = access.GetResGenMode(false);
                genMode.GXSetNumTevStages(tev.GetNumTevStages() + 1);
                nw4r::g3d::ResMatPix pix = access.GetResMatIndMtxAndScaleEx();
                if (blendMode != GX_BM_NONE) {
                    pix.GXSetBlendMode(blendMode, srcFactor, dstFactor, logicOp);
                } else {
                    pix.GXSetBlendMode(GX_BM_BLEND, GX_BL_SRCALPHA, GX_BL_INVSRCALPHA, GX_LO_CLEAR);
                }
                pix.GXSetAlphaCompare(GX_GREATER, 0, GX_AOP_AND, GX_GREATER, 0);
                pix.DCStore(false);
            }
            if (blendMode == GX_BM_NONE || blendMode == GX_BM_BLEND) {
                nw4r::g3d::ResMatTevColor tevColor = access.GetResMatTexCoordGenEx();
                GXColor color;
                color.r = 255;
                color.g = 255;
                color.b = 255;
                color.a = (u8)(255.0f * (1.0f - param));
                tevColor.GXSetTevColor(GX_TEVREG0, color);
                tevColor.DCStore(false);
            } else {
                nw4r::g3d::ResMatTevColor tevColor = access.GetResMatTexCoordGenEx();
                tevColor.GXSetTevKColor(GX_KCOLOR3, ml::CCol4(0.0f, 0.0f, 0.0f, 1.0f - param));
                tevColor.DCStore(false);
            }
        }
        flags7A4.set(0xC00);
        flags7A4.reset(0x8000);
        vfuncA4(1);
    }
    CScnItemModel::vfunc48(param);
}

// vfunc50: publish (mode 1) or clear the +0x1650 maru-shadow sub-object in
// the base's +0x7EC slot.
void CScnItemModelNw4r::vfunc50(u32 mode) {
    if ((s32)mode == 1) {
        this->mPolyShadow = &this->mMaruShadow;
    } else {
        this->mPolyShadow = 0;
    }
}

// scnImN4UpdateShadowMtx: per-frame shadow-node world-matrix update. Gated on the
// +0x7A4 bit-28 flag; computes a fade scale (getLeafDist7B0 result forced to
// 1.0 by the +0x7A8 bit-2 flag, times the owner scale CScn::getFrameDelta, capped
// at 1.0). For each of the two +0x17DC shadow nodes: resolve the resource
// node by id and its world-matrix slot; when the entry's flag bit 0 is set,
// reset the offset vec to zero and store the matrix translation; otherwise
// advance the stored offset toward the matrix translation (clamped step,
// rotated by the u16 angle converted through the 0x4330 double trick),
// rotate the world matrix around the up axis toward the offset direction
// (quaternion path via PSMTXQuat, identity fallback), and write the
// concatenated matrix back keeping the original translation column.
void CScnItemModelNw4r::updateShadowMtx(nw4r::math::MTX34* mtxs) {
    if (!flags7A4.test(0x10000000)) {
        return;
    }
    f32 speed = getLeafDist7B0();
    if (flags7A8.test(4)) {
        speed = 1.0f;
    }
    f32 step = speed * mParent->getFrameDelta();
    if (step > 1.0f) {
        step = 1.0f;
    }
    for (int i = 0; i < 2; i++) {
        CScnItemModelNw4rShadowNode* node = &shadowNodes[i];
        if (node->id != -1) {
            nw4r::g3d::ResNode resNode = getResMdl().GetResNode((u32)node->id);
            ml::CMat34* mtx = reinterpret_cast<ml::CMat34*>(&mtxs[resNode.GetMtxID()]);
            if (node->field_0x1E & 1) {
                // First frame: start at rest at the node.
                node->vecB = ml::CVec3::zero;
                node->vecA.x = mtx->m[0][3];
                node->vecA.y = mtx->m[1][3];
                node->vecA.z = mtx->m[2][3];
                node->field_0x1E &= ~1;
            } else {
                ml::CVec3 pos;
                pos.x = mtx->m[0][3];
                pos.y = mtx->m[1][3];
                pos.z = mtx->m[2][3];
                ml::CVec3 diff = pos - node->vecA;
                // Trails at most 0.3 behind on the ground plane and 1 in height.
                f32 lenSq = diff.x * diff.x + diff.z * diff.z;
                if (lenSq >= 0.09f) {
                    f32 rate = 0.3f * (1.0f / (f32)sqrt(lenSq));
                    diff.x *= rate;
                    diff.z *= rate;
                    node->vecA.x = pos.x - diff.x;
                    node->vecA.z = pos.z - diff.z;
                }
                if (ml::math::abs(diff.y) > 1.0f) {
                    if (diff.y < 0.0f) {
                        diff.y = -1.0f;
                    } else {
                        diff.y = 1.0f;
                    }
                    node->vecA.y = pos.y - diff.y;
                }
                // Spring towards the node, with gravity and a speed limit of 0.1.
                diff *= 0.01f * node->field_0x18 * step;
                node->vecB += diff;
                node->vecB.y += -0.02f * step;
                f32 speedSq = node->vecB.lenSq();
                if (speedSq >= 0.010000001f) {
                    f32 inv = 1.0f / (f32)sqrt(speedSq);
                    node->vecB *= inv;
                    node->vecB *= 0.1f;
                }
                if (step) {
                    node->vecA += node->vecB;
                    node->vecB *= 0.01f * node->field_0x1A * step;
                }
                // Turn the node from straight down towards the trailing point.
                ml::CVec3 dir = node->vecA - pos;
                ml::CMat34 rot;
                if (dir.x || dir.z) {
                    dir.y = -1.0f;
                    dir.normalizeSub();
                    ml::CQuat quat;
                    quat.setFromTo(ml::CVec3(0.0f, -1.0f, 0.0f), dir);
                    rot.setRotQuat(quat);
                } else {
                    rot.setUnit();
                }
                dir.x = mtx->m[0][3];
                dir.y = mtx->m[1][3];
                dir.z = mtx->m[2][3];
                nw4r::math::MTX34 turned;
                nw4r::math::MTX34Mult(&turned, rot, *mtx);
                *mtx = turned;
                mtx->replaceTranslation(dir);
            }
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
    CScnItemModel::vfunc28(name, flag);
    CScnItemModelNode* entry =
        mNodes.begin();
    while (entry != mNodes.end()) {
        nw4r::g3d::ResNode node = getResMdl()
                                      .GetResNode(entry->id);
        if (node.ptr() != 0) {
            if (strcmp(node.GetName(), name) == 0) {
                if (flag ^ entry->flags.bit(3)) {
                    entry->flags.set(0x8, flag);
                    vfuncA4(1);
                }
                break;
            }
        }
        entry++;
    }
}

// simProbeVfunc2C: reference-chain busy query (defined in CScnItemModel.cpp).

// scnImN4GetHidByNm: scan the +0x824 entry table for the entry whose resource
// node (by id) has the string at node+8 matching `name`; return the entry's
// hidden flag (flags bit 3). Reports "handled" (1) when the reference chain
// answers the query first or no entry matches.
int CScnItemModelNw4r::vfunc2C(const char* name) {
    if (CScnItemModel::vfunc2C(name) != 0) {
        return 1;
    }
    CScnItemModelNode* it = mNodes.begin();
    // End recomputed each iteration (retail reloads both fields).
    while (it != mNodes.end()) {
        nw4r::g3d::ResNode node =
            getResMdl().GetResNode(it->id);
        if (node.ptr() != 0) {
            const char* nodeName = node.GetName();
            if (strcmp(nodeName, name) == 0) {
                return it->flags.bit(3);
            }
        }
        it++;
    }
    return 1;
}

// scnImN4FindNodeByName: scan the +0x824 node table (count at +0x828) for an entry
// whose resolved node name matches `name`. Always returns 1. The null assert
// after the null-continue is ResNode::GetName's ref() check.
int CScnItemModelNw4r::vfunc38(const char* name) const {
    // End recomputed each iteration (retail reloads both fields).
    for (const CScnItemModelNode* entry = mNodes.begin(); entry != mNodes.end(); ++entry) {
        nw4r::g3d::ResNode node = getResMdl()
                                      .GetResNode(entry->id);
        if (node.ptr() == 0) {
            continue;
        }
        if (strcmp(node.GetName(), name) == 0) {
            return 1;
        }
    }
    return 1;
}

u32 CScnItemModelNw4r::vfunc20() { return mNodes.size(); }

// scnImN4GetNodeName: resolve the node named by the +0x824 entry table and
// return its name string (node data + this-relative +8 offset), or 0 when
// the node or its name offset is absent. A missing node panics first.
const char* CScnItemModelNw4r::vfunc24(u32 index) const {
    const CScnItemModelNode& node = mNodes[index];
    return getResMdl().GetResNode(node.id).GetName();
}

// scnImN4SetNodeVis: set the visibility bit (entry flags bit 3) for the node at
// `index`. Propagates (index, value) to the chain first (simNotifyVfunc30);
// when the new value differs from the current flag (xor test), rewrite the
// flag and notify via the vtable-0xA4 virtual.
void CScnItemModelNw4r::vfunc30(u32 index, u32 value) {
    CScnItemModel::vfunc30(index, value);
    nw4r::g3d::ResNode node = getResMdl()
                                  .GetResNode(mNodes[index].id);
    if (node.ptr() != 0) {
        CScnItemModelNode* entry =
            &mNodes[index];
        if (value ^ entry->flags.bit(3)) {
            entry->flags.set(0x8, value);
            vfuncA4(1);
        }
    }
}

// scnImN4GetHidByIx: if any model in the reference chain reports handled for
// the query (simProbeVfunc34), report "busy" (1). Otherwise resolve the node
// named by the +0x824 entry table and return its hidden flag (entry flags
// bit 3); 0 when the node is absent.
int CScnItemModelNw4r::vfunc34(u32 index) {
    if (CScnItemModel::vfunc34(index) != 0) {
        return 1;
    }
    CScnItemModelNode* entry =
        &mNodes[index];
    nw4r::g3d::ResNode node =
        getResMdl().GetResNode(entry->id);
    if (node.ptr() != 0) {
        return mNodes[index].flags.bit(3);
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
    return this->field_0x147C->GetWldMtxArray() + mtxID;
}

// scnImN4MtxByIdx: resolve the node at `index` in the model resource and
// return a pointer to its world-matrix slot in the scene object's
// per-node world-matrix array (indexed by the node's mtxID, 0x30 bytes
// each). Absent node -> 0; the second null check is ResNode::GetMtxID's
// own assert.
nw4r::math::MTX34* CScnItemModelNw4r::vfunc40(u32 index) {
    nw4r::g3d::ResNode node =
        getResMdl().GetResNode(index);
    if (node.ptr() == 0) {
        return 0;
    }
    u32 mtxID = node.GetMtxID();
    return this->field_0x147C->GetWldMtxArray() + mtxID;
}

// Takes the bounding box from the model resource and sets the bounding sphere around it:
// the centre is the root bone's translation when that bone is bound, else the middle of the
// box moved by the model's position.
void CScnItemModelNw4r::updateShadowPos() {
    if (mNodes.size() == 0) {
        return;
    }
    const nw4r::g3d::ResMdlInfo info = getResMdl().GetResMdlInfo();
    const nw4r::math::_VEC3& boxMin = info.ptr()->volume_min;
    const nw4r::math::_VEC3& boxMax = info.ptr()->volume_max;
    mBox.mPoints[0].set(boxMin.x, boxMin.y, boxMin.z);
    mBox.mPoints[1].set(boxMax.x, boxMax.y, boxMax.z);
    if (field_0x14AC != 0) {
        nw4r::g3d::ResNode node =
            getResMdl().GetResNode(field_0x14A0);
        nw4r::g3d::ChrAnmResult result;
        node.CalcChrAnmResult(&result);
        nw4r::math::MTX34 mtx;
        result.GetMtx(&mtx);
        mBoundCenter.set(mtx.m[0][3], mtx.m[1][3], mtx.m[2][3]);
        mBoundRadius = 0.0f;
    } else {
        const ml::CVec3& boxMin = mBox.mPoints[0];
        const ml::CVec3& boxMax = mBox.mPoints[1];
        mBoundCenter.set(0.5f * (boxMax.x + boxMin.x), 0.5f * (boxMax.y + boxMin.y),
                         0.5f * (boxMax.z + boxMin.z));
        mBoundRadius = 0.0f;
        mBoundCenter += getLeafActData()->mPrevPos;
    }
    // Radius to the farthest corner of the box.
    f32 maxDist = 0.0f;
    const ml::CVec3* points = mBox.mPoints;
    for (int i = 0; i < 8; i++) {
        ml::CVec3 corner(points[(i >> 2) & 1].x, points[(i >> 1) & 1].y, points[i & 1].z);
        f32 dist = ml::CVec3::distSq(mBoundCenter, corner);
        if (maxDist < dist) {
            maxDist = dist;
        }
    }
    mBoundRadius = nw4r::math::FSqrt(maxDist);
    value7AC = mBoundRadius;
}

// scnImN4NodeIdByNm: resolve a named node in the model resource and return its
// id. Absent node -> -1; ResNode::GetID then repeats its own validity assert.
int CScnItemModelNw4r::vfunc44(const char* name) const {
    nw4r::g3d::ResNode node = getResMdl().GetResNode(name);
    if (node.ptr() == 0) {
        return -1;
    }
    return node.GetID();
}

extern "C" nw4r::g3d::ChrAnmResult* scnImN4AnimFn(CScnItemModelNw4r* model, const char* name, f32 frame) {
    return model->mChrAnim.FindChrAnm(name, frame);
}

// Requests hiding by flag 0x200000 and brings the hidden state up to date.
void CScnItemModelNw4r::vfunc84(u32 param) {
    if (param != flags7A4.bit(21)) {
        CScnItemModel::vfunc84(param);
        syncCamHookup();
    }
}

// Requests hiding by flag 0x100 of flags7A8 and brings the hidden state up to date.
void CScnItemModelNw4r::vfunc80(u32 param) {
    if (param != flags7A8.bit(8)) {
        CScnItemModel::vfunc80(param);
        syncCamHookup();
    }
}

void CScnItemModelNw4r::vfunc88(int enable) {
    u32 v = this->flags7A4.bit(27);
    if (enable == v) return;
    CScnItemModel::vfunc88(enable);
}

// MEMAllocator alloc callback: heapParam1 carries the owning model.
void* scnImN4AllocFromBuf(MEMAllocator* allocator, u32 size) {
    return ((CScnItemModelNw4r*)allocator->heapParam1)->allocPool(size);
}

void scnImN4AllocFree(MEMAllocator* allocator, void* block) {}

// Retail-named float constant (.sdata2) used by scnImN4StampShadNd's u16
// conversions.

// One-shot allocator switch.
u8 gScnImN4AllocPathFlag;
