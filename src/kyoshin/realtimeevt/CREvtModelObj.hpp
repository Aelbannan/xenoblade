#pragma once

#include <types.h>
#include "monolib/work/IWorkEvent.hpp"
#include "kyoshin/realtimeevt/CREvtModel.hpp"
#include "monolib/core/CSchedule.hpp"
#include "monolib/device/CFileHandle.hpp"
#include "monolib/device/CDeviceFile.hpp"
#include "monolib/work/CEventFile.hpp"

namespace cf {

// Object of an event (kind 3, 0x88 bytes). Private bases: IWorkEvent (0x38) and CScheduleChild (0x3C), with which it
// registers itself with an effect.
class CREvtModelObj : public CREvtModel, IWorkEvent, CScheduleChild {
public:
    CREvtModelObj(CREvtModelParam* pData);
    virtual ~CREvtModelObj();
    virtual bool isReady();           // waiting in stepWaitForLoad / stepUpdate
    virtual bool isLoaded();          // FLAG_LOADED and FLAG_LOAD_STARTED
    virtual bool isBusy();           // still loading in the step it is for
    virtual int getLoadFileCount();  // returns 1
    virtual void load();             // clears FLAG_WAITS
    virtual void setEventData(nw4r::g3d::ResFileData* pData, const EvtSeqModelBind* pBind);
    virtual int reset();
    virtual void unload();
    virtual bool OnFileEvent(CEventFile* pEvent);
    virtual void OnScheduleDelete(CSchedule* pSchedule);

    // mCallback states (non-virtual, installed as ptmf constants)
    void stepWaitForLoad();
    void stepLoad();
    void stepSetup();
    void stepUpdate();
    void updateWeaponEffect();
    void freeFile();
    void freeCoupledFile();
    void retireEffect();
    void setupModel();
    void findPackModel(u8* data, u8*& model);
    // Same-name lookups over the sequence's model list (CTaskREvtSequence.cpp).
    CREvtModelObj* findSameName();
    bool isSameNameBusy();

    // name-guess: where the file of the model is.
    enum FileMemory {
        FILE_MEM_NONE = 0,
        FILE_MEM_EVENT = 1, // CREvtMem
        FILE_MEM_PRELOAD = 2, // KyoshinHeap::allocPreload
        FILE_MEM_HEAP = 3
    };

    // name-guess: the light of the model, for CScnItemModel::setFixedLight.
    enum LightType {
        LIGHT_UNSET = 0, // counts as LIGHT_CHARACTER
        LIGHT_CHARACTER = 1,
        LIGHT_ENEMY = 2,
        LIGHT_OBJECT = 3
    };

    // name-guess: the effect of the weapon.
    enum EffectState {
        EFFECT_NONE = 0,
        EFFECT_ON = 1,
        EFFECT_ENDED = 2
    };

    // IWorkEvent at 0x38, CScheduleChild at 0x3C
    /* 0x40 */ CFileHandle* mFile;
    /* 0x44 */ s32 mFileState;       // FileMemory
    /* 0x48 */ u8* mFileData;
    /* 0x4C */ s32 mFileUsers;        // models that borrow mFileData
    /* 0x50 */ s32 mLightType;       // LightType
    /* 0x54 */ CREvtModelObj* mFileOwner; // model whose mFileData we borrow
    /* 0x58 */ s32 mFileSize;          // set, but never read
    /* 0x5C */ u32 mResId;
    /* 0x60 */ u32 mCoupledResId;
    /* 0x64 */ u8 mIsArchive;        // name-guess: the model is in a "KYP" archive
    /* 0x68 */ u8* mModelData;
    /* 0x6C */ CFileHandle* mCoupledFile;
    /* 0x70 */ nw4r::g3d::ResFileData* mCoupledData;
    /* 0x74 */ s32 mLoadStep;        // step isLoadDue reported
    /* 0x78 */ void* mPreloadData;
    /* 0x7C */ CSchedule* mSchedule;  // cleared by OnScheduleDelete
    /* 0x80 */ u32 mWeaponEffectNo;  // name-guess: effect of a party member's weapon model, 0 = none
    /* 0x84 */ s32 mWeaponEffectState; // EffectState
};

} // namespace cf

using cf::CREvtModelObj;
