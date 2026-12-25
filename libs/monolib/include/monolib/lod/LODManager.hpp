#pragma once

#include <types.h>
#include <revolution/GX.h>                  // GXLightObj members
#include <nw4r/g3d/res/g3d_resfile.h>
#include <nw4r/g3d/res/g3d_resmat.h>
#include <nw4r/math/math_types.h>
#include "monolib/math/CCol4.hpp"
#include "monolib/lod/LODMemMan.hpp"
#include "monolib/lod/LODSwing.hpp"

class CEventFile;   // global (retail mangles P10CEventFile)
class CFileHandle;
class CScn;
class CScnItem;

namespace nw4r {
namespace g3d {
class ScnObj;
class ScnMdl;
class ScnProc;
class ScnGroup;
}
}

namespace LOD {

/** One g3d object slot of the sub-manager (0xC bytes). */
struct LODG3dSlot {
    // name-guess
    enum Flag {
        FLAG_USED = 0x1,    // asked for in this frame
        FLAG_REMOVED = 0x4  // out of the scene, destroyed in the next frame
    };

    /* 0x00 */ nw4r::g3d::ScnMdl* mObject; // g3d model (bindModelToSlot)
    /* 0x04 */ s32 mId;                    // -1 while the slot is free
    /* 0x08 */ u16 field_0x08;             // (only ever cleared)
    /* 0x0A */ u16 mFlags;                 // Flag
};

/** One child-manager slot of the sub-manager (0xC bytes). */
struct LODChildEntry {
    // name-guess
    enum Flag {
        FLAG_USED = 0x1  // asked for in this frame
    };

    /* 0x00 */ nw4r::g3d::ResFile mResFile; // child resource file data
    /* 0x04 */ LODBlockHeader* mBlock;      // loaded block
    /* 0x08 */ s16 mId;                     // element id (-1 while the slot is free)
    /* 0x0A */ u16 mFlags;                  // Flag
};

/** Per-child GX light block of the sub-manager (0x28C bytes). */
struct LODChildLight {
    /* 0x000 */ GXLightObj mLightObjs[8];  // light objects loaded per slot
    /* 0x200 */ ml::CCol4  mSlotColors[8];   // per-slot light colour, scaled by its intensity
    /* 0x280 */ s32        mSlotCount;     // slots in use
    /* 0x284 */ u32        mUsedMask;      // per-slot bound mask
    /* 0x288 */ u32        mDoneMask;      // per-slot initialised mask
};

/**
 * g3d sub-manager of a LOD manager, embedded at LODManager +0x0CC
 * (0x978 bytes, no vtable of its own).
 *
 * It owns the scene group that holds the manager's g3d objects, the sixteen
 * child-manager slots, the three per-child GX light blocks and the shared
 * light object/scale the LOD light pass reloads every frame.
 */
class LODG3dMgr {
public:
    LODG3dMgr() {
        mGroup = 0;
        for (int i = 0; i < 16; i++) mChildren[i].mBlock = 0;
        for (int i = 0; i < 16; i++) mSlots[i].mObject = 0;
    }

    // Tear down the g3d slots and unlink the child elements from `sub`.
    void teardownSubEntries(LODMemMan* sub);
    void destroyAllG3dObjects();
    void notifyG3dManager(CScn* scene);
    void initSceneGroup(nw4r::g3d::ResFileData* resFile, CScn* scene);
    void resetChildMasks();
    void resetLightColor();
    void setLightScale(s16 value);
    void initLightScales();
    void reloadChildGxLights(int childIdx);
    void registerChildSlot(CLight* light, const f32 mtx[3][4], int index);

    // Model/resource slot binding (LODManager.cpp).
    int bindResMdl(CScn* scene, u32 mdlIdx, u32 elem, const LODElemDesc* desc);
    s32 acquireResFileSlot(LODMemMan* pool, s32 id, s32* out);
    int bindModelToSlot(CScn* scene, nw4r::g3d::ResFile* resFile, u32 id,
                        int mdlIdx, const LODElemDesc* desc);

