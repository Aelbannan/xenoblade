#include "kyoshin/action/CActParamAnim.hpp"
#include "kyoshin/menu/CMenuSkipTimer.hpp"
#include "kyoshin/cf/voice/CCharVoiceMan.hpp"
#include "kyoshin/cf/CfCamBase.hpp"

#include "kyoshin/cf/CBattleManager.hpp"
#include "kyoshin/cf/CPartyGauge.hpp"
#include "kyoshin/cf/CtrlRemoteApi.hpp"
#include "kyoshin/cf/chain/CChainApi.hpp"
#include "kyoshin/cf/object/CActorParam.hpp"
#include "kyoshin/cf/CfMapItemManager.hpp"

#include "kyoshin/cf/CtrlRemote.hpp"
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

// Pad buttons of each action, for the Wii Remote and the classic controller.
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

// Pad button mask for action `index` in the active controller's layout.
u32 getPadConfigEntry(int index) {
    return cf::CfGameManager::isClassicController(-1) ? sPadMasksClassic[index]
                                                      : sPadMasks[index];
}

// Changes the standard table.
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

    menuBattleSweep();
    decideAction();
    updateBattleState();
    emptyHook();
    pollPadLatchBit();
    pollActionLatchBit8();
    menuComboSweep();
    artsWindowDispatch();
    parseActEntry();
    handleMenuSelect();
    interactTarget();
    updateAim();

    if (player()->checkObjFlags(cf::ACTOR_WANTS_TURN) != 0) {
        player()->mImpl->setObjectFlags(cf::CfObjectImpl::FLAG_NO_CONTROL, 1);
    }

    if (cf::CfGameManager::getInstance()->testGameFlags(GAME_FLAG_VISION_EVENT)) {
        return;
    }

    u32 mask = getPadConfigEntry(21);
    CPad* sub = getActivePad();
    if ((sub->mPressedButtonFlags & mask) != 0) {
        CUICfManager::queueMainMenu();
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
    cf::CfObjectMove* actionSrc = (cf::CfObjectMove*)findObjectById(CfObjectSelectorData::getInstance()->mPrimary.mResult);
    u32 vf14res = player()->mImpl->hasAnyFlags(cf::CfObjectImpl::FLAG_NO_CONTROL);
    int inBattle = cf::CBattleManager::getInstance()->mChain.isActive();
    int chainRunning = cf::CBattleManager::getInstance()->mChainState.isRunning();
    int blownAway = player()->hasActorStatus(cf::ACTOR_STATE_BLOWN_AWAY);

    {
        cf::CActParamAnimGame* sub3f60 = player()->mTarget[0];
        if (sub3f60 != nullptr) {
            if (blownAway != 0) {
                if (!sub3f60->mMoveFlags.test(cf::CActParamAnimGame::MOVE_FIXED_LEVEL)) {
                    sub3f60->mMoveFlags.set(cf::CActParamAnimGame::MOVE_FIXED_LEVEL);
                    ml::CVec3* pos = player()->getPosVector();
                    player()->mTarget[0]->mFixedLevelY = pos->y;
                }
            } else {
                if (cf::CfGameManager::getInstance()->testGameFlags(GAME_FLAG_VISION_EVENT) == 0) {
                    player()->getAnimTarget()->endClimb();
                }
            }
        }
    }

    // Status 0xB: sways.
    if (player()->isStatusActive(cf::BATTLE_STATUS_SWAY) != 0) {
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
    if (player()->hasActorStatus(cf::ACTOR_STATE_TALK) != 0 ||
        player()->hasActorStatus(2) != 0 ||
        player()->hasActorStatus(cf::ACTOR_STATE_BATTLE_END) != 0 ||
        player()->hasActorStatus(cf::ACTOR_STATE_TURNS) != 0 ||
        player()->hasActorStatus(cf::ACTOR_STATE_HELD) != 0 ||
        player()->isStatusActive(cf::BATTLE_STATUS_FAINT) != 0 ||
        player()->isStatusActive(cf::BATTLE_STATUS_SLEEP) != 0 ||
        player()->isStatusActive(0xa) != 0 ||
        player()->isStatusActive(cf::BATTLE_STATUS_SWAY) != 0 ||
        (getGimmickGlobal()->mFlags & CGimmickGlobal::FLAG_NO_CONTROL) != 0 ||
        CMenuSkipTimer::isCreated() != 0 ||
        (gmGameFlags & (GAME_FLAG_PC_CTRL_OFF | GAME_FLAG_EVENT_SCRIPT | GAME_FLAG_GIMMICK_JUMP |
                        GAME_FLAG_TBOX_OPENING | GAME_FLAG_VISION_EVENT | GAME_FLAG_MINING)) != 0 ||
        gmTestPauseFlags(PAUSE_FLAG_WAIT_POP | PAUSE_FLAG_WAIT_NEAR_POP | PAUSE_FLAG_PAD_DISABLED) ||
        cf::CfPadTask::isInputDisabled() != 0 ||
        inBattle != 0 ||
        chainRunning != 0 ||
        (player()->getAnimTarget() != nullptr && player()->getAnimTarget()->isHeld())) {
        if (vf14res == 0 || mMoveRate > 0.0f) {
            player()->mImpl->setObjectFlags(cf::CfObjectImpl::FLAG_NO_CONTROL, 1);
            if (player()->isStatusActive(cf::BATTLE_STATUS_SWAY) == 0) {
                mMoveRate = 0.0f;
            }
            if (player()->hasActorStatus(cf::ACTOR_STATE_BATTLE_END) != 0 ||
                player()->isStatusActive(cf::BATTLE_STATUS_FAINT) != 0 ||
                cf::CfGameManager::getInstance()->testGameFlags(GAME_FLAG_VISION_EVENT) != 0) {
                mStickAngle = 0.0f;
                if (player()->mTarget[0] != nullptr) {
                    player()->mTarget[0]->mFlags.set(CActParamAnim::ANIM_KEEP_HEADING);
                }
            }
        }
        if (inBattle != 0 || chainRunning != 0) {
            approachActionTarget();
        } else {
            return;
        }
    } else {
        if (vf14res != 0 && player()->checkObjFlags(cf::ACTOR_WANTS_TURN) == 0) {
            if (player()->hasActorStatus(cf::ACTOR_STATE_IDLE) != 0 ||
                player()->hasActorStatus(cf::ACTOR_STATE_BATTLE) != 0 ||
                player()->hasActorStatus(cf::ACTOR_STATE_ANY_ACTION) != 0) {
                player()->mImpl->setObjectFlags(cf::CfObjectImpl::FLAG_NO_CONTROL, 0);
            }
        }

        // Manual control: any stick axis beyond +/-10, or the menu button.
        if (ml::math::abs(getActivePad()->mLStickX) > 10 ||
            ml::math::abs(getActivePad()->mLStickY) > 10 ||
            ml::math::abs(getActivePad()->mRStickX) > 10 ||
            ml::math::abs(getActivePad()->mRStickY) > 10 ||
            isPressed(getPadConfigEntry(2))) {
            mInputFlags.set(INPUT_STICK);
        }

        // In battle within 15 metres of the target: face it.
        if (player()->hasActorStatus(cf::ACTOR_STATE_IN_BATTLE) != 0) {
            if (actionSrc != nullptr &&
                (actionSrc->getPos() - player()->getPos()).lenSq() < 225.0f) {
                if (player()->mImpl->hasAnyFlags(cf::CfObjectImpl::FLAG_FACE_TARGET) == 0) {
                    player()->mImpl->setObjectFlags(cf::CfObjectImpl::FLAG_FACE_TARGET, 1);
                }
            } else {
                if (player()->mImpl->hasAnyFlags(cf::CfObjectImpl::FLAG_FACE_TARGET) != 0) {
                    player()->mImpl->clearObjectFlags(cf::CfObjectImpl::FLAG_FACE_TARGET);
                }
            }
        } else {
            if (player()->mImpl->hasAnyFlags(cf::CfObjectImpl::FLAG_FACE_TARGET) != 0) {
                player()->mImpl->clearObjectFlags(cf::CfObjectImpl::FLAG_FACE_TARGET);
            }
        }

        // Direction bits relative to the target.
        if (player()->hasActorStatus(cf::ACTOR_STATE_ARTS) == 0) {
            if (actionSrc == nullptr || player()->mImpl->hasAnyFlags(cf::CfObjectImpl::FLAG_FACE_TARGET) == 0) {
                if (mInputFlags.test(INPUT_STICK)) {
                    mInputFlags.set(INPUT_FORWARD);
                }
            } else {
                const ml::CVec3* pSelf = player()->getPosVector();
                const ml::CVec3* pSrc = actionSrc->getPosVector();
                ml::CVec3 d = *pSrc - *pSelf;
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

        if (player()->hasActorStatus(cf::ACTOR_STATE_DEFEATED) == 0 &&
            player()->hasActorStatus(cf::ACTOR_STATE_REVIVE) == 0 &&
            player()->hasActorStatus(cf::ACTOR_STATE_FLINCH) == 0 &&
            player()->hasActorStatus(cf::ACTOR_STATE_GUARD) == 0 &&
            player()->hasActorStatus(cf::ACTOR_STATE_ANY_DOWN) == 0) {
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

        if (player()->isStatusActive(cf::BATTLE_STATUS_NO_MOVE) != 0 ||
            player()->isStatusActive(cf::BATTLE_STATUS_BIND) != 0 ||
            player()->hasActorStatus(cf::ACTOR_STATE_HELD) != 0) {
            mMoveRate = 0.0f;
            if (player()->mImpl->hasAnyFlags(cf::CfObjectImpl::FLAG_FACE_TARGET) == 0) {
                if (player()->getAnimTarget() != nullptr) {
                    if ((player()->getAnimTarget()->mClimbFlags & cf::CActParamAnimGame::CLIMB_ACTIVE) == 0) {
                        player()->setRotY(mMoveAngle);
                    }
                } else {
                    player()->setRotY(mMoveAngle);
                }
            }
        }

        if (player()->hasActorStatus(cf::ACTOR_STATE_IN_BATTLE) != 0) {
            if (player()->hasActorStatus(cf::ACTOR_STATE_KNOCK_BACK) == 0 &&
                blownAway == 0) {
                mMoveRate = getInputRate() * 0.81f;
            }
        }

        mMoveRate = getInputRate() * player()->getSpeedRate();
    }

    if ((player()->hasActorStatus(cf::ACTOR_STATE_IDLE) != 0 ||
         player()->hasActorStatus(cf::ACTOR_STATE_BATTLE) != 0 ||
         player()->hasActorStatus(cf::ACTOR_STATE_ATTACK) != 0 ||
         player()->hasActorStatus(cf::ACTOR_STATE_ANY_CAST) != 0) &&
        player()->checkObjFlags(cf::ACTOR_WANTS_TURN) != 0) {
        cf::CfObjectActor* other = getObjectActor(findObjectById((s32)player()->getTargetId()));
        if (other != nullptr) {
            const ml::CVec3* pSelf = player()->getPosVector();
            const ml::CVec3* pOther = other->getPosVector();
            ml::CVec3 d = *pOther - *pSelf;
            f32 ang = ml::math::atan2Rad(d.x, d.z);
            mMoveRate = 0.0f;
            mMoveAngle = ang;
            player()->setRotY(mMoveAngle);
        }
        player()->clearObjFlags(cf::ACTOR_WANTS_TURN);
    }

    if (cf::CBattleManager::getInstance()->mChain.HasMemberEntry(mPlayer) != 0 &&
        player()->hasActorStatus(cf::ACTOR_STATE_ANY_ACTION) != 0) {
        cf::CActorMove* stats = player()->getMove();
        cf::CfObjectActor* t = getObjectActor(findObjectById((s32)stats->mTargetId));
        if (t != nullptr && player() != t) {
            const ml::CVec3* pSelf = player()->getPosVector();
            const ml::CVec3* pT = t->getPosVector();
            ml::CVec3 d = *pT - *pSelf;
            mMoveAngle = ml::math::atan2Rad(d.x, d.z);
            player()->setRotY(mMoveAngle);
        }
    }
}

float cf::CActorParam::getSpeedRate() { return mCurrentStats.speedRate; }

// Input flag 1: the button of pad entry 2 is pressed while nothing is selected.
void cf::CtrlRemote::pollPadLatchBit()
{
    bool flag = true;
    if (cf::CfGameManager::getInstance()->testGameFlags(GAME_FLAG_VISION_EVENT) != 0) {
        return;
    }
    if (player()->isStatusActive(cf::BATTLE_STATUS_FAINT) != 0 ||
        player()->isStatusActive(cf::BATTLE_STATUS_BIND) != 0) {
        flag = false;
    }
    if (player()->hasActorStatus(cf::ACTOR_STATE_TALK) != 0 ||
        player()->hasActorStatus(2) != 0) {
        flag = false;
    }
    if (player()->mImpl->hasAnyFlags(cf::CfObjectImpl::FLAG_CAN_INTERACT) != 0) {
        flag = false;
    }
    if (CMainMenu::getInstance() != nullptr) {
        flag = false;
    }
    if (player()->mImpl->hasAnyFlags(cf::CfObjectImpl::FLAG_PAD_TURNS_CAMERA) != 0) {
        flag = false;
    }
    if (player()->hasActorStatus(cf::ACTOR_STATE_IDLE) == 0 &&
        player()->hasActorStatus(cf::ACTOR_STATE_JUMP) == 0) {
        flag = false;
    }
    if (CfObjectSelectorData::getInstance()->mPrimary.mResult != 0) {
        flag = false;
    }
    if (flag) {
        u32 jumpButton = getPadConfigEntry(2);
        u32 pressed = getActivePad()->mPressedButtonFlags;
        if ((pressed & jumpButton) != 0) {
            if (cf::CfGameManager::isClassicController(-1) != 0 &&
                (getActivePad()->mHeldButtonFlags & PAD_INPUT_FLAG_CLASSIC_L)) {
                return;
            }
            u32 jumpButton = getPadConfigEntry(2);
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

    if (player()->hasActorStatus(cf::ACTOR_STATE_TALK) != 0 ||
        player()->hasActorStatus(2) != 0) {
        return;
    }
    int lookAtTarget = 0;
    int lookFree = 0;

    u32 turnButton = getPadConfigEntry(16);
    CPad* pad = getPad();
    player()->mImpl->setObjectFlags(cf::CfObjectImpl::FLAG_PAD_TURNS_CAMERA, (pad->mHeldButtonFlags & turnButton) != 0);

    if (player()->hasActorStatus(cf::ACTOR_STATE_IN_BATTLE) != 0) {
        if (cf::CfGameManager::isClassicController(-1) != 0) {
            u32 button = getPadConfigEntry(18);
            CPad* pad = getPad();
            if ((pad->mShortPressButtonFlags & button) != 0) {
                if ((camera->mFlags.mBits & cf::CfCam::CAM_TURN_BY_BUTTON) != 0) {
                    lookAtTarget = 1;
                    camera->clearFlag(cf::CfCam::CAM_KEEP_DIRECTION);
                    camera->clearFlag(cf::CfCam::CAM_TURN_BY_BUTTON);
                } else {
                    if (player()->mImpl->hasAnyFlags(cf::CfObjectImpl::FLAG_AIM_SUSPENDED) == 0) {
                        lookAtTarget = 1;
                        camera->clearFlag(cf::CfCam::CAM_KEEP_DIRECTION);
                    } else {
                        lookFree = 1;
                        camera->setFlag(cf::CfCam::CAM_KEEP_DIRECTION, 1);
                        player()->mImpl->clearObjectFlags(cf::CfObjectImpl::FLAG_AIM_SUSPENDED);
                    }
                }
            } else {
                u32 button = getPadConfigEntry(18);
                CPad* pad = getPad();
                if ((pad->mReleasedButtonFlags & button) != 0) {
                    if ((camera->mFlags.mBits & cf::CfCam::CAM_TURN_BY_BUTTON) != 0) {
                        lookAtTarget = 1;
                        camera->clearFlag(cf::CfCam::CAM_KEEP_DIRECTION);
                        camera->clearFlag(cf::CfCam::CAM_TURN_BY_BUTTON);
                    } else {
                        if (player()->mImpl->hasAnyFlags(cf::CfObjectImpl::FLAG_AIM_SUSPENDED) == 0) {
                            lookFree = 1;
                            camera->setFlag(cf::CfCam::CAM_KEEP_DIRECTION, 1);
                            player()->mImpl->clearObjectFlags(cf::CfObjectImpl::FLAG_AIM_SUSPENDED);
                        } else {
                            lookAtTarget = 1;
                            camera->clearFlag(cf::CfCam::CAM_KEEP_DIRECTION);
                        }
                    }
                } else {
                    u32 button = getPadConfigEntry(29);
                    CPad* pad = getPad();
                    if ((pad->mReleasedButtonFlags & button) != 0) {
                        camera->setFlag(cf::CfCam::CAM_KEEP_DIRECTION, 1);
                        u32 button = getPadConfigEntry(18);
                        CPad* pad = getPad();
                        if ((pad->mHeldButtonFlags & button) == 0) {
                            player()->mImpl->clearObjectFlags(cf::CfObjectImpl::FLAG_AIM_SUSPENDED);
                        }
                    } else {
                        u32 button = getPadConfigEntry(18);
                        CPad* pad = getPad();
                        if ((pad->mHeldButtonFlags & button) != 0 ||
                            (getPad()->mHeldButtonFlags & getPadConfigEntry(29)) != 0) {
                            u32 cameraFlags = camera->mFlags.mBits;
                            if ((cameraFlags & cf::CfCam::CAM_TURN_BY_BUTTON) == 0) {
                                if ((cameraFlags & cf::CfCam::CAM_AIM) != 0) {
                                    player()->mImpl->setObjectFlags(cf::CfObjectImpl::FLAG_AIM_SUSPENDED, 1);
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
            u32 button = getPadConfigEntry(18);
            CPad* pad = getPad();
            if ((pad->mShortPressButtonFlags & button) != 0) {
                if (player()->mImpl->hasAnyFlags(cf::CfObjectImpl::FLAG_AIM_SUSPENDED) == 0) {
                    if ((camera->mFlags.mBits & cf::CfCam::CAM_AIM) != 0) {
                        lookFree = 1;
                    } else {
                        lookAtTarget = 1;
                    }
                } else {
                    player()->mImpl->clearObjectFlags(cf::CfObjectImpl::FLAG_AIM_SUSPENDED);
                    camera->setFlag(cf::CfCam::CAM_KEEP_DIRECTION, 1);
                }
                camera->clearFlag(cf::CfCam::CAM_TURN_BY_BUTTON);
            } else {
                u32 button = getPadConfigEntry(18);
                CPad* pad = getPad();
                if ((pad->mReleasedButtonFlags & button) != 0) {
                    if ((camera->mFlags.mBits & cf::CfCam::CAM_TURN_BY_BUTTON) == 0) {
                        player()->mImpl->clearObjectFlags(cf::CfObjectImpl::FLAG_AIM_SUSPENDED);
                        camera->setFlag(cf::CfCam::CAM_KEEP_DIRECTION, 1);
                    }
                    camera->clearFlag(cf::CfCam::CAM_TURN_BY_BUTTON);
                } else {
                    u32 cameraFlags = camera->mFlags.mBits;
                    if ((cameraFlags & cf::CfCam::CAM_AIM) != 0) {
                        u32 button = getPadConfigEntry(18);
                        CPad* pad = getPad();
                        if ((pad->mHeldButtonFlags & button) != 0) {
                            if ((camera->mFlags.mBits & cf::CfCam::CAM_TURN_BY_BUTTON) == 0) {
                                lookFree = 1;
                                player()->mImpl->setObjectFlags(cf::CfObjectImpl::FLAG_AIM_SUSPENDED, 1);
                            } else {
                                u32 button = getPadConfigEntry(28);
                                CPad* pad = getPad();
                                if ((pad->mHeldButtonFlags & button) != 0) {
                                    lookFree = 1;
                                    player()->mImpl->setObjectFlags(cf::CfObjectImpl::FLAG_AIM_SUSPENDED, 1);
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
                        u32 button = getPadConfigEntry(18);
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

    if (player()->hasActorStatus(cf::ACTOR_STATE_OUT_OF_BATTLE) != 0) {
        u32 button = getPadConfigEntry(19);
        CPad* pad = getPad();
        if ((pad->mShortPressButtonFlags & button) != 0 &&
            (camera->mFlags.mBits & (cf::CfCam::CAM_TURN_BEHIND | cf::CfCam::CAM_TURNING)) == 0) {
            camera->setFlag(cf::CfCam::CAM_TURN_BEHIND, 1);
        }
    }

    camera->setFlag(cf::CfCam::CAM_NO_PAD_X | cf::CfCam::CAM_NO_PAD_Y,
                    player()->mImpl->hasAnyFlags(cf::CfObjectImpl::FLAG_PAD_TURNS_CAMERA) == 0);
}

// Target selection: button entry 7 asks for a target (control flag 0x200), entry 1 cancels it
// (0x400), entries 8 and 9 step to the next one (0x100000/0x80000).
void cf::CtrlRemote::menuBattleSweep()
{
    cf::CfGameManager::getInstance();
    cf::CfGameManager::getCamera();
    cf::CfObjectMove* actionSrc =
        (cf::CfObjectMove*)findObjectById(
            (s32)CfObjectSelectorData::getInstance()->mPrimary.mResult);
    if (cf::CfGameManager::getInstance()->testGameFlags(GAME_FLAG_VISION_EVENT) != 0) {
        return;
    }

    if (mPlayer->hasActorStatus(cf::ACTOR_STATE_TALK) != 0 ||
        mPlayer->hasActorStatus(2) != 0) {
        return;
    }
    if (CMainMenu::getInstance() != nullptr) {
        return;
    }
    if (mPlayer->mImpl->hasAnyFlags(cf::CfObjectImpl::FLAG_PAD_TURNS_CAMERA) != 0) {
        return;
    }

    int wantTarget = 0;
    int wantLockOn = 0;

    if (actionSrc == nullptr) {
        // No target yet.
        if ((getActivePad()->mHeldButtonFlags & getPadConfigEntry(7)) != 0) {
            int keep = (getActivePad()->mTurboPressButtonFlags & getPadConfigEntry(8)) != 0 ||
                       (getActivePad()->mTurboPressButtonFlags & getPadConfigEntry(9)) != 0;
            if (cf::CfGameManager::isClassicController(-1) == 0) {
                keep = keep || (getActivePad()->mLongHoldButtonFlags & getPadConfigEntry(7)) != 0;
            }
            if (keep != 0 && mPlayer->mImpl->hasAnyFlags(cf::CfObjectImpl::FLAG_TARGET_CANCELLED) == 0) {
                wantTarget = 1;
            }
        } else {
            if ((getActivePad()->mShortPressButtonFlags & getPadConfigEntry(7)) != 0) {
                wantTarget = 1;
            } else {
                mPlayer->mImpl->clearObjectFlags(cf::CfObjectImpl::FLAG_TARGET_CANCELLED);
            }
        }
    } else {
        if ((getActivePad()->mShortPressButtonFlags & getPadConfigEntry(7)) != 0) {
            if (cf::CfGameManager::isClassicController(-1) == 0) {
                wantLockOn = 1;
                wantTarget = 1;
            } else if ((getActivePad()->mHeldButtonFlags & PAD_INPUT_FLAG_CLASSIC_ZR) != 0) {
                wantLockOn = 1;
                wantTarget = 1;
            }
        }
        if (((getActivePad()->mTurboPressButtonFlags & getPadConfigEntry(5)) != 0 &&
             (getActivePad()->mHeldButtonFlags & getPadConfigEntry(7)) != 0) ||
            mPlayer->mImpl->hasAnyFlags(cf::CfObjectImpl::FLAG_TARGET_CANCELLED) != 0) {
            if (mPlayer->isStatusActive(cf::BATTLE_STATUS_TARGET_LOCK) == 0) {
                if (mPlayer->hasActorStatus(cf::ACTOR_STATE_IDLE) != 0) {
                    wantLockOn = 1;
                } else {
                    mPlayer->mImpl->clearObjectFlags(cf::CfObjectImpl::FLAG_TARGET_CANCELLED);
                }
            }
        } else if ((getActivePad()->mPressedButtonFlags & getPadConfigEntry(1)) != 0) {
            if (mPlayer->hasActorStatus(cf::ACTOR_STATE_IDLE) != 0 &&
                mPlayer->isStatusActive(cf::BATTLE_STATUS_TARGET_LOCK) == 0) {
                if ((getActivePad()->mHeldButtonFlags & getPadConfigEntry(16)) == 0) {
                    wantLockOn = 1;
                }
            }
        }
    }

    if (wantLockOn != 0) {
        if (mPlayer->checkObjFlags(cf::ACTOR_WANTS_BATTLE_START) == 0) {
            mPlayer->mImpl->setObjectFlags(cf::CfObjectImpl::FLAG_TARGET_CANCELLED, 1);
            mCtrlFlags |= CTRL_TARGET_CANCEL;
            if ((getActivePad()->mHeldButtonFlags & getPadConfigEntry(7)) == 0) {
                mPlayer->mImpl->clearObjectFlags(cf::CfObjectImpl::FLAG_TARGET_CANCELLED);
            }
        }
    }
    if (wantTarget != 0) {
        // Ask the selector for a target.
        mPlayer->mImpl->clearObjectFlags(cf::CfObjectImpl::FLAG_TARGET_CANCELLED);
        mCtrlFlags = (mCtrlFlags & ~CTRL_TARGET_CANCEL) | CTRL_RETARGET;
        if (mPlayer->hasActorStatus(cf::ACTOR_STATE_IN_BATTLE) == 0) {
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
    if ((CfObjectSelectorData::getInstance()->mFlags & 2) == 0) {
        return;
    }
    if ((getActivePad()->mHeldButtonFlags & getPadConfigEntry(7)) == 0) {
        return;
    }
    if (mPlayer->hasActorStatus(cf::ACTOR_STATE_ANY_DOWN) != 0 ||
        mPlayer->isStatusActive(cf::BATTLE_STATUS_FAINT) != 0 ||
        mPlayer->isStatusActive(cf::BATTLE_STATUS_TARGET_LOCK) != 0) {
        CfObjectSelectorData::getInstance()->setActive(1);
    }
    if ((CfObjectSelectorData::getInstance()->mFlags & 2) == 0) {
        return;
    }
    if (CfObjectSelectorData::getInstance()->testFlagBit10() != 0) {
        return;
    }
    if (cf::CfGameManager::isClassicController(-1) != 0 &&
        (getActivePad()->mHeldButtonFlags & PAD_INPUT_FLAG_CLASSIC_ZR) != 0) {
        return;
    }
    if ((getActivePad()->mTurboPressButtonFlags & getPadConfigEntry(9)) != 0) {
        mCtrlFlags |= CTRL_NEXT_TARGET;
        return;
    }
    if ((getActivePad()->mTurboPressButtonFlags & getPadConfigEntry(8)) != 0) {
        mCtrlFlags |= CTRL_PREV_TARGET;
    }
}

// Drawing and putting away the weapon: input flags 4 and 8. (name-guess)
void cf::CtrlRemote::pollActionLatchBit8()
{
    cf::CfGameManager::getInstance();
    cf::CfGameManager::getCamera();
    cf::CfObject* handle = findObjectById(CfObjectSelectorData::getInstance()->mPrimary.mResult);
    if (cf::CfGameManager::getInstance()->testGameFlags(GAME_FLAG_VISION_EVENT)) {
        return;
    }

    if (player()->hasActorStatus(cf::ACTOR_STATE_TALK) != 0 ||
        player()->hasActorStatus(2) != 0) {
        return;
    }

    if (CMainMenu::getInstance() != nullptr) {
        return;
    }
    if (player()->mImpl->hasAnyFlags(cf::CfObjectImpl::FLAG_NO_CONTROL) != 0) {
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
        if (player()->hasActorStatus(cf::ACTOR_STATE_IN_BATTLE) == 0 ||
            player()->hasActorStatus(cf::ACTOR_STATE_COMMAND) != 0) {
            cf::CActParamAnimGame* sub3f60 = player()->mTarget[0];
            if (sub3f60 != nullptr && (sub3f60->mMoveFlags & cf::CActParamAnimGame::MOVE_IN_WATER) == 0) {
                if (getObjectActor(handle) != nullptr) {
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

    if (player()->hasActorStatus(cf::ACTOR_STATE_IDLE) != 0 ||
        player()->hasActorStatus(0xe) != 0 ||
        player()->hasActorStatus(cf::ACTOR_STATE_BATTLE_END) != 0 ||
        player()->hasActorStatus(cf::ACTOR_STATE_COMMAND) != 0) {
        if (player()->mImpl->hasAnyFlags(cf::CfObjectImpl::FLAG_PAD_TURNS_CAMERA) != 0) {
            return;
        }
        cf::CActParamAnimGame* sub3f60 = player()->mTarget[0];
        if (sub3f60 == nullptr) {
            return;
        }
        if (sub3f60->mMoveFlags & cf::CActParamAnimGame::MOVE_IN_WATER) {
            return;
        }
        if (player()->mImpl->hasAnyFlags(cf::CfObjectImpl::FLAG_TARGET_CANCELLED) != 0) {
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
        if (player()->mImpl->hasAnyFlags(cf::CfObjectImpl::FLAG_CAN_INTERACT) != 0) {
            return;
        }
        if (getObjectActor(handle) == nullptr) {
            return;
        }
        player()->setObjFlags(cf::ACTOR_WANTS_BATTLE_START);
        return;
    }

    if (player()->checkObjFlags(cf::ACTOR_WANTS_BATTLE_END) != 0) {
        mInputFlags |= INPUT_BATTLE_END;
        return;
    }
    if (player()->hasActorStatus(cf::ACTOR_STATE_BATTLE) != 0 ||
        player()->hasActorStatus(cf::ACTOR_STATE_ATTACK) != 0 ||
        player()->hasActorStatus(cf::ACTOR_STATE_FLINCH) != 0 ||
        player()->hasActorStatus(cf::ACTOR_STATE_GUARD) != 0 ||
        player()->hasActorStatus(cf::ACTOR_STATE_REPELLED) != 0) {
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
        CCharVoiceMan::flagPendingVoice();
    }
}

void cf::CtrlRemote::menuComboSweep()
{
    cf::CfObject* handle = findObjectById(CfObjectSelectorData::getInstance()->mPrimary.mResult);
    if (handle == nullptr) {
        return;
    }
    cf::CfObjectActor* pl = player();
    if (pl->hasActorStatus(cf::ACTOR_STATE_IN_BATTLE) == 0) {
        return;
    }
    if (cf::CBattleManager::getInstance()->mChain.isActive() != 0) {
        return;
    }
    if (cf::CBattleManager::getInstance()->mChainState.isRunning()) {
        return;
    }
    if (cf::CfGameManager::getInstance()->testGameFlags(GAME_FLAG_VISION_EVENT) != 0) {
        return;
    }
    u32 orderButton = getPadConfigEntry(24);
    u32 held = getPad()->mHeldButtonFlags;
    if ((held & orderButton) != 0) {
        // Nobody to give orders to.
        cf::CBattleManager* bm = cf::CBattleManager::getInstance();
        if ((s32)bm->mActorList2.size() <= 1) {
            return;
        }
        if (player()->mImpl->hasAnyFlags(cf::CfObjectImpl::FLAG_PAD_TURNS_CAMERA) != 0) {
            return;
        }
        if (CMenuBattleCommu::isActive() != 0) {
            return;
        }
        if (CMenuZeal::getInstance() != nullptr) {
            return;
        }
        u32 cancelButton = getPadConfigEntry(26);
        u32 pressed = getPad()->mPressedButtonFlags;
        if ((pressed & cancelButton) != 0) {
            // Cancel every order.
            bool flag = false;
            CfEnumListHolder holder1;
            cf::CfObjEnumList* list = holder1.get();
            list->clear();
            holder1.get()->startEnumObjects(cf::CfObjEnumList::ENUM_PC, 0);
            for (s32 i = 0;
                 i < holder1.get()->mObjList.mCount;
                 i++) {
                cf::CfObjectActor* acc = getObjectActor(holder1.get()->getObjectAt(i));
                if (acc->mOrderTargetId != 0 || (acc->ring.mFlags & cf::CAIActionRing::RING_ORDER_GIVEN) != 0) {
                    flag = true;
                }
                acc->mOrderTargetId = 0;
                acc->ring.mFlags &= ~cf::CAIActionRing::RING_ORDER_GIVEN;
            }
            if (flag) {
                CCharVoiceMan::enqueueOrderVoice1();
            }
        } else {
            u32 attackButton = getPadConfigEntry(25);
            u32 pressed = getPad()->mPressedButtonFlags;
            if ((pressed & attackButton) != 0) {
                // Have everyone attack the selected target.
                bool flag2 = false;
                CfEnumListHolder holder2;
                cf::CfObjEnumList* list2 = holder2.get();
                list2->clear();
                holder2.get()->startEnumObjects(cf::CfObjEnumList::ENUM_PC, 0);
                for (s32 i = 0;
                     i < holder2.get()->mObjList.mCount;
                     i++) {
                    cf::CfObjectActor* acc = getObjectActor(holder2.get()->getObjectAt(i));
                    u32 targetId = handle->getObjectId();
                    if (acc->mOrderTargetId != targetId ||
                        (acc->ring.mFlags & cf::CAIActionRing::RING_ORDER_GIVEN) != 0) {
                        flag2 = true;
                    }
                    acc->mOrderTargetId = targetId;
                    acc->ring.mFlags &= ~cf::CAIActionRing::RING_ORDER_GIVEN;
                }
                if (flag2) {
                    CCharVoiceMan::enqueueOrderVoice0();
                    CTaskGameEff::bindIndexedEffect(0xBC,
                        static_cast<cf::CfObjectMove*>(getObjectActor(handle)));
                }
            } else {
                u32 returnButton = getPadConfigEntry(27);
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
                        CCharVoiceMan::enqueueOrderVoice2();
                        CTaskGameEff::bindIndexedEffect(0xBC, static_cast<cf::CfObjectMove*>(player()));
                    }
                }
            }
        }
    }
}

// Runs the choice the player made in the party gauge or vision prompt: starts the action for it
// or, with a full gauge, the chain attack.
void cf::CtrlRemote::artsWindowDispatch()
{
    cf::CfObjectActor* target;
    u32 chainId;
    cf::CVision* vision;
    int bmFlag;
    cf::CVisionSub* ea;

    CfObjectImplPc* sub = static_cast<CfObjectImplPc*>(player()->mImpl);
    int mode = pickChainTarget(&sub->mChainPick, sub->mActor, 0, nullptr);
    bmFlag = sub->mChainPick.mVisionPick;

    if (cf::CBattleManager::getInstance()->mSuddenCommu.isStateActive() != 0) {
        return;
    }

    u32 mask = getPadConfigEntry(22);
    u32 menuState = getPad()->mPressedButtonFlags;
    if ((menuState & mask) == 0) {
        return;
    }

    CMenuZeal* fd = CMenuZeal::getInstance();
    if (fd != nullptr) {
        u32 sel = fd->mKind;
        if (sel == 1) {
            switch (fd->getZealResult()) {
            case 0:
                sub->onZealFail();
                return;
            case 1:
                sub->onZealSuccess(0);
                tickAwardCounter29();
                fd->addEffect(0);
                return;
            case 2:
                sub->onZealSuccess(1);
                tickAwardCounter29();
                fd->addEffect(1);
                break;
            }
            return;
        }

        if (sel == 5) {
            ea = cf::CBattleManager::getInstance()->getActiveVision();
            if (ea != nullptr) {
                s32 page = fd->getZealResult();
                if ((u32)(page - 1) <= 1) {
                    ea->mFlags |= cf::CVisionSub::VISION_ZEAL_DONE;
                }
            }
        }
    }

    cf::CfObjectActor* pl = player();
    if (pl->hasActorStatus(cf::ACTOR_STATE_ARTS) != 0) {
        return;
    }

    target = sub->mChainPick.mTarget;
    cf::CAIActionSlot prm;

    switch (mode) {
    case 1:
        prm.mTargetId = target->getObjectId();
        prm.entry.mType = cf::CAIActionEntry::AI_ACTION_TYPE_53;
        prm.entry.mRate = 100;
        prm.mArtsSlot = 0;
        prm.mDelay = 0.0f;
        prm.entry.flags = 0;
        prm.entry.mTarget = cf::CAIActionEntry::AI_ACTION_TARGET_PASSTHROUGH;
        if (player()->mTarget[0] != nullptr) {
            player()->mTarget[0]->getCurrentActionId();
            player()->startAct(cf::ACTION_IDLE, 0, -1, 1);
        }
        break;
    case 2:
        prm.mTargetId = target->getObjectId();
        prm.entry.mType = cf::CAIActionEntry::AI_ACTION_TYPE_54;
        prm.entry.mRate = 100;
        prm.mArtsSlot = 0;
        prm.mDelay = 0.0f;
        prm.entry.flags = 0;
        prm.entry.mTarget = cf::CAIActionEntry::AI_ACTION_TARGET_PASSTHROUGH;
        if (player()->mTarget[0] != nullptr) {
            player()->mTarget[0]->getCurrentActionId();
            player()->startAct(cf::ACTION_IDLE, 0, -1, 1);
        }
        break;
    case 3:
        prm.mTargetId = target->getObjectId();
        prm.entry.mType = cf::CAIActionEntry::AI_ACTION_TYPE_55;
        prm.entry.mRate = 100;
        prm.mArtsSlot = 0;
        prm.mDelay = 0.0f;
        prm.entry.flags = 0;
        prm.entry.mTarget = cf::CAIActionEntry::AI_ACTION_TARGET_PASSTHROUGH;
        if (player()->mTarget[0] != nullptr) {
            player()->mTarget[0]->getCurrentActionId();
            player()->startAct(cf::ACTION_IDLE, 0, -1, 1);
        }
        break;
    case 7:
        prm.mTargetId = target->getObjectId();
        prm.entry.mType = cf::CAIActionEntry::AI_ACTION_TYPE_59;
        prm.entry.mRate = 100;
        prm.mArtsSlot = 0;
        prm.mDelay = 0.0f;
        prm.entry.flags = 0;
        prm.entry.mTarget = cf::CAIActionEntry::AI_ACTION_TARGET_PASSTHROUGH;
        if (player()->mTarget[0] != nullptr) {
            player()->mTarget[0]->getCurrentActionId();
            player()->startAct(cf::ACTION_IDLE, 0, -1, 1);
        }
        break;
    case 8:
        prm.mTargetId = target->getObjectId();
        prm.entry.mType = cf::CAIActionEntry::AI_ACTION_TYPE_60;
        prm.entry.mRate = 100;
        prm.mArtsSlot = 0;
        prm.mDelay = 0.0f;
        prm.entry.flags = 0;
        prm.entry.mTarget = cf::CAIActionEntry::AI_ACTION_TARGET_PASSTHROUGH;
        if (player()->mTarget[0] != nullptr) {
            player()->mTarget[0]->getCurrentActionId();
            player()->startAct(cf::ACTION_IDLE, 0, -1, 1);
        }
        break;
    case 4:
        if (bmFlag != 1) {
            return;
        }
        {
            vision = &cf::CBattleManager::getInstance()->mVision;
            chainId = cf::CBattleManager::getInstance()->getActiveVision()->mActorId;
            if (cf::CBattleManager::getInstance()->mChainState.start(
                    player(), target, chainId) != 0) {
                CCharVoiceMan::pushChainVoiceNode(player(), target);
                vision->mChainStarted = 1;
                cf::CBattleManager::getInstance()->mPartyGauge.addClamped(-100);
            }
        }
        break;
    default:
        return;
    }

    player()->mImpl->setObjectFlags(cf::CfObjectImpl::FLAG_NO_CONTROL, 1);
    if (prm.entry.mType != cf::CAIActionEntry::AI_ACTION_NONE) {
        player()->ringPrepend(&prm);
    }
    player()->setObjFlags(cf::ACTOR_WANTS_COMMAND);
    CMenuBattleCommu::brightOut();
}

// These belong to CfObjectImplPc but stand here.
void cf::CfObjectImplPc::onZealFail() {}

void cf::CfObjectImplPc::onZealSuccess(u32 result) {}

// Requests to look at the target, talk or open a treasure box (control flags 0x200000 to 0x800000).
void cf::CtrlRemote::interactTarget()
{
    if (cf::CfGameManager::getInstance()->testGameFlags(GAME_FLAG_VISION_EVENT) != 0) {
        return;
    }
    if (CMainMenu::getInstance() != nullptr) {
        return;
    }
    u32 mask = getPadConfigEntry(16);
    CPad* sub = getPad();
    if ((sub->mHeldButtonFlags & mask) != 0) {
        return;
    }
    if (player()->checkObjFlags(cf::ACTOR_WANTS_TALK) != 0) {
        mCtrlFlags |= CTRL_TALK;
        return;
    }
    if (player()->mImpl->hasAnyFlags(cf::CfObjectImpl::FLAG_CAN_INTERACT) == 0) {
        return;
    }
    u32 boxButton = getPadConfigEntry(4);
    u32 boxPressed = getActivePad()->mPressedButtonFlags;
    if ((boxPressed & boxButton) != 0) {
        mCtrlFlags |= CTRL_TALK | CTRL_TBOX;
        return;
    }
    u32 battleButton = getPadConfigEntry(23);
    u32 battlePressed = getActivePad()->mPressedButtonFlags;
    if ((battlePressed & battleButton) != 0) {
        mCtrlFlags |= CTRL_BATTLE;
    }
}

int cf::CtrlRemote::isMoveAngleAbsolute()
{
    return player()->mImpl->hasAnyFlags(cf::CfObjectImpl::FLAG_NO_CONTROL);
}

u32 cf::CtrlRemote::isTurnAllowed()
{
    if (player()->mImpl->hasAnyFlags(cf::CfObjectImpl::FLAG_NO_CONTROL) != 0) {
        return 1;
    }
    return !player()->mImpl->hasAnyFlags(cf::CfObjectImpl::FLAG_FACE_TARGET);
}
