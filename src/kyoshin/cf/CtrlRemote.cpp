#include "kyoshin/action/CActParamAnim.hpp"
#include "kyoshin/menu/CMenuSkipTimer.hpp"
#include "kyoshin/cf/voice/CCharVoiceMan.hpp"
#include "kyoshin/cf/CfCamBase.hpp"

#include "kyoshin/cf/CBattleManager.hpp"
#include "kyoshin/cf/CPartyGauge.hpp"
#include "kyoshin/cf/CfGameFlag.hpp"
#include "kyoshin/cf/chain/CChainVoice.hpp"
#include "kyoshin/cf/object/CActorParam.hpp"
#include "kyoshin/cf/CfMapItemManager.hpp"

#include "kyoshin/cf/CfObjectManager.hpp"
#include "kyoshin/CTaskGameEff.hpp"
#include "kyoshin/cf/CfObjEnumList.hpp"
#include "kyoshin/cf/CfMapEffectManager.hpp"
#include "kyoshin/menu/CMenuZeal.hpp"
#include "kyoshin/CGimmickGlobal.hpp"
#include "kyoshin/cfsys/CfObjectImpl.hpp"
#include "kyoshin/CMainMenu.hpp" // CMainMenu::getInstance
#include "kyoshin/cf/object/CfObjectSelectorObj.hpp"
#include "kyoshin/Award.hpp"
#include "kyoshin/cf/CtrlPc.hpp"
#include "kyoshin/cf/CfGameManager.hpp"
#include "kyoshin/cf/CfPadTask.hpp"
#include "monolib/core/CPadManager.hpp"
#include "monolib/math/CVec3.hpp"
#include "monolib/math/Utility.hpp"
#include "monolib/util/MemManager.hpp"
#include <nw4r/math/math_types.h>
#include <nw4r/math/math_triangular.h>
#include <nw4r/db/db_assert.h>

#include <stdlib.h>
#include <string.h>
#include "kyoshin/CfEnumListHolder.hpp"
#include "kyoshin/menu/CMenuBattleCommu.hpp"
#include "kyoshin/cf/CSuddenCommu.hpp"
#include "kyoshin/cf/object/CBattleState.hpp"
#include "kyoshin/cf/CActParamAnimGame.hpp"
#include "kyoshin/CUICfManager.hpp"
#include "kyoshin/menu/CMenuArtsSelect.hpp"

// Indices: PadButton.
u32 sPadMasks[30] = {
    0x0, 0x20, 0x20, 0x20, 0x10, 0x0,
    0x8, 0x1000, 0x1, 0x2, 0x0, 0x4,
    0x1, 0x2, 0x20, 0x8, 0x800, 0x0,
    0x800, 0x800, 0x80, 0x400, 0x20, 0x80,
    0x1000, 0x10, 0x20, 0x8, 0xF, 0x0,
};
u32 sPadMasksClassic[30] = {
    0x0, 0x20, 0x20, 0x20, 0x10, 0x0,
    0x8, 0x6000000, 0x2000000, 0x4000000, 0x0, 0x4,
    0x1, 0x2, 0x20, 0x8, 0x81E0000, 0x0,
    0x8000000, 0x8000000, 0x800000, 0x800000, 0x400000, 0x1000000,
    0x10000000, 0x4, 0x2, 0x8, 0x0, 0x1E0000,
};

// Mask of the button in use for `index` (PadButton).
u32 getPadConfigEntry(int index) {
    return cf::CfGameManager::isClassicController(-1) ? sPadMasksClassic[index]
                                                      : sPadMasks[index];
}

// Changes the table of the remote.
void setPadConfigEntry(int index, u32 value) {
    sPadMasks[index] = value;
}

cf::CtrlRemote::CtrlRemote(CfObjectMove* owner, int padIndex) : CtrlPc(owner, padIndex) {
    mMoveAngleLogPos = 0;
    mField260 = 0;
    for (int i = 0; i < 32; i++) {
        mMoveAngleLog[i] = 0.0f;
    }
    CPadManager::updateLongHoldTimerThreshold(0xa);
}

// Stick tilt, clamped to +/-55 and scaled to +/-1.
f32 cf::CtrlRemote::getStickX()
{
    if (getActivePad()->mConnected == 0) {
        return 0.0f;
    }
    f32 v = getActivePad()->mLStickX;
    if (v < -55.0f) {
        v = -55.0f;
    } else if (v > 55.0f) {
        v = 55.0f;
    }
    return v / 55.0f;
}

f32 cf::CtrlRemote::getStickY()
{
    if (getActivePad()->mConnected == 0) {
        return 0.0f;
    }
    f32 v = getActivePad()->mLStickY;
    if (v < -55.0f) {
        v = -55.0f;
    } else if (v > 55.0f) {
        v = 55.0f;
    }
    return v / 55.0f;
}

// Update of the party leader: reads the pad, then runs the actions.
void cf::CtrlRemote::updateInput()
{
    if (((gmGameFlags & GAME_FLAG_REALTIME_EVENT) | (gmGameFlags & GAME_FLAG_EVENT_SEQUENCE)) != 0) {
        return;
    }

    mInputFlags = 0;
    mCtrlFlags &= 0xFF;

    updateTargetButtons();
    decideAction();
    updateBattleState();
    emptyHook();
    updateJumpButton();
    updateBattleButton();
    updateOrderButtons();
    updatePromptButton();
    runNextAction();
    handleMenuSelect();
    interactTarget();
    updateAim();

    if (player()->checkObjFlags(cf::ACTOR_WANTS_TURN) != 0) {
        player()->mImpl->setFlags(cf::CfObjectImpl::FLAG_NO_CONTROL, 1);
    }

    if (cf::CfGameManager::getInstance()->testGameFlags(GAME_FLAG_VISION_EVENT)) {
        return;
    }

    u32 mask = getPadConfigEntry(BUTTON_MENU);
    CPad* pad = getActivePad();
    if ((pad->mPressedButtonFlags & mask) != 0) {
        CUICfManager::createMainMenu();
    }

    // Remember the move angle.
    if ((mInputFlags & INPUT_STICK) == 0) {
        u32 i = mMoveAngleLogPos;
        mMoveAngleLogPos = i + 1;
        mMoveAngleLog[i] = 100.0f;
    } else {
        u32 i = mMoveAngleLogPos;
        mMoveAngleLogPos = i + 1;
        mMoveAngleLog[i] = mMoveAngle;
    }
    if ((s32)mMoveAngleLogPos >= 0x20) {
        mMoveAngleLogPos = 0;
    }
}

