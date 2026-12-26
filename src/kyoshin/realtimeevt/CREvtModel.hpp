#pragma once

// Base of the models of an event (kind 3): cf::CREvtModelMap, cf::CREvtModelObj and cf::CREvtModelPc. Two of its
// virtuals are defined in CTaskREvtSequence.cpp.

#include <types.h>
#include "kyoshin/realtimeevt/CREvtObj.hpp"
#include "kyoshin/realtimeevt/CREvtRecord.hpp"

class CScnItemAnim;
class CScnItemModel;
namespace nw4r {
namespace g3d {
struct ResFileData;
}
} // namespace nw4r::g3d

// Model record of the realtime-event sequence (the type-3 table at
// CTaskREvtSequence::mModelParams). CREvtModel::create picks the model class
// from mKind and keeps the record in mParam.
struct CREvtModelParam : CREvtRecord {
    /* 0x08 */ u8 pad_08[0x0C - 0x08];
    /* 0x0C */ u32 mNameId;           // matched against EvtSeqEffectBind::mNameId
    /* 0x10 */ char mName[0x10];      // model name ("ma.." = map model)
    /* 0x20 */ u32 mResId;            // packed resource token (unpackToken)
    /* 0x24 */ u8 pad_24[0x28 - 0x24];
    /* 0x28 */ u32 mKind;             // Kind
    /* 0x2C */ u8 pad_2C[0x30 - 0x2C];
    /* 0x30 */ u32 mLoadStep;         // name-guess: step the model has to be loaded for (sorts the load order)
    /* 0x34 */ u32 mLastStep;         // name-guess: the model is released after this step (-1: never)
    /* 0x38 */ u16 mReloadSteps[8];   // high byte: step in which it is unloaded, low byte: step it is loaded again for
    /* 0x48 */ char mOutfitEvent[0x10];    // name-guess: the recorded event whose outfits it wears, "vs..."
    /* 0x58 */ u32 mFlags;
    // name-guess: when the effect of a weapon starts (mFrame > 0, mValue: frames of it to skip) and ends (mFrame < 0,
    // mValue != 0: it fades).
    /* 0x5C */ struct { s16 mFrame; s16 mValue; } mEffectTimes[4];
    /* 0x6C */ u16 mToggleFrame[4];

    // name-guess: after the directories the files are in.
    enum Kind {
        KIND_MAP = 1,
        KIND_PC = 2,
        KIND_NPC = 3,
        KIND_ENE = 4,
        KIND_WEAPON = 5,
        KIND_OBJ = 6
    };

    enum Flags {
        FLAG_TAIL_ALLOC = 1, // its files go to the end of the heap
        FLAG_SCENE_HEAP = 2, // its files go into the heap of the scene first
        FLAG_LATE_DRAW = 4, // name-guess: load priority 8, not 7
        FLAG_NO_CULLING = 8,
        FLAG_NOT_AHEAD = 0x10, // name-guess: loaded in the step before its own, never earlier (isLoadDue)
        FLAG_MEM1 = 0x20, // its files go into MEM1 first
        FLAG_EXTERNAL_PACK = 0x40,
        FLAG_NOT_IN_NEW_GAME_PLUS = 0x80, // name-guess
        FLAG_HIDE_CORE = 0x100, // name-guess: hides the node "core"
        FLAG_ALWAYS_DUE = 0x200, // name-guess: loaded in any step (isLoadDue)
        FLAG_EYES_OFF = 0x400 // name-guess: the textures of the eyes are left alone
    };
};

namespace cf {

class CTaskREvtSequence;

class CREvtModel : public CREvtObj {
public:
    CREvtModel(CREvtModelParam* pData, int kind);
    virtual ~CREvtModel();
    // The names of the new slots are guesses, like those of CREvtObj.
    virtual void start();                // reset the leaf pose of mModel
    virtual void releasePrevAnim();
    virtual CScnItemModel* getModel();   // returns mModel (CTaskREvtSequence.cpp)
    virtual bool isReady();               // FLAG_READY
    virtual bool isLoaded();              // FLAG_LOADED
    virtual void updateFrame();
    virtual int getLoadFileCount();      // returns 0; never called
    virtual void load();                 // empty (CTaskREvtSequence.cpp)
    virtual void setMono(int mono);
    virtual void setEventData(nw4r::g3d::ResFileData* pData, const EvtSeqModelBind* pBind);
    virtual void setModelVisible(u32 visible);  // empty
    virtual int reset();            // unload() once (FLAG_RESET)
    virtual void unload();

    const char* getName();
    bool isNotLoadedAhead(); // CREvtModelParam::FLAG_NOT_AHEAD
    void setupShadow(CScnItemModel* pModel);
    // Hides the nodes of the texts "HidePT" of the animation, or shows them again.
    void applyHideParts(CScnItemAnim* anim, CScnItemModel* pModel, int visible);
    // Defined in CTaskREvtSequence.cpp.
    int releaseAfterLastStep();
    void insertIntoModelList();
    bool isLoadDue(s32* out);
    int claimStep(CTaskREvtSequence* seq, u32 step, s32* out);

    static CREvtModel* create(CREvtModelParam* pData);
    bool isFlag(u32 f) const { return (mFlags & f) != 0; }
    void setFlag(u32 f) { mFlags |= f; }
    void clrFlag(u32 f) { mFlags &= ~f; }

    // name-guess: the class of the model.
    enum ModelClass {
        MODEL_MAP = 1, // CREvtModelMap
        MODEL_PC = 2, // CREvtModelPc
        MODEL_OBJ = 3 // CREvtModelObj
    };

    // name-guess: bits of mFlags.
    enum StateFlag {
        FLAG_LOADED = 0x1,
        FLAG_FILES_ASKED = 0x2, // its files are read, not found in what is loaded
        FLAG_FILE_MISSING = 0x4, // a file is not there or could not be read
        FLAG_READY = 0x10,
        FLAG_WAITS = 0x20, // for its load step; never tested
        FLAG_LOAD_STARTED = 0x40,
        FLAG_RESET = 0x80,
        FLAG_UNLOADED = 0x100, // until the next load
        FLAG_WAITS_FOR_OTHER = 0x200, // another object reads the same file
        FLAG_INDOOR = 0x400, // turned round at each step of mParam->mToggleFrame
        FLAG_MODEL_MADE = 0x800
    };

    /* 0x14 */ s32 mModelKind;            // ModelClass
    /* 0x18 */ u32 mFlags;              // a StateFlag set
    /* 0x1C */ CREvtModelParam* mParam;  // sequence model record
    /* 0x20 */ CScnItemModel* mModel;
    /* 0x24 */ CScnItemAnim* mAnim;             // current animation
    /* 0x28 */ CScnItemAnim* mPrevAnim;            // previous animation
    /* 0x2C */ s32 mMonochrome;              // curves "Monochrome" and "MonoRGB" of the animation
    /* 0x30 */ s32 mMonoRgb;
    /* 0x34 */ int mToggleIndex;             // next entry of mParam->mToggleFrame
};

} // namespace cf

using cf::CREvtModel;
