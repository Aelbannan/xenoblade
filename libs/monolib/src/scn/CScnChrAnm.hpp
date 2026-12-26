#pragma once

#include <types.h>
#include "monolib/math/CVec3.hpp"
#include "nw4r/g3d/res/g3d_resanmchr.h"
#include "nw4r/g3d/res/g3d_resmdl.h"

class CScn;
class CScnItemAnim;
struct CScnChrAnm;
class CScnItemModelNw4r;
struct CScnChrAnmLayer;
struct CScnChrAnmBind;
struct CScnChrAnmListener;
namespace nw4r { namespace g3d { class AnmObjChrBlend; class AnmObjChrRes; class ScnMdl; } }

// One animation played on the model and its blend state. (name-guess)
struct CScnChrAnmBind {
    // mFlags bits; the names are guesses.
    enum {
        FLAG_MOVES_MODEL = 0x1, // the root node's movement goes to the model
        FLAG_LOOP = 0x2,
        FLAG_FADE_TARGET = 0x4, // started by crossfadeAnim()
        FLAG_KEEP = 0x8         // stays when both layers play the same animation
    };

    CScnChrAnmBind() : mFlags(0) {}

    nw4r::g3d::ResAnmChr GetResAnm() const { return mResAnm; }
    inline void getAnmResult(nw4r::g3d::ChrAnmResult* pResult, const char* name, f32 frame) const;

    s16 mIndex;                       // 0x00 number in the layer
    u16 mFlags;                       // 0x02
    f32 mBlendFrames;                 // 0x04 frames to blend in over
    f32 mBlendTime;                   // 0x08 frames blended in so far
    f32 mBlendRatio;                  // 0x0C
    nw4r::g3d::AnmObjChrRes* mAnmObj; // 0x10
    nw4r::g3d::ResAnmChr mResAnm;     // 0x14
    CScnItemAnim* mItemAnim;          // 0x18 item the animation is from
    f32 mFrameNum;                    // 0x1C length of the animation
    f32 mWeight;                      // 0x20 share in the layer
    f32 mFrame;                       // 0x24 frame while it was the newest
    u16 mStamp;                       // 0x28 number given by CScnChrAnm::nextStamp()
};

// A stack of up to three animations; the newest blends in over the older ones. (name-guess)
struct CScnChrAnmLayer {
    CScnChrAnmLayer();
    ~CScnChrAnmLayer();

    // (name-guess, inlined)
    void init(CScnChrAnm* owner, nw4r::g3d::ResMdl mdl, nw4r::g3d::AnmObjChrBlend* blend, u16 max, u16 index) {
        mOwner = owner;
        mBlend = blend;
        mActiveMax = max;
        mLayerIndex = index;
        mMdl = mdl;
    }
    // Stops the animations of `item`, or all of them when it is null.
    void releaseItemAnim(CScnItemAnim* item);
    u32 bindAnim(nw4r::g3d::ResAnmChr anm, nw4r::g3d::AnmObjChrRes* anmObj, CScnItemAnim* item, u32 blendFrames,
                 u32 movesModel);
    void updateWeights(f32 share);
    void sumNodeTrans(ml::CVec3* delta, ml::CVec3* rootPos, ml::CVec3* trans, u32 nodeId);

    // Inline members; the names are guesses, retail only has their inlined bodies.
    inline void releaseNode(CScnChrAnmBind* node);
    inline void releaseAll();
    inline f32 getFrame() const;
    inline void setFrame(f32 frame);
    inline void setUpdateRate(f32 rate);
    inline void setUpdateRateInt(int rate);
    inline void releaseTail();
    inline void unbindModelNode(u32 nodeId);
    inline void bindModelNode(u32 nodeId);

    bool isPlaying() const { return mActive[0] != nullptr; }
    CScnItemAnim* getHeadAnim() const { return mActive[0]->mItemAnim; }
    nw4r::g3d::ResAnmChr getHeadResAnm() const { return mActive[0]->mResAnm; }
    // Both layers play just one animation, and it is the same one.
    bool isSameAnim(const CScnChrAnmLayer* other) const {
        if (mActive[0] == nullptr || other->mActive[0] == nullptr) return false;
        if (mActive[1] != nullptr || other->mActive[1] != nullptr) return false;
        if (other->mActive[0]->mItemAnim != mActive[0]->mItemAnim) return false;
        return other->mActive[0]->GetResAnm() == mActive[0]->GetResAnm();
    }
    f32 getHeadFrameNum() const { return mActive[0] != nullptr ? mActive[0]->mFrameNum : 0.0f; }
    bool isHeadFadeTarget() const {
        const CScnChrAnmBind* head = mActive[0];
        return head != nullptr ? (head->mFlags >> 2) & 1 : 0;
    }
    bool isHeadKept() const { return mActive[0] != nullptr ? (mActive[0]->mFlags >> 3) & 1 : false; }