// Reads the stick: move angle and rate, and the direction bits relative to the target. While the
// player can't steer, the leader stands still or, in a chain attack, walks to its target.
void cf::CtrlRemote::decideAction()
{
    cf::CfGameManager::getInstance();
    cf::CfCam* camera = cf::CfGameManager::getCamera();
    cf::CfObjectMove* target = (cf::CfObjectMove*)findObjectById(CfObjectSelectorData::getInstance()->mPrimary.mResult);
    u32 hasNoControl = player()->mImpl->hasAnyFlags(cf::CfObjectImpl::FLAG_NO_CONTROL);
    int chainRunning = cf::CBattleManager::getInstance()->mChain.isRunning();
    int tellRunning = cf::CBattleManager::getInstance()->mVisionTell.isRunning();
    bool blownAway = player()->hasActorStatus(cf::ACTOR_STATE_BLOWN_AWAY);

    {
        cf::CActParamAnimGame* anim = player()->mTarget[0];
        if (anim != nullptr) {
            if (blownAway != 0) {
                if (!anim->mMoveFlags.test(cf::CActParamAnimGame::MOVE_FIXED_LEVEL)) {
                    anim->mMoveFlags.set(cf::CActParamAnimGame::MOVE_FIXED_LEVEL);
                    ml::CVec3* pos = player()->getPosVector();
                    player()->mTarget[0]->mFixedLevelY = pos->y;
                }
            } else {
                if (!cf::CfGameManager::getInstance()->testGameFlags(GAME_FLAG_VISION_EVENT)) {
                    player()->getAnimTarget()->endClimb();
                }
            }
        }
    }

    // Sways.
    if (player()->isStatusActive(cf::BATTLE_STATUS_SWAY)) {
        ml::CVec3 vec;
        if (calcSwayDir(&vec) != 0 && (gmGameFlags & GAME_FLAG_VISION_EVENT) == 0) {
            f32 v = ml::math::atan2Rad(vec.x, vec.z);
            mMoveRate = 0.4f;
            mMoveAngle = v;
            mFaceAngle = v;
        } else {
            mMoveRate = 0.0f;
        }
    }

    // The player can't steer.
    if (player()->hasActorStatus(cf::ACTOR_STATE_TALK) ||
        player()->hasActorStatus(2) ||
        player()->hasActorStatus(cf::ACTOR_STATE_BATTLE_END) ||
        player()->hasActorStatus(cf::ACTOR_STATE_TURNS) ||
        player()->hasActorStatus(cf::ACTOR_STATE_HELD) ||
        player()->isStatusActive(cf::BATTLE_STATUS_FAINT) ||
        player()->isStatusActive(cf::BATTLE_STATUS_SLEEP) ||
        player()->isStatusActive(0xa) ||
        player()->isStatusActive(cf::BATTLE_STATUS_SWAY) ||
        (getGimmickGlobal()->mFlags & CGimmickGlobal::FLAG_NO_CONTROL) != 0 ||
        CMenuSkipTimer::isCreated() ||
        (gmGameFlags & (GAME_FLAG_PC_CTRL_OFF | GAME_FLAG_EVENT_SCRIPT | GAME_FLAG_GIMMICK_JUMP |
                        GAME_FLAG_TBOX_OPENING | GAME_FLAG_VISION_EVENT | GAME_FLAG_MINING)) != 0 ||
        gmTestPauseFlags(PAUSE_FLAG_WAIT_POP | PAUSE_FLAG_WAIT_NEAR_POP | PAUSE_FLAG_PAD_DISABLED) ||
        cf::CfPadTask::isInputDisabled() ||
        chainRunning != 0 ||
        tellRunning != 0 ||
        (player()->getAnimTarget() != nullptr && player()->getAnimTarget()->isHeld())) {
        if (hasNoControl == 0 || mMoveRate > 0.0f) {
            player()->mImpl->setFlags(cf::CfObjectImpl::FLAG_NO_CONTROL, 1);
            if (!player()->isStatusActive(cf::BATTLE_STATUS_SWAY)) {
                mMoveRate = 0.0f;
            }
            if (player()->hasActorStatus(cf::ACTOR_STATE_BATTLE_END) ||
                player()->isStatusActive(cf::BATTLE_STATUS_FAINT) ||
                cf::CfGameManager::getInstance()->testGameFlags(GAME_FLAG_VISION_EVENT)) {
                mStickAngle = 0.0f;
                if (player()->mTarget[0] != nullptr) {
                    player()->mTarget[0]->mFlags.set(CActParamAnim::ANIM_KEEP_HEADING);
                }
            }
        }
        if (chainRunning != 0 || tellRunning != 0) {
            approachActionTarget();
        } else {
            return;
        }
    } else {
        if (hasNoControl != 0 && player()->checkObjFlags(cf::ACTOR_WANTS_TURN) == 0) {
            if (player()->hasActorStatus(cf::ACTOR_STATE_IDLE) ||
                player()->hasActorStatus(cf::ACTOR_STATE_BATTLE) ||
                player()->hasActorStatus(cf::ACTOR_STATE_ANY_ACTION)) {
                player()->mImpl->setFlags(cf::CfObjectImpl::FLAG_NO_CONTROL, 0);
            }
        }

        // Manual control: any stick axis beyond +/-10, or the jump button.
        if (ml::math::abs(getActivePad()->mLStickX) > 10 ||
            ml::math::abs(getActivePad()->mLStickY) > 10 ||
            ml::math::abs(getActivePad()->mRStickX) > 10 ||
            ml::math::abs(getActivePad()->mRStickY) > 10 ||
            isPressed(getPadConfigEntry(BUTTON_JUMP))) {
            mInputFlags.set(INPUT_STICK);
        }

        // In battle within 15 metres of the target: face it.
        if (player()->hasActorStatus(cf::ACTOR_STATE_IN_BATTLE)) {
            if (target != nullptr &&
                (target->getPos() - player()->getPos()).lenSq() < 225.0f) {
                if (!player()->mImpl->hasAnyFlags(cf::CfObjectImpl::FLAG_FACE_TARGET)) {
                    player()->mImpl->setFlags(cf::CfObjectImpl::FLAG_FACE_TARGET, 1);
                }
            } else {
                if (player()->mImpl->hasAnyFlags(cf::CfObjectImpl::FLAG_FACE_TARGET)) {
                    player()->mImpl->clearFlags(cf::CfObjectImpl::FLAG_FACE_TARGET);
                }
            }
        } else {
            if (player()->mImpl->hasAnyFlags(cf::CfObjectImpl::FLAG_FACE_TARGET)) {
                player()->mImpl->clearFlags(cf::CfObjectImpl::FLAG_FACE_TARGET);
            }
        }

        // Direction bits relative to the target.
        if (!player()->hasActorStatus(cf::ACTOR_STATE_ARTS)) {
            if (target == nullptr || !player()->mImpl->hasAnyFlags(cf::CfObjectImpl::FLAG_FACE_TARGET)) {
                if (mInputFlags.test(INPUT_STICK)) {
                    mInputFlags.set(INPUT_FORWARD);
                }
            } else {
                const ml::CVec3* ownPos = player()->getPosVector();
                const ml::CVec3* targetPos = target->getPosVector();
                ml::CVec3 d = *targetPos - *ownPos;
                if (mInputFlags.test(INPUT_STICK)) {
                    f32 camYaw = -mMoveAngle;
                    f32 opposite = ml::pi + camera->getDir()->y;
                    camYaw = opposite + camYaw;
                    f32 delta = camYaw - ml::math::atan2Rad(d.x, d.z);
                    while (ml::pi <= delta) {
                        delta -= ml::tau;
                    }
                    while (delta < -ml::pi) {
                        delta += ml::tau;
                    }
                    f32 ang = delta * ml::rad2deg;
                    mInputFlags.set(INPUT_LEFT, ang > 35.0f && ang < 140.0f);
                    mInputFlags.set(INPUT_RIGHT, ang < -35.0f && ang > -140.0f);
                    mInputFlags.set(INPUT_FORWARD, ang >= -35.0f && ang <= 35.0f);
                    mInputFlags.set(INPUT_BACK, ang >= 140.0f || ang <= -140.0f);
                }
                mFaceAngle = ml::math::atan2Rad(d.x, d.z);
            }
        }

        f32 stickX = getStickX();
        f32 stickY = getStickY();

        if (!player()->hasActorStatus(cf::ACTOR_STATE_DEFEATED) &&
            !player()->hasActorStatus(cf::ACTOR_STATE_REVIVE) &&
            !player()->hasActorStatus(cf::ACTOR_STATE_DODGE) &&
            !player()->hasActorStatus(cf::ACTOR_STATE_GUARD) &&
            !player()->hasActorStatus(cf::ACTOR_STATE_ANY_DOWN)) {
            if (stickX != 0.0f || stickY != 0.0f) {
                mMoveAngle = ml::math::atan2Rad(stickX, stickY);
            }
        }
        if (stickX != 0.0f || stickY != 0.0f) {
            mStickAngle = ml::math::atan2Rad(stickX, stickY);
        }
        f32 dist = nw4r::math::FSqrt(stickX * stickX + stickY * stickY);
        if (dist > 1.0f) {
            dist = 1.0f;
        }
        mMoveRate = dist;

        if (player()->isStatusActive(cf::BATTLE_STATUS_NO_MOVE) ||
            player()->isStatusActive(cf::BATTLE_STATUS_BIND) ||
            player()->hasActorStatus(cf::ACTOR_STATE_HELD)) {
            mMoveRate = 0.0f;
            if (!player()->mImpl->hasAnyFlags(cf::CfObjectImpl::FLAG_FACE_TARGET)) {
                if (player()->getAnimTarget() != nullptr) {
                    if ((player()->getAnimTarget()->mClimbFlags & cf::CActParamAnimGame::CLIMB_ACTIVE) == 0) {
                        player()->setRotY(mMoveAngle);
                    }
                } else {
                    player()->setRotY(mMoveAngle);
                }
            }
        }

        if (player()->hasActorStatus(cf::ACTOR_STATE_IN_BATTLE)) {
            if (!player()->hasActorStatus(cf::ACTOR_STATE_KNOCK_BACK) &&
                blownAway == 0) {
                mMoveRate = getInputRate() * 0.81f;
            }
        }

        mMoveRate = getInputRate() * player()->getSpeedRate();
    }

    if ((player()->hasActorStatus(cf::ACTOR_STATE_IDLE) ||
         player()->hasActorStatus(cf::ACTOR_STATE_BATTLE) ||
         player()->hasActorStatus(cf::ACTOR_STATE_ATTACK) ||
         player()->hasActorStatus(cf::ACTOR_STATE_ANY_CAST)) &&
        player()->checkObjFlags(cf::ACTOR_WANTS_TURN) != 0) {
        cf::CfObjectActor* other = getObjectActor(findObjectById((s32)player()->getTargetId()));
        if (other != nullptr) {
            const ml::CVec3* ownPos = player()->getPosVector();
            const ml::CVec3* pOther = other->getPosVector();
            ml::CVec3 d = *pOther - *ownPos;
            f32 ang = ml::math::atan2Rad(d.x, d.z);
            mMoveRate = 0.0f;
            mMoveAngle = ang;
            player()->setRotY(mMoveAngle);
        }
        player()->clearObjFlags(cf::ACTOR_WANTS_TURN);
    }

    if (cf::CBattleManager::getInstance()->mChain.isMember(mActor) &&
        player()->hasActorStatus(cf::ACTOR_STATE_ANY_ACTION)) {
        cf::CActorMove* stats = player()->getMove();
        cf::CfObjectActor* t = getObjectActor(findObjectById((s32)stats->mTargetId));
        if (t != nullptr && player() != t) {
            const ml::CVec3* ownPos = player()->getPosVector();
            const ml::CVec3* pT = t->getPosVector();
            ml::CVec3 d = *pT - *ownPos;
            mMoveAngle = ml::math::atan2Rad(d.x, d.z);
            player()->setRotY(mMoveAngle);
        }
    }
}

