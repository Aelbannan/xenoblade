// cf::CtrlPad (CtrlPc.hpp): the controller of the player with a gamepad. A file of its own: its tables stand in front
// of the vtable of CtrlPc.
#include "kyoshin/cf/CActParamAnimGame.hpp"
#include "kyoshin/cf/CfObjectManagerApi.hpp"
#include "kyoshin/cf/CfCamBase.hpp"
#include "kyoshin/cf/CfCamSymbols.hpp"
#include "kyoshin/cf/CfGameManager.hpp"
#include "kyoshin/cf/CBattleManager.hpp"
#include "kyoshin/cf/CtrlMoveBase.hpp"
#include "kyoshin/cf/object/CfObjectEff.hpp"
#include "kyoshin/harness_catalog.hpp"

#include "kyoshin/cf/CtrlPc.hpp"
#include "kyoshin/CMainMenu.hpp" // CMainMenu::getInstance
#include "kyoshin/cf/object/CfObject.hpp"
#include "kyoshin/cf/object/CfObjectPc.hpp"
#include "kyoshin/cf/object/CfObjectObj.hpp" // getCfObjectPc
#include "kyoshin/cf/object/CfObjectSelectorObj.hpp"
#include "kyoshin/cf/CArtsSet.hpp"
#include "kyoshin/cf/CPcEffect07.hpp"
#include "kyoshin/cfsys/CfObjectImpl.hpp"
#include "kyoshin/cf/CVisionSub.hpp"
#include "monolib/core/CPadManager.hpp"
#include "kyoshin/cf/object/CBattleState.hpp"
#include "kyoshin/CfEnumListHolder.hpp"
#include "kyoshin/cf/CfObjectEnumList.hpp"
#include "kyoshin/CUIBattleManager.hpp" // getObjectActor

// The buttons of the gamepad.
static u32 sPadMaskDefaults[30] = {
    0x0, 0x0, 0x10, 0x20, 0x10, 0x8,
    0x8, 0x1000, 0x1, 0x2, 0x0, 0x4,
    0x1, 0x2, 0x20, 0x8, 0x800, 0x0,
    0x800, 0x800, 0x80, 0x600, 0x0, 0x0,
    0x0, 0x0, 0x0, 0x0, 0x0, 0x0,
};

// The CtrlRemote base is built with padIndex 0 (CtrlPad's own
// padIndex is unused), then the pad is cached and the default masks installed.
cf::CtrlPad::CtrlPad(CfObjectMove* owner, int padIndex) : CtrlRemote(owner, 0) {
    mPad = CfGameManager::getCurrentPad();
    for (int i = 0; i < 30; i++) {
        setPadConfigEntry(i, sPadMaskDefaults[i]);
    }
}

// Turns the character to its target while the target button is held.
void cf::CtrlPad::updateAim() {
    CfGameManager::getInstance();
    CfCam* cam = CfGameManager::getCamera();
    CfObjectMove* target =
        static_cast<CfObjectMove*>(findObjectById(CfObjectSelectorData::getInstance()->mPrimary.mResult));

    if (player()->hasActorStatus(cf::ACTOR_STATE_TALK) || player()->hasActorStatus(2)) {
        return;
    }
    int lock = 0;
    int unlock = 0;
    int aimOn = 0;
    int aimOff = 0;
    player()->mImpl->setObjectFlags(cf::CfObjectImpl::FLAG_PAD_TURNS_CAMERA, 1);
    if (isHeld(getPadConfigEntry(0x12))) {
        if (target != nullptr && !isHeld(3)) {
            if (isLongHeld(getPadConfigEntry(0x12))) {
                lock = 1;
            }
        } else {
            unlock = 1;
        }
    } else if ((cam->mFlags.mBits & CfCam::CAM_AIM) != 0) {
        unlock = 1;
    }
    // Clear the lock-on request when its button is released.
    if (!isHeld(getPadConfigEntry(0x10))) {
        player()->mImpl->clearObjectFlags(cf::CfObjectImpl::FLAG_AIM_SUSPENDED);
    }
    if (unlock != 0) {
        player()->mImpl->setObjectFlags(cf::CfObjectImpl::FLAG_AIM_SUSPENDED, 1);
        if ((cam->mFlags.mBits & CfCam::CAM_AIM) != 0) {
            cam->clearFlag(CfCam::CAM_AIM);
            if (player()->mImpl->hasAnyFlags(cf::CfObjectImpl::FLAG_PAD_TURNS_CAMERA) == 0) {
                aimOff = 1;
            }
        }
    }
    if (lock != 0) {
        if ((cam->mFlags.mBits & CfCam::CAM_AIM) == 0) {
            if (player()->mImpl->hasAnyFlags(cf::CfObjectImpl::FLAG_AIM_SUSPENDED) == 0) {
                cam->setFlag(CfCam::CAM_AIM, 1);
                aimOn = 1;
            }
        }
    }
    if ((cam->mFlags.mBits & CfCam::CAM_AIM) != 0) {
        cam->setLookatSrc(target->getPosVector());
    }
    if (isShortPressed(getPadConfigEntry(0x13))) {
        cam->setFlag(CfCam::CAM_TURN_BEHIND, 1);
    }
    cam->setFlag(CfCam::CAM_NO_PAD_X | CfCam::CAM_NO_PAD_Y, player()->mImpl->hasAnyFlags(cf::CfObjectImpl::FLAG_PAD_TURNS_CAMERA) == 0);
    if (isPressed(getPadConfigEntry(0x14))) {
        int on = player()->mImpl->hasAnyFlags(cf::CfObjectImpl::FLAG_FACE_TARGET);
        if (on != 0) {
            aimOff = 1;
        }
        if (on == 0) {
            aimOn = 1;
        }
    }
    // Facing-angle sync: aim the player at the lock-on target.
    if (player()->mImpl->hasAnyFlags(cf::CfObjectImpl::FLAG_FACE_TARGET) != 0) {
        if (target != nullptr) {
            ml::CVec3* playerPos = player()->getPosVector();
            ml::CVec3* targetPos = target->getPosVector();
            ml::CVec3 d = *targetPos - *playerPos;
            mFaceAngle = 0.0245436926f * nw4r::math::Atan2FIdx(d.x, d.z);
        } else {
            aimOff = 1;
        }
    }
    if (player()->hasActorStatus(cf::ACTOR_STATE_IDLE)) {
        aimOff = 1;
        aimOn = 0;
    }
    if (aimOn != 0) {
        if (player()->mImpl->hasAnyFlags(cf::CfObjectImpl::FLAG_FACE_TARGET) == 0) {
            player()->mImpl->setObjectFlags(cf::CfObjectImpl::FLAG_FACE_TARGET, 1);
        }
    }
    if (aimOff != 0) {
        if (player()->mImpl->hasAnyFlags(cf::CfObjectImpl::FLAG_FACE_TARGET) != 0) {
            player()->mImpl->clearObjectFlags(cf::CfObjectImpl::FLAG_FACE_TARGET);
        }
    }
}
