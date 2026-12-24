// kyoshin/cf/CtrlPad: cf::CtrlPad (CtrlPc.hpp), CtrlRemote with lock-on aiming.
// A file of its own: retail has its mask table and vtable before CtrlPc's vtable
// and the tables of CtrlRemote.cpp, its RTTI strings start an 8-byte group, and
// CtrlPc.cpp's constants start at the next 8-byte boundary after its one float.
#include "kyoshin/cf/CActParamAnimGame.hpp"
#include "kyoshin/code_800B06A4Api.hpp"
#include "kyoshin/cf/CfCamBase.hpp"
#include "kyoshin/cf/CfCamSymbols.hpp"
#include "kyoshin/cf/CfGameManager.hpp"
#include "kyoshin/cf/CBattleManager.hpp"
#include "kyoshin/cf/CtrlMoveBase.hpp"
#include "kyoshin/cf/object/CfObjectEff.hpp"
#include "kyoshin/harness_catalog.hpp"

#include "kyoshin/cf/CtrlPc.hpp"
#include "kyoshin/CMainMenu.hpp" // CMainMenu_GetInstancePtr
#include "kyoshin/cf/object/CfObject.hpp"
#include "kyoshin/cf/object/CfObjectPc.hpp"
#include "kyoshin/cf/object/CfObjectObj.hpp" // getCfObjectPc
#include "kyoshin/cf/object/CfObjectSelectorObj.hpp"
#include "kyoshin/cf/CArtsSet.hpp"
#include "kyoshin/cf/CPcEffect07.hpp"
#include "kyoshin/cfsys/CfObjectImpl.hpp"
#include "kyoshin/cf/code_800F42AC.hpp"
#include "monolib/core/CPadManager.hpp"
#include "kyoshin/cf/object/CBattleState.hpp"
#include "kyoshin/CfEnumListHolder.hpp"
#include "kyoshin/cf/CfObjectEnumList.hpp"
#include "kyoshin/CUIBattleManager.hpp" // MapFx_ResolveOwner

// Default pad-config masks CtrlPad's ctor copies into sPadMasks (US .data
// 0x80527C08).
static u32 sPadMaskDefaults[30] = {
    0x0, 0x0, 0x10, 0x20, 0x10, 0x8,
    0x8, 0x1000, 0x1, 0x2, 0x0, 0x4,
    0x1, 0x2, 0x20, 0x8, 0x800, 0x0,
    0x800, 0x800, 0x80, 0x600, 0x0, 0x0,
    0x0, 0x0, 0x0, 0x0, 0x0, 0x0,
};

// Retail 0x80097274. The CtrlRemote base is built with arg 0 (CtrlPad's own
// arg is unused), then the pad is cached and the default masks installed.
cf::CtrlPad::CtrlPad(CfObjectMove* owner, int arg) : CtrlRemote(owner, 0) {
    mPad = CfGameManager::getCurrentPad();
    for (int i = 0; i < 30; i++) {
        setPadConfigEntry(i, sPadMaskDefaults[i]);
    }
}

// Retail 0x8009734C (CtrlPc_UpdateLockOnAim): player auto-pad/aiming handler.
// Routes the pad state through the sub-objects, applies target-lock flags,
// and computes the facing angle toward the locked target.
void cf::CtrlPad::updateAim() {
    CfGameManager::getInstance();
    CfCam* cam = CfGameManager::getCameraDataBlock();
    CfObjectMove* target =
        (CfObjectMove*)findObjectById(Selector_GetInstance()->mPrimary.mResult);

    if (player()->hasActorStatus(1) || player()->hasActorStatus(2)) {
        return;
    }
    int lock = 0;
    int unlock = 0;
    int aimOn = 0;
    int aimOff = 0;
    player()->mSubObj38->toggleObjectMask8(0x400, 1);
    if (isHeld(getPadConfigEntry(0x12))) {
        if (target != 0 && !isHeld(3)) {
            if (isLongHeld(getPadConfigEntry(0x12))) {
                lock = 1;
            }
        } else {
            unlock = 1;
        }
    } else if ((cam->mFlags.mBits & 0x10) != 0) {
        unlock = 1;
    }
    // Clear the lock-on request when its button is released.
    if (!isHeld(getPadConfigEntry(0x10))) {
        player()->mSubObj38->clearObjectFlags(0x2000);
    }
    if (unlock != 0) {
        player()->mSubObj38->toggleObjectMask8(0x2000, 1);
        if ((cam->mFlags.mBits & 0x10) != 0) {
            cam->clearFlag(0x10);
            if (player()->mSubObj38->hasAnyFlags(0x400) == 0) {
                aimOff = 1;
            }
        }
    }
    if (lock != 0) {
        if ((cam->mFlags.mBits & 0x10) == 0) {
            if (player()->mSubObj38->hasAnyFlags(0x2000) == 0) {
                cam->setFlag(0x10, 1);
                aimOn = 1;
            }
        }
    }
    if ((cam->mFlags.mBits & 0x10) != 0) {
        cam->setLookatSrc(target->CfObject_getPosVector());
    }
    if (isShortPressed(getPadConfigEntry(0x13))) {
        cam->setFlag(0x20, 1);
    }
    cam->setFlag(3, player()->mSubObj38->hasAnyFlags(0x400) == 0);
    if (isPressed(getPadConfigEntry(0x14))) {
        int on = player()->mSubObj38->hasAnyFlags(0x1000);
        if (on != 0) {
            aimOff = 1;
        }
        if (on == 0) {
            aimOn = 1;
        }
    }
    // Facing-angle sync: aim the player at the lock-on target.
    if (player()->mSubObj38->hasAnyFlags(0x1000) != 0) {
        if (target != 0) {
            ml::CVec3* p1 = player()->CfObject_getPosVector();
            ml::CVec3* p2 = target->CfObject_getPosVector();
            ml::CVec3 d = *p2 - *p1;
            mField10 = 0.0245436926f * nw4r::math::Atan2FIdx(d.x, d.z);
        } else {
            aimOff = 1;
        }
    }
    if (player()->hasActorStatus(3)) {
        aimOff = 1;
        aimOn = 0;
    }
    if (aimOn != 0) {
        if (player()->mSubObj38->hasAnyFlags(0x1000) == 0) {
            player()->mSubObj38->toggleObjectMask8(0x1000, 1);
        }
    }
    if (aimOff != 0) {
        if (player()->mSubObj38->hasAnyFlags(0x1000) != 0) {
            player()->mSubObj38->clearObjectFlags(0x1000);
        }
    }
}