float cf::CActorParam::getSpeedRate() { return mCurrentStats.speedRate; }

// Jumps while nothing is selected.
void cf::CtrlRemote::updateJumpButton()
{
    bool canJump = true;
    if (cf::CfGameManager::getInstance()->testGameFlags(GAME_FLAG_VISION_EVENT)) {
        return;
    }
    if (player()->isStatusActive(cf::BATTLE_STATUS_FAINT) ||
        player()->isStatusActive(cf::BATTLE_STATUS_BIND)) {
        canJump = false;
    }
    if (player()->hasActorStatus(cf::ACTOR_STATE_TALK) ||
        player()->hasActorStatus(2)) {
        canJump = false;
    }
    if (player()->mImpl->hasAnyFlags(cf::CfObjectImpl::FLAG_CAN_INTERACT)) {
        canJump = false;
    }
    if (CMainMenu::getInstance() != nullptr) {
        canJump = false;
    }
    if (player()->mImpl->hasAnyFlags(cf::CfObjectImpl::FLAG_PAD_TURNS_CAMERA)) {
        canJump = false;
    }
    if (!player()->hasActorStatus(cf::ACTOR_STATE_IDLE) &&
        !player()->hasActorStatus(cf::ACTOR_STATE_JUMP)) {
        canJump = false;
    }
    if (CfObjectSelectorData::getInstance()->mPrimary.mResult != 0) {
        canJump = false;
    }
    if (canJump) {
        u32 jumpButton = getPadConfigEntry(BUTTON_JUMP);
        u32 pressed = getActivePad()->mPressedButtonFlags;
        if ((pressed & jumpButton) != 0) {
            if (cf::CfGameManager::isClassicController(-1) &&
                (getActivePad()->mHeldButtonFlags & PAD_INPUT_FLAG_CLASSIC_L)) {
                return;
            }
            u32 jumpButton = getPadConfigEntry(BUTTON_JUMP);
            u32 pressed = getActivePad()->mPressedButtonFlags;
            if ((pressed & jumpButton) != 0) {
                mInputFlags |= INPUT_JUMP;
            } else {
                mInputFlags &= ~INPUT_JUMP;
            }
        }
    }
}

