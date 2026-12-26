#pragma once

#include <types.h>
#include "libs/monolib/src/scn/CScnChrAnm.hpp"
#include <revolution/MEM.h>
#include <nw4r/math.h>
#include "libs/monolib/src/scn/CScnItemModel.hpp"
#include "libs/monolib/src/scn/CMdlAnmEye.hpp"
#include "libs/monolib/src/scn/CMdlMouth.hpp"
#include "libs/monolib/src/scn/CMdlAnmUV.hpp"
#include "monolib/scn/CScnEnvLgtData.hpp"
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

class CScnVirtualLight;
struct CScnEnvLgtCtrlResList;
class CMdlLook;

namespace nw4r {
namespace g3d {
class ScnObj;
class ScnGroup;
class ScnMdlExpand;
class ResTev;
struct ResMdlData;
}
} // namespace nw4r

#include "monolib/scn/CScnRootNw4r.hpp"
#include "monolib/scn/CScnNw4r.hpp"
class CScn;
class CScnItemModelNw4r;

// A bone that swings after the movement of the model, like a sheath: it points at a point that a
// spring pulls along behind it. (name-guess)
struct CScnItemModelNw4rSwingNode {
    // mFlags bit.
    enum { SWING_RESTART = 0x1 };

    ml::CVec3 mPos;      // 0x00 the trailing point
    ml::CVec3 mVelocity; // 0x0C
    u16 mSpring;         // 0x18 percent
    u16 mDamping;        // 0x1A percent of the velocity that is left after a frame
    s16 mNodeId;         // 0x1C -1: free
    u16 mFlags;          // 0x1E

    void setRates(f32 spring, f32 damping);
};

