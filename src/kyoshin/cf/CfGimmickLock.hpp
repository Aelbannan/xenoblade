#pragma once

#include <types.h>
#include "kyoshin/cf/CfGimmick.hpp"
class CView;
#include "monolib/coli/CColiNode.hpp"
#include "kyoshin/cf/object/CfObjectEff.hpp"  // real type of mEffectObj
#include "kyoshin/cf/CfGameManagerData.hpp"

namespace cf {

// Closed area (size 0x1FC): while the story is between S_FLG_MIN and S_FLG_MAX and, if popID1..4 are given, one
// of these enemy groups is alive, its border cannot be crossed. mInnerNode is the border, mOuterNode a second one that
// shrinks onto it while the camera is outside; an effect shows the area once the player is in it. mMsgId is posted when
// the player runs into it.
class CfGimmickLock : public CfGimmick {
public:
    CfGimmickLock(int row);
    virtual ~CfGimmickLock();
    virtual void update();                // +0x10
    virtual void updateColliderMatrix();  // +0x20 (geometry rebuild)
    // name-guess: bits of mStateFlags, named after their use.
    enum StateFlag {
        FLAG_INNER_ADDED = 0x1, // mInnerNode is in the collision manager
        FLAG_SHOWN = 0x2, // the player is in it and its effect plays
        FLAG_MESSAGE = 0x4, // a message of this gimmick is on screen
        FLAG_TOUCHES_BORDER = 0x8,
        FLAG_HAS_GROUPS = 0x10,
        FLAG_GROUP1_MARKED = 0x20, // the enemies of popID1 have ACTOR_FLAG_OF_LOCK
        FLAG_GROUP2_MARKED = 0x40,
        FLAG_GROUP3_MARKED = 0x80,
        FLAG_GROUP4_MARKED = 0x100,
        FLAG_GROUPS_ALL = 0x1E0,
        FLAG_WAVE1_SEEN = 0x200,
        FLAG_WAVE2_SEEN = 0x400,
        FLAG_CAMERA_INSIDE = 0x800,
        FLAG_OUTER_ADDED = 0x1000 // mOuterNode is in the collision manager
    };

    // name-guess: bits of mRectype; RECT_SET means that enemy groups are given.
    enum LockRectypeFlag {
        RECT_ONCE_INSIDE = 0x1, // closes only once the player is in it
        RECT_KEEPS_IN = 0x4, // the border holds what is inside, no message
        RECT_TWO_WAVES = 0x10 // popID2 appears after popID1
    };

    void closeArea();
    void showArea();
    void markEnemies(int isLocked);
    inline void placeRegion(CColiNode* node);
    inline void releaseInnerRegion();
    inline void releaseOuterRegion();
    inline void hideAreaEffect();

    /* 0x84 */ u16 mPopIds[4];  // popID1..4: enemy groups
    /* 0x8C */ CColiNode mInnerNode;
    /* 0x140 */ CColiNode mOuterNode;
    /* 0x1F4 */ f32 mOuterScale; // name-guess: size of mOuterNode relative to the area, 2 to 1
    /* 0x1F8 */ s16 mMsgTimer;   // name-guess: frames until mMsgId may be posted again
    void hideArea();
    bool isInActiveArea(const ml::CVec3* target);
};

} // namespace cf


// Small-data constants / globals.
#include "kyoshin/cf/CfObjectEnumList.hpp"  // owning header for sColiManager
#include "kyoshin/cf/CfBdat.hpp"  // cf::CfBdat::spCurFieldLockFileData
extern char* sGimmickLockIdColumns[2];      // sda21 pointer table (first word is lock-id column name buffer)