// Camera: holding or tapping the camera button switches between following the target (CAM_AIM)
// and looking ahead (CAM_KEEP_DIRECTION).
void cf::CtrlRemote::updateAim()
{
    cf::CfGameManager::getInstance();
    cf::CfCam* camera = cf::CfGameManager::getCamera();
    cf::CfObjectMove* target =
        (cf::CfObjectMove*)findObjectById(CfObjectSelectorData::getInstance()->mPrimary.mResult);

    if (player()->hasActorStatus(cf::ACTOR_STATE_TALK) ||
        player()->hasActorStatus(2)) {
        return;
    }
    int lookAtTarget = 0;
    int lookFree = 0;

    u32 turnButton = getPadConfigEntry(BUTTON_CAMERA);
    CPad* pad = getPad();
    player()->mImpl->setFlags(cf::CfObjectImpl::FLAG_PAD_TURNS_CAMERA, (pad->mHeldButtonFlags & turnButton) != 0);

    if (player()->hasActorStatus(cf::ACTOR_STATE_IN_BATTLE)) {
        if (cf::CfGameManager::isClassicController(-1)) {
            u32 button = getPadConfigEntry(BUTTON_AIM);
            CPad* pad = getPad();
            if ((pad->mShortPressButtonFlags & button) != 0) {
                if ((camera->mFlags.mBits & cf::CfCam::CAM_TURN_BY_BUTTON) != 0) {
                    lookAtTarget = 1;
                    camera->clearFlag(cf::CfCam::CAM_KEEP_DIRECTION);
                    camera->clearFlag(cf::CfCam::CAM_TURN_BY_BUTTON);
                } else {
                    if (!player()->mImpl->hasAnyFlags(cf::CfObjectImpl::FLAG_AIM_SUSPENDED)) {
                        lookAtTarget = 1;
                        camera->clearFlag(cf::CfCam::CAM_KEEP_DIRECTION);
                    } else {
                        lookFree = 1;
                        camera->setFlag(cf::CfCam::CAM_KEEP_DIRECTION, 1);
                        player()->mImpl->clearFlags(cf::CfObjectImpl::FLAG_AIM_SUSPENDED);
                    }
                }
            } else {
                u32 button = getPadConfigEntry(BUTTON_AIM);
                CPad* pad = getPad();
                if ((pad->mReleasedButtonFlags & button) != 0) {
                    if ((camera->mFlags.mBits & cf::CfCam::CAM_TURN_BY_BUTTON) != 0) {
                        lookAtTarget = 1;
                        camera->clearFlag(cf::CfCam::CAM_KEEP_DIRECTION);
                        camera->clearFlag(cf::CfCam::CAM_TURN_BY_BUTTON);
                    } else {
                        if (!player()->mImpl->hasAnyFlags(cf::CfObjectImpl::FLAG_AIM_SUSPENDED)) {
                            lookFree = 1;
                            camera->setFlag(cf::CfCam::CAM_KEEP_DIRECTION, 1);
                            player()->mImpl->clearFlags(cf::CfObjectImpl::FLAG_AIM_SUSPENDED);
                        } else {
                            lookAtTarget = 1;
                            camera->clearFlag(cf::CfCam::CAM_KEEP_DIRECTION);
                        }
                    }
                } else {
                    u32 button = getPadConfigEntry(BUTTON_TURN_CLASSIC);
                    CPad* pad = getPad();
                    if ((pad->mReleasedButtonFlags & button) != 0) {
                        camera->setFlag(cf::CfCam::CAM_KEEP_DIRECTION, 1);
                        u32 button = getPadConfigEntry(BUTTON_AIM);
                        CPad* pad = getPad();
                        if ((pad->mHeldButtonFlags & button) == 0) {
                            player()->mImpl->clearFlags(cf::CfObjectImpl::FLAG_AIM_SUSPENDED);
                        }
                    } else {
                        u32 button = getPadConfigEntry(BUTTON_AIM);
                        CPad* pad = getPad();
                        if ((pad->mHeldButtonFlags & button) != 0 ||
                            (getPad()->mHeldButtonFlags & getPadConfigEntry(BUTTON_TURN_CLASSIC)) != 0) {
                            u32 cameraFlags = camera->mFlags.mBits;
                            if ((cameraFlags & cf::CfCam::CAM_TURN_BY_BUTTON) == 0) {
                                if ((cameraFlags & cf::CfCam::CAM_AIM) != 0) {
                                    player()->mImpl->setFlags(cf::CfObjectImpl::FLAG_AIM_SUSPENDED, 1);
                                }
                                lookFree = 1;
                                camera->clearFlag(cf::CfCam::CAM_KEEP_DIRECTION);
                            }
                        } else {
                            if ((camera->mFlags.mBits & cf::CfCam::CAM_AIM) != 0) {
                                lookAtTarget = 1;
                            } else {
                                lookFree = 1;
                            }
                        }
                    }
                }
            }
        } else {
            u32 button = getPadConfigEntry(BUTTON_AIM);
            CPad* pad = getPad();
            if ((pad->mShortPressButtonFlags & button) != 0) {
                if (!player()->mImpl->hasAnyFlags(cf::CfObjectImpl::FLAG_AIM_SUSPENDED)) {
                    if ((camera->mFlags.mBits & cf::CfCam::CAM_AIM) != 0) {
                        lookFree = 1;
                    } else {
                        lookAtTarget = 1;
                    }
                } else {
                    player()->mImpl->clearFlags(cf::CfObjectImpl::FLAG_AIM_SUSPENDED);
                    camera->setFlag(cf::CfCam::CAM_KEEP_DIRECTION, 1);
                }
                camera->clearFlag(cf::CfCam::CAM_TURN_BY_BUTTON);
            } else {
                u32 button = getPadConfigEntry(BUTTON_AIM);
                CPad* pad = getPad();
                if ((pad->mReleasedButtonFlags & button) != 0) {
                    if ((camera->mFlags.mBits & cf::CfCam::CAM_TURN_BY_BUTTON) == 0) {
                        player()->mImpl->clearFlags(cf::CfObjectImpl::FLAG_AIM_SUSPENDED);
                        camera->setFlag(cf::CfCam::CAM_KEEP_DIRECTION, 1);
                    }
                    camera->clearFlag(cf::CfCam::CAM_TURN_BY_BUTTON);
                } else {
                    u32 cameraFlags = camera->mFlags.mBits;
                    if ((cameraFlags & cf::CfCam::CAM_AIM) != 0) {
                        u32 button = getPadConfigEntry(BUTTON_AIM);
                        CPad* pad = getPad();
                        if ((pad->mHeldButtonFlags & button) != 0) {
                            if ((camera->mFlags.mBits & cf::CfCam::CAM_TURN_BY_BUTTON) == 0) {
                                lookFree = 1;
                                player()->mImpl->setFlags(cf::CfObjectImpl::FLAG_AIM_SUSPENDED, 1);
                            } else {
                                u32 button = getPadConfigEntry(BUTTON_TURN);
                                CPad* pad = getPad();
                                if ((pad->mHeldButtonFlags & button) != 0) {
                                    lookFree = 1;
                                    player()->mImpl->setFlags(cf::CfObjectImpl::FLAG_AIM_SUSPENDED, 1);
                                    camera->clearFlag(cf::CfCam::CAM_TURN_BY_BUTTON);
                                }
                            }
                        } else {
                            lookAtTarget = 1;
                        }
                    } else {
                        if ((cameraFlags & cf::CfCam::CAM_TURN_BY_BUTTON) == 0) {
                            lookFree = 1;
                        } else {
                            lookAtTarget = 1;
                        }
                        u32 button = getPadConfigEntry(BUTTON_AIM);
                        CPad* pad = getPad();
                        if ((pad->mHeldButtonFlags & button) != 0) {
                            u32 cameraFlags = camera->mFlags.mBits;
                            if ((cameraFlags & cf::CfCam::CAM_TURN_BY_BUTTON) == 0) {
                                lookFree = 1;
                                if ((cameraFlags & cf::CfCam::CAM_KEEP_DIRECTION) != 0) {
                                    camera->clearFlag(cf::CfCam::CAM_KEEP_DIRECTION);
                                }
                            }
                        }
                    }
                }
            }
        }
    } else {
        if (player()->checkObjFlags(cf::ACTOR_WANTS_BATTLE_START) == 0) {
            lookFree = 1;
        }
        if ((camera->mFlags.mBits & cf::CfCam::CAM_KEEP_DIRECTION) != 0) {
            camera->clearFlag(cf::CfCam::CAM_KEEP_DIRECTION);
        }
    }

    if (target == nullptr) {
        lookFree = 1;
    }
    if (lookFree != 0 && (camera->mFlags.mBits & cf::CfCam::CAM_AIM) != 0) {
        camera->clearFlag(cf::CfCam::CAM_AIM);
    }
    if (lookAtTarget != 0) {
        if ((camera->mFlags.mBits & cf::CfCam::CAM_KEEP_DIRECTION) != 0) {
            camera->clearFlag(cf::CfCam::CAM_KEEP_DIRECTION);
        }
        if ((camera->mFlags.mBits & cf::CfCam::CAM_AIM) == 0 && target != nullptr) {
            camera->setFlag(cf::CfCam::CAM_AIM, 1);
        }
    }
    if ((camera->mFlags.mBits & cf::CfCam::CAM_AIM) != 0 && target != nullptr) {
        camera->setLookatSrc(target->getPosVector());
    }

    if (player()->hasActorStatus(cf::ACTOR_STATE_OUT_OF_BATTLE)) {
        u32 button = getPadConfigEntry(BUTTON_CAMERA_BEHIND);
        CPad* pad = getPad();
        if ((pad->mShortPressButtonFlags & button) != 0 &&
            (camera->mFlags.mBits & (cf::CfCam::CAM_TURN_BEHIND | cf::CfCam::CAM_TURNING)) == 0) {
            camera->setFlag(cf::CfCam::CAM_TURN_BEHIND, 1);
        }
    }

    camera->setFlag(cf::CfCam::CAM_NO_PAD_X | cf::CfCam::CAM_NO_PAD_Y,
                    !player()->mImpl->hasAnyFlags(cf::CfObjectImpl::FLAG_PAD_TURNS_CAMERA));
}

