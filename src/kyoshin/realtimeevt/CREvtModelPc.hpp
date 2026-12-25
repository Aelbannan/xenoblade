#pragma once

#include <types.h>
#include "kyoshin/realtimeevt/CREvtModel.hpp"
#include "monolib/work/IWorkEvent.hpp"
#include "monolib/device/CFileHandle.hpp"
#include "monolib/device/CDeviceFile.hpp"
#include "monolib/work/CEventFile.hpp"

class CScnItemModel;

namespace cf {

// Character of an event (kind 2, 0xB4 bytes). IWorkEvent is a private base (0x38). It has six files (0 = model, 1 to 4
// = parts, 5 = optional), each with its resource token, the pending request, the data and the state (1 = in the arena,
// 2 = in the archive heap, 3 = streamed into MEM2).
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
    nw4r::g3d::ResFileData* getPartFile(u32 part, int* type);
    // Run gate over the sequence's pc models (CTaskREvtSequence.cpp).
    int checkRunGate();

    /* 0x3C */ u32 mResIds[6];       // packed resource tokens
    /* 0x54 */ CFileHandle* mFileReq[6];
    /* 0x6C */ nw4r::g3d::ResFileData* mFileData[6];  // models of the parts
    /* 0x84 */ s32 mStatus[6];
    /* 0x9C */ u8 _pad9C[0xA8 - 0x9C];  // never accessed by this TU
    /* 0xA8 */ f32 mSpeed;
    /* 0xAC */ u8 mLoaded;
    /* 0xB0 */ s32 mLoadStep;        // step isLoadDue reported
};

} // namespace cf

using cf::CREvtModelPc;
