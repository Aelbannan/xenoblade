
#include "nw4r_g3d.mch"
#include "monolib/math/CQuat.hpp"
#include <types.h>
#include "monolib/scn/CScnNw4r.hpp"
#include "monolib/scn/CScnItemPool.hpp"
#include "monolib/scn/CScn.hpp"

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

// User data key of the nodes that are drawn in the bloom pass, and the node that carries the
// model's own movement.
const char* spScnImN4UserDataItemName = "bloom";
const char* spScnImN4NodeName = "move";

void* allocFromModelPool(MEMAllocator* allocator, u32 size);
void freeToModelPool(MEMAllocator* allocator, void* block);

// Builds the scene object and the parts that animate it. Small buffers come from the item's own
// pool while they fit.
CScnItemModelNw4r::CScnItemModelNw4r(CScn* pParent, nw4r::g3d::ResMdl mdl,
                                     nw4r::g3d::ResFileData* resFileData, u32 drawGroup, u32 flags)
    : CScnItemModel(pParent, resFileData),
      mResMdl(mdl),
      mGroup(nullptr),
      mAttachedGroup(nullptr),
      mCoupledGroup(nullptr),
      mScnMdl(nullptr),
      mExpandGroup(nullptr),
      mAnmScn(nullptr),
      mAnmTexSrt(nullptr),
      mAnmTexPat(nullptr),
      mAnmMatClr(nullptr),
      mOwnerNodeMtx(nullptr),
      mCoupledNodeMtx(nullptr),
      mOwnerNodeMtxCount(0),
      mCoupledNodeMtxCount(0),
      mMoveNodeId(-1),
      mLinkNodeId(-1),
      mMoveNodeMtx(nullptr),
      mLinkNodeMtx(nullptr),
      mMoveNodePos(0.0f, 0.0f, 0.0f),
      mpEffectAct(nullptr),
      mPausedStep(0.0f),
      mDrawGroup(drawGroup),
      mCallbackIndex(0),
      mLook(nullptr) {
    if (mDrawGroup == -1) {
        mDrawGroup = 7;
    }

    nw4r::g3d::ResFile resFile(resFileData);

    // The groups below are allocated from the item's own pool.
    mAllocFuncs.allocFunc = &allocFromModelPool;
    mAllocFuncs.freeFunc = &freeToModelPool;
    mAllocator.funcs = &mAllocFuncs;
    mAllocator.heap = nullptr;
    mAllocator.heapParam1 = (u32)this;
    mAllocator.heapParam2 = 0;

    // The scene model gets its own copies of what the animations in the file change.
    u32 bufferOption = 0;
    if (resFile.HasResAnmTexPat()) bufferOption |= nw4r::g3d::ScnMdl::ANM_TEXPAT;
    if (resFile.HasResAnmTexSrt()) bufferOption |= nw4r::g3d::ScnMdl::ANM_TEXSRT;
    if (resFile.HasResAnmClr()) bufferOption |= nw4r::g3d::ScnMdl::ANM_MATCLR;
    if (resFile.HasResAnmShp()) bufferOption |= nw4r::g3d::ScnMdl::ANM_SHP;
    bufferOption |= nw4r::g3d::ScnMdl::BUFFER_RESTEXSRT | nw4r::g3d::ScnMdl::BUFFER_RESCHAN |
                    nw4r::g3d::ScnMdl::BUFFER_RESGENMODE | nw4r::g3d::ScnMdl::ANM_VIS |
                    nw4r::g3d::ScnMdl::BUFFER_RESMATPIX | nw4r::g3d::ScnMdl::BUFFER_RESTEVCOLOR |
                    nw4r::g3d::ScnMdl::BUFFER_RESTEV;

    u32 scnMdlSize;
    if (gScnImN4AllocPathFlag != 0) {
        mScnMdl = nw4r::g3d::ScnMdl::Construct(
            getScnAllocMEM2(pParent), &scnMdlSize, getResMdl(),
            bufferOption, 2);
    } else {
        mScnMdl = nw4r::g3d::ScnMdl::Construct(
            getScnAlloc(pParent), &scnMdlSize, getResMdl(),
            bufferOption, 2);
    }
    gScnImN4AllocPathFlag = 0;

    if (flags & BUILD_IN_SCENE) {
        if (!(flags & BUILD_ALONE)) {
            mGroup = nw4r::g3d::ScnGroup::Construct(&mAllocator, nullptr, 3);
            mExpandGroup = nw4r::g3d::ScnMdlExpand::Construct(&mAllocator, nullptr, 4, mScnMdl);
            mCoupledGroup = nw4r::g3d::ScnGroup::Construct(&mAllocator, nullptr, 1);
            mGroup->Insert(mGroup->Size(), mCoupledGroup);
            mGroup->Insert(mGroup->Size(), mExpandGroup);
            mAttachedGroup = nw4r::g3d::ScnGroup::Construct(&mAllocator, nullptr, 4);
            mGroup->Insert(mGroup->Size(), mAttachedGroup);
        }
        if (getScnRootPtr(pParent)->addModel(this) != 0) {
            mFlags.set(SCN_MODEL_IN_DRAW_GROUP);
        } else {
            mFlags.reset(SCN_MODEL_IN_DRAW_GROUP);
        }
    }

    mScnMdl->SetScnObjCallback(this);
    mScnMdl->EnableScnObjCallbackTiming(nw4r::g3d::ScnObj::CALLBACK_TIMING_A);
    mScnMdl->EnableScnObjCallbackTiming(nw4r::g3d::ScnObj::CALLBACK_TIMING_C);
    mScnMdl->EnableScnObjCallbackExecOp(nw4r::g3d::ScnObj::EXECOP_DRAW_OPA);
    mScnMdl->EnableScnObjCallbackExecOp(nw4r::g3d::ScnObj::EXECOP_DRAW_XLU);
    mScnMdl->EnableScnObjCallbackExecOp(nw4r::g3d::ScnObj::EXECOP_CALC_WORLD);

    mPoolUsed += mCallbackNodes.attach(&mPool[mPoolUsed], 8);
    mScnMdl->SetScnMdlCallback(this);
    mScnMdl->EnableScnMdlCallbackTiming(nw4r::g3d::ScnObj::CALLBACK_TIMING_A);
    mScnMdl->EnableScnMdlCallbackTiming(nw4r::g3d::ScnObj::CALLBACK_TIMING_B);
    mScnMdl->EnableScnMdlCallbackTiming(nw4r::g3d::ScnObj::CALLBACK_TIMING_C);
    mScnMdl->SetScnObjOption(nw4r::g3d::ScnMdl::OPTID_VISBUFFER_REFRESH_NEEDED, 0);
    mScnMdl->SetScnObjOption(nw4r::g3d::ScnObj::OPTID_ENABLE_CULLING, 0);

    if (flags & BUILD_DYNAMICS) {
        mDynamics.bindModel(this);
    }
    mSwingNodes[0].mNodeId = -1;
    mSwingNodes[1].mNodeId = -1;
    if (flags & BUILD_MATERIAL) {
        mMaterial.bindModel(this);
    }
    if (flags & BUILD_CHR_ANIM) {
        mChrAnim.attachModel(pParent, this, 2);
    }

    // The scene animation of the file drives the fog and lights of the scene.
    if (resFile.HasResAnmScn()) {
        nw4r::g3d::ResAnmScn resAnmScn = resFile.GetResAnmScn(0);
        resAnmScn.Bind();
        u32 anmSize;
        mAnmScn = nw4r::g3d::AnmScnRes::Construct(getScnAlloc(pParent), &anmSize, resAnmScn, 0);
        mAnmScn->SetPlayPolicy(nw4r::g3d::PlayPolicy_Loop);
        if (getScnG3dRoot(pParent)->mpAnmScn != nullptr) {
            getScnG3dRoot(pParent)->RemoveAnmScn();
        }
        getScnG3dRoot(pParent)->SetAnmScn(mAnmScn);
        if (mAnmScn->GetNumFog() != 0) {
            nw4r::g3d::FogData fogData;
            nw4r::g3d::Fog fog(&fogData);
            mAnmScn->GetFog(fog, 0);
            GXFogType fogType;
            f32 startz, endz, nearz, farz;
            GXColor fogColor;
            fog.GetFog(&fogType, &startz, &endz, &nearz, &farz, &fogColor);
            if (fogType != 0) {
                mParent->mFogMan->setBaseFog(fogType,
                                    ml::CCol4(fogColor.r / 255.0f, fogColor.g / 255.0f,
                                              fogColor.b / 255.0f, fogColor.a / 255.0f),
                                    startz, endz, nearz, farz);
            }
        }
    }

    if (resFile.HasResAnmClr()) {
        u32 clrSize;
        mAnmMatClr = nw4r::g3d::AnmObjMatClrRes::Construct(
            getScnAllocS(pParent), &clrSize, resFile.GetResAnmClr(0), mdl, 0);
        mAnmMatClr->Bind(mdl);
        mScnMdl->SetAnmObj(mAnmMatClr, nw4r::g3d::ScnMdlSimple::ANMOBJTYPE_NOT_SPECIFIED);
    }
    if (resFile.HasResAnmTexSrt()) {
        u32 srtSize;
        mAnmTexSrt = nw4r::g3d::AnmObjTexSrtRes::Construct(
            getScnAllocS(pParent), &srtSize, resFile.GetResAnmTexSrt(0), mdl, 0);
        if (mAnmTexSrt != nullptr) {
            mAnmTexSrt->Bind(mdl);
            mScnMdl->SetAnmObj(mAnmTexSrt, nw4r::g3d::ScnMdlSimple::ANMOBJTYPE_NOT_SPECIFIED);
        }
    }
    if (resFile.HasResAnmTexPat()) {
        u32 patSize;
        mAnmTexPat = nw4r::g3d::AnmObjTexPatRes::Construct(
            getScnAlloc(pParent), &patSize, resFile.GetResAnmTexPat(0), mdl, 0);
        if (mAnmTexPat != nullptr) {
            mAnmTexPat->Bind(mdl);
            mScnMdl->SetAnmObj(mAnmTexPat, nw4r::g3d::ScnMdlSimple::ANMOBJTYPE_NOT_SPECIFIED);
        }
    }

    {
        int nodeCount = countModelNodes(getResMdl().GetResNode(0));
        if (nodeCount != 0) {
            if (hasPoolSpace(nodeCount * sizeof(CScnItemModelNode))) {
                mPoolUsed += mNodes.attach(&mPool[mPoolUsed], nodeCount);
            } else {
                mNodes.reserve(pParent->getGroupHandle(), nodeCount);
            }
            resvector<u32> ids;
            ids.reserve(pParent->getGroupHandle(), nodeCount);
            collectModelNodes(getResMdl().GetResNode(0), &ids);
            for (u32 i = 0; i < nodeCount; i++) {
                mNodes.push_back(CScnItemModelNode(
                    ids[i], CScnItemModelNode::NODE_ON | CScnItemModelNode::NODE_BLOOM_PASS | CScnItemModelNode::NODE_VISIBLE));
            }
        }
    }

    {
        nw4r::g3d::ResNode node = getResMdl().GetResNode(spScnImN4NodeName);
        if (node.IsValid()) {
            mMoveNodeId = node.GetID();
            addCallbackNode(mMoveNodeId);
            mMoveNodeMtx = reinterpret_cast<ml::CMat34*>(mScnMdl->GetWldMtxArray() + node.GetMtxID());
            mMaterial.readNodeUserData(node, *mMoveNodeMtx);
        }
    }

    mMouth.bindModel(this);

    if (flags & BUILD_LOOK) {
        void* buf = allocPool(sizeof(CMdlLook));
        if (buf != nullptr) {
            mLook = new (buf) CMdlLook();
            mPoolFlags |= POOL_LOOK;
        } else {
            mLook = new (getScnRootPtr(mParent)->getBaseHandle()) CMdlLook();
        }
        mLook->bindModel(this);
    }

    mAnmUV.bindModel(this);
    mAnmEye.bindModel(this);
    readUserData();

    // Append one tev stage to the copied tev block of every material, for setTransparency(). It
    // passes the previous colour through and multiplies the alpha by A0; materials that blend by
    // logic or subtraction get the konst 3 alpha multiplied into both instead.
    u32 numMats = getResMdl().GetResMatNumEntries();
    for (u32 i = 0; i < numMats; i++) {
        nw4r::g3d::ScnMdl::CopiedMatAccess access(mScnMdl, i);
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

    mpEffectAct = &mEffectAct;
    mEffectAct.init(this);
    setVisible(1);
    initBound();
    if (mBaseRadius >= 30.0f) {
        mFlags.set(SCN_MODEL_NO_OCCLUSION);
    }
    u32 type;
    mMaruShadow.buildScaleTable(&type, this);
    if (type != 0) {
        if (type & SCN_NODE_FORCE_OUTDOOR) {
            mEnvLight.forceOutdoor(1);
        } else if (type & SCN_NODE_FORCE_INDOOR) {
            mEnvLight.forceIndoor(1);
        }
        if (type & SCN_NODE_LIGHT_MODE_0) {
            mFlags2.set(SCN_MODEL2_LIGHT_MODE_0);
        } else if (type & SCN_NODE_LIGHT_MODE_1) {
            mFlags2.set(SCN_MODEL2_LIGHT_MODE_1);
        } else if (type & SCN_NODE_LIGHT_MODE_2) {
            mFlags2.set(SCN_MODEL2_LIGHT_MODE_2);
        }
    }
}

void CScnItemModelNw4rSwingNode::setRates(f32 spring, f32 damping) {
    f32 base = 100.0f;
    mSpring = (u16)(base * spring);
    mDamping = (u16)(base * damping);
}

CScnItemModelNw4r::~CScnItemModelNw4r() {
    mScnMdl->Destroy();
}

IEffectAct* CScnItemModelNw4r::getEffectAct() { return mpEffectAct; }

void CScnItemModelNw4r::bindResource(CScnItemModel* source) {
    bool failed = getResMdl()
                      .Bind(static_cast<CScnItemModelNw4r*>(source)->getResMdl().GetParent()) ==
                  0;
    if (failed) {
        mFlags.set(SCN_MODEL_BIND_FAILED);
    } else {
        mFlags.reset(SCN_MODEL_BIND_FAILED);
    }
}

void CScnItemModelNw4r::setSwingNode(const char* name, u32 enable) {
    nw4r::g3d::ResNode node = getResMdl().GetResNode(name);
    if (node.ptr() == nullptr) {
        return;
    }
    s32 nodeId = node.GetID();
    if (enable != 0) {
        for (u32 i = 0; i < 2; i++) {
            if (mSwingNodes[i].mNodeId == -1) {
                mSwingNodes[i].mNodeId = nodeId;
                mSwingNodes[i].mFlags = 0;
                mSwingNodes[i].mPos = ml::CVec3::zero;
                mSwingNodes[i].mVelocity = ml::CVec3::zero;
                mSwingNodes[i].mSpring = 10;
                mSwingNodes[i].mDamping = 90;
                break;
            }
        }
        if (enable != 0) {
            mFlags.set(SCN_MODEL_SWING_NODES);
        } else {
            mFlags.reset(SCN_MODEL_SWING_NODES);
        }
    } else {
        for (u32 i = 0; i < 2; i++) {
            if (mSwingNodes[i].mNodeId == (s32)(u32)nodeId) {
                mSwingNodes[i].mNodeId = -1;
                break;
            }
        }
        s32 anyActive = 0;
        for (u32 i = 0; i < 2; i++) {
            if (mSwingNodes[i].mNodeId != -1) {
                anyActive = 1;
                break;
            }
        }
        if (anyActive != 0) {
            mFlags.set(SCN_MODEL_SWING_NODES);
        } else {
            mFlags.reset(SCN_MODEL_SWING_NODES);
        }
    }
}

void CScnItemModelNw4r::setSwingRates(const char* name, f32 spring, f32 damping) {
    nw4r::g3d::ResMdl mdl = getResMdl();
    nw4r::g3d::ResNode node = mdl.GetResNode(name);
    if (node.ptr() == nullptr) {
        return;
    }
    s32 nodeId = node.GetID();
    for (int i = 0; i < 2; i++) {
        if (nodeId == (s16)mSwingNodes[i].mNodeId) {
            mSwingNodes[i].setRates(spring, damping);
            return;
        }
    }
}

void CScnItemModelNw4r::resetSwing() {
    mSwingNodes[0].mFlags |= CScnItemModelNw4rSwingNode::SWING_RESTART;
    mSwingNodes[1].mFlags |= CScnItemModelNw4rSwingNode::SWING_RESTART;
}

void CScnItemModelNw4r::resetDynamics() { mDynamics.reset(); }

void CScnItemModelNw4r::moveDynamics(const ml::CVec3& offset) { mDynamics.move(offset); }

void CScnItemModelNw4r::rebindResource() {
    nw4r::g3d::ResMdl mdl = getResMdl();
    mdl.Release();
    nw4r::g3d::ResFile parent = getResMdl().GetParent();
    nw4r::g3d::ResFile file(parent);
    if (file.Bind(parent) == 0) {
        mFlags.set(SCN_MODEL_BIND_FAILED);
    } else {
        mFlags.reset(SCN_MODEL_BIND_FAILED);
    }
}

void CScnItemModelNw4r::uncouple() {
    if (mCoupled != nullptr) {
        updateHiddenParts(1, (CScnItemModelNw4r*)mCoupled);
        mCoupledGroup->Remove(((CScnItemModelNw4r*)mCoupled)->mScnMdl);
        CScn::releaseItem(mCoupled);
        mCoupled = nullptr;
        if ((mPoolFlags & POOL_COUPLED_NODE_MTX) == 0) {
            if (mCoupledNodeMtx != nullptr) {
                mtl::MemManager::deallocate(mCoupledNodeMtx);
                mCoupledNodeMtx = nullptr;
            }
        } else {
            mCoupledNodeMtx = nullptr;
        }
        mFlags.reset(SCN_MODEL_COUPLED);
        mCoupledNodeMtxCount = 0;
    }
}

void CScnItemModelNw4r::releaseParts() {
    mChrAnim.releaseAnims();
    CScnItemModel::releaseParts();

    mNodes.destroy();
    mCallbackNodes.destroy();
    mMaterial.releaseBuffer();
    if (!(mPoolFlags & POOL_OWNER_NODE_MTX)) {
        if (mOwnerNodeMtx != nullptr) {
            mtl::MemManager::deallocate(mOwnerNodeMtx);
            mOwnerNodeMtx = nullptr;
        }
    } else {
        mOwnerNodeMtx = nullptr;
    }
    for (u16 i = 0; i < 4; i++) {
        if (mAttached[i] != nullptr) {
            updateHiddenParts(1, static_cast<CScnItemModelNw4r*>(mAttached[i]));
            mAttachedGroup->Remove(static_cast<CScnItemModelNw4r*>(mAttached[i])->mScnMdl);
            CScn::releaseItem(mAttached[i]);
            mAttached[i] = nullptr;
        }
    }
    uncouple();
    if (mAnmMatClr != nullptr) {
        mAnmMatClr->Destroy();
        mAnmMatClr = nullptr;
    }
    if (mAnmTexSrt != nullptr) {
        mScnMdl->RemoveAnmObj(mAnmTexSrt);
        mAnmTexSrt->Destroy();
    }
    if (mAnmTexPat != nullptr) {
        mScnMdl->RemoveAnmObj(mAnmTexPat);
        mAnmTexPat->Destroy();
    }
    CScn* owner = mParent;
    if (mAnmScn != nullptr) {
        if (getScnG3dRoot(owner)->mpAnmScn == mAnmScn) {
            getScnG3dRoot(owner)->RemoveAnmScn();
        }
        mAnmScn->Destroy();
    }
    if (!(mPoolFlags & POOL_LOOK)) {
        if (mLook != nullptr) {
            delete mLook;
            mLook = nullptr;
        }
    }
    mDynamics.releaseChains();
    if (!mFlags.test(SCN_MODEL_ATTACHED) && !mFlags.test(SCN_MODEL_COUPLED) && !mFlags.test(SCN_MODEL_TAKEN_OUT)) {
        ((CScnRootNw4r*)mParent->mRoot)->removeModel(this);
    }
    if (mGroup != nullptr) {
        mGroup->Remove(mAttachedGroup);
        mGroup->Remove(mCoupledGroup);
        mGroup->Remove(mExpandGroup);
        mExpandGroup->Destroy();
        mExpandGroup = nullptr;
        mAttachedGroup->Destroy();
        mAttachedGroup = nullptr;
        mCoupledGroup->Destroy();
        mCoupledGroup = nullptr;
        mGroup->Destroy();
        mGroup = nullptr;
    }
}

const char* CScnItemModelNw4r::getName() {
    return getResMdl().GetName();
}

void CScnItemModelNw4r::updateNodeVisibility(u32 enable) {
    u32 shown = 0;
    u32 drawn = 0;
    if (mFlags.test(SCN_MODEL_VISIBLE) && !mFlags.test(SCN_MODEL_FADED_OUT)) {
        shown = 1;
    }
    if (shown != 0 && !mFlags.test(SCN_MODEL_CULLED)) {
        drawn = 1;
    }
    if (mNodes.size() != 0) {
        CScnItemModelNode* it = mNodes.begin();
        while (it != mNodes.end()) {
            nw4r::g3d::ScnMdl::CopiedVisAccess access(mScnMdl, it->id);
            access.SetVisibilityEx(enable != 0 && drawn != 0 &&
                                   it->flags.test(CScnItemModelNode::NODE_ON) &&
                                   it->flags.test(CScnItemModelNode::NODE_VISIBLE) &&
                                   it->flags.test(CScnItemModelNode::NODE_BLOOM_PASS));
            it++;
        }
    }
}

// Monochrome gives all three colour channels the red one.
void CScnItemModelNw4r::setMonochrome(u32 enable) {
    mFlags.set(SCN_MODEL_MONOCHROME, enable);
    u32 red, green, blue, alpha;
    if (enable != 0) {
        red = 0;
        green = 0;
        blue = 0;
        alpha = 3;
    } else {
        red = 0;
        green = 1;
        blue = 2;
        alpha = 3;
    }
    for (u32 i = 0; i < getResMdl().GetResMatNumEntries(); i++) {
        nw4r::g3d::ScnMdl::CopiedMatAccess access(mScnMdl, i);
        GXTevColorChan chan;
        nw4r::g3d::ResTev tev = access.GetResTevEx();
        if (tev.GXGetTevSwapModeTable(GX_TEV_SWAP0, &chan, &chan, &chan, &chan)) {
            tev.GXSetTevSwapModeTable(GX_TEV_SWAP0,
                                      (GXTevColorChan)red,
                                      (GXTevColorChan)green,
                                      (GXTevColorChan)blue,
                                      (GXTevColorChan)alpha);
        }
        if (tev.GXGetTevSwapModeTable(GX_TEV_SWAP1, &chan, &chan, &chan, &chan)) {
            tev.GXSetTevSwapModeTable(GX_TEV_SWAP1,
                                      (GXTevColorChan)red,
                                      (GXTevColorChan)green,
                                      (GXTevColorChan)blue,
                                      (GXTevColorChan)alpha);
        }
        if (tev.GXGetTevSwapModeTable(GX_TEV_SWAP2, &chan, &chan, &chan, &chan)) {
            tev.GXSetTevSwapModeTable(GX_TEV_SWAP2,
                                      (GXTevColorChan)red,
                                      (GXTevColorChan)green,
                                      (GXTevColorChan)blue,
                                      (GXTevColorChan)alpha);
        }
        if (tev.GXGetTevSwapModeTable(GX_TEV_SWAP3, &chan, &chan, &chan, &chan)) {
            tev.GXSetTevSwapModeTable(GX_TEV_SWAP3,
                                      (GXTevColorChan)red,
                                      (GXTevColorChan)green,
                                      (GXTevColorChan)blue,
                                      (GXTevColorChan)alpha);
        }
    }
    CScnItemModel::setMonochrome(enable);
}

void CScnItemModelNw4r::setTalking(int talking, int reset) { mMouth.setTalking(talking, reset); }
void CScnItemModelNw4r::setMouthScale(f32 scale) { mMouth.setScale(scale); }

u32 CScnItemModelNw4r::isTalking() { return mMouth.mTalking; }

void CScnItemModelNw4r::setEyeState(u32 state) {
    CScnItemModel* coupled = mCoupled;
    if (coupled != nullptr) {
        coupled->setEyeState(state);
    }
    mAnmEye.setState(state);
}

int CScnItemModelNw4r::getEyeState() {
    CScnItemModel* coupled = mCoupled;
    if (coupled != nullptr) return coupled->getEyeState();
    return mAnmEye.mState;
}

// Takes the scene object out of its draw group while the model is hidden for any reason, and puts it back.
inline void CScnItemModelNw4r::syncHidden() {
    u32 hidden = mFlags.test(SCN_MODEL_TAKEN_OUT);
    u32 hide = mFlags.test(SCN_MODEL_HIDDEN) | mFlags2.test(SCN_MODEL2_SUPPRESSED) | mFlags.test(SCN_MODEL_HIDDEN_BY_CULLING);
    if (hidden ^ hide) {
        mFlags.set(SCN_MODEL_TAKEN_OUT, hide);
        if (mFlags.test(SCN_MODEL_TAKEN_OUT)) {
            if (mFlags.test(SCN_MODEL_IN_DRAW_GROUP)) {
                mFlags.set(SCN_MODEL_IN_DRAW_GROUP, ((CScnRootNw4r*)mParent->mRoot)->removeModel(this) == 0);
            }
        } else {
            if (!mFlags.test(SCN_MODEL_IN_DRAW_GROUP)) {
                mFlags.set(SCN_MODEL_IN_DRAW_GROUP, ((CScnRootNw4r*)mParent->mRoot)->addModel(this));
            }
        }
    }
}

// Tests the model against the camera's view and the occluders.
inline void CScnItemModelNw4r::updateCulled() {
    u32 culled = mFlags.test(SCN_MODEL_CULLED);
    if (!mFlags2.test(SCN_MODEL2_NO_CULLING)) {
        mFlags.set(SCN_MODEL_CULLED, !mParent->findCamera(-1)->testSphere(&mBound));
        if (!mFlags.test(SCN_MODEL_NO_OCCLUSION) && !mFlags.test(SCN_MODEL_CULLED)) {
            ICulling* culling = mParent->mCulling;
            if (culling != nullptr) {
                mFlags.set(SCN_MODEL_CULLED, culling->isOccluded(mBound.mCenter, mBound.mRadius));
            }
        }
    } else {
        mFlags.reset(SCN_MODEL_CULLED);
    }
    if (culled ^ mFlags.test(SCN_MODEL_CULLED)) {
        updateNodeVisibility(1);
    }
}

// Per-frame update: moves the parts that animate by themselves, hands the transform to the scene
// object, and does the culling of a model that is not in a draw group.
void CScnItemModelNw4r::update() {
    if (mCallbackNodes.size() != 0) {
        mScnMdl->SetScnMdlCallbackNodeID(mCallbackNodes[0]);
    }
    mCallbackIndex = 0;
    CScnItemModel::update();
    if (mFlags.test(SCN_MODEL_IN_DRAW_GROUP)) {
        mAnmEye.update();
        mMouth.applyToMaterial();
        f32 step = mParent->mFrame->mElapsed;
        f32 speed = getAnimSpeed();
        if (mFlags2.test(SCN_MODEL2_PARTS_FULL_SPEED)) {
            speed = 1.0f;
        }
        if (mAnmScn != nullptr) {
            mAnmScn->SetUpdateRate(step);
        }
        // When the animation speed comes back from zero, one step uses the time step of the last
        // frame it stood still.
        if (0.0f != step && 0.0f == speed) {
            mPausedStep = step;
        } else {
            if (0.0f != mPausedStep) {
                if (0.0f != speed) {
                    step = mPausedStep;
                }
                mPausedStep = 0.0f;
            }
        }
        f32 rate = step * speed;
        if (rate < 0.001f) {
            rate = 0.0f;
        }
        if (0.0f != rate && !mFlags2.test(SCN_MODEL2_TEX_OWN_SPEED)) {
            rate = 1.0f;
        }
        if (mAnmTexSrt != nullptr) {
            mAnmTexSrt->SetUpdateRate(rate);
        }
        if (mAnmTexPat != nullptr) {
            mAnmTexPat->SetUpdateRate(rate);
        }
    }
    if (!mFlags.test(SCN_MODEL_ATTACHED) && mNodeOwner == nullptr) {
        mScnMdl->SetMtx(nw4r::g3d::ScnObj::MTX_LOCAL, *mTransform.mLocalMat);
    }
    mScnMdl->SetScale(*static_cast<const nw4r::math::VEC3*>(mScale));
    if (mFlags.test(SCN_MODEL_IN_DRAW_GROUP)) {
        mDynamics.updateAnimSpeed();
    }
    if (!mFlags.test(SCN_MODEL_IN_DRAW_GROUP)) {
        if (!isLinked() && !(isFirstAnimSet() && isAnimPlaying())) {
            updateCulled();
            mFlags2.set(SCN_MODEL2_CULL_TESTED);
        }
    }
    if (mFlags.test(SCN_MODEL_HIDE_WHEN_CULLED)) {
        if (mFlags.test(SCN_MODEL_CULLED) && !mFlags.test(SCN_MODEL_HIDDEN_BY_CULLING)) {
            setHiddenByCulling(1);
            syncHidden();
        } else if (!mFlags.test(SCN_MODEL_CULLED) && mFlags.test(SCN_MODEL_HIDDEN_BY_CULLING)) {
            setHiddenByCulling(0);
            syncHidden();
        }
    } else if (mFlags.test(SCN_MODEL_HIDDEN_BY_CULLING)) {
        setHiddenByCulling(0);
        syncHidden();
    }
}

void CScnItemModelNw4r::lateUpdate() {
    CScnItemModel::lateUpdate();
    ml::CMat34* src = mMoveNodeMtx;
    if (src != nullptr) {
        mPos.x = src->m[0][3];
        mPos.y = src->m[1][3];
        mPos.z = src->m[2][3];
    } else {
        ml::CAttrTransform* t = getTransform();
        mPos = t->mPrevPos;
    }
}

void CScnItemModelNw4r::applyTransform() {
    getTransform()->update();
    mScnMdl->SetMtx(nw4r::g3d::ScnObj::MTX_LOCAL, *mTransform.mLocalMat);
    mScnMdl->SetScale(*static_cast<const nw4r::math::VEC3*>(mScale));
}

bool CScnItemModelNw4r::isLinked() {
    return mOwner != nullptr || mNodeOwner != nullptr || mFlags2.test(SCN_MODEL2_COUPLED_TO_OWNER);
}

inline void CScnItemModelNw4r::updateBound() {
    const ml::CVec3& boxMin = mBox.mPoints[0];
    const ml::CVec3& boxMax = mBox.mPoints[1];
    mBound.mCenter.x = mScale.x * (0.5f * (boxMax.x + boxMin.x));
    mBound.mCenter.y = mScale.y * (0.5f * (boxMax.y + boxMin.y));
    mBound.mCenter.z = mScale.z * (0.5f * (boxMax.z + boxMin.z));
    mBound.mRadius = mBaseRadius * mScale.getMax();
    PSMTXMultVec(getTransform()->mLocalMat.m, mBound.mCenter, mBound.mCenter);
}

// Before drawing: tests the visibility, and lets the light and the dynamics rest while the model is
// not drawn. The bounding sphere of a hidden model is not updated by the calcWorld callback, so
// that happens here.
void CScnItemModelNw4r::apply() {
    mDepthDrawCount = 0;
    if (mFlags.test(SCN_MODEL_TAKEN_OUT)) {
        if (mMoveNodeMtx != nullptr) {
            mBound.mCenter.x = mMoveNodePos.x;
            mBound.mCenter.y = mMoveNodePos.y;
            mBound.mCenter.z = mMoveNodePos.z;
            PSMTXMultVec(getTransform()->mLocalMat.m, mBound.mCenter, mBound.mCenter);
        } else {
            updateBound();
        }
    }
    if (mNodes.size() != 0) {
        if (!mFlags2.test(SCN_MODEL2_CULL_TESTED)) {
            updateCulled();
            mFlags2.set(SCN_MODEL2_CULL_TESTED);
        }
        mFlags2.reset(SCN_MODEL2_CULL_TESTED);
    }
    if (mFlags.test(SCN_MODEL_TAKEN_OUT) || !isDrawn()) {
        if (mFlags.test(SCN_MODEL_OWN_LIGHT) && mFlags.test(SCN_MODEL_LIGHT_UPDATE) && !mFlags.test(SCN_MODEL_ATTACHED) &&
            mNodeOwner == nullptr) {
            mEnvLight.mFlags.reset(CScnEnvLgtData::FLAG_STARTED);
        }
        if (!mFlags2.test(SCN_MODEL2_KEEP_DYNAMICS)) {
            mDynamics.reset();
        }
    }
}

int CScnItemModelNw4r::attach(CScnItemModel* model) {
    CScnItemModelNw4r* other = static_cast<CScnItemModelNw4r*>(model);
    if (CScnItemModel::attach(model)) {
        nw4r::g3d::ScnGroup* group = mAttachedGroup;
        u32 r = group->Insert(group->Size(), other->mScnMdl);
        updateHiddenParts(0, other);
        return r;
    }
    return 0;
}

bool CScnItemModelNw4r::hasPoolSpace(u32 size) const {
    return size < sizeof(mPool) - mPoolUsed;
}

void* CScnItemModelNw4r::allocPool(u32 size) {
    if (!hasPoolSpace(size)) {
        return nullptr;
    }
    void* p = &mPool[mPoolUsed];
    mPoolUsed += size;
    return p;
}

// The table is filled by ExecCallbackC.
void CScnItemModelNw4r::onAttached(CScnItemModel* owner) {
    CScnItemModel::onAttached(owner);
    u32 size = getResMdl().GetResNodeNumEntries() * 8;
    if (hasPoolSpace(size)) {
        mOwnerNodeMtx = static_cast<nw4r::math::MTX34**>(allocPool(size));
        mPoolFlags |= POOL_OWNER_NODE_MTX;
    } else {
        mOwnerNodeMtx = static_cast<nw4r::math::MTX34**>(
            mtl::MemManager::allocate_head(mParent->getGroupHandle(), size, 4));
    }
}

int CScnItemModelNw4r::couple(CScnItemModel* model) {
    CScnItemModelNw4r* other = static_cast<CScnItemModelNw4r*>(model);
    if (CScnItemModel::couple(model) != 0) {
        nw4r::g3d::ScnGroup* group = mCoupledGroup;
        u32 r = group->Insert(group->Size(), other->mScnMdl);
        updateHiddenParts(0, other);
        return r;
    }
    return 0;
}

void CScnItemModelNw4r::onCoupled(CScnItemModel* model) {
    CScnItemModel::onCoupled(model);
    u32 size = getResMdl().GetResNodeNumEntries() * 8;
    if (hasPoolSpace(size)) {
        mCoupledNodeMtx = static_cast<nw4r::math::MTX34**>(allocPool(size));
        mPoolFlags |= POOL_COUPLED_NODE_MTX;
    } else {
        mCoupledNodeMtx = static_cast<nw4r::math::MTX34**>(
            mtl::MemManager::allocate_head(mParent->getGroupHandle(), size, 4));
    }
}

// A model can hide material groups of the models it is worn with. Shows or hides them for `other` and all the
// others that belong to `model`.
void CScnItemModelNw4r::updateHiddenParts(u32 show, CScnItemModelNw4r* other) {
    for (u32 i = 0; i < 4; i++) {
        CScnItemModelNw4r* m = static_cast<CScnItemModelNw4r*>(mAttached[i]);
        if (m != nullptr && other != m) {
            m->mMaterial.showCoveredGroups(show, other);
            other->mMaterial.showCoveredGroups(show, m);
        }
    }
    CScnItemModelNw4r* link = (CScnItemModelNw4r*)mCoupled;
    if (link != nullptr && other != link) {
        link->mMaterial.showCoveredGroups(show, other);
        other->mMaterial.showCoveredGroups(show, link);
    }
    mMaterial.showCoveredGroups(show, other);
    other->mMaterial.showCoveredGroups(show, this);
}

void CScnItemModelNw4r::showMatGroup(int show, u32 group) {
    mMaterial.showGroup(show, group);
}

void CScnItemModelNw4r::setAmbient(const f32* rgb) {
    if (mMaterial.setAmbient(rgb)) {
        CScnItemModel::setAmbient(rgb);
    }
}

int CScnItemModelNw4r::setLightSetAmbient(const f32* rgb, s32 lightSet) {
    int v = mMaterial.setLightSetAmbient(rgb, lightSet);
    if (v != 0) {
        v = (v | CScnItemModel::setLightSetAmbient(rgb, lightSet)) != 0;
    }
    return v;
}

void CScnItemModelNw4r::setEnvAmbient(const ml::CVec3* color) {
    mEnvLight.mColor = *color;
    CScnItemModel::setEnvAmbient(color);
}

void CScnItemModelNw4r::restoreAmbient() {
    if (mMaterial.restoreAmbient()) {
        CScnItemModel::restoreAmbient();
    }
}

// How strong the scene lights a model, by light mode.
static float sOutdoorAmbientScales[3] = {0.7f, 0.5f, 0.5f};
static float sOutdoorLightScales[3] = {0.75f, 1.0f, 1.0f};
static float sIndoorAmbientScales[3] = {0.7f, 0.3f, 0.3f};
static float sIndoorLightScales[3] = {0.3f, 0.7f, 0.7f};

// Gives a model whose materials take the ambient colour a fixed light colour. The mode comes from
// the model's own user data (SCN_MODEL2_LIGHT_MODE_), else from `defaultMode` (3 is mode 0 without
// the colour of the ground).
void CScnItemModelNw4r::setFixedLight(u32 defaultMode, u32 keepState) {
    ml::CVec3 color(1.0f, 1.0f, 1.0f);
    if (mMaterial.setLightSetAmbient(&color.x, 0) != 0) {
        if (keepState == 0) {
            setOwnLight(1);
            setLightUpdate(1);
            mEnvLight.mFlags.set(CScnEnvLgtData::FLAG_GROUND);
        }
        int mode = defaultMode;
        if (mFlags2.test(SCN_MODEL2_LIGHT_MODE_0)) {
            mode = 0;
        } else if (mFlags2.test(SCN_MODEL2_LIGHT_MODE_1)) {
            mode = 1;
        } else if (mFlags2.test(SCN_MODEL2_LIGHT_MODE_2)) {
            mode = 2;
        }
        switch (mode) {
        case 3:
            mEnvLight.mFlags.set(CScnEnvLgtData::FLAG_NO_GROUND);
            // fall through
        case 0:
            mEnvLight.mOutdoorAmbientScale = sOutdoorAmbientScales[0];
            mEnvLight.mIndoorAmbientScale = sIndoorAmbientScales[0];
            mEnvLight.mOutdoorLightScale = sOutdoorLightScales[0];
            mEnvLight.mIndoorLightScale = sIndoorLightScales[0];
            break;
        case 1:
            mEnvLight.mOutdoorAmbientScale = sOutdoorAmbientScales[1];
            mEnvLight.mIndoorAmbientScale = sIndoorAmbientScales[1];
            mEnvLight.mOutdoorLightScale = sOutdoorLightScales[1];
            mEnvLight.mIndoorLightScale = sIndoorLightScales[1];
            break;
        case 2:
            mEnvLight.mOutdoorAmbientScale = sOutdoorAmbientScales[2];
            mEnvLight.mIndoorAmbientScale = sIndoorAmbientScales[2];
            mEnvLight.mOutdoorLightScale = sOutdoorLightScales[2];
            mEnvLight.mIndoorLightScale = sIndoorLightScales[2];
            break;
        }
    }
    CScnItemModel::setFixedLight(defaultMode, 1);
}

void CScnItemModelNw4r::clearFixedLight() {
    setOwnLight(0);
    setLightUpdate(0);
    restoreAmbient();
}

void CScnItemModelNw4r::addCallbackNode(u32 nodeId) {
    if (std::find(mCallbackNodes.begin(), mCallbackNodes.end(), nodeId) != mCallbackNodes.end()) {
        return;
    }
    mCallbackNodes.push_back(nodeId);

    bool swapped;
    do {
        swapped = false;
        u32* q = mCallbackNodes.begin();
        while (q != mCallbackNodes.end()) {
            if (q + 1 == mCallbackNodes.end()) break;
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

void CScnItemModelNw4r::setLookTarget(const ml::CVec3* target) {
    CMdlLook* look = mLook;
    if (look == nullptr) return;
    look->setTarget(target);
}

void CScnItemModelNw4r::setLookLimits(f32 pitch, f32 yaw) {
    CMdlLook* look = mLook;
    if (look == nullptr) return;
    look->setLimits(pitch, yaw);
}

// Before the matrix of a bone is calculated: moves the model by the movement of its "move" node, or
// animates the textures and the mouth that hang on the bone.
void CScnItemModelNw4r::ExecCallbackA(nw4r::g3d::ChrAnmResult* pResult, nw4r::g3d::ResMdl mdl,
                                      nw4r::g3d::FuncObjCalcWorld* pFuncObj) {
    if (mMoveNodeId == pFuncObj->GetCallbackNodeID()) {
        if (mChrAnim.mScn != nullptr) {
            ml::CVec3 trans;
            mChrAnim.getNodeTrans(&mDeltaTrans, &mDeltaRot, &trans, mMoveNodeId);
            pResult->SetTranslate(trans);
            nw4r::math::VEC3TransformNormal(mDeltaTrans, getTransform()->mLocalMat, mDeltaTrans);
            nw4r::math::VEC3TransformNormal(mDeltaRot, getTransform()->mLocalMat, mDeltaRot);
            ml::CVec3& pos = getTransform()->mPos;
            pos.add(pos, mDeltaTrans);
        }
        if (!mFlags.test(SCN_MODEL_ATTACHED) && mNodeOwner == nullptr) {
            ml::CAttrTransform* t = getTransform();
            t->update();
            t = getTransform();
            mScnMdl->SetMtx(nw4r::g3d::ScnObj::MTX_LOCAL, *t->mLocalMat);
        }
        pResult->GetTranslate(&mMoveNodePos);
        return;
    }
    if (mAnmUV.applyNode(pFuncObj->GetCallbackNodeID(), pResult) == 0) {
        if (!isLinked()) {
            mMouth.applyToNode(pFuncObj->GetCallbackNodeID(), pResult);
        }
    }
}

// Turns the spine or the head, then asks for the next node that needs a callback.
void CScnItemModelNw4r::ExecCallbackB(nw4r::g3d::WorldMtxManip* pManip, nw4r::g3d::ResMdl mdl,
                                      nw4r::g3d::FuncObjCalcWorld* pFuncObj) {
    if (mLook != nullptr) {
        mLook->applyNode(this, pFuncObj->GetCallbackNodeID(), pManip);
    }
    if (++mCallbackIndex < mCallbackNodes.size()) {
        pFuncObj->SetCallbackNodeID(mCallbackNodes[mCallbackIndex]);
    }
}

// After all bones are calculated: copies the ones shared with the coupled model or the owner, then
// runs the dynamics.
void CScnItemModelNw4r::ExecCallbackC(nw4r::math::MTX34* mtxs, nw4r::g3d::ResMdl mdl,
                                      nw4r::g3d::FuncObjCalcWorld* pFuncObj) {
    CScnItemModelNw4r* coupled = static_cast<CScnItemModelNw4r*>(mCoupled);
    if (coupled != nullptr) {
        if (mCoupledNodeMtxCount == 0) {
            u32 count = getResMdl().GetResNodeNumEntries();
            nw4r::g3d::ResMdl srcMdl = coupled->getResMdl();
            nw4r::math::MTX34* srcMtxs = coupled->mScnMdl->GetWldMtxArray();
            for (u32 i = 0; i < count; i++) {
                nw4r::g3d::ResNode node = getResMdl().GetResNode(i);
                nw4r::g3d::ResNode srcNode = srcMdl.GetResNode(node.GetName());
                if (srcNode.IsValid()) {
                    mCoupledNodeMtx[mCoupledNodeMtxCount++] = &srcMtxs[srcNode.GetMtxID()];
                    mCoupledNodeMtx[mCoupledNodeMtxCount++] = &mtxs[node.GetMtxID()];
                }
            }
        }
        for (u16 i = 0; i < mCoupledNodeMtxCount; i += 2) {
            PSMTXCopy(mCoupledNodeMtx[i]->m, mCoupledNodeMtx[i + 1]->m);
        }
    }
    mDynamics.update((ml::CMat34*)mtxs);
    updateSwingNodes(mtxs);
    if (mCoupled == nullptr && mOwner != nullptr) {
        if (mOwnerNodeMtxCount == 0) {
            u32 count = getResMdl().GetResNodeNumEntries();
            CScnItemModelNw4r* parent = static_cast<CScnItemModelNw4r*>(mOwner);
            nw4r::g3d::ResMdl srcMdl = parent->getResMdl();
            nw4r::g3d::ScnMdlSimple* srcObj = parent->mScnMdl;
            nw4r::math::MTX34* srcMtxs = srcObj->GetWldMtxArray();
            for (u32 i = 0; i < count; i++) {
                nw4r::g3d::ResNode node = getResMdl().GetResNode(i);
                nw4r::g3d::ResNode srcNode = srcMdl.GetResNode(node.GetName());
                if (srcNode.IsValid()) {
                    mOwnerNodeMtx[mOwnerNodeMtxCount++] = &srcMtxs[srcNode.GetMtxID()];
                    mOwnerNodeMtx[mOwnerNodeMtxCount++] = &mtxs[node.GetMtxID()];
                }
            }
        }
        for (u16 i = 0; i < mOwnerNodeMtxCount; i += 2) {
            PSMTXCopy(mOwnerNodeMtx[i]->m, mOwnerNodeMtx[i + 1]->m);
        }
    }
}

// Updates the bounding sphere and the lights at the end of the world pass.
void CScnItemModelNw4r::ExecCallback_CALC_WORLD(nw4r::g3d::ScnObj::Timing timing,
                                                nw4r::g3d::ScnObj* pObj, u32 param, void* pInfo) {
    if (timing != nw4r::g3d::ScnObj::CALLBACK_TIMING_C) {
        return;
    }
    if (mFlags.test(SCN_MODEL_MTX_READY)) {
        for (int i = 0; i < 4; i++) {
            if (mNodeLinkMtx[i] != nullptr) {
                mNodeLinkMtx[i]->normalizeAxes();
            }
        }
    }
    for (int i = 0; i < mCallbackCount; i++) {
        mCallbacks[i]->execCallback(this);
    }
    if (mMoveNodeMtx != nullptr) {
        ml::CMat34* src = mMoveNodeMtx;
        mBound.mCenter.x = src->m[0][3];
        mBound.mCenter.y = src->m[1][3];
        mBound.mCenter.z = src->m[2][3];
        mBound.mRadius = mBaseRadius * PSVECMag((const Vec*)src);
        if (mNodeOwner != nullptr) {
            ml::CAttrTransform* t = getTransform();
            t->mMtx = *src;
            t->mFlags |= ml::CAttrTransform::FLAG_USE_MTX;
            getTransform()->update();
        }
    } else {
        updateBound();
    }
    mFlags.set(SCN_MODEL_MTX_READY);
    if (mFlags.test(SCN_MODEL_OWN_LIGHT) && mFlags.test(SCN_MODEL_LIGHT_UPDATE) && !mFlags.test(SCN_MODEL_ATTACHED) &&
        mNodeOwner == nullptr) {
        int mode = (mFlags.test(SCN_MODEL_VISIBLE) && !mFlags.test(SCN_MODEL_CULLED)) ? 1 : 0;
        ml::CVec3 pos = mBound.mCenter;
        mParent->mVirtualLight->update(&mEnvLight, &pos, mode, mBound.mRadius);
        setEnvLight(nullptr);
        mEnvLight.applyScales();
    }
}

// Loads the lights. A half-transparent model is first drawn once without colour, for the depth buffer.
void CScnItemModelNw4r::ExecCallback_DRAW_OPA(nw4r::g3d::ScnObj::Timing timing,
                                              nw4r::g3d::ScnObj* pObj, u32 param, void* pInfo) {
    if (timing != nw4r::g3d::ScnObj::CALLBACK_TIMING_A) {
        return;
    }
    if (mFlags.test(SCN_MODEL_OWN_LIGHT)) {
        mParent->mLgtCtrl->loadModelLights(&mEnvLight);
    } else {
        mParent->mLgtCtrl->loadSceneLights();
    }
    if (!mFlags.test(SCN_MODEL_DEPTH_FIRST)) {
        return;
    }
    s16 count = (s16)mDepthDrawCount;
    if (count == 0) {
        mDepthDrawCount = count + 1;
        GXSetColorUpdate(GX_FALSE);
        pObj->G3dProc(nw4r::g3d::G3dObj::G3DPROC_DRAW_OPA, param, pInfo);
        GXSetColorUpdate(GX_TRUE);
    }
}

void CScnItemModelNw4r::ExecCallback_DRAW_XLU(nw4r::g3d::ScnObj::Timing timing,
                                              nw4r::g3d::ScnObj* pObj, u32 param, void* pInfo) {
    if (timing == nw4r::g3d::ScnObj::CALLBACK_TIMING_A) {
        if (mFlags.test(SCN_MODEL_OWN_LIGHT)) {
            mParent->mLgtCtrl->loadModelLights(&mEnvLight);
        } else {
            mParent->mLgtCtrl->loadSceneLights();
        }
    }
    mFlags.reset(SCN_MODEL_ANIM_STARTED | SCN_MODEL_FIRST_ANIM);
}

// Items too large for the scene's own region go to MEM2.
CScnItemModelNw4r* createScnItemModelNw4r(CScn* scn, nw4r::g3d::ResFileData* resFileData,
                                 u32 drawGroup, u32 enable, int index, u32 flags) {
    bool bound;
    mtl::ALLOC_HANDLE handle;
    CScnItemPool* pool;
    CScnItemModelNw4r* model;
    if (scn->mStopped != 0) {
        return nullptr;
    }
    if (!scn->mItemPool->hasFreeSlot(CScnItem::ITEM_MODEL)) {
        return nullptr;
    }
    nw4r::g3d::ResFile resFile(resFileData);
    if (resFile.ptr() == nullptr) {
        return nullptr;
    }
    if (!resFile.CheckRevision()) {
        return nullptr;
    }
    if (resFile.GetResMdlNumEntries() == 0) {
        return nullptr;
    }
    resFile.Init();
    bound = resFile.Bind();
    if (resFile.GetResMdl(index).ptr() == nullptr) {
        return nullptr;
    }
    if (enable != 0) {
        flags |= CScnItemModelNw4r::BUILD_IN_SCENE;
    }
    handle = scn->getBaseHandle();
    if (mtl::MemManager::getMaxAllocSize(handle) < sizeof(CScnItemModelNw4r) * 2) {
        model = new (mtl::MemManager::getHandleMEM2(), -0x20)
            CScnItemModelNw4r(scn, resFile.GetResMdl(index), resFileData, drawGroup, flags);
    } else {
        model = new (handle)
            CScnItemModelNw4r(scn, resFile.GetResMdl(index), resFileData, drawGroup, flags);
    }
    if (model == nullptr) {
        return nullptr;
    }
    pool = scn->mItemPool;
    const char* name = model->getName();
    pool->registerItem(model, name);
    if (!bound) {
        model->mFlags.set(SCN_MODEL_BIND_FAILED);
    } else {
        model->mFlags.reset(SCN_MODEL_BIND_FAILED);
    }
    return model;
}

IEffectAct* createEffectActNw4r(CScn* scn, nw4r::g3d::ResFileData* resFileData,
                                 u32 drawGroup) {
    bool bound;
    CScnItemPool* pool;
    mtl::ALLOC_HANDLE handle;
    CScnItemModelNw4r* model;
    if (scn->mStopped != 0) {
        return nullptr;
    }
    if (!scn->mItemPool->hasFreeSlot(CScnItem::ITEM_MODEL)) {
        return nullptr;
    }
    nw4r::g3d::ResFile resFile(resFileData);
    if (resFile.ptr() == nullptr) {
        return nullptr;
    }
    if (resFile.GetResMdlNumEntries() == 0) {
        return nullptr;
    }
    if (!resFile.CheckRevision()) {
        return nullptr;
    }
    resFile.Init();
    bound = resFile.Bind();
    if (resFile.GetResMdl(0).ptr() == nullptr) {
        return nullptr;
    }
    handle = scn->getBaseHandle();
    if (mtl::MemManager::getMaxAllocSize(handle) < sizeof(CScnItemModelNw4r) * 2) {
        return nullptr;
    }
    model = new (handle) CScnItemModelNw4r(scn, resFile.GetResMdl(0), resFileData, drawGroup,
                                           CScnItemModelNw4r::BUILD_IN_SCENE | CScnItemModelNw4r::BUILD_ALONE);
    if (model == nullptr) {
        return nullptr;
    }
    pool = scn->mItemPool;
    pool->registerItem(model, model->getName());
    model->mFlags.set(SCN_MODEL_BIND_FAILED, bound == 0);
    model->mFlags2.set(SCN_MODEL2_TEX_OWN_SPEED);
    return model->getEffectAct();
}

int CScnItemModelNw4r::linkToNode(CScnItemModel* model, u32 nodeId, const ml::CMat34* mtx) {
    if (mParent->mStopped != 0) {
        return false;
    }
    if (mExpandGroup == nullptr) {
        return false;
    }
    CScnItemModelNw4r* other = static_cast<CScnItemModelNw4r*>(model);
    nw4r::g3d::ScnObj* scnObj = other->mScnMdl;
    other->setTransparency(getTransparency());
    bool pushed = mExpandGroup->PushBack(scnObj, nodeId);
    if (pushed) {
        if (mtx != nullptr) {
            ml::CAttrTransform* transform = &other->mTransform;
            transform->mMtx = *mtx;
            transform->mFlags |= ml::CAttrTransform::FLAG_USE_MTX;
        } else {
            other->mTransform.clear();
        }
        for (u32 i = 0; i < 4; i++) {
            if (mNodeLinked[i] == nullptr) {
                mNodeLinked[i] = other;
                other->mNodeOwner = this;
                other->mLinkNodeId = nodeId;
                nw4r::math::MTX34* nodeMtx = getNodeMtxAt(nodeId);
                other->mLinkNodeMtx = nodeMtx;
                mNodeLinkMtx[i] = reinterpret_cast<ml::CMat34*>(nodeMtx);
                break;
            }
        }
    }
    return pushed;
}

int CScnItemModelNw4r::linkToNamedNode(CScnItemModel* other, const char* name, const ml::CMat34* mtx) {
    if (mParent->mStopped != 0) {
        return 0;
    }
    nw4r::g3d::ResNode node = getResMdl().GetResNode(name);
    if (node.ptr() == nullptr) {
        return 0;
    }
    return linkToNode(other, node.GetID(), mtx);
}

int CScnItemModelNw4r::unlinkFromNode(CScnItemModel* model) {
    CScnItemModelNw4r* other = static_cast<CScnItemModelNw4r*>(model);
    if (mParent->mStopped != 0) {
        return false;
    }
    nw4r::g3d::ScnGroup* group = mExpandGroup;
    if (group == nullptr) {
        return false;
    }
    bool removed = group->Remove(other->mScnMdl);
    if (removed) {
        for (u32 i = 0; i < 4; i++) {
            if (mNodeLinked[i] == other) {
                mNodeLinked[i] = nullptr;
                mNodeLinkMtx[i] = nullptr;
                other->mNodeOwner = nullptr;
                other->mLinkNodeId = -1;
                break;
            }
        }
    }
    return removed;
}

void CScnItemModelNw4r::readUserData() {
    for (CScnItemModelNode* entry = mNodes.begin(); entry != mNodes.end(); entry++) {
        nw4r::g3d::ResNode node = getResMdl()
                .GetResNode((u32)entry->id);
        nw4r::g3d::ResUserData userData = node.GetResUserData();
        if (!userData.IsValid()) continue;

        for (u32 i = 0; i < userData.GetNumData(); i++) {
            nw4r::g3d::ResUserDataItem item = userData.GetResUserDataItem(i);
            if (strcmp(item.GetName(), spScnImN4UserDataItemName) == 0) {
                if (item.GetValueS32Array() != nullptr) {
                    entry->flags.set(CScnItemModelNode::NODE_BLOOM);
                } else {
                    entry->flags.reset(CScnItemModelNode::NODE_BLOOM);
                }
                if (item.GetValueS32Array()[0] != 0) {
                    mFlags.set(SCN_MODEL_HAS_BLOOM_NODES);
                }
            }
        }
    }
}

void CScnItemModelNw4r::setTransparency(float transparency) {
    if (mTransparency == transparency) {
        return;
    }
    if (!transparency) {
        // Back to opaque: restore every material's own stage count, blend mode and alpha test.
        if (mFlags.test(SCN_MODEL_FADE_MATERIALS)) {
            u32 count = getResMdl().GetResMatNumEntries();
            for (u32 i = 0; i < count; i++) {
                nw4r::g3d::ScnMdl::CopiedMatAccess access(mScnMdl, i);
                const nw4r::g3d::ResMat mat = getResMdl().GetResMat(i);
                const nw4r::g3d::ResTev tev = getResMdl().GetResTev(i);
                nw4r::g3d::ResGenMode genMode = access.GetResGenMode(false);
                genMode.GXSetNumTevStages(tev.GetNumTevStages());
                nw4r::g3d::ResMatPix pix = access.GetResMatPixEx();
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
            mFlags.reset(SCN_MODEL_FADE_MATERIALS | SCN_MODEL_DEPTH_FIRST);
        }
        mFlags.reset(SCN_MODEL_FADED_OUT);
        updateNodeVisibility(1);
    } else if (transparency >= 1.0f) {
        // Fully transparent: not drawn at all.
        mFlags.set(SCN_MODEL_FADED_OUT);
        updateNodeVisibility(1);
    } else {
        // Partly transparent: one more tev stage applies the fade, by a tev colour where the
        // material did not blend by subtraction and by a konst colour otherwise.
        u32 count = getResMdl().GetResMatNumEntries();
        for (u32 i = 0; i < count; i++) {
            nw4r::g3d::ScnMdl::CopiedMatAccess access(mScnMdl, i);
            const nw4r::g3d::ResMat mat = getResMdl().GetResMat(i);
            const nw4r::g3d::ResTev tev = getResMdl().GetResTev(i);
            GXBlendMode blendMode;
            GXBlendFactor srcFactor;
            GXBlendFactor dstFactor;
            GXLogicOp logicOp;
            const nw4r::g3d::ResMatPix resPix = mat.GetResMatPix();
            resPix.GXGetBlendMode(&blendMode, &srcFactor, &dstFactor, &logicOp);
            if (!mFlags.test(SCN_MODEL_FADE_MATERIALS)) {
                nw4r::g3d::ResGenMode genMode = access.GetResGenMode(false);
                genMode.GXSetNumTevStages(tev.GetNumTevStages() + 1);
                nw4r::g3d::ResMatPix pix = access.GetResMatPixEx();
                if (blendMode != GX_BM_NONE) {
                    pix.GXSetBlendMode(blendMode, srcFactor, dstFactor, logicOp);
                } else {
                    pix.GXSetBlendMode(GX_BM_BLEND, GX_BL_SRCALPHA, GX_BL_INVSRCALPHA, GX_LO_CLEAR);
                }
                pix.GXSetAlphaCompare(GX_GREATER, 0, GX_AOP_AND, GX_GREATER, 0);
                pix.DCStore(false);
            }
            if (blendMode == GX_BM_NONE || blendMode == GX_BM_BLEND) {
                nw4r::g3d::ResMatTevColor tevColor = access.GetResMatTevColorEx();
                GXColor color;
                color.r = 255;
                color.g = 255;
                color.b = 255;
                color.a = (u8)(255.0f * (1.0f - transparency));
                tevColor.GXSetTevColor(GX_TEVREG0, color);
                tevColor.DCStore(false);
            } else {
                nw4r::g3d::ResMatTevColor tevColor = access.GetResMatTevColorEx();
                tevColor.GXSetTevKColor(GX_KCOLOR3, ml::CCol4(0.0f, 0.0f, 0.0f, 1.0f - transparency));
                tevColor.DCStore(false);
            }
        }
        mFlags.set(SCN_MODEL_FADE_MATERIALS | SCN_MODEL_DEPTH_FIRST);
        mFlags.reset(SCN_MODEL_FADED_OUT);
        updateNodeVisibility(1);
    }
    CScnItemModel::setTransparency(transparency);
}

void CScnItemModelNw4r::setShadowType(u32 type) {
    if ((s32)type == SHADOW_ROUND) {
        mPolyShadow = &mMaruShadow;
    } else {
        mPolyShadow = nullptr;
    }
}

void CScnItemModelNw4r::updateSwingNodes(nw4r::math::MTX34* mtxs) {
    if (!mFlags.test(SCN_MODEL_SWING_NODES)) {
        return;
    }
    f32 speed = getAnimSpeed();
    if (mFlags2.test(SCN_MODEL2_PARTS_FULL_SPEED)) {
        speed = 1.0f;
    }
    f32 step = speed * mParent->getFrameDelta();
    if (step > 1.0f) {
        step = 1.0f;
    }
    for (int i = 0; i < 2; i++) {
        CScnItemModelNw4rSwingNode* node = &mSwingNodes[i];
        if (node->mNodeId != -1) {
            nw4r::g3d::ResNode resNode = getResMdl().GetResNode((u32)node->mNodeId);
            ml::CMat34* mtx = reinterpret_cast<ml::CMat34*>(&mtxs[resNode.GetMtxID()]);
            if (node->mFlags & CScnItemModelNw4rSwingNode::SWING_RESTART) {
                // First frame: start at rest at the node.
                node->mVelocity = ml::CVec3::zero;
                node->mPos.x = mtx->m[0][3];
                node->mPos.y = mtx->m[1][3];
                node->mPos.z = mtx->m[2][3];
                node->mFlags &= ~CScnItemModelNw4rSwingNode::SWING_RESTART;
            } else {
                ml::CVec3 pos;
                pos.x = mtx->m[0][3];
                pos.y = mtx->m[1][3];
                pos.z = mtx->m[2][3];
                ml::CVec3 diff = pos - node->mPos;
                // Trails at most 0.3 behind on the ground plane and 1 in height.
                f32 lenSq = diff.x * diff.x + diff.z * diff.z;
                if (lenSq >= 0.09f) {
                    f32 rate = 0.3f * (1.0f / (f32)sqrt(lenSq));
                    diff.x *= rate;
                    diff.z *= rate;
                    node->mPos.x = pos.x - diff.x;
                    node->mPos.z = pos.z - diff.z;
                }
                if (ml::math::abs(diff.y) > 1.0f) {
                    if (diff.y < 0.0f) {
                        diff.y = -1.0f;
                    } else {
                        diff.y = 1.0f;
                    }
                    node->mPos.y = pos.y - diff.y;
                }
                // Spring towards the node, with gravity and a speed limit of 0.1.
                diff *= 0.01f * node->mSpring * step;
                node->mVelocity += diff;
                node->mVelocity.y += -0.02f * step;
                f32 speedSq = node->mVelocity.lenSq();
                if (speedSq >= 0.010000001f) {
                    f32 inv = 1.0f / (f32)sqrt(speedSq);
                    node->mVelocity *= inv;
                    node->mVelocity *= 0.1f;
                }
                if (step) {
                    node->mPos += node->mVelocity;
                    node->mVelocity *= 0.01f * node->mDamping * step;
                }
                // Turn the node from straight down towards the trailing point.
                ml::CVec3 dir = node->mPos - pos;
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

void CScnItemModelNw4r::setNodeVisible(const char* name, u32 visible) {
    CScnItemModel::setNodeVisible(name, visible);
    CScnItemModelNode* entry = mNodes.begin();
    while (entry != mNodes.end()) {
        nw4r::g3d::ResNode node = getResMdl()
                                      .GetResNode(entry->id);
        if (node.ptr() != nullptr) {
            if (strcmp(node.GetName(), name) == 0) {
                if (visible ^ entry->flags.test(CScnItemModelNode::NODE_VISIBLE)) {
                    entry->flags.set(CScnItemModelNode::NODE_VISIBLE, visible);
                    updateNodeVisibility(1);
                }
                break;
            }
        }
        entry++;
    }
}

bool CScnItemModelNw4r::isNodeVisible(const char* name) {
    if (CScnItemModel::isNodeVisible(name)) {
        return true;
    }
    CScnItemModelNode* it = mNodes.begin();
    while (it != mNodes.end()) {
        nw4r::g3d::ResNode node = getResMdl().GetResNode(it->id);
        if (node.ptr() != nullptr) {
            const char* nodeName = node.GetName();
            if (strcmp(nodeName, name) == 0) {
                return it->flags.test(CScnItemModelNode::NODE_VISIBLE);
            }
        }
        it++;
    }
    return true;
}

// Always reports the node as present.
bool CScnItemModelNw4r::hasNode(const char* name) const {
    for (const CScnItemModelNode* entry = mNodes.begin(); entry != mNodes.end(); ++entry) {
        nw4r::g3d::ResNode node = getResMdl()
                                      .GetResNode(entry->id);
        if (node.ptr() == nullptr) {
            continue;
        }
        if (strcmp(node.GetName(), name) == 0) {
            return true;
        }
    }
    return true;
}

u32 CScnItemModelNw4r::getNodeCount() { return mNodes.size(); }

const char* CScnItemModelNw4r::getNodeName(u32 index) const {
    const CScnItemModelNode& node = mNodes[index];
    return getResMdl().GetResNode(node.id).GetName();
}

void CScnItemModelNw4r::setNodeVisibleAt(u32 index, u32 visible) {
    CScnItemModel::setNodeVisibleAt(index, visible);
    nw4r::g3d::ResNode node = getResMdl()
                                  .GetResNode(mNodes[index].id);
    if (node.ptr() != nullptr) {
        CScnItemModelNode* entry = &mNodes[index];
        if (visible ^ entry->flags.test(CScnItemModelNode::NODE_VISIBLE)) {
            entry->flags.set(CScnItemModelNode::NODE_VISIBLE, visible);
            updateNodeVisibility(1);
        }
    }
}

bool CScnItemModelNw4r::isNodeVisibleAt(u32 index) {
    if (CScnItemModel::isNodeVisibleAt(index)) {
        return true;
    }
    CScnItemModelNode* entry = &mNodes[index];
    nw4r::g3d::ResNode node = getResMdl().GetResNode(entry->id);
    if (node.ptr() != nullptr) {
        return mNodes[index].flags.test(CScnItemModelNode::NODE_VISIBLE);
    }
    return false;
}

nw4r::math::MTX34* CScnItemModelNw4r::getNodeMtx(const char* name) {
    if (name == nullptr) {
        return nullptr;
    }
    nw4r::g3d::ResNode node = findModelNode(this, name);
    if (node.ptr() == nullptr) {
        return nullptr;
    }
    u32 mtxID = node.GetMtxID();
    return mScnMdl->GetWldMtxArray() + mtxID;
}

nw4r::math::MTX34* CScnItemModelNw4r::getNodeMtxAt(u32 nodeId) {
    nw4r::g3d::ResNode node = getResMdl().GetResNode(nodeId);
    if (node.ptr() == nullptr) {
        return nullptr;
    }
    u32 mtxID = node.GetMtxID();
    return mScnMdl->GetWldMtxArray() + mtxID;
}

// The centre is the "move" node when the model has one, else the middle of the box.
void CScnItemModelNw4r::initBound() {
    if (mNodes.size() == 0) {
        return;
    }
    const nw4r::g3d::ResMdlInfo info = getResMdl().GetResMdlInfo();
    const nw4r::math::_VEC3& boxMin = info.ptr()->volume_min;
    const nw4r::math::_VEC3& boxMax = info.ptr()->volume_max;
    mBox.mPoints[0].set(boxMin.x, boxMin.y, boxMin.z);
    mBox.mPoints[1].set(boxMax.x, boxMax.y, boxMax.z);
    if (mMoveNodeMtx != nullptr) {
        nw4r::g3d::ResNode node = getResMdl().GetResNode(mMoveNodeId);
        nw4r::g3d::ChrAnmResult result;
        node.CalcChrAnmResult(&result);
        nw4r::math::MTX34 mtx;
        result.GetMtx(&mtx);
        mBound.mCenter.set(mtx.m[0][3], mtx.m[1][3], mtx.m[2][3]);
        mBound.mRadius = 0.0f;
    } else {
        const ml::CVec3& boxMin = mBox.mPoints[0];
        const ml::CVec3& boxMax = mBox.mPoints[1];
        mBound.mCenter.set(0.5f * (boxMax.x + boxMin.x), 0.5f * (boxMax.y + boxMin.y),
                         0.5f * (boxMax.z + boxMin.z));
        mBound.mRadius = 0.0f;
        mBound.mCenter += getTransform()->mPrevPos;
    }
    // Radius to the farthest corner of the box.
    f32 maxDist = 0.0f;
    const ml::CVec3* points = mBox.mPoints;
    for (int i = 0; i < 8; i++) {
        ml::CVec3 corner(points[(i >> 2) & 1].x, points[(i >> 1) & 1].y, points[i & 1].z);
        f32 dist = ml::CVec3::distSq(mBound.mCenter, corner);
        if (maxDist < dist) {
            maxDist = dist;
        }
    }
    mBound.mRadius = nw4r::math::FSqrt(maxDist);
    mBaseRadius = mBound.mRadius;
}

int CScnItemModelNw4r::getNodeId(const char* name) const {
    nw4r::g3d::ResNode node = getResMdl().GetResNode(name);
    if (node.ptr() == nullptr) {
        return -1;
    }
    return node.GetID();
}

nw4r::g3d::ChrAnmResult* evalModelNodeAnim(CScnItemModel* model, const char* name, f32 frame) {
    return model->mChrAnim.evalNodeAnim(name, frame);
}

void CScnItemModelNw4r::setHidden(u32 enable) {
    if (enable != mFlags.test(SCN_MODEL_HIDDEN)) {
        CScnItemModel::setHidden(enable);
        syncHidden();
    }
}

void CScnItemModelNw4r::setSuppressed(u32 enable) {
    if (enable != mFlags2.test(SCN_MODEL2_SUPPRESSED)) {
        CScnItemModel::setSuppressed(enable);
        syncHidden();
    }
}

void CScnItemModelNw4r::setHideWhenCulled(int enable) {
    u32 current = mFlags.test(SCN_MODEL_HIDE_WHEN_CULLED);
    if (enable == current) return;
    CScnItemModel::setHideWhenCulled(enable);
}

void* allocFromModelPool(MEMAllocator* allocator, u32 size) {
    return ((CScnItemModelNw4r*)allocator->heapParam1)->allocPool(size);
}

void freeToModelPool(MEMAllocator* allocator, void* block) {}

u8 gScnImN4AllocPathFlag;