// Target selection: asks for a target, lets it go or steps to the next one (CtrlFlag).
void cf::CtrlRemote::updateTargetButtons()
{
    cf::CfGameManager::getInstance();
    cf::CfGameManager::getCamera();
    cf::CfObjectMove* target =
        (cf::CfObjectMove*)findObjectById(
            (s32)CfObjectSelectorData::getInstance()->mPrimary.mResult);
    if (cf::CfGameManager::getInstance()->testGameFlags(GAME_FLAG_VISION_EVENT)) {
        return;
    }

    if (mActor->hasActorStatus(cf::ACTOR_STATE_TALK) ||
        mActor->hasActorStatus(2)) {
        return;
    }
    if (CMainMenu::getInstance() != nullptr) {
        return;
    }
    if (mActor->mImpl->hasAnyFlags(cf::CfObjectImpl::FLAG_PAD_TURNS_CAMERA)) {
        return;
    }

    int wantTarget = 0;
    int wantCancel = 0;

    if (target == nullptr) {
        // No target yet.
        if ((getActivePad()->mHeldButtonFlags & getPadConfigEntry(BUTTON_TARGET)) != 0) {
            int keep = (getActivePad()->mTurboPressButtonFlags & getPadConfigEntry(BUTTON_PREV_TARGET)) != 0 ||
                       (getActivePad()->mTurboPressButtonFlags & getPadConfigEntry(BUTTON_NEXT_TARGET)) != 0;
            if (!cf::CfGameManager::isClassicController(-1)) {
                keep = keep || (getActivePad()->mLongHoldButtonFlags & getPadConfigEntry(BUTTON_TARGET)) != 0;
            }
            if (keep != 0 && !mActor->mImpl->hasAnyFlags(cf::CfObjectImpl::FLAG_TARGET_CANCELLED)) {
                wantTarget = 1;
            }
        } else {
            if ((getActivePad()->mShortPressButtonFlags & getPadConfigEntry(BUTTON_TARGET)) != 0) {
                wantTarget = 1;
            } else {
                mActor->mImpl->clearFlags(cf::CfObjectImpl::FLAG_TARGET_CANCELLED);
            }
        }
    } else {
        if ((getActivePad()->mShortPressButtonFlags & getPadConfigEntry(BUTTON_TARGET)) != 0) {
            if (!cf::CfGameManager::isClassicController(-1)) {
                wantCancel = 1;
                wantTarget = 1;
            } else if ((getActivePad()->mHeldButtonFlags & PAD_INPUT_FLAG_CLASSIC_ZR) != 0) {
                wantCancel = 1;
                wantTarget = 1;
            }
        }
        if (((getActivePad()->mTurboPressButtonFlags & getPadConfigEntry(BUTTON_CANCEL)) != 0 &&
             (getActivePad()->mHeldButtonFlags & getPadConfigEntry(BUTTON_TARGET)) != 0) ||
            mActor->mImpl->hasAnyFlags(cf::CfObjectImpl::FLAG_TARGET_CANCELLED)) {
            if (!mActor->isStatusActive(cf::BATTLE_STATUS_TARGET_LOCK)) {
                if (mActor->hasActorStatus(cf::ACTOR_STATE_IDLE)) {
                    wantCancel = 1;
                } else {
                    mActor->mImpl->clearFlags(cf::CfObjectImpl::FLAG_TARGET_CANCELLED);
                }
            }
        } else if ((getActivePad()->mPressedButtonFlags & getPadConfigEntry(BUTTON_CANCEL_TARGET)) != 0) {
            if (mActor->hasActorStatus(cf::ACTOR_STATE_IDLE) &&
                !mActor->isStatusActive(cf::BATTLE_STATUS_TARGET_LOCK)) {
                if ((getActivePad()->mHeldButtonFlags & getPadConfigEntry(BUTTON_CAMERA)) == 0) {
                    wantCancel = 1;
                }
            }
        }
    }

    if (wantCancel != 0) {
        if (mActor->checkObjFlags(cf::ACTOR_WANTS_BATTLE_START) == 0) {
            mActor->mImpl->setFlags(cf::CfObjectImpl::FLAG_TARGET_CANCELLED, 1);
            mCtrlFlags |= CTRL_TARGET_CANCEL;
            if ((getActivePad()->mHeldButtonFlags & getPadConfigEntry(BUTTON_TARGET)) == 0) {
                mActor->mImpl->clearFlags(cf::CfObjectImpl::FLAG_TARGET_CANCELLED);
            }
        }
    }
    if (wantTarget != 0) {
        // Ask the selector for a target.
        mActor->mImpl->clearFlags(cf::CfObjectImpl::FLAG_TARGET_CANCELLED);
        mCtrlFlags = (mCtrlFlags & ~CTRL_TARGET_CANCEL) | CTRL_RETARGET;
        if (!mActor->hasActorStatus(cf::ACTOR_STATE_IN_BATTLE)) {
            CfObjectSelectorData::getInstance()->setRequestParams(cf::CfObjEnumList::ENUM_TARGET_ANY,
                    cf::CfObjEnumList::ENUM_OPT_VISIBLE | cf::CfObjEnumList::ENUM_OPT_ALIVE |
                            cf::CfObjEnumList::ENUM_OPT_IN_CONE, 0);
        } else {
            CfObjectSelectorData::getInstance()->setRequestParams(cf::CfObjEnumList::ENUM_TARGET_ENE,
                    cf::CfObjEnumList::ENUM_OPT_VISIBLE | cf::CfObjEnumList::ENUM_OPT_ALIVE |
                            cf::CfObjEnumList::ENUM_OPT_IN_CONE, 0);
        }
    }

    if ((CfObjectSelectorData::getInstance()->mFlags & 1) != 0) {
        return;
    }
    if ((CfObjectSelectorData::getInstance()->mFlags & CfObjectSelectorData::FLAG_PRIMARY) == 0) {
        return;
    }
    if ((getActivePad()->mHeldButtonFlags & getPadConfigEntry(BUTTON_TARGET)) == 0) {
        return;
    }
    if (mActor->hasActorStatus(cf::ACTOR_STATE_ANY_DOWN) ||
        mActor->isStatusActive(cf::BATTLE_STATUS_FAINT) ||
        mActor->isStatusActive(cf::BATTLE_STATUS_TARGET_LOCK)) {
        CfObjectSelectorData::getInstance()->lockStep(1);
    }
    if ((CfObjectSelectorData::getInstance()->mFlags & CfObjectSelectorData::FLAG_PRIMARY) == 0) {
        return;
    }
    if (CfObjectSelectorData::getInstance()->isAutoTargetOff() != 0) {
        return;
    }
    if (cf::CfGameManager::isClassicController(-1) &&
        (getActivePad()->mHeldButtonFlags & PAD_INPUT_FLAG_CLASSIC_ZR) != 0) {
        return;
    }
    if ((getActivePad()->mTurboPressButtonFlags & getPadConfigEntry(BUTTON_NEXT_TARGET)) != 0) {
        mCtrlFlags |= CTRL_NEXT_TARGET;
        return;
    }
    if ((getActivePad()->mTurboPressButtonFlags & getPadConfigEntry(BUTTON_PREV_TARGET)) != 0) {
        mCtrlFlags |= CTRL_PREV_TARGET;
    }
}