    /* 0x000 */ nw4r::g3d::ScnGroup* mGroup;   // scene group holding the objects
    /* 0x004 */ nw4r::g3d::ResFile mResFile;   // bound g3d resource file
    /* 0x008 */ LODChildEntry mChildren[16];   // 0x008..0x0C8
    /* 0x0C8 */ LODG3dSlot mSlots[16];         // 0x0C8..0x188
    /* 0x188 */ LODChildLight mChildLights[3]; // 0x188..0x92C
    /* 0x92C */ GXLightObj mLight;             // shared light object
    /* 0x96C */ f32 mLightScale;               // base light scale
    /* 0x970 */ f32 mStoredLightScale;         // scale of the last reload
    /* 0x974 */ s32 mLastChildIdx;             // child bound to the light
};

/**
 * Draws the elements of a map LOD file. CTaskLOD holds one, and makes another
 * one while an event shows its own map. (name-guess, and all member names)
 */
class LODManager {
public:
    // name-guess: mFlags
    enum Flag {
        FLAG_ENABLED = 0x1,
        FLAG_DRAW = 0x2,
        FLAG_READY = 0x4,              // the file is set up
        FLAG_PAUSED = 0x8,
        FLAG_NO_SWING = 0x10,          // only read
        FLAG_NO_HIDDEN_TEST = 0x20,    // no test against the collision; only read
        FLAG_RED_ONLY = 0x40,          // draws red in all colour channels
        FLAG_UPDATED = 0x80,           // updateLodTick has run
        FLAG_LOOK = 0x100,             // an alternative look is shown
        FLAG_FADE_IN = 0x200,          // fadeElements
        FLAG_FADE_OUT = 0x400,
        FLAG_PALETTE_MODEL = 0x800,    // has mPaletteModel
        FLAG_TEX_NAMES_FOUND = 0x1000,
        FLAG_TEX_NAMES = 0x2000,       // the file has texture names
        FLAG_CLOSED = 0x8000,          // the models are destroyed after another frame
        FLAG_DESTROY_MODELS = 0x10000
    };

    // name-guess: mDrawFlags
    enum DrawFlag {
        DRAW_ANY = 0x1,
        DRAW_OPAQUE = 0x2,       // draw chains in use
        DRAW_TRANSLUCENT = 0x4,
        DRAW_BLOOM = 0x8,
        DRAW_HIDDEN_TEST = 0x10  // test against the collision
    };

    LODManager();
    ~LODManager();

    void initElementBuffers(u32 handle, u32 size);

