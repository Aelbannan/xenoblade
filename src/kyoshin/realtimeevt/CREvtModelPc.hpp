#pragma once

#include <types.h>
#include "kyoshin/realtimeevt/CREvtModel.hpp"
#include "monolib/work/IWorkEvent.hpp"
#include "monolib/device/CFileHandle.hpp"
#include "monolib/device/CDeviceFile.hpp"
#include "monolib/work/CEventFile.hpp"

class CScnItemModel;

namespace cf {

// realtime-event party-character model (kind 2, 0xB4
// bytes). Bases (retail vtable 0x805321F0 + RTTI base list): public
// cf::CREvtModel at 0x00, private IWorkEvent at 0x38. OnFileEvent overrides
// only the IWorkEvent slot, so MWCC appends its direct entry after the
// IWorkEvent vtable (the secondary slot holds the @56@ thunk).
//
// Six file slots (0 = model, 1-4 = parts, 5 = optional extra): packed
// resource token, pending read request, loaded data and load status
// (1 = arena, 2 = archive heap, 3 = streamed MEM2).
class CREvtModelPc : public CREvtModel, IWorkEvent {
public:
    CREvtModelPc(CREvtModelParam* pData);
    virtual ~CREvtModelPc();
    virtual CScnItemModel* getModel();
    virtual int isLoaded();
    virtual bool isBusy();
    virtual int getLoadFileCount();
    virtual void load();
    virtual void setEventData(nw4r::g3d::ResFileData* pData, const EvtSeqModelBind* pBind);
    virtual int reset();
    virtual void unload();
    virtual bool OnFileEvent(CEventFile* pEvent);

    // mCallback states (installed as ptmf constants).
    void stepProbe();
    void stepLoad();
    void stepSetup();
    void stepUpdate();

    void createModel();
    // Run gate over the sequence's pc models (CTaskREvtSequence.cpp).
    int checkRunGate();

    /* 0x3C */ u32 mResIds[6];       // packed resource tokens
    /* 0x54 */ CFileHandle* mFileReq[6];
    /* 0x6C */ void* mFileData[6];
    /* 0x84 */ s32 mStatus[6];
    /* 0x9C */ u8 _pad9C[0xA8 - 0x9C];  // never accessed by this TU
    /* 0xA8 */ f32 mSpeed;
    /* 0xAC */ u8 mLoaded;
    /* 0xB0 */ s32 mLoadStep;        // step isLoadDue reported
};

} // namespace cf

using cf::CREvtModelPc;