// Drawing and putting away the weapon.
void cf::CtrlRemote::updateBattleButton()
{
    cf::CfGameManager::getInstance();
    cf::CfGameManager::getCamera();
    cf::CfObject* target = findObjectById(CfObjectSelectorData::getInstance()->mPrimary.mResult);
    if (cf::CfGameManager::getInstance()->testGameFlags(GAME_FLAG_VISION_EVENT)) {
        return;
    }

    if (player()->hasActorStatus(cf::ACTOR_STATE_TALK) ||
        player()->hasActorStatus(2)) {
        return;
    }

    if (CMainMenu::getInstance() != nullptr) {
        return;
    }
    if (player()->mImpl->hasAnyFlags(cf::CfObjectImpl::FLAG_NO_CONTROL)) {
        if (player()->checkObjFlags(cf::ACTOR_WANTS_BATTLE_END) != 0) {
            mInputFlags |= INPUT_BATTLE_END;
        }
        return;
    }

    cf::CfObjectMove* move = &static_cast<cf::CfObjectMove&>(*player());
    if (move->mTarget[0] == nullptr) {
        return;
    }

    if (player()->checkObjFlags(cf::ACTOR_WANTS_BATTLE_START) != 0) {
        if (!player()->hasActorStatus(cf::ACTOR_STATE_IN_BATTLE) ||
            player()->hasActorStatus(cf::ACTOR_STATE_COMMAND)) {
            cf::CActParamAnimGame* anim = player()->mTarget[0];
            if (anim != nullptr && (anim->mMoveFlags & cf::CActParamAnimGame::MOVE_IN_WATER) == 0) {
                if (getObjectActor(target) != nullptr) {
                    CfEnumListHolder holder;
                    holder.get()->startEnumObjects(cf::CfObjEnumList::ENUM_PC, cf::CfObjEnumList::ENUM_OPT_NOT_READY);
                    mInputFlags |= INPUT_BATTLE_START;
                }
                return;
            }
        }
        player()->clearObjFlags(cf::ACTOR_WANTS_BATTLE_START);
        return;
    }

    if (player()->hasActorStatus(cf::ACTOR_STATE_IDLE) ||
        player()->hasActorStatus(cf::ACTOR_STATE_HURT_OUT_OF_BATTLE) ||
        player()->hasActorStatus(cf::ACTOR_STATE_BATTLE_END) ||
        player()->hasActorStatus(cf::ACTOR_STATE_COMMAND)) {
        if (player()->mImpl->hasAnyFlags(cf::CfObjectImpl::FLAG_PAD_TURNS_CAMERA)) {
            return;
        }
        cf::CActParamAnimGame* anim = player()->mTarget[0];
        if (anim == nullptr) {
            return;
        }
        if (anim->mMoveFlags & cf::CActParamAnimGame::MOVE_IN_WATER) {
            return;
        }
        if (player()->mImpl->hasAnyFlags(cf::CfObjectImpl::FLAG_TARGET_CANCELLED)) {
            return;
        }
        CArtsSelectState* sel = CMenuArtsSelect::getSelectState();
        if (sel == nullptr) {
            return;
        }
        if (sel->mKind) {
            return;
        }
        if (sel->mIndex) {
            return;
        }
        if (player()->mImpl->hasAnyFlags(cf::CfObjectImpl::FLAG_CAN_INTERACT)) {
            return;
        }
        if (getObjectActor(target) == nullptr) {
            return;
        }
        player()->setObjFlags(cf::ACTOR_WANTS_BATTLE_START);
        return;
    }

    if (player()->checkObjFlags(cf::ACTOR_WANTS_BATTLE_END) != 0) {
        mInputFlags |= INPUT_BATTLE_END;
        return;
    }
    if (player()->hasActorStatus(cf::ACTOR_STATE_BATTLE) ||
        player()->hasActorStatus(cf::ACTOR_STATE_ATTACK) ||
        player()->hasActorStatus(cf::ACTOR_STATE_DODGE) ||
        player()->hasActorStatus(cf::ACTOR_STATE_GUARD) ||
        player()->hasActorStatus(cf::ACTOR_STATE_REPELLED)) {
        CArtsSelectState* sel = CMenuArtsSelect::getSelectState();
        if (sel == nullptr) {
            return;
        }
        if (sel->mKind) {
            return;
        }
        if (sel->mIndex) {
            return;
        }
        mInputFlags |= INPUT_BATTLE_END;
        CCharVoiceMan::noteEscapePressed();
    }
}

