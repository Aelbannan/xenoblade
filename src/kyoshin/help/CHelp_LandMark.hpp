#pragma once

#include <types.h>
#include "kyoshin/help/CHelp.hpp"
#include "kyoshin/cf/IFlagEvent.hpp"
#include "kyoshin/cf/CtrlRemoteApi.hpp" // unified with CChain.hpp/CSuddenCommu.hpp/CPassiveSkill.hpp

namespace cf {

// A landmark was found. IFlagEvent is a private base: it is not in the RTTI base list.
class CHelp_LandMark : public CHelp, IFlagEvent {
public:
    CHelp_LandMark(u32 seenFlag, u32 tutorialId, s32 landmarkId);
    virtual ~CHelp_LandMark();

    virtual void reset();
    virtual bool isTriggered();
    virtual void FlagEvent1(int id, int value, int oldValue);

    s32 mLandmarkId; // +0x10 name-guess: offset of the landmark flag event id from 0x20C8
    s32 mTimer;      // +0x14
    u32 mSavedFlags; // +0x18
};

} // namespace cf
