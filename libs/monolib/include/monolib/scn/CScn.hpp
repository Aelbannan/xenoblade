#pragma once

#include <types.h>
#include "monolib/work/CTTask.hpp"
#include "monolib/work/IWorkEvent.hpp"
#include "monolib/math/CCol4.hpp"
#include "monolib/util/FixStr.hpp"
#include <revolution/mtx/mtxtypes.h>

// Canonical CScn definition. Every TU that needs CScn (kyoshin render-callback
// users, monolib scene managers, CScnNw4r) includes this header.
// Kept lean on purpose (no umbrella includes, no C-linkage imports) so that any
// TU can include it without dragging in unrelated declarations.

class IScnRender;
class IScnRenderPair;
class CView;
class CScnRoot;
class CScnBloomView;
class CScnItemCamera;
namespace ml {
struct CMat34;
struct CMat44;
}
class ICulling;
class CScnItemPool;
class IEffectAct;
class CScnFilterMan;
class CScnFadeMan;
class CScnMem;
struct CScnEnvLgtCtrlResList;
struct CScnFrame;

class CScn;

struct ScnRenderCB {
    IScnRender* cb; //0x0
    s32 prio; //0x4
    u8 flag; //0x8
}; // size = 0xC

// Sizes of a scene, given to CScnNw4r::create. A scene without one keeps the defaults.
struct ScnInitParam {
    ScnInitParam() {
        mParentScene = NULL;
        mSmallPercent = 10.0f;
        mMaxScnObj = 0x100;
        mMaxAnim = 0x40;
        for (int i = 0; i < 10; i++) {
            mGroupMax[i] = 0x50;
        }
    }
    ScnInitParam(CScn* parentScene, f32 smallPercent, u16 maxScnObj, u16 groupMax, u16 maxAnim) {
        mParentScene = parentScene;
        mSmallPercent = smallPercent;
        mMaxScnObj = maxScnObj;
        mMaxAnim = maxAnim;
        for (int i = 0; i < 10; i++) {
            mGroupMax[i] = groupMax;
        }
    }

    CScn* mParentScene; //0x00 (name-guess)
    u32 field_0x4;      //0x04
    f32 mSmallPercent;  //0x08 share of the scene memory for the region "NW4R Mem(S)" (name-guess)
    u16 mMaxScnObj;     //0x0C maxScnObj of the nw4r scene root
    u16 mGroupMax[10];  //0x0E capacities of the ten nw4r scene groups
    u16 mMaxAnim;       //0x22 number of animation items in the item pool
}; // size = 0x24

class CScnCameraMan;
class CScnItemId;
class CScnItemModel;
class CScnItemAnim;
namespace nw4r { namespace g3d { struct ResFileData; } }
class CScnVirtualLight;
class CScnLightMan;
class CScnFogMan;
class CScnIdMan;
class CScnTexWorkMan;

// Returns a scene item to its scene's item pool (null items count as released).
class CScnItem;

class CScn : public CTTask<CScn>, public IWorkEvent{
public:
    // Retail: __dt__4CScnFv (0x80499E30) is out of line; declaring it here
    // keeps MWCC from synthesizing an inline destructor in user TUs.
    CScn();
    virtual ~CScn();
    void addRenderCB(IScnRender* cb, u32 prio, u32 flag);
    void removeRenderCB(IScnRender* cb);
    void initSubsystems(u32 handle, u32 size, const char* name, const ScnInitParam* param);
    virtual void Init();
    void Term();
    virtual void Move();
    virtual void Draw();
    // IWorkEvent overrides (secondary base): MWCC appends their real slots
    // to the end of __vt__4CScn in this declaration order.
    virtual bool WorkEvent4();
    virtual bool WorkEvent3(UNKTYPE* event);
    CScnRoot* getRoot() { return mRoot; }
    // Scene-root relays (mRoot, CScnRoot virtuals +0x20..+0x34).
    void addRenderPair(IScnRenderPair* cb, u32 frame);
    void removeRenderPair(IScnRenderPair* cb, s32 frame);
    u32 getBaseHandle();
    u32 getAllocHandle();
    u32 getGroupHandle();
    // name-guess: releaseItem, setCurrentScene, getCurrentScene. The item may be null, the scene is null between frames.
    static bool releaseItem(CScnItem* item);
    static void setCurrentScene(CScn* scene);
    static CScn* getCurrentScene();
    void releaseItem(IEffectAct* act);
    CScnItemId* createItemId(void* data, const char* name);
    // Model / animation item factories (relays to the CScnItemModel and
    // CScnItemAnim creators).
    CScnItemModel* loadModel(nw4r::g3d::ResFileData* data, s32 param, u32 enable);
    CScnItemModel* loadModel(nw4r::g3d::ResFileData* data);
    IEffectAct* createModel(nw4r::g3d::ResFileData* data, int);
    CScnItemAnim* createItemAnim(nw4r::g3d::ResFileData* data, const char* name);
    CScnBloomView* getBloom();