void cf::CtrlRemote::updateOrderButtons()
{
    cf::CfObject* target = findObjectById(CfObjectSelectorData::getInstance()->mPrimary.mResult);
    if (target == nullptr) {
        return;
    }
    cf::CfObjectActor* pl = player();
    if (!pl->hasActorStatus(cf::ACTOR_STATE_IN_BATTLE)) {
        return;
    }
    if (cf::CBattleManager::getInstance()->mChain.isRunning()) {
        return;
    }
    if (cf::CBattleManager::getInstance()->mVisionTell.isRunning()) {
        return;
    }
    if (cf::CfGameManager::getInstance()->testGameFlags(GAME_FLAG_VISION_EVENT)) {
        return;
    }
    u32 orderButton = getPadConfigEntry(BUTTON_ORDER);
    u32 held = getPad()->mHeldButtonFlags;
    if ((held & orderButton) != 0) {
        // Nobody to give orders to.
        cf::CBattleManager* bm = cf::CBattleManager::getInstance();
        if ((s32)bm->mPartyActors.size() <= 1) {
            return;
        }
        if (player()->mImpl->hasAnyFlags(cf::CfObjectImpl::FLAG_PAD_TURNS_CAMERA)) {
            return;
        }
        if (CMenuBattleCommu::isActive()) {
            return;
        }
        if (CMenuZeal::getInstance() != nullptr) {
            return;
        }
        u32 cancelButton = getPadConfigEntry(BUTTON_ORDER_CANCEL);
        u32 pressed = getPad()->mPressedButtonFlags;
        if ((pressed & cancelButton) != 0) {
            // Cancel every order.
            bool hadOrder = false;
            CfEnumListHolder holder1;
            cf::CfObjEnumList* list = holder1.get();
            list->clear();
            holder1.get()->startEnumObjects(cf::CfObjEnumList::ENUM_PC, 0);
            for (s32 i = 0;
                 i < holder1.get()->mObjList.mCount;
                 i++) {
                cf::CfObjectActor* acc = getObjectActor(holder1.get()->getObjectAt(i));
                if (acc->mOrderTargetId != 0 || (acc->ring.mFlags & cf::CAIActionRing::RING_ORDER_GIVEN) != 0) {
                    hadOrder = true;
                }
                acc->mOrderTargetId = 0;
                acc->ring.mFlags &= ~cf::CAIActionRing::RING_ORDER_GIVEN;
            }
            if (hadOrder) {
                CCharVoiceMan::enqueueCancelOrderVoice();
            }
        } else {
            u32 attackButton = getPadConfigEntry(BUTTON_ORDER_ATTACK);
            u32 pressed = getPad()->mPressedButtonFlags;
            if ((pressed & attackButton) != 0) {
                // Have everyone attack the selected target.
                bool isNewOrder = false;
                CfEnumListHolder holder2;
                cf::CfObjEnumList* list2 = holder2.get();
                list2->clear();
                holder2.get()->startEnumObjects(cf::CfObjEnumList::ENUM_PC, 0);
                for (s32 i = 0;
                     i < holder2.get()->mObjList.mCount;
                     i++) {
                    cf::CfObjectActor* acc = getObjectActor(holder2.get()->getObjectAt(i));
                    u32 targetId = target->getObjectId();
                    if (acc->mOrderTargetId != targetId ||
                        (acc->ring.mFlags & cf::CAIActionRing::RING_ORDER_GIVEN) != 0) {
                        isNewOrder = true;
                    }
                    acc->mOrderTargetId = targetId;
                    acc->ring.mFlags &= ~cf::CAIActionRing::RING_ORDER_GIVEN;
                }
                if (isNewOrder) {
                    CCharVoiceMan::enqueueAttackOrderVoice();
                    CTaskGameEff::createCasterEffect(0xBC,
                        static_cast<cf::CfObjectMove*>(getObjectActor(target)));
                }
            } else {
                u32 returnButton = getPadConfigEntry(BUTTON_ORDER_RETURN);
                u32 pressed = getPad()->mPressedButtonFlags;
                if ((pressed & returnButton) != 0) {
                    // Have everyone come back to the leader.
                    bool flag3 = false;
                    CfEnumListHolder holder3;
                    cf::CfObjEnumList* list3 = holder3.get();
                    list3->clear();
                    holder3.get()->startEnumObjects(cf::CfObjEnumList::ENUM_PC, 0);
                    for (s32 i = 0;
                         i < holder3.get()->mObjList.mCount;
                         i++) {
                        cf::CfObjectActor* acc = getObjectActor(holder3.get()->getObjectAt(i));
                        acc->mOrderTargetId = 0;
                        flag3 = true;
                        acc->ring.mFlags |= cf::CAIActionRing::RING_ORDER_GIVEN;
                    }
                    if (flag3) {
                        CCharVoiceMan::enqueueReturnOrderVoice();
                        CTaskGameEff::createCasterEffect(0xBC, static_cast<cf::CfObjectMove*>(player()));
                    }
                }
            }
        }
    }
}

