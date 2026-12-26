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
    virtual bool isReady();           // waiting in stepProbe / stepUpdate
    virtual bool isLoaded();          // flags 0x1 and 0x40 both set
    virtual bool isBusy();           // walk slot reached while loading
    virtual int getLoadFileCount();  // returns 1
    virtual void load();             // clears flag 0x20
    virtual void setEventData(nw4r::g3d::ResFileData* pData, const EvtSeqModelBind* pBind);
    virtual int reset();
    virtual void unload();
    virtual bool OnFileEvent(CEventFile* pEvent);
    virtual void OnScheduleDelete(CSchedule* pSchedule);

    // mCallback states (non-virtual, installed as ptmf constants)
    void stepProbe();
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

    // IWorkEvent at 0x38, CScheduleChild at 0x3C
    /* 0x40 */ CFileHandle* mFileHandle;
    /* 0x44 */ s32 mFileState;       // FileMemory
    /* 0x48 */ u8* mAllocData;
    /* 0x4C */ s32 mRefCount;        // users borrowing mAllocData
    /* 0x50 */ s32 mModelType;       // 1 arc, 2 chr, 3 ?
    /* 0x54 */ CREvtModelObj* mRefOwner; // model whose mAllocData we borrow
    /* 0x58 */ s32 mFileId;          // -1 = none
    /* 0x5C */ u32 mResId;
    /* 0x60 */ u32 mCoupledResId;
    /* 0x64 */ u8 mIsArchive;        // name-guess: the model is in a "KYP" archive
    /* 0x68 */ u8* mExtractData;
    /* 0x6C */ CFileHandle* mFileHandle2;
    /* 0x70 */ nw4r::g3d::ResFileData* mAllocData2;
    /* 0x74 */ s32 mLoadStep;        // step isLoadDue reported
    /* 0x78 */ void* mAllocData3;
    /* 0x7C */ CSchedule* mSchedule;  // cleared by OnScheduleDelete
    /* 0x80 */ u32 mWeaponEffectNo;  // name-guess: effect of a party member's weapon model, 0 = none
    /* 0x84 */ s32 mWeaponEffectState;
};

} // namespace cf

using cf::CREvtModelObj;
