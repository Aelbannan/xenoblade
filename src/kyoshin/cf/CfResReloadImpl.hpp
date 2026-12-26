#pragma once

#include "monolib/coli/CColiNode.hpp"
#include "kyoshin/cf/CfWeather.hpp"
#include "kyoshin/cf/object/CfObjectModel.hpp"
#include "kyoshin/cf/CfBdat.hpp"
#include "kyoshin/menu/MenuSnd.hpp"

#include <types.h>
#include "monolib/math/CVec3.hpp"
#include "kyoshin/plugin/ocBdat.hpp"
#include "kyoshin/cf/CfGameManagerData.hpp"
#include "monolib/math/FloatUtils.hpp"
#include "monolib/util/flagword.hpp"
#include "kyoshin/cf/CfSoundMan.hpp"
#include "kyoshin/cf/CfRes.hpp"
#include "kyoshin/cf/CfResImpl.hpp"
#include "kyoshin/cf/CfObjectManagerApi.hpp"

#include <nw4r/snd/snd_BasicSound.h>

namespace cf { class IResInfo; }
class CScnItemAnim;
namespace cf { class CfObjectModel; }

namespace cf {

// Resource driver of an enemy.
class CfResReloadImpl : public CfResImpl {
public:
    // name-guess: values of mState, rows of the table that update() runs.
    enum State {
        STATE_REQUEST = 0,
        STATE_LOAD_MODEL = 1,
        STATE_HOLD = 2, // an enemy waits for mHoldTime
        STATE_READY = 3,
        STATE_COUNT = 4
    };

    CfResReloadImpl(CfObjectMove* parent);

    virtual ~CfResReloadImpl();                                                     // 0x08
    virtual void update();                                                      // 0x0C
    virtual void countEntryUsers();                                             // 0x10
    virtual bool isReady() const;                                                // 0x14
    virtual bool isModelLoaded() const;                                          // 0x18
    virtual void setupModel();                                                  // 0x1C
    virtual int getObjectTypeMask();                                            // 0x20
    virtual void release();                                                     // 0x28
    virtual void forceReload();                                                 // 0x2C
    virtual void setResId(int index, u32 value);                                // 0x30
    virtual u32 getResId(int index);                                            // 0x34
    virtual int requestModel(u32 id);                                           // 0x48
    virtual int requestMotion(int id);                                          // 0x4C
    virtual void playSound(int soundId, int relayId, int priority, f32 volume, f32 maxVolume); // 0x54
    virtual void stopSound(int soundId, int fade);                              // 0x58
    virtual void pauseSound(int soundId, bool pause, int fade);                 // 0x5C
    virtual int getSoundRecord() const;                                         // 0x60
    virtual int vfunc64();                                                      // 0x64
    virtual int getSizeUnits();                                                 // 0x68

    // State handlers run by update.
    void runReloadDrive();
    void advanceReload();
    void tickReloadState();
    void resetReloadIfFlagged();

    // Attribute of the file that is being loaded, or -1.
    inline int resolveReloadAttrId() const;


    /* 0x14 */ u32 mResIds[2];   // resource tokens: 1 = the archive with model and motion
    /* 0x1C */ s16 mReloadDelay; // frames until the archive is requested
    /* 0x1E */ u8 mHoldTime;     // name-guess: ticks an enemy is held still after the load
    /* 0x1F */ u8 mSizeUnits;    // archive size in units of 0xBD000 bytes, 0 = not known yet
};






} // namespace cf

// State functions, indexed by mState (CfResReloadImpl::update).
typedef void (cf::CfResReloadImpl::*CfResReloadImplPMF)();

namespace cf { class CfObjectMove; }

// Imports used by advanceReload (defined in CfTFile.cpp / CfRes.cpp /
// CfGameManager.cpp / object/CfObjectModel.cpp).

namespace cf { class CfObjectModel; } class CScnItemModelNw4r;
#include "kyoshin/cf/CMcaFile.hpp"
class CScn;
void CfRes_stub_63990();
// startAct is owned by kyoshin/cf/object/CfObjectMove.hpp.


#include "kyoshin/CtrlWork.hpp"