    // Fade wrappers over mFadeMan (CScnFadeMan).
    void startFade(u32 frames, const ml::CCol4& color);
    u32 isFadeIdle();
    ml::CCol4* getFadeColor();
    // Fade finished with the screen clear (alpha 0) / fully covered (alpha >= 1).
    bool isFadeInDone();
    bool isFadeOutDone();
    u32 isFadeSettled();

    // Camera wrappers over mCamWork (CScnCameraMan).
    CScnCameraMan* getCameraMan() { return mCamWork; }
    const CScnCameraMan* getCameraMan() const { return mCamWork; }
    void swapViewParam(CView* view, u32 idx);
    void copyProjMtx(ml::CMat44& out, s32 id);
    ml::CMat34* getCameraMtx(s32 id) const;
    ml::CMat34* getCameraMtxInv(s32 id) const;
    f32 getFrameDelta();
    CScnLightMan* getLightMan() { return mLightMan; }
    CScnVirtualLight* getVirtualLight() { return mVirtualLight; }
    CScnFogMan* getFogMan() { return mFogMan; }
    CScnEnvLgtCtrlResList* getLgtCtrl() { return mLgtCtrl; }
    CScnItemCamera* findCamera(s32 id);
    CScnItemCamera* findViewCamera(CView* view);
    CScnItemCamera* findViewCamera(CView* view) const;
    CView* getView(s32 id);

    void setTimeScale(f32 scale);
    void setDrawEnabled(u8 flag);
    void setModelDrawEnabled(bool flag);
    void setPalFixed(u8 flag);

    //0x000: vtable 1 (CTTask)
    //0x000-054: CTTask
    //0x054: vtable 2 (IWorkEvent)
    CScn* mParentScene; //0x058 (name-guess)
    CScnVirtualLight* mVirtualLight; //0x05C
    CScnItemPool* mItemPool; //0x060 (CScnIdMan reads sub-pool 5)
    CScnLightMan* mLightMan; //0x064
    CScnCameraMan* mCamWork; //0x068
    CScnTexWorkMan* mTexWorkMan; //0x06C texture-work manager (released by Term)
    CScnFilterMan* mFilterMan; //0x070
    CScnIdMan* mIdMan; //0x074
    CScnFogMan* mFogMan; //0x078
    CScnEnvLgtCtrlResList* mLgtCtrl; //0x07C light control (destroyed directly by Term)
    CScnFadeMan* mFadeMan; //0x080
    CScnFrame* mFrame; //0x084
    CScnMem* mMem; //0x088 memory region of the scene
    CScnRoot* mRoot; //0x08C scene root (CScnRootNw4r)
    ScnInitParam mInitParam; //0x090
    ICulling* mCulling; //0x0B4 occlusion test of the models, or NULL
    u8 unkB8; //0x0B8 (ctor stores a byte)
    ScnRenderCB mRenderCBs[64]; //0x0BC
    s32 mRenderCBCount; //0x3BC
    ml::FixStr<32> mName; //0x3C0
    u8 mStopped;          //0x3E4 nothing moves, is drawn or gets a new model
    u8 mDrawEnabled;      //0x3E5
    u8 mModelDrawEnabled; //0x3E6 off: only the render callbacks draw
    u8 mMoveStopped;      //0x3E7 never set
    u8 mCanAddModels;     //0x3E8 off between Move and the end of Draw: new models wait (CScnRootNw4r)
    u8 mPalFixed;         //0x3E9 no longer sped up on 50 Hz consoles
    u8 unk_3EA[0x3EC - 0x3EA]; //0x3EA
}; // size = 0x3EC

// Registers / removes the script commands of the scenes (called by CWorkSystem).
void execScriptCode();
void resetScriptCode();
