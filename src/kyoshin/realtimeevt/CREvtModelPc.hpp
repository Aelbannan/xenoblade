#pragma once

#include <types.h>
#include "kyoshin/realtimeevt/CREvtModel.hpp"
#include "monolib/work/IWorkEvent.hpp"
#include "monolib/device/CFileHandle.hpp"
#include "monolib/device/CDeviceFile.hpp"
#include "monolib/work/CEventFile.hpp"

class CScnItemModel;

namespace cf {

// Character of an event (kind 2, 0xB4 bytes). IWorkEvent is a private base (0x38). It has six files, each with
// its resource token, the pending request, the data and its place (FileMemory): 0 is the head or the whole
// character, 1 to 4 are body, arms, waist and legs, which are attached to it, 5 is a model that is coupled to it.
class CREvtModelPc : public CREvtModel, IWorkEvent {
public:
    CREvtModelPc(CREvtModelParam* pData);
    virtual ~CREvtModelPc();
    virtual CScnItemModel* getModel();
    virtual bool isLoaded();
    virtual bool isBusy();
    virtual int getLoadFileCount();
    virtual void load();
    virtual void setEventData(nw4r::g3d::ResFileData* pData, const EvtSeqModelBind* pBind);
    virtual int reset();
    virtual void unload();
    virtual bool OnFileEvent(CEventFile* pEvent);

    // mCallback states (installed as ptmf constants).
    void stepWaitForLoad();
    void stepLoad();
    void stepSetup();
    void stepUpdate();

    // name-guess: where the file of a part is.
    enum FileMemory {
        FILE_MEM_NONE = 0,
        FILE_MEM_EVENT = 1, // CREvtMem
        FILE_MEM_PRELOAD = 2, // KyoshinHeap::allocPreload
        FILE_MEM_HEAP = 3
    };

    void createModel();
    nw4r::g3d::ResFileData* getPartFile(u32 file, int* resState);
    // In CTaskREvtSequence.cpp.
    int needsOwnFiles();

    /* 0x3C */ u32 mResIds[6];       // packed resource tokens
    /* 0x54 */ CFileHandle* mFileReq[6];
    /* 0x6C */ nw4r::g3d::ResFileData* mFileData[6];  // models of the parts
    /* 0x84 */ s32 mFileState[6];
    /* 0x9C */ u8 _pad9C[0xA8 - 0x9C];  // not used
    /* 0xA8 */ f32 mSpeed;
    /* 0xAC */ u8 mLoaded;
    /* 0xB0 */ s32 mLoadStep;        // step isLoadDue reported
};

} // namespace cf

using cf::CREvtModelPc;
