#pragma once

#include <types.h>
#include "monolib/work/IWorkEvent.hpp"
#include "kyoshin/realtimeevt/CREvtModel.hpp"
#include "monolib/core/CSchedule.hpp"
#include "monolib/device/CFileHandle.hpp"
#include "monolib/device/CDeviceFile.hpp"
#include "monolib/work/CEventFile.hpp"

namespace cf {

// cf::CREvtModelObj - realtime-event object model (kind 3, 0x88 bytes).
// Bases (retail vtable 0x80531FA0 + RTTI base list): public cf::CREvtModel
// at 0x00, private IWorkEvent at 0x38, private CScheduleChild at 0x3C (the
// object registers itself with AttachChild). OnFileEvent and
// OnScheduleDelete override secondary-base slots only, so MWCC appends their
// direct entries after the secondary vtables.
class CREvtModelObj : public CREvtModel, IWorkEvent, CScheduleChild {
public:
    CREvtModelObj(CREvtModelParam* pData);
    virtual ~CREvtModelObj();
    virtual int isReady();           // waiting in stepProbe / stepUpdate
    virtual int isLoaded();          // flags 0x1 and 0x40 both set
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
    void findPackModel(u8* data, u8*& model);
    // Same-name lookups over the sequence's model list (CTaskREvtSequence.cpp).
    CREvtModelObj* findSameName();
    int isSameNameBusy();

    // IWorkEvent at 0x38, CScheduleChild at 0x3C
    /* 0x40 */ CFileHandle* mFileHandle;
    /* 0x44 */ s32 mFileState;       // 0 none, 1 evt mem, 2 heap node, 3 file read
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
    /* 0x70 */ u8* mAllocData2;
    /* 0x74 */ s32 mLoadStep;        // step isLoadDue reported
    /* 0x78 */ void* mAllocData3;
    /* 0x7C */ CSchedule* mSchedule;  // cleared by OnScheduleDelete
    /* 0x80 */ u32 mWeaponEffectNo;  // name-guess: effect of a party member's weapon model, 0 = none
    /* 0x84 */ s32 mWeaponEffectState;
};

} // namespace cf

using cf::CREvtModelObj;