// The player pressed the button of the prompt: answers the zeal menu, helps the member that needs it or, during a
// vision, gives a member a turn for one bar of the party gauge.
void cf::CtrlRemote::updatePromptButton()
{
    cf::CfObjectActor* target;
    u32 visionActorId;
    cf::CVision* vision;
    int isVisionPick;
    cf::CVisionSub* visionSub;

    CfObjectImplPc* impl = static_cast<CfObjectImplPc*>(player()->mImpl);
    int command = pickPartyCommand(&impl->mPartyCommand, impl->mActor, 0, nullptr);
    isVisionPick = impl->mPartyCommand.mVisionPick;

    if (cf::CBattleManager::getInstance()->mSuddenCommu.isActive()) {
        return;
    }

    u32 promptButton = getPadConfigEntry(BUTTON_PROMPT);
    u32 pressed = getPad()->mPressedButtonFlags;
    if ((pressed & promptButton) == 0) {
        return;
    }

    CMenuZeal* zeal = CMenuZeal::getInstance();
    if (zeal != nullptr) {
        u32 kind = zeal->mKind;
        if (kind == CMenuZeal::KIND_BATTLE_START) {
            switch (zeal->getZealResult()) {
            case CMenuZeal::RESULT_MISSED:
                impl->onZealFail();
                return;
            case CMenuZeal::RESULT_GOOD:
                impl->onZealSuccess(0);
                countBattleStartAffinity();
                zeal->addEffect(0);
                return;
            case CMenuZeal::RESULT_BEST:
                impl->onZealSuccess(1);
                countBattleStartAffinity();
                zeal->addEffect(1);
                break;
            }
            return;
        }

        if (kind == CMenuZeal::KIND_VISION) {
            visionSub = cf::CBattleManager::getInstance()->getActiveVision();
            if (visionSub != nullptr) {
                s32 result = zeal->getZealResult();
                if (result == CMenuZeal::RESULT_GOOD || result == CMenuZeal::RESULT_BEST) {
                    visionSub->mFlags |= cf::CVisionSub::VISION_ZEAL_DONE;
                }
            }
        }
    }

    cf::CfObjectActor* pl = player();
    if (pl->hasActorStatus(cf::ACTOR_STATE_ARTS)) {
        return;
    }

    target = impl->mPartyCommand.mTarget;
    cf::CAIActionSlot action;

    switch (command) {
    case cf::PARTY_COMMAND_REVIVE:
        action.setActionOn(target->getObjectId(), cf::CAIActionEntry::AI_ACTION_REVIVE, 0, 0, 0.0f);
        if (player()->mTarget[0] != nullptr) {
            player()->mTarget[0]->getCurrentActionId();
            player()->startAct(cf::ACTION_IDLE, 0, -1, 1);
        }
        break;
    case cf::PARTY_COMMAND_WAKE:
        action.setActionOn(target->getObjectId(), cf::CAIActionEntry::AI_ACTION_WAKE, 0, 0, 0.0f);
        if (player()->mTarget[0] != nullptr) {
            player()->mTarget[0]->getCurrentActionId();
            player()->startAct(cf::ACTION_IDLE, 0, -1, 1);
        }
        break;
    case cf::PARTY_COMMAND_HELP_UP:
        action.setActionOn(target->getObjectId(), cf::CAIActionEntry::AI_ACTION_HELP_UP, 0, 0, 0.0f);
        if (player()->mTarget[0] != nullptr) {
            player()->mTarget[0]->getCurrentActionId();
            player()->startAct(cf::ACTION_IDLE, 0, -1, 1);
        }
        break;
    case cf::PARTY_COMMAND_ENCOURAGE:
        action.setActionOn(target->getObjectId(), cf::CAIActionEntry::AI_ACTION_ENCOURAGE, 0, 0, 0.0f);
        if (player()->mTarget[0] != nullptr) {
            player()->mTarget[0]->getCurrentActionId();
            player()->startAct(cf::ACTION_IDLE, 0, -1, 1);
        }
        break;
    case cf::PARTY_COMMAND_8:
        action.setActionOn(target->getObjectId(), cf::CAIActionEntry::AI_ACTION_TYPE_60, 0, 0, 0.0f);
        if (player()->mTarget[0] != nullptr) {
            player()->mTarget[0]->getCurrentActionId();
            player()->startAct(cf::ACTION_IDLE, 0, -1, 1);
        }
        break;
    case cf::PARTY_COMMAND_VISION_TELL:
        if (isVisionPick != 1) {
            return;
        }
        {
            vision = &cf::CBattleManager::getInstance()->mVision;
            visionActorId = cf::CBattleManager::getInstance()->getActiveVision()->mActorId;
            if (cf::CBattleManager::getInstance()->mVisionTell.start(
                    player(), target, visionActorId) != 0) {
                CCharVoiceMan::enqueueVisionTellVoice(player(), target);
                vision->mIsTellUsed = 1;
                cf::CBattleManager::getInstance()->mPartyGauge.addClamped(-100);
            }
        }
        break;
    default:
        return;
    }

    player()->mImpl->setFlags(cf::CfObjectImpl::FLAG_NO_CONTROL, 1);
    if (action.entry.mType != cf::CAIActionEntry::AI_ACTION_NONE) {
        player()->pushActionFront(&action);
    }
    player()->setObjFlags(cf::ACTOR_WANTS_COMMAND);
    CMenuBattleCommu::brightOut();
}

// These belong to CfObjectImplPc but stand here.
void cf::CfObjectImplPc::onZealFail() {}

void cf::CfObjectImplPc::onZealSuccess(u32 result) {}

// Asks to draw the weapon at the target, talk or open a treasure box.
void cf::CtrlRemote::interactTarget()
{
    if (cf::CfGameManager::getInstance()->testGameFlags(GAME_FLAG_VISION_EVENT)) {
        return;
    }
    if (CMainMenu::getInstance() != nullptr) {
        return;
    }
    u32 mask = getPadConfigEntry(BUTTON_CAMERA);
    CPad* pad = getPad();
    if ((pad->mHeldButtonFlags & mask) != 0) {
        return;
    }
    if (player()->checkObjFlags(cf::ACTOR_WANTS_TALK) != 0) {
        mCtrlFlags |= CTRL_TALK;
        return;
    }
    if (!player()->mImpl->hasAnyFlags(cf::CfObjectImpl::FLAG_CAN_INTERACT)) {
        return;
    }
    u32 boxButton = getPadConfigEntry(BUTTON_TALK);
    u32 boxPressed = getActivePad()->mPressedButtonFlags;
    if ((boxPressed & boxButton) != 0) {
        mCtrlFlags |= CTRL_TALK | CTRL_TBOX;
        return;
    }
    u32 battleButton = getPadConfigEntry(BUTTON_BATTLE);
    u32 battlePressed = getActivePad()->mPressedButtonFlags;
    if ((battlePressed & battleButton) != 0) {
        mCtrlFlags |= CTRL_BATTLE;
    }
}

bool cf::CtrlRemote::isMoveAngleAbsolute()
{
    return player()->mImpl->hasAnyFlags(cf::CfObjectImpl::FLAG_NO_CONTROL);
}

bool cf::CtrlRemote::isTurnAllowed()
{
    if (player()->mImpl->hasAnyFlags(cf::CfObjectImpl::FLAG_NO_CONTROL)) {
        return true;
    }
    return !player()->mImpl->hasAnyFlags(cf::CfObjectImpl::FLAG_FACE_TARGET);
}
