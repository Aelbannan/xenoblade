#pragma once

#include <types.h>
#include "kyoshin/cf/CfGimmick.hpp"
class CView;
#include "monolib/coli/CColiNode.hpp"
#include "kyoshin/cf/object/CfObjectEff.hpp"  // real type of mEffectObj
#include "kyoshin/cf/CfGameManagerData.hpp"

namespace cf {

// Closed area (size 0x1FC): while the story is between S_FLG_MIN and S_FLG_MAX and, if popID1..4 are given, one
// of these enemy groups is alive, its border cannot be crossed. subA is the border, subB a second one that shrinks onto
// it while the camera is outside; an effect shows the area once the player is in it. rectype 0x10: popID2 appears after popID1. mMsgId is posted when the player runs into it.
class CfGimmickLock : public CfGimmick {
public:
    CfGimmickLock(int row);
    virtual ~CfGimmickLock();
    virtual void CfGimmick_Update();                // +0x10
    virtual void CfGimmick_UpdateColliderMatrix();  // +0x20 (geometry rebuild)
    void Refresh();
    void Activate();
    void MarkSlots(int flag);
    inline void placeRegion(CColiNode* node);
    inline void releaseInnerRegion();
    inline void releaseOuterRegion();
    inline void unbind();

    /* 0x84 */ u16 mPopIds[4];  // popID1..4: enemy groups
    /* 0x8C */ CColiNode subA;
    /* 0x140 */ CColiNode subB;
    /* 0x1F4 */ f32 mOuterScale; // name-guess: size of subB relative to the area, 2 to 1
    /* 0x1F8 */ s16 mMsgTimer;   // name-guess: frames until mMsgId may be posted again
    void clearBinding();
    int dispatchState(void* target);
};

} // namespace cf

void CfGimmick_SetLockActive();


// Small-data constants / globals.
#include "kyoshin/cf/CfObjectEnumList.hpp"  // owning header for sEneColiProbe
#include "kyoshin/cf/CfBdat.hpp"  // cf::CfBdat::spCurFieldLockFileData
extern const void* sGimmickLockIdColumns[2];      // sda21 pointer table (first word is lock-id column name buffer)
extern CView* gmCurrentView;    // current scene view
extern u32 gGimmickPartyFlags;