    void rebuildFromSharedBuffer(LODFileHeader* file);
    bool resetAndReload(LODFileHeader* file, CScn* scene);
    void resetFrameFields();
    void clearManagers();
    void teardownG3dObjects(int forgetFile);
    void updateLodTick();
    void updateLodLayersForView(const nw4r::math::MTX34* viewMtx, f32 scale);
    void updateSubViewFrame(const nw4r::math::MTX34* viewMtx, int opaque);
    void setRunning(int running);
    void attachSceneObjects(CScnItem* item);
    void setLodScaleAndRefresh(float scale);
    void setTime(u32 hour, u32 minute, u32 second);
    void showElements(int id);
    void hideElements(int id);
    void setElementsVisible(int id, int flag);
    bool isElementVisible(int id);
    void setElementAlpha(int id, f32 value);
    void fadeElements(f32 val, int id, int flag);
    void setElementLoop(int id, int flag);
    void setElementFrame(int id, f32 value);
    void setElementLastFrame(int id);
    f32 getElementFrame(int id);
    void setElementPlaying(int id, int flag);
    void setElementReverse(int id, int flag);
    void setElementGroup(int id, int value);
    u16 getElementGroup(int id);
    void setElementEndFrame(int id, f32 value);
    f32 getElementEndFrame(int id);
    void updateElement(int id);
    void setPlaySpeed(float speed);
    float getPlaySpeed();
    void configureFadeMode(int mode, int value, f32 fadeTime);
    void setVariation(int type);
    void updateViewLayers(LODBoxElem* boxes);
    void updateBoxElement(LODBoxElem* box);
    void linkBoxElements(u16 count, const LODTypedElem* list);
    void updateElementsByDesc();
    void refreshPaletteBinding();
    void unlinkElement(LODElem* elem);
    void linkElementToChains(LODElem* elem, u16 id, const ml::CVec3* v);
    void rebuildElementChains(int count);
    void updateElementAnim(LODElem* elem);
    void updateAnimElements();
    void bindLodChildren(const nw4r::math::MTX34* viewMtx);
    void handleViewUpdate(int param);
    static void dispatchViewUpdate(nw4r::g3d::ScnProc* proc, bool opa);

public:
    /* 0x000 */ nw4r::g3d::ResFile mResFile;  // textures of the file
    /* 0x004 */ LODElem* mElems;
    /* 0x008 */ LODElem** mTypeChains;               // per type and draw chain: first and last element
    /* 0x00C */ LODAnimElem* mAnims;  // in the order of mAnimDescs
    /* 0x010 */ LODElem* mActiveHead;  // elements that are animated
    /* 0x014 */ LODElem* mActiveTail;
    /* 0x018 */ s32 mElemCount;
    /* 0x01C */ CScn* mScene;
    /* 0x020 */ ml::CVec3 mViewPos;  // camera position
    /* 0x02C */ ml::CVec3 mViewDir;  // camera direction
    /* 0x038 */ f32 mViewDirInvLenSq;  // 1 / (length of mViewDir)^2
    /* 0x03C */ LODElem* mHeadClr[3];  // draw chains of the elements of the file
    /* 0x048 */ LODElem* mHeadSet[3];  // draw chains of the elements in blocks
    /* 0x054 */ LODElem* mShrinkElems[2];  // elements that fade (fadeElements)
    /* 0x05C */ LODFileHeader* mFile;
    /* 0x060 */ LODBoxElem* mBoxes;
    /* 0x064 */ u32* mSeenBits;  // elements already handled in this view
    /* 0x068 */ u32 mDrawFlags;  // DrawFlag
    /* 0x06C */ u32 mFlags;  // Flag
    /* 0x070 */ u32 mTypeFlags;  // flags of all types in view
    /* 0x074 */ f32 mConeSlope;  // view cone
    /* 0x078 */ f32 mConeRadiusScale;
    /* 0x07C */ f32 mPlaySpeed;  // play speed
    /* 0x080 */ f32 mFrameStep;  // frames to advance
    /* 0x084 */ f32 mFadeSpeed;  // of mChannels
    /* 0x088 */ f32 mShrinkFrame;  // frames of the fade so far
    /* 0x08C */ f32 mShrinkFrames;  // length of the fade
    /* 0x090 */ LODElemDesc* mElemDescs;
    /* 0x094 */ LODTypeDesc* mTypes;
    /* 0x098 */ LODColiRecord* mColiRecords;
    /* 0x09C */ LODAnimDesc* mAnimDescs;
    /* 0x0A0 */ u16* mAnimIndices;              // LODAnimElem of each element
    /* 0x0A4 */ s32 mAnimDescCount;
    /* 0x0A8 */ nw4r::g3d::ScnProc* mOpaProc;
    /* 0x0AC */ nw4r::g3d::ScnProc* mXluProc;
    /* 0x0B0 */ nw4r::g3d::ResTexPlttInfo* mTexPlttInfos;  // per name of LODTexNameGroup
    /* 0x0B4 */ CScnItem* mPaletteModel;             // model item whose palette is bound (attachSceneObjects)
    /* 0x0B8 */ u16 mHour;  // time of day
    /* 0x0BA */ u16 mMinute;
    /* 0x0BC */ u16 mSecond;
    /* 0x0BE */ s16 mFadeMode;  // channel that is faded in
    /* 0x0C0 */ f32 mChannels[3];  // alternative looks of the map (0..1)
    /* 0x0CC */ LODG3dMgr mG3dMgr;
    /* 0x0A44 */ LOD::LODMemMan mMemMan;
    /* 0x0ABC */ LOD::LODSwing mSubObject;  // swinging and wandering points
    /* 0x1CDC */ f32 mColiLeadFrames;  // frames the collision is ahead of the drawing
};

} // namespace LOD