// The g3d callback interfaces are private bases (they are not in the RTTI base list).
class CScnItemModelNw4r : public CScnItemModel,
                          nw4r::g3d::ICalcWorldCallback,
                          nw4r::g3d::IScnObjCallback {
public:
    // Constructor flags; the names are guesses.
    enum BuildFlag {
        BUILD_IN_SCENE = 0x1, // put into the draw group
        BUILD_DYNAMICS = 0x2,
        BUILD_LOOK = 0x4,
        BUILD_ALONE = 0x10, // no groups for attached and coupled models
        BUILD_MATERIAL = 0x20,
        BUILD_CHR_ANIM = 0x40
    };
    // mPoolFlags bits: what is in the pool, not on the heap.
    enum {
        POOL_LOOK = 0x2,
        POOL_OWNER_NODE_MTX = 0x4,
        POOL_COUPLED_NODE_MTX = 0x8
    };

    CScnItemModelNw4r(CScn* pParent, nw4r::g3d::ResMdl mdl, nw4r::g3d::ResFileData* resFileData,
                      u32 drawGroup, u32 flags);
    virtual ~CScnItemModelNw4r();

    virtual void update();
    virtual void apply();
    virtual const char* getName();
    virtual u32 getNodeCount();
    virtual const char* getNodeName(u32 index) const;
    virtual void setNodeVisible(const char* name, u32 visible);
    virtual bool isNodeVisible(const char* name);
    virtual void setNodeVisibleAt(u32 index, u32 visible);
    virtual bool isNodeVisibleAt(u32 index);
    virtual bool hasNode(const char* name) const;
    virtual nw4r::math::MTX34* getNodeMtx(const char* name);
    virtual nw4r::math::MTX34* getNodeMtxAt(u32 nodeId);
    virtual int getNodeId(const char* name) const;
    virtual void setTransparency(float transparency);
    virtual void setShadowType(u32 type);
    virtual bool hasShadowTable();
    virtual void setTalking(int talking, int reset);
    virtual void setMouthScale(f32 scale);
    virtual u32 isTalking();
    virtual void setEyeState(u32 state);
    virtual int getEyeState();
    virtual void setLookTarget(const ml::CVec3* target);
    virtual void setLookLimits(f32 pitch, f32 yaw);
    virtual bool isLinked();
    virtual void bindResource(CScnItemModel* source);
    virtual void rebindResource();
    virtual void setSuppressed(u32 enable);
    virtual void setHidden(u32 enable);
    virtual void setHideWhenCulled(int enable);
    virtual void setAmbient(const f32* rgb);
    virtual int setLightSetAmbient(const f32* rgb, s32 lightSet);
    virtual void setEnvAmbient(const ml::CVec3* color);
    virtual void restoreAmbient();
    virtual void setFixedLight(u32 defaultMode, u32 keepState);
    virtual void clearFixedLight();
    virtual void updateNodeVisibility(u32 enable);
    virtual IEffectAct* getEffectAct();
    virtual int attach(CScnItemModel* model);
    virtual int couple(CScnItemModel* model);
    virtual void setMonochrome(u32 enable);
    virtual void uncouple();
    virtual int linkToNode(CScnItemModel* other, u32 nodeId, const ml::CMat34* mtx);
    virtual int linkToNamedNode(CScnItemModel* other, const char* name, const ml::CMat34* mtx);
    virtual int unlinkFromNode(CScnItemModel* other);
    virtual void releaseParts();
    virtual void lateUpdate();
    virtual void onAttached(CScnItemModel* owner);
    virtual void onCoupled(CScnItemModel* model);

    // nw4r::g3d::ICalcWorldCallback
    virtual void ExecCallbackA(nw4r::g3d::ChrAnmResult* pResult, nw4r::g3d::ResMdl mdl,
                               nw4r::g3d::FuncObjCalcWorld* pFuncObj);
    virtual void ExecCallbackB(nw4r::g3d::WorldMtxManip* pManip, nw4r::g3d::ResMdl mdl,
                               nw4r::g3d::FuncObjCalcWorld* pFuncObj);
    virtual void ExecCallbackC(nw4r::math::MTX34* pMtxArray, nw4r::g3d::ResMdl mdl,
                               nw4r::g3d::FuncObjCalcWorld* pFuncObj);
    // nw4r::g3d::IScnObjCallback
    virtual void ExecCallback_CALC_WORLD(nw4r::g3d::ScnObj::Timing timing,
                                         nw4r::g3d::ScnObj* pObj, u32 param, void* pInfo);
    virtual void ExecCallback_DRAW_OPA(nw4r::g3d::ScnObj::Timing timing,
                                       nw4r::g3d::ScnObj* pObj, u32 param, void* pInfo);
    virtual void ExecCallback_DRAW_XLU(nw4r::g3d::ScnObj::Timing timing,
                                       nw4r::g3d::ScnObj* pObj, u32 param, void* pInfo);

    nw4r::g3d::ResMdl getResMdl() const { return mResMdl; }

    void syncHidden(); // inline
    void readUserData();
    void updateSwingNodes(nw4r::math::MTX34* worldMtxBase);
    void initBound();
    void updateBound(); // inline
    void updateCulled(); // inline
    // Hands the transform and the scale to the scene object.
    void applyTransform();
    // Whether `size` more bytes fit in the pool.
    bool hasPoolSpace(u32 size) const;
    // Null when `size` bytes do not fit.
    void* allocPool(u32 size);
    void showMatGroup(int show, u32 group);
    void addCallbackNode(u32 nodeId);
    void updateHiddenParts(u32 show, CScnItemModelNw4r* other);
    void moveDynamics(const ml::CVec3& offset);
    void resetDynamics();
    void resetSwing();
    void setSwingRates(const char* name, f32 spring, f32 damping);
    // Lets the node `name` swing after the movement of the model, or stops that.
    void setSwingNode(const char* name, u32 enable);

    /* 0x146C */ nw4r::g3d::ResMdl mResMdl;
    /* 0x1470 */ nw4r::g3d::ScnGroup* mGroup;          // the three below; null when built alone
    /* 0x1474 */ nw4r::g3d::ScnGroup* mAttachedGroup;  // scene objects of mAttached
    /* 0x1478 */ nw4r::g3d::ScnGroup* mCoupledGroup;   // scene object of mCoupled
    /* 0x147C */ nw4r::g3d::ScnMdl* mScnMdl;
    /* 0x1480 */ nw4r::g3d::ScnMdlExpand* mExpandGroup; // mScnMdl and the scene objects of mNodeLinked
    /* 0x1484 */ nw4r::g3d::AnmScnRes* mAnmScn;
    /* 0x1488 */ nw4r::g3d::AnmObjTexSrtRes* mAnmTexSrt;
    /* 0x148C */ nw4r::g3d::AnmObjTexPatRes* mAnmTexPat;
    /* 0x1490 */ nw4r::g3d::AnmObjMatClrRes* mAnmMatClr;
    // Pairs of matrices of the nodes that this model shares with its owner or the coupled model: the
    // other model's, this one's.
    /* 0x1494 */ nw4r::math::MTX34** mOwnerNodeMtx;
    /* 0x1498 */ nw4r::math::MTX34** mCoupledNodeMtx;
    /* 0x149C */ u16 mOwnerNodeMtxCount;
    /* 0x149E */ u16 mCoupledNodeMtxCount;
    /* 0x14A0 */ u32 mMoveNodeId;             // the node "move", which carries the model's own movement
    /* 0x14A4 */ u8 _pad_0x14A4[0x4];
    /* 0x14A8 */ u32 mLinkNodeId;             // node of mNodeOwner that this model is linked to, or -1
    /* 0x14AC */ ml::CMat34* mMoveNodeMtx;
    /* 0x14B0 */ nw4r::math::MTX34* mLinkNodeMtx;
    /* 0x14B4 */ nw4r::math::VEC3 mMoveNodePos; // in the model
    /* 0x14C0 */ IEffectAct* mpEffectAct;     // &mEffectAct
    /* 0x14C4 */ CScnEffectActNw4r mEffectAct;
    /* 0x1650 */ CScnMaruShadowNw4r mMaruShadow;
    /* 0x16A4 */ MEMAllocatorFuncs mAllocFuncs; // take from the pool
    /* 0x16AC */ MEMAllocator mAllocator;
    /* 0x16BC */ f32 mPausedStep;             // time step while the animation stood still, see update()
    /* 0x16C0 */ s16 mDrawGroup;              // index in the scene root
    /* 0x16C2 */ u16 mDepthDrawCount;         // depth passes in this frame
    /* 0x16C4 */ u16 mCallbackIndex;          // index in mCallbackNodes in this frame
    /* 0x16C8 */ CMdlMaterial mMaterial;
    /* 0x1700 */ CMdlMouth mMouth;
    /* 0x1730 */ CMdlAnmUV mAnmUV;
    /* 0x1770 */ CMdlAnmEye mAnmEye;
    /* 0x17A0 */ CMdlDynamics mDynamics;
    /* 0x17C8 */ CMdlLook* mLook;
    /* 0x17CC */ resvector<u32> mCallbackNodes; // sorted ids of the nodes that need a callback
    /* 0x17DC */ CScnItemModelNw4rSwingNode mSwingNodes[2];
};

// Set while the scene model of the next item is to come from the scene's other allocator.
extern u8 gScnImN4AllocPathFlag;

// Defined in CScnUtilNw4r.cpp.
nw4r::g3d::ResNode findModelNode(CScnItemModelNw4r* model, const char* name);
// Box around all nodes. Returns 0 when the model has none.
int getModelNodeBounds(CScnItemModelNw4r* model, ml::CVec3* pMin, ml::CVec3* pMax);
// The nodes that have a bounding volume.
int countModelNodes(nw4r::g3d::ResNode root);
void collectModelNodes(nw4r::g3d::ResNode root, resvector<u32>* ids);
