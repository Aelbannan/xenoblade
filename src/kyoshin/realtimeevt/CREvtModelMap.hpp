#pragma once

#include <types.h>
#include "kyoshin/realtimeevt/CREvtModel.hpp"
#include "monolib/work/IWorkEvent.hpp"
#include "monolib/device/CFileHandle.hpp"
#include "monolib/device/CDeviceFile.hpp"
#include "monolib/work/CEventFile.hpp"
#include "monolib/util/FixStr.hpp"

class IScnEnvCtl;


#include "kyoshin/realtimeevt/CREvtCamera.hpp"
#include "kyoshin/cf/CfGimmick.hpp"

namespace cf {

// realtime-event map model (kind 1, 0x1F0 bytes).
// Bases (from the retail vtable 0x80531D80 and RTTI base list): public
// cf::CREvtModel at 0x00, private IWorkEvent at 0x38 (private bases are not
// listed in MWCC's RTTI base list). OnFileEvent overrides only the
// IWorkEvent slot, so MWCC appends its direct entry after the IWorkEvent
// vtable (the secondary slot holds the @56@ thunk).
class CREvtModelMap : public CREvtModel, IWorkEvent {
public:
    CREvtModelMap(CREvtModelParam* pData);
    virtual ~CREvtModelMap();
    int isMapModel();
    virtual bool isBusy();
    virtual int reset();
    void stepProbe();
    void stepLoad();
    void stepSetup();
    void stepUpdate();
    virtual void setModelVisible(u32 visible);
    virtual void setMono(int mono);
    virtual int getLoadFileCount();
    virtual bool OnFileEvent(CEventFile* pEvent);

    // IWorkEvent subobject at 0x38
    /* 0x3C */ u8 mVisible;
    /* 0x3D */ u8 mIsFieldMap;             // name-guess: the model is the map the player is on
    /* 0x40 */ CFileHandle* mFileHandle1;   // .map
    /* 0x44 */ void* mFileData1;
    /* 0x48 */ CFileHandle* mFileHandle2;   // .lod
    /* 0x4C */ void* mFileData2;
    /* 0x50 */ ml::FixStr<64> mBasePath;    
    /* 0x94 */ CFileHandle* mFileHandle3;   // .lgt
    /* 0x98 */ void* mFileData3;
    /* 0x9C */ ml::FixStr<64> mPath2;       // only constructed in this TU
    /* 0xE0 */ IScnEnvCtl* mLightCtrl;  // env-light controller
    /* 0xE4 */ CScnItemModel* mMapModel;
    /* 0xE8 */ u8 mObjVisible[0x100];   // name-guess: map objects that were visible before the event
    /* 0x1E8 */ s32 mObjCount;
    /* 0x1EC */ s32 mLoadStep;

    // Hide and show the map, its objects and LOD while an event runs (CTaskREvtSequence);
    // no-ops when the field map takes part in the event itself.
    static void hideFieldMap();
    static void showFieldMap();

    static CREvtModelMap* sFieldMapModel;   // 0x806642B0
    static CREvtModelMap* sVisibleModel;   // 0x806642B4
};

} // namespace cf

using cf::CREvtModelMap;