    CScnChrAnmBind mBinds[3];          // 0x00
    CScnChrAnmBind* mActive[3];        // 0x84 the bound ones of mBinds, newest first
    s16 mLayerIndex;                   // 0x90 0 main, 1 sub
    s16 mActiveCount;                  // 0x92
    s16 mActiveMax;                    // 0x94
    s16 mPosReset;                     // 0x96 mPrevPos is to be set again
    nw4r::g3d::AnmObjChrBlend* mBlend; // 0x98
    ml::CVec3 mPrevPos;                // 0x9C root position at the last call
    nw4r::g3d::ResMdl mMdl;            // 0xA8
    CScnChrAnm* mOwner;                // 0xAC
};

// The bone animations of a scene model. The main layer drives the whole model; while the sub layer
// plays, it drives the part below node mSubNodeId. (name-guess)
struct CScnChrAnm {
    CScnChrAnm();
    ~CScnChrAnm();

    void releaseAnims();
    void attachModel(CScn* scn, CScnItemModelNw4r* model, u16 layerMax);
    nw4r::g3d::ChrAnmResult* evalNodeAnim(const char* name, f32 frame);
    void setSubNode(const char* name);
    bool isMainLooping();
    u32 playAnim(CScnItemAnim* item, int index, u32 blendFrames, u32 movesModel, u32 withSub, u32 startFrame);
    u32 crossfadeAnim(CScnItemAnim* item, int index, unsigned int frames, u32 startFrame);
    u32 startAnim(CScnChrAnmLayer* layer, CScnItemAnim* item, nw4r::g3d::ResAnmChr resAnm, u32 blendFrames,
                  u32 movesModel, int startFrame);
    void setAnimSpeed(float speed);
    f32 getMainFrame();
    void setMainFrame(f32 frame);
    float getMainFrameNum();
    float getSubFrameNum();
    f32 getSubFrame();
    void releaseItemAnim(CScnItemAnim* item);
    bool isMainPlaying() const;
    bool isSubAnimDifferent();
    bool isSameAnimPlaying();
    bool isSubPlaying();
    void getNodeTrans(ml::CVec3* delta, ml::CVec3* rootPos, ml::CVec3* trans, u32 nodeId);
    void updateAnims();

    // Inlined in retail; the names are guesses.
    inline u32 copyHead(CScnChrAnmLayer* dst, CScnChrAnmLayer* src);
    inline void notifyReplaced(u32 stamp, u32 isSub);

    // 0 is never used. (name-guess)
    u16 nextStamp() {
        if (++mLastStamp == 0) {
            mLastStamp = 1;
        }
        return mLastStamp;
    }

    CScn* mScn;                         // 0x000
    CScnItemModelNw4r* mModel;          // 0x004
    CScnChrAnmLayer* mMain;             // 0x008 &mLayer0
    CScnChrAnmLayer* mSub;              // 0x00C &mLayer1
    CScnChrAnmLayer mLayer0;            // 0x010
    CScnChrAnmLayer mLayer1;            // 0x0C0
    f32 mFadeFrames;                    // 0x170 length of the cross-fade
    f32 mFadeTime;                      // 0x174
    f32 mSpeed;                         // 0x178
    u16 mLastStamp;                     // 0x17C
    u16 mBlendAttached;                 // 0x17E mBlend is set on the model
    nw4r::g3d::ChrAnmResult mAnmResult; // 0x180 result of evalNodeAnim()
    nw4r::g3d::AnmObjChrBlend* mBlend;  // 0x1CC
    nw4r::g3d::ResMdl mMdl;             // 0x1D0
    nw4r::g3d::ScnMdl* mScnMdl;         // 0x1D4
    s32 mSubNodeId;                     // 0x1D8 -1: the sub layer is not used
    CScnChrAnmListener* mListeners[4];  // 0x1DC
};
