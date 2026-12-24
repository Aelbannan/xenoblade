#include "kyoshin/action/CActParamAnim.hpp"
#include "kyoshin/menu/CMenuSkipTimer.hpp"
#include "kyoshin/cf/voice/CCharVoiceMan.hpp"
#include "kyoshin/cf/CfCamBase.hpp"
// Auto-scaffolded catalog TU for kyoshin/cf/CtrlRemote
// Replace stubs with high-level C/C++ during decomp.

#include "kyoshin/cf/CBattleManager.hpp"
#include "kyoshin/menu/code_8018C5FC.hpp"
#include "kyoshin/cf/CtrlRemoteApi.hpp"
#include "kyoshin/cf/chain/CChainApi.hpp"
#include "kyoshin/cf/object/CActorParam.hpp"
#include "kyoshin/cf/CfMapItemManager.hpp"
// harness_catalog.hpp removed: it pulls CTaskGameEff.hpp ->
// CfObjectImplMove.hpp, whose ScnRes_VertRayForward_E398 decl clashes with
// CtrlMoveBase.hpp (via CtrlPc.hpp). Nothing in this TU needs it.

#include "kyoshin/cf/CtrlRemote.hpp"
#include "kyoshin/cfsys/CfObjectImpl.hpp"
#include "kyoshin/CMainMenu.hpp" // CMainMenu_GetInstancePtr
#include "kyoshin/cf/object/CfObjectSelectorObj.hpp"
#include "kyoshin/code_8028130C.hpp"
// CtrlPc.hpp scaffolds
// returning signature (CtrlRemote.hpp). Hide the scaffold decl so the two do
// not conflict (the hidden name is never referenced in this TU).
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

// Pad-config mask tables (US .data 0x80527E98 standard, 0x80527F10 classic
// controller), indexed by pad action.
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

// Retail setPadConfigEntry: store into the standard table (CtrlPad's ctor
// installs its defaults through here).
void setPadConfigEntry(int index, u32 value) {
    sPadMasks[index] = value;
}

// Retail 0x800995BC.
cf::CtrlRemote::CtrlRemote(CfObjectMove* owner, int arg) : CtrlPc(owner, arg) {
    mField25C = 0;
    mField260 = 0;
    for (int i = 0; i < 32; i++) {
        mFloats1DC[i] = 0.0f;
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

// Target us-80099690. Per-frame remote-control update: when neither the
// 0x20 nor the 0x400000 global gate is set, reset the +0x04 flag word and
// the low byte of +0x2C, run the state virtual sweep, refresh the voice-
// owner 4-gate and mirror it into the 0x800 flag range, then (outside menu
// mode) re-aim via vf37 and push one sample into the 32-float ring buffer.
void cf::CtrlRemote::updateInput()
{
    if (((gmGameFlags & 0x02000000) | (gmGameFlags & 0x400)) != 0) {
        return;
    }

    // clear +0x04, keep only the low byte of +0x2C
    mField4 = 0;
    mField2C &= 0xFF;

    // State-refresh virtual sweep.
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
    aimVoiceOwner();
    updateAim();

    // Gate 4 on the embedded voice-owner interface: arm the 0x800 range.
    if (player()->checkStateFlags(4) != 0) {
        player()->mSubObj38->toggleObjectMask8(0x800, 1);
    }

    if (cf::CfGameManager::getInstance()->isGlobalCamFlagSet(0x4000000)) {
        return;
    }

    u32 mask = getPadConfigEntry(21);
    CPad* sub = getActivePad();
    if ((sub->mPressedButtonFlags & mask) != 0) {
        CUICfManager::queueMainMenu();
    }

    // Push one sample into the float ring: the constant while the cutscene
    // bit is clear, else the current target angle; wrap at 32 entries.
    if ((mField4 & 0x200) == 0) {
        u32 i = mField25C;
        mField25C = i + 1;
        mFloats1DC[i] = 100.0f;
    } else {
        u32 i = mField25C;
        mField25C = i + 1;
        mFloats1DC[i] = mFieldC;
    }
    if ((s32)mField25C >= 0x20) {
        mField25C = 0;
    }
}

// Target us-800998d0. Player-aim update: probe the player's control gates
// and battle-manager state, then derive the aim fields (mField8/mFieldC /
// mField10/mField14) from the voice-owner target positions, the stick
// bytes, and the 0x1000 flag-range state. The final pass mirrors the
// aim-sector bits into mField4 and re-aims at the battle target.
void cf::CtrlRemote::decideAction()
{
    cf::CfCam* gm8;
    cf::CfObjectMove* actionSrc;
    u32 vf14res;
    int inBattle;
    int timerNZ;
    int probe1a;

    cf::CfGameManager::getInstance();
    gm8 = cf::CfGameManager::getCameraDataBlock();
    actionSrc = (cf::CfObjectMove*)findObjectById(Selector_GetInstance()->mPrimary.mResult);
    vf14res = player()->mSubObj38->hasAnyFlags(0x800);
    inBattle = cf::CBattleManager::getInstance()->mChain.isBattleType();
    timerNZ = cf::CBattleManager::getInstance()->unk20C8.isRunning();
    probe1a = player()->hasActorStatus(0x1a);

    {
        cf::CActParamAnimGame* sub3f60 = player()->mTarget[0];
        if (sub3f60 != NULL) {
            if (probe1a != 0) {
                if (!sub3f60->field4EC.test(0x10)) {
                    sub3f60->field4EC.set(0x10);
                    ml::CVec3* pos = player()->CfObject_getPosVector();
                    player()->mTarget[0]->field510 = pos->y;
                }
            } else {
                if (cf::CfGameManager::getInstance()->isGlobalCamFlagSet(0x4000000) == 0) {
                    player()->getAnimTarget()->endClimb();
                }
            }
        }
    }

    // Player-state probe 0xb: re-aim the facing angle from the vf25 vector.
    if (player()->CBattleState_isStatusActive(0xb) != 0) {
        ml::CVec3 vec;
        if (faceTargetVec(&vec) != 0 && (gmGameFlags & 0x4000000) == 0) {
            f32 v = ml::math::atan2Rad(vec.x, vec.z);
            mField14 = 0.4f;
            mFieldC = v;
            mField10 = v;
        } else {
            mField14 = 0.0f;
        }
    }

    // Control-gate guard chain: any active gate/state routes to the
    // aim/fallback block below; the fully-clear path takes the voice-owner
    // sub-gate (DD0) branch.
    if (player()->hasActorStatus(1) != 0 ||
        player()->hasActorStatus(2) != 0 ||
        player()->hasActorStatus(8) != 0 ||
        player()->hasActorStatus(0x1000) != 0 ||
        player()->hasActorStatus(0x4000) != 0 ||
        player()->CBattleState_isStatusActive(0xf) != 0 ||
        player()->CBattleState_isStatusActive(0x9) != 0 ||
        player()->CBattleState_isStatusActive(0xa) != 0 ||
        player()->CBattleState_isStatusActive(0xb) != 0 ||
        (getUnk80664658()->mFlags & 2) != 0 ||
        CMenuSkipTimer::isCreated() != 0 ||
        (gmGameFlags & 0x8428A000) != 0 ||
        gmTestPauseFlags(0x20030) ||
        cf::CfPadTask::isInputDisabled() != 0 ||
        inBattle != 0 ||
        timerNZ != 0 ||
        (player()->getAnimTarget() != NULL && player()->getAnimTarget()->isHeld())) {
        // Fallback: clear the 0x800 aim range unless the aim timer already
        // ran out, and drop the facing angle when the 0x8 gate or menu state
        // is active.
        if (vf14res == 0 || mField14 > 0.0f) {
            player()->mSubObj38->toggleObjectMask8(0x800, 1);
            if (player()->CBattleState_isStatusActive(0xb) == 0) {
                mField14 = 0.0f;
            }
            if (player()->hasActorStatus(8) != 0 ||
                player()->CBattleState_isStatusActive(0xf) != 0 ||
                cf::CfGameManager::getInstance()->isGlobalCamFlagSet(0x4000000) != 0) {
                mField8 = 0.0f;
                if (player()->mTarget[0] != NULL) {
                    player()->mTarget[0]->field0C.set(0x400);
                }
            }
        }
        if (inBattle != 0 || timerNZ != 0) {
            updateActMain();
        } else {
            return;
        }
    } else {
        // DD0: voice-owner chain gate - when the 0x800 aim range is set and the
        // battle chain is idle, clear the range flags.
        if (vf14res != 0 && player()->checkStateFlags(4) == 0) {
            if (player()->hasActorStatus(3) != 0 ||
                player()->hasActorStatus(6) != 0 ||
                player()->hasActorStatus(0x801) != 0) {
                player()->mSubObj38->toggleObjectMask8(0x800, 0);
            }
        }

        // Manual control: any stick axis beyond +/-10, or the menu button.
        if (ml::math::abs(getActivePad()->mLStickX) > 10 ||
            ml::math::abs(getActivePad()->mLStickY) > 10 ||
            ml::math::abs(getActivePad()->mRStickX) > 10 ||
            ml::math::abs(getActivePad()->mRStickY) > 10 ||
            isPressed(getPadConfigEntry(2))) {
            mField4.set(0x200);
        }

        // 0x803 gate: engage the 0x1000 aim range toward the action source.
        if (player()->hasActorStatus(0x803) != 0) {
            if (actionSrc != 0 &&
                (actionSrc->getPos() - player()->getPos()).lenSq() < 225.0f) {
                if (player()->mSubObj38->hasAnyFlags(0x1000) == 0) {
                    player()->mSubObj38->toggleObjectMask8(0x1000, 1);
                }
            } else {
                if (player()->mSubObj38->hasAnyFlags(0x1000) != 0) {
                    player()->mSubObj38->clearObjectFlags(0x1000);
                }
            }
        } else {
            if (player()->mSubObj38->hasAnyFlags(0x1000) != 0) {
                player()->mSubObj38->clearObjectFlags(0x1000);
            }
        }

        // 0xa gate: aim-sector flags from the action-source bearing.
        if (player()->hasActorStatus(0xa) == 0) {
            if (actionSrc == 0 || player()->mSubObj38->hasAnyFlags(0x1000) == 0) {
                if (mField4.test(0x200)) {
                    mField4.set(0x2000);
                }
            } else {
                const ml::CVec3* pSelf = player()->CfObject_getPosVector();
                const ml::CVec3* pSrc = actionSrc->CfObject_getPosVector();
                ml::CVec3 d = *pSrc - *pSelf;
                if (mField4.test(0x200)) {
                    f32 camYaw = -mFieldC;
                    f32 opposite = ml::pi + gm8->getDir()->y;
                    camYaw = opposite + camYaw;
                    f32 delta = camYaw - ml::math::atan2Rad(d.x, d.z);
                    while (ml::pi <= delta) {
                        delta -= ml::tau;
                    }
                    while (delta < -ml::pi) {
                        delta += ml::tau;
                    }
                    f32 ang = delta * ml::rad2deg;
                    mField4.set(0x800, ang > 35.0f && ang < 140.0f);
                    mField4.set(0x400, ang < -35.0f && ang > -140.0f);
                    mField4.set(0x2000, ang >= -35.0f && ang <= 35.0f);
                    mField4.set(0x1000, ang >= 140.0f || ang <= -140.0f);
                }
                mField10 = ml::math::atan2Rad(d.x, d.z);
            }
        }

        f32 stickX = getStickX();
        f32 stickY = getStickY();

        if (player()->hasActorStatus(0x1c) == 0 &&
            player()->hasActorStatus(0x1d) == 0 &&
            player()->hasActorStatus(0x12) == 0 &&
            player()->hasActorStatus(0x13) == 0 &&
            player()->hasActorStatus(0x805) == 0) {
            if (stickX != 0.0f || stickY != 0.0f) {
                mFieldC = ml::math::atan2Rad(stickX, stickY);
            }
        }
        if (stickX != 0.0f || stickY != 0.0f) {
            mField8 = ml::math::atan2Rad(stickX, stickY);
        }
        f32 dist = nw4r::math::FSqrt(stickX * stickX + stickY * stickY);
        if (dist > 1.0f) {
            dist = 1.0f;
        }
        mField14 = dist;

        if (player()->CBattleState_isStatusActive(0xcd) != 0 ||
            player()->CBattleState_isStatusActive(0x6) != 0 ||
            player()->hasActorStatus(0x4000) != 0) {
            mField14 = 0.0f;
            if (player()->mSubObj38->hasAnyFlags(0x1000) == 0) {
                if (player()->getAnimTarget() != NULL) {
                    if ((player()->getAnimTarget()->field530 & 1) == 0) {
                        player()->CfObject_setMoveHeadAngle(mFieldC);
                    }
                } else {
                    player()->CfObject_setMoveHeadAngle(mFieldC);
                }
            }
        }

        if (player()->hasActorStatus(0x803) != 0) {
            if (player()->hasActorStatus(0x19) == 0 &&
                probe1a == 0) {
                mField14 = getField14() * 0.81f;
            }
        }

        mField14 = getField14() * player()->CActorParam_UnkVirtualFunc106();
    }

    if ((player()->hasActorStatus(3) != 0 ||
         player()->hasActorStatus(6) != 0 ||
         player()->hasActorStatus(9) != 0 ||
         player()->hasActorStatus(0x806) != 0) &&
        player()->checkStateFlags(4) != 0) {
        cf::CfObjectActor* other = MapFx_ResolveOwner(findObjectById((s32)player()->CObjectParam_getSelfObjectId()));
        if (other != 0) {
            const ml::CVec3* pSelf = player()->CfObject_getPosVector();
            const ml::CVec3* pOther = other->CfObject_getPosVector();
            ml::CVec3 d = *pOther - *pSelf;
            f32 ang = ml::math::atan2Rad(d.x, d.z);
            mField14 = 0.0f;
            mFieldC = ang;
            player()->CfObject_setMoveHeadAngle(mFieldC);
        }
        player()->setStateBitFlag(4);
    }

    if (cf::CBattleManager::getInstance()->mChain.HasMemberEntry(mPlayer) != 0 &&
        player()->hasActorStatus(0x801) != 0) {
        cf::CActorParam_UnkStruct1* stats = player()->CActorParam_getBattleStats();
        cf::CfObjectActor* t = MapFx_ResolveOwner(findObjectById((s32)stats->unk4));
        if (t != 0 && player() != t) {
            const ml::CVec3* pSelf = player()->CfObject_getPosVector();
            const ml::CVec3* pT = t->CfObject_getPosVector();
            ml::CVec3 d = *pT - *pSelf;
            mFieldC = ml::math::atan2Rad(d.x, d.z);
            player()->CfObject_setMoveHeadAngle(mFieldC);
        }
    }
}

float cf::CActorParam::CActorParam_UnkVirtualFunc106() { return unk17E4.field_5C; }

// Target us-8009abb4. Pad-handler gate: when the global "demo/idle" state
// word clears, run a battery of player-state probes; if none of them flag a
// blocking condition, mirror the current menu-state bitmask into mField4
// bit 0 (set when the arts/menu mask is active, clear otherwise).
void cf::CtrlRemote::pollPadLatchBit()
{
    bool flag = true;
    if (cf::CfGameManager::getInstance()->isGlobalCamFlagSet(0x4000000) != 0) {
        return;
    }
    if (player()->CBattleState_isStatusActive(0xf) != 0 ||
        player()->CBattleState_isStatusActive(0x6) != 0) {
        flag = false;
    }
    if (player()->hasActorStatus(1) != 0 ||
        player()->hasActorStatus(2) != 0) {
        flag = false;
    }
    if (player()->mSubObj38->hasAnyFlags(0x40000) != 0) {
        flag = false;
    }
    if (CMainMenu_GetInstancePtr() != 0) {
        flag = false;
    }
    if (player()->mSubObj38->hasAnyFlags(0x400) != 0) {
        flag = false;
    }
    if (player()->hasActorStatus(3) == 0 &&
        player()->hasActorStatus(4) == 0) {
        flag = false;
    }
    if (Selector_GetInstance()->mPrimary.mResult != 0) {
        flag = false;
    }
    if (flag) {
        u32 mask = getPadConfigEntry(2);
        u32 mf4 = getActivePad()->mPressedButtonFlags;
        if ((mf4 & mask) != 0) {
            if (cf::CfGameManager::isClassicController(-1) != 0 &&
                (getActivePad()->mHeldButtonFlags & 0x2000000)) {
                return;
            }
            u32 mask2 = getPadConfigEntry(2);
            u32 mf4b = getActivePad()->mPressedButtonFlags;
            if ((mf4b & mask2) != 0) {
                mField4 |= 1;
            } else {
                mField4 &= ~1;
            }
        }
    }
}

// Target us-8009ae84. Control-gate sweep: probe the player's control word
// (gates 1, 2, 0x803, 0x802). When the 0x803 gate is active, run the
// menu/battle-state mask sweep that derives the aim/voice flags (flagA /
// flagB) and pushes them into the game-manager sub-object via
// cfCam_andcUnk04 / cfCam_setClear04; the final pass mirrors the 0x400 flag
// range state into the 0x3 range.
void cf::CtrlRemote::updateAim()
{
    cf::CfGameManager::getInstance();
    cf::CfCam* gm8 = cf::CfGameManager::getCameraDataBlock();
    cf::CfObjectMove* actionSrc =
        (cf::CfObjectMove*)findObjectById(Selector_GetInstance()->mPrimary.mResult);

    if (player()->hasActorStatus(1) != 0 ||
        player()->hasActorStatus(2) != 0) {
        return;
    }
    int flagA = 0;
    int flagB = 0;

    u32 mask = getPadConfigEntry(16);
    CPad* sub = getPad();
    player()->mSubObj38->toggleObjectMask8(0x400, (sub->mHeldButtonFlags & mask) != 0);

    if (player()->hasActorStatus(0x803) != 0) {
        if (cf::CfGameManager::isClassicController(-1) != 0) {
            u32 mask2 = getPadConfigEntry(18);
            CPad* s2 = getPad();
            if ((s2->mShortPressButtonFlags & mask2) != 0) {
                if ((gm8->mFlags.mBits & 0x8000) != 0) {
                    flagA = 1;
                    gm8->clearFlag(0x100);
                    gm8->clearFlag(0x8000);
                } else {
                    if (player()->mSubObj38->hasAnyFlags(0x2000) == 0) {
                        flagA = 1;
                        gm8->clearFlag(0x100);
                    } else {
                        flagB = 1;
                        gm8->setFlag(0x100, 1);
                        player()->mSubObj38->clearObjectFlags(0x2000);
                    }
                }
            } else {
                u32 mask3 = getPadConfigEntry(18);
                CPad* s3 = getPad();
                if ((s3->mReleasedButtonFlags & mask3) != 0) {
                    if ((gm8->mFlags.mBits & 0x8000) != 0) {
                        flagA = 1;
                        gm8->clearFlag(0x100);
                        gm8->clearFlag(0x8000);
                    } else {
                        if (player()->mSubObj38->hasAnyFlags(0x2000) == 0) {
                            flagB = 1;
                            gm8->setFlag(0x100, 1);
                            player()->mSubObj38->clearObjectFlags(0x2000);
                        } else {
                            flagA = 1;
                            gm8->clearFlag(0x100);
                        }
                    }
                } else {
                    u32 mask4 = getPadConfigEntry(29);
                    CPad* s4 = getPad();
                    if ((s4->mReleasedButtonFlags & mask4) != 0) {
                        gm8->setFlag(0x100, 1);
                        u32 mask5 = getPadConfigEntry(18);
                        CPad* s5 = getPad();
                        if ((s5->mHeldButtonFlags & mask5) == 0) {
                            player()->mSubObj38->clearObjectFlags(0x2000);
                        }
                    } else {
                        u32 mask6 = getPadConfigEntry(18);
                        CPad* s6 = getPad();
                        if ((s6->mHeldButtonFlags & mask6) != 0 ||
                            (getPad()->mHeldButtonFlags & getPadConfigEntry(29)) != 0) {
                            // Either menu-state word is set: clear the
                            // 0x2000 flag range unless the 0x8000 menu bit
                            // is already active.
                            u32 mf4 = gm8->mFlags.mBits;
                            if ((mf4 & 0x8000) == 0) {
                                if ((mf4 & 0x10) != 0) {
                                    player()->mSubObj38->toggleObjectMask8(0x2000, 1);
                                }
                                flagB = 1;
                                gm8->clearFlag(0x100);
                            }
                        } else {
                            if ((gm8->mFlags.mBits & 0x10) != 0) {
                                flagA = 1;
                            } else {
                                flagB = 1;
                            }
                        }
                    }
                }
            }
        } else {
            u32 mask7 = getPadConfigEntry(18);
            CPad* s7 = getPad();
            if ((s7->mShortPressButtonFlags & mask7) != 0) {
                if (player()->mSubObj38->hasAnyFlags(0x2000) == 0) {
                    if ((gm8->mFlags.mBits & 0x10) != 0) {
                        flagB = 1;
                    } else {
                        flagA = 1;
                    }
                } else {
                    player()->mSubObj38->clearObjectFlags(0x2000);
                    gm8->setFlag(0x100, 1);
                }
                gm8->clearFlag(0x8000);
            } else {
                u32 mask8 = getPadConfigEntry(18);
                CPad* s8 = getPad();
                if ((s8->mReleasedButtonFlags & mask8) != 0) {
                    if ((gm8->mFlags.mBits & 0x8000) == 0) {
                        player()->mSubObj38->clearObjectFlags(0x2000);
                        gm8->setFlag(0x100, 1);
                    }
                    gm8->clearFlag(0x8000);
                } else {
                    u32 mf4 = gm8->mFlags.mBits;
                    if ((mf4 & 0x10) != 0) {
                        u32 mask9 = getPadConfigEntry(18);
                        CPad* s9 = getPad();
                        if ((s9->mHeldButtonFlags & mask9) != 0) {
                            if ((gm8->mFlags.mBits & 0x8000) == 0) {
                                flagB = 1;
                                player()->mSubObj38->toggleObjectMask8(0x2000, 1);
                            } else {
                                u32 maskA = getPadConfigEntry(28);
                                CPad* sA = getPad();
                                if ((sA->mHeldButtonFlags & maskA) != 0) {
                                    flagB = 1;
                                    player()->mSubObj38->toggleObjectMask8(0x2000, 1);
                                    gm8->clearFlag(0x8000);
                                }
                            }
                        } else {
                            flagA = 1;
                        }
                    } else {
                        if ((mf4 & 0x8000) == 0) {
                            flagB = 1;
                        } else {
                            flagA = 1;
                        }
                        u32 maskB = getPadConfigEntry(18);
                        CPad* sB = getPad();
                        if ((sB->mHeldButtonFlags & maskB) != 0) {
                            u32 mf4b = gm8->mFlags.mBits;
                            if ((mf4b & 0x8000) == 0) {
                                flagB = 1;
                                if ((mf4b & 0x100) != 0) {
                                    gm8->clearFlag(0x100);
                                }
                            }
                        }
                    }
                }
            }
        }
    } else {
        // 0x803 gate clear: voice-owner state probe.
        if (player()->checkStateFlags(0x100) == 0) {
            flagB = 1;
        }
        if ((gm8->mFlags.mBits & 0x100) != 0) {
            gm8->clearFlag(0x100);
        }
    }

    // Merge point: push the derived flags into the game-manager sub-object.
    if (actionSrc == 0) {
        flagB = 1;
    }
    if (flagB != 0 && (gm8->mFlags.mBits & 0x10) != 0) {
        gm8->clearFlag(0x10);
    }
    if (flagA != 0) {
        if ((gm8->mFlags.mBits & 0x100) != 0) {
            gm8->clearFlag(0x100);
        }
        if ((gm8->mFlags.mBits & 0x10) == 0 && actionSrc != 0) {
            gm8->setFlag(0x10, 1);
        }
    }
    if ((gm8->mFlags.mBits & 0x10) != 0 && actionSrc != 0) {
        gm8->setLookatSrc(actionSrc->CfObject_getPosVector());
    }

    // 0x802 gate: clear the 0x20 flag range when the mask-19 word is set
    // and neither 0x200 nor 0x20 is already active.
    if (player()->hasActorStatus(0x802) != 0) {
        u32 maskC = getPadConfigEntry(19);
        CPad* sC = getPad();
        if ((sC->mShortPressButtonFlags & maskC) != 0 && (gm8->mFlags.mBits & 0x220) == 0) {
            gm8->setFlag(0x20, 1);
        }
    }

    // Mirror the 0x400 flag range state into the 0x3 range.
    gm8->setFlag(0x3, player()->mSubObj38->hasAnyFlags(0x400) == 0);
}

// Target us-8009b858. Menu/battle-state sweep: probe the player control
// gates, then combine the vf37 menu-state words with the action-source
// presence to drive the 0x3ED4 flag ranges (0x400 / 0x4000), the +0x2C aim
// mirror bits, and the camera shake requests.
void cf::CtrlRemote::menuBattleSweep()
{
    cf::CfGameManager::getInstance();
    cf::CfGameManager::getCameraDataBlock();
    cf::CfObjectMove* actionSrc =
        (cf::CfObjectMove*)findObjectById(
            (s32)Selector_GetInstance()->mPrimary.mResult);
    if (cf::CfGameManager::getInstance()->isGlobalCamFlagSet(0x4000000) != 0) {
        return;
    }

    if (mPlayer->hasActorStatus(1) != 0 ||
        mPlayer->hasActorStatus(2) != 0) {
        return;
    }
    if (CMainMenu_GetInstancePtr() != 0) {
        return;
    }
    if (mPlayer->mSubObj38->hasAnyFlags(0x400) != 0) {
        return;
    }

    int flag31 = 0;
    int flag30 = 0;

    // The pad-mask ternary is written inline at each use site: retail keeps
    // the selected mask in a callee-saved register and leaves the freshly
    // loaded menu-state word in r0, which only falls out of this expression
    // shape.
    if (actionSrc == NULL) {
        // No action source: gate the 0x4000 range purely on the vf37 words.
        if ((getActivePad()->mHeldButtonFlags & getPadConfigEntry(7)) != 0) {
            int keep = (getActivePad()->mTurboPressButtonFlags & getPadConfigEntry(8)) != 0 ||
                       (getActivePad()->mTurboPressButtonFlags & getPadConfigEntry(9)) != 0;
            if (cf::CfGameManager::isClassicController(-1) == 0) {
                keep = keep || (getActivePad()->mLongHoldButtonFlags & getPadConfigEntry(7)) != 0;
            }
            if (keep != 0 && mPlayer->mSubObj38->hasAnyFlags(0x4000) == 0) {
                flag31 = 1;
            }
        } else {
            if ((getActivePad()->mShortPressButtonFlags & getPadConfigEntry(7)) != 0) {
                flag31 = 1;
            } else {
                mPlayer->mSubObj38->clearObjectFlags(0x4000);
            }
        }
    } else {
        // Action source present: the 0x10 menu word arms both flags.
        if ((getActivePad()->mShortPressButtonFlags & getPadConfigEntry(7)) != 0) {
            if (cf::CfGameManager::isClassicController(-1) == 0) {
                flag30 = 1;
                flag31 = 1;
            } else if ((getActivePad()->mHeldButtonFlags & 0x10000000) != 0) {
                flag30 = 1;
                flag31 = 1;
            }
        }
        if (((getActivePad()->mTurboPressButtonFlags & getPadConfigEntry(5)) != 0 &&
             (getActivePad()->mHeldButtonFlags & getPadConfigEntry(7)) != 0) ||
            mPlayer->mSubObj38->hasAnyFlags(0x4000) != 0) {
            // State probe 0x11 either sets flag30 or clears the 0x4000
            // range.
            if (mPlayer->CBattleState_isStatusActive(0x11) == 0) {
                if (mPlayer->hasActorStatus(3) != 0) {
                    flag30 = 1;
                } else {
                    mPlayer->mSubObj38->clearObjectFlags(0x4000);
                }
            }
        } else if ((getActivePad()->mPressedButtonFlags & getPadConfigEntry(1)) != 0) {
            // Gate-3 probe plus the 0x04 menu word sets flag30.
            if (mPlayer->hasActorStatus(3) != 0 &&
                mPlayer->CBattleState_isStatusActive(0x11) == 0) {
                if ((getActivePad()->mHeldButtonFlags & getPadConfigEntry(16)) == 0) {
                    flag30 = 1;
                }
            }
        }
    }

    if (flag30 != 0) {
        // Arm the 0x4000 range and mirror the 0x400 bit into +0x2C unless the
        // voice-owner chain already holds the 0x100 flag.
        if (mPlayer->checkStateFlags(0x100) == 0) {
            mPlayer->mSubObj38->toggleObjectMask8(0x4000, 1);
            mField2C |= 0x400;
            if ((getActivePad()->mHeldButtonFlags & getPadConfigEntry(7)) == 0) {
                mPlayer->mSubObj38->clearObjectFlags(0x4000);
            }
        }
    }
    if (flag31 != 0) {
        // Clear the 0x4000 range, swap +0x2C bit 0x400 for 0x200, and request
        // the camera shake matching the 0x803 gate state.
        mPlayer->mSubObj38->clearObjectFlags(0x4000);
        mField2C = (mField2C & ~0x400) | 0x200;
        if (mPlayer->hasActorStatus(0x803) == 0) {
            Selector_GetInstance()->setRequestParams( 0x80000004, 0x4802, 0);
        } else {
            Selector_GetInstance()->setRequestParams( 0x80000003, 0x4802, 0);
        }
    }

    if ((Selector_GetInstance()->mFlags & 1) != 0) {
        return;
    }
    if ((Selector_GetInstance()->mFlags & 2) == 0) {
        return;
    }
    if ((getActivePad()->mHeldButtonFlags & getPadConfigEntry(7)) == 0) {
        return;
    }
    if (mPlayer->hasActorStatus(0x805) != 0 ||
        mPlayer->CBattleState_isStatusActive(0xf) != 0 ||
        mPlayer->CBattleState_isStatusActive(0x11) != 0) {
        Selector_GetInstance()->setActive(1);
    }
    if ((Selector_GetInstance()->mFlags & 2) == 0) {
        return;
    }
    if (Selector_GetInstance()->testFlagBit10() != 0) {
        return;
    }
    if (cf::CfGameManager::isClassicController(-1) != 0 &&
        (getActivePad()->mHeldButtonFlags & 0x10000000) != 0) {
        return;
    }
    // Mirror the 0x08 menu-word bits into +0x2C (mask idx 9 -> 0x80000,
    // mask idx 8 -> 0x100000).
    if ((getActivePad()->mTurboPressButtonFlags & getPadConfigEntry(9)) != 0) {
        mField2C |= 0x80000;
        return;
    }
    if ((getActivePad()->mTurboPressButtonFlags & getPadConfigEntry(8)) != 0) {
        mField2C |= 0x100000;
    }
}

// Target us-8009c160. Remote-control command dispatch: after the 0x400
// global gate and the basic arts gates pass, branch on the 0x800 sub-object
// flag and the embedded voice-owner 0x100/0x200 flags to either trigger the
// camera enum-list sweep (0x20 mask), request voice-owner state changes, or
// mirror the menu-word bits into mField4 (0x4 camera / 0x8 sudden-commu).
void cf::CtrlRemote::pollActionLatchBit8()
{
    cf::CfGameManager::getInstance();
    cf::CfGameManager::getCameraDataBlock();
    cf::CfObject* handle = findObjectById(Selector_GetInstance()->mPrimary.mResult);
    if (cf::CfGameManager::getInstance()->isGlobalCamFlagSet(0x4000000)) {
        return;
    }

    if (player()->hasActorStatus(1) != 0 ||
        player()->hasActorStatus(2) != 0) {
        return;
    }

    if (CMainMenu_GetInstancePtr() != 0) {
        return;
    }
    if (player()->mSubObj38->hasAnyFlags(0x800) != 0) {
        if (player()->checkStateFlags(0x200) != 0) {
            mField4 |= 0x8;
        }
        return;
    }

    cf::CfObjectMove* move = &static_cast<cf::CfObjectMove&>(*player());
    if (move->mTarget[0] == NULL) {
        return;
    }

    if (player()->checkStateFlags(0x100) != 0) {
        if (player()->hasActorStatus(0x803) == 0 ||
            player()->hasActorStatus(0x1f) != 0) {
            // Camera-sweep path: only when the voice/battle target exists,
            // its cutscene bit is clear, and the handle resolves.
            cf::CActParamAnimGame* sub3f60 = player()->mTarget[0];
            if (sub3f60 != NULL && (sub3f60->field4EC & 0x2) == 0) {
                if (MapFx_ResolveOwner(handle) != 0) {
                    CfEnumListHolder holder;
                    holder.get()->startEnumObjects(0x20, 1);
                    mField4 |= 0x4;
                }
                return;
            }
        }
        player()->setStateBitFlag(0x100);
        return;
    }

    if (player()->hasActorStatus(3) != 0 ||
        player()->hasActorStatus(0xe) != 0 ||
        player()->hasActorStatus(8) != 0 ||
        player()->hasActorStatus(0x1f) != 0) {
        if (player()->mSubObj38->hasAnyFlags(0x400) != 0) {
            return;
        }
        cf::CActParamAnimGame* sub3f60 = player()->mTarget[0];
        if (sub3f60 == NULL) {
            return;
        }
        if (sub3f60->field4EC & 0x2) {
            return;
        }
        if (player()->mSubObj38->hasAnyFlags(0x4000) != 0) {
            return;
        }
        CArtsSelectState* sel = CMenuArtsSelect_getSelectState();
        if (sel == NULL) {
            return;
        }
        if (sel->mKind) {
            return;
        }
        if (sel->mIndex) {
            return;
        }
        if (player()->mSubObj38->hasAnyFlags(0x40000) != 0) {
            return;
        }
        if (MapFx_ResolveOwner(handle) == 0) {
            return;
        }
        player()->setStateBitMask(0x100);
        return;
    }

    if (player()->checkStateFlags(0x200) != 0) {
        mField4 |= 0x8;
        return;
    }
    if (player()->hasActorStatus(6) != 0 ||
        player()->hasActorStatus(9) != 0 ||
        player()->hasActorStatus(0x12) != 0 ||
        player()->hasActorStatus(0x13) != 0 ||
        player()->hasActorStatus(0x14) != 0) {
        CArtsSelectState* sel = CMenuArtsSelect_getSelectState();
        if (sel == NULL) {
            return;
        }
        if (sel->mKind) {
            return;
        }
        if (sel->mIndex) {
            return;
        }
        mField4 |= 0x8;
        CCharVoiceMan_FlagPendingVoice();
    }
}

void cf::CtrlRemote::menuComboSweep()
{
    // The actor-list count is local to the battle-menu gate below; the
    // circular list is walked only when the menu mask reaches that branch.
    cf::CfObject* handle = findObjectById(Selector_GetInstance()->mPrimary.mResult);
    if (handle == 0) {
        return;
    }
    cf::CfObjectActor* pl = player();
    u32 v = *(pl->CActorState::unk4)->getStateData();
    if (testActorStatus(pl, &v, 0x803) == 0) {
        return;
    }
    u32 bs = cf::CBattleManager::getInstance()->mChain.mHead.field_2;
    // Second comparison commuted: two same-operand unsigned compares with
    // the same branch target get fused by MWCC into a subi/cmpli range
    // check; commuting keeps retail's two cmplwi branches.
    int inBattle = bs >= 1u && 0x18u >= bs;
    if (inBattle != 0) {
        return;
    }
    if (cf::CBattleManager::getInstance()->unk20C8.isRunning()) {
        return;
    }
    if (cf::CfGameManager::getInstance()->isGlobalCamFlagSet(0x4000000) != 0) {
        return;
    }
    u32 mask = getPadConfigEntry(24);
    u32 mf0 = getPad()->mHeldButtonFlags;
    if ((mf0 & mask) != 0) {
        // Count the battle-manager's circular actor list from its +0x28
        // reslist sentinel; a solo (or empty) party cannot trigger the
        // menu-state sweeps below. The sentinel is held for the whole walk
        // and compared against the advancing node each iteration.
        cf::CBattleManager* bm = cf::CBattleManager::getInstance();
        if ((s32)bm->mActorList2.size() <= 1) {
            return;
        }
        if (player()->mSubObj38->hasAnyFlags(0x400) != 0) {
            return;
        }
        if (CMenuBattleCommu::isActive() != 0) {
            return;
        }
        if (GetZealObjPtr() != 0) {
            return;
        }
        u32 mask1 = getPadConfigEntry(26);
        u32 mf1 = getPad()->mPressedButtonFlags;
        if ((mf1 & mask1) != 0) {
            // Menu-state block 1: clear every actor accessor's combo word and the
            // 0x10 state bit, noting whether any accessor already had either set.
            bool flag = false;
            CfEnumListHolder holder1;
            cf::CfObjEnumList* list = holder1.get();
            list->clear();
            holder1.get()->startEnumObjects(0x20, 0);
            for (s32 i = 0;
                 i < holder1.get()->mObjList.mCount;
                 i++) {
                cf::CfObjectActor* acc = MapFx_ResolveOwner(holder1.get()->getObjectAt(i));
                if (acc->unkB18 != 0 || (acc->ring.unk4 & 0x10) != 0) {
                    flag = true;
                }
                acc->unkB18 = 0;
                acc->ring.unk4 &= ~0x10;
            }
            if (flag) {
                CCharVoiceMan_EnqueueOrderVoice1();
            }
        } else {
            u32 mask2 = getPadConfigEntry(25);
            u32 mf2 = getPad()->mPressedButtonFlags;
            if ((mf2 & mask2) != 0) {
                // Menu-state block 2: restore each accessor's combo word to the
                // voice handle's id, flagging accessors that were out of sync.
                bool flag2 = false;
                CfEnumListHolder holder2;
                cf::CfObjEnumList* list2 = holder2.get();
                list2->clear();
                holder2.get()->startEnumObjects(0x20, 0);
                for (s32 i = 0;
                     i < holder2.get()->mObjList.mCount;
                     i++) {
                    cf::CfObjectActor* acc = MapFx_ResolveOwner(holder2.get()->getObjectAt(i));
                    // Retail reloads the voice handle id from the handle each
                    // iteration (lwz r4, 0x74(r31) inside the loop body).
                    u32 hv = handle->getTargetId();
                    if (acc->unkB18 != hv || (acc->ring.unk4 & 0x10) != 0) {
                        flag2 = true;
                    }
                    acc->unkB18 = hv;
                    acc->ring.unk4 &= ~0x10;
                }
                if (flag2) {
                    CCharVoiceMan_EnqueueOrderVoice0();
                    bindIndexedEffect(0xBC,
                        static_cast<cf::CfObjectMove*>(MapFx_ResolveOwner(handle)));
                }
            } else {
                u32 mask3 = getPadConfigEntry(27);
                u32 mf3 = getPad()->mPressedButtonFlags;
                if ((mf3 & mask3) != 0) {
                    // Menu-state block 3: zero every accessor's combo word and set
                    // the 0x10 state bit, then re-arm the voice chain.
                    bool flag3 = false;
                    CfEnumListHolder holder3;
                    cf::CfObjEnumList* list3 = holder3.get();
                    list3->clear();
                    holder3.get()->startEnumObjects(0x20, 0);
                    for (s32 i = 0;
                         i < holder3.get()->mObjList.mCount;
                         i++) {
                        cf::CfObjectActor* acc = MapFx_ResolveOwner(holder3.get()->getObjectAt(i));
                        acc->unkB18 = 0;
                        flag3 = true;
                        acc->ring.unk4 |= 0x10;
                    }
                    if (flag3) {
                        CCharVoiceMan_EnqueueOrderVoice2();
                        bindIndexedEffect(0xBC, static_cast<cf::CfObjectMove*>(player()));
                    }
                }
            }
        }
    }
}

// Target us-8009cb94. Remote-control event pump: run the party-menu target
// search over the player's sub3ED4 state, bail on sudden-commu activity and
// on the menu-state word gate, apply the arts-select window-state actions,
// then (once the 0xA state gate passes) dispatch one of six voice/battle
// commands built from the player's +0x3F10 word; case 4 arms the chain
// timer instead.
void cf::CtrlRemote::artsWindowDispatch()
{
    // Declaration order drives MWCC's saved-GPR assignment
    // (fd=r26, sub=r27, bmFlag=r28, mode=r29 in retail).
    cf::CfObjectActor* obj374;
    u32 chainId;
    cf::CVision* vision;
    int bmFlag;
    CfObjectImplPc* sub;
    CMenuZeal* fd;
    int mode;
    u32 mask;
    cf::CVisionSub* ea;
    s32 page;
    u32 gateVal;

    sub = static_cast<CfObjectImplPc*>(player()->mSubObj38);
    mode = CfCmd_PickChain(&sub->mChainPick, sub->mActor, 0, 0);
    bmFlag = sub->mChainPick.mVisionPick;

    if (cf::CBattleManager::getInstance()->mSuddenCommu.isStateActive() != 0) {
        return;
    }

    mask = getPadConfigEntry(22);
    u32 menuState = getPad()->mPressedButtonFlags;
    if ((menuState & mask) == 0) {
        return;
    }

    fd = GetZealObjPtr();
    if (fd != NULL) {
        // Arts-select window-state dispatch: window value 1 drives the
        // select-state machine (slot 0xF4 closed / slots 0xF0 with the new
        // page plus a UI refresh pair); value 5 flags the enum-list object
        // once the select state sits in pages 1/2.
        u32 sel = fd->mField_B8;
        if (sel == 1) {
            switch (fd->getZealResult()) {
            case 0:
                sub->nopF4();
                return;
            case 1:
                sub->nopF0(0);
                SysWinLog_TickCounter29();
                AddZealEffect(fd, 0);
                return;
            case 2:
                sub->nopF0(1);
                SysWinLog_TickCounter29();
                AddZealEffect(fd, 1);
                break;
            }
            return;
        }

        if (sel == 5) {
            ea =
                cf::CBattleManager::getInstance()->CBattleMan_FetchVisionObj();
            if (ea != NULL) {
                page = fd->getZealResult();
                if ((u32)(page - 1) <= 1) {
                    ea->field_824 |= 0x00080000;
                }
            }
        }
    }

    cf::CfObjectActor* pl = player();
    gateVal = *(pl->CActorState::unk4)->getStateData();
    if (testActorStatus(pl, &gateVal, 0xA) != 0) {
        return;
    }

    obj374 = sub->mChainPick.mTarget;
    cf::CAIActionSlot prm;

    switch (mode) {
    case 1:
        prm.unk00 = obj374->getTargetId();
        prm.entry.b9 = cf::CAIActionEntry::AI_ACTION_TYPE_53;
        prm.entry.b10 = 100;
        prm.unk12 = 0;
        prm.unk14 = 0.0f;
        prm.entry.flags = 0;
        prm.entry.b2 = cf::CAIActionEntry::AI_ACTION_TARGET_PASSTHROUGH;
        if (player()->mTarget[0] != NULL) {
            player()->mTarget[0]->getAnimModelId();
            player()->setAnimModeArgs(1, 0, -1, 1);
        }
        break;
    case 2:
        prm.unk00 = obj374->getTargetId();
        prm.entry.b9 = cf::CAIActionEntry::AI_ACTION_TYPE_54;
        prm.entry.b10 = 100;
        prm.unk12 = 0;
        prm.unk14 = 0.0f;
        prm.entry.flags = 0;
        prm.entry.b2 = cf::CAIActionEntry::AI_ACTION_TARGET_PASSTHROUGH;
        if (player()->mTarget[0] != NULL) {
            player()->mTarget[0]->getAnimModelId();
            player()->setAnimModeArgs(1, 0, -1, 1);
        }
        break;
    case 3:
        prm.unk00 = obj374->getTargetId();
        prm.entry.b9 = cf::CAIActionEntry::AI_ACTION_TYPE_55;
        prm.entry.b10 = 100;
        prm.unk12 = 0;
        prm.unk14 = 0.0f;
        prm.entry.flags = 0;
        prm.entry.b2 = cf::CAIActionEntry::AI_ACTION_TARGET_PASSTHROUGH;
        if (player()->mTarget[0] != NULL) {
            player()->mTarget[0]->getAnimModelId();
            player()->setAnimModeArgs(1, 0, -1, 1);
        }
        break;
    case 7:
        prm.unk00 = obj374->getTargetId();
        prm.entry.b9 = cf::CAIActionEntry::AI_ACTION_TYPE_59;
        prm.entry.b10 = 100;
        prm.unk12 = 0;
        prm.unk14 = 0.0f;
        prm.entry.flags = 0;
        prm.entry.b2 = cf::CAIActionEntry::AI_ACTION_TARGET_PASSTHROUGH;
        if (player()->mTarget[0] != NULL) {
            player()->mTarget[0]->getAnimModelId();
            player()->setAnimModeArgs(1, 0, -1, 1);
        }
        break;
    case 8:
        prm.unk00 = obj374->getTargetId();
        prm.entry.b9 = cf::CAIActionEntry::AI_ACTION_TYPE_60;
        prm.entry.b10 = 100;
        prm.unk12 = 0;
        prm.unk14 = 0.0f;
        prm.entry.flags = 0;
        prm.entry.b2 = cf::CAIActionEntry::AI_ACTION_TARGET_PASSTHROUGH;
        if (player()->mTarget[0] != NULL) {
            player()->mTarget[0]->getAnimModelId();
            player()->setAnimModeArgs(1, 0, -1, 1);
        }
        break;
    case 4:
        if (bmFlag != 1) {
            return;
        }
        {
            vision = &cf::CBattleManager::getInstance()->mVision;
            chainId = cf::CBattleManager::getInstance()->CBattleMan_FetchVisionObj()->field_00;
            if (cf::CBattleManager::getInstance()->unk20C8.Tmr_Start(
                    player(), obj374, chainId) != 0) {
                CCharVoiceMan_PushChainVoiceNode(player(), obj374);
                vision->field_261A4 = 1;
                cf::CBattleManager::getInstance()->unk194.addClamped(-100);
            }
        }
        break;
    default:
        return;
    }

    // Common tail: re-arm the 0x800 flag range, install the command block
    // when a voice id was selected, then notify the voice owner.
    player()->mSubObj38->toggleObjectMask8(0x800, 1);
    if (prm.entry.b9 != cf::CAIActionEntry::AI_ACTION_TYPE_0) {
        player()->ringPrepend(&prm);
    }
    player()->setStateBitMask(0x800);
    battleCommuDisableAnims();
}

// CfObjectImplPc's two empty slots (vtable +0xF4, +0xF0); retail emits
// their out-of-line definitions here.
void cf::CfObjectImplPc::nopF4() {}

void cf::CfObjectImplPc::nopF0(u32 arg) {}

// Target us-8009d094. Menu/voice state gate: when the global demo flag and
// the 0x04000000 game-manager flag are clear, mirror three probe results into
// the high bits of mField2C: voice-owner busy (bit 0x20000000), and two
// menu-state words read through vf37() gated by the 0x40000 actor-flag range
// (bits 0xA0000000 / 0x40000000).
void cf::CtrlRemote::aimVoiceOwner()
{
    if (cf::CfGameManager::getInstance()->isGlobalCamFlagSet(0x4000000) != 0) {
        return;
    }
    if (CMainMenu_GetInstancePtr() != 0) {
        return;
    }
    u32 mask = getPadConfigEntry(16);
    CPad* sub = getPad();
    if ((sub->mHeldButtonFlags & mask) != 0) {
        return;
    }
    if (player()->checkStateFlags(1) != 0) {
        mField2C |= 0x200000;
        return;
    }
    if (player()->mSubObj38->hasAnyFlags(0x40000) == 0) {
        return;
    }
    u32 mask2 = getPadConfigEntry(4);
    u32 mf4 = getActivePad()->mPressedButtonFlags;
    if ((mf4 & mask2) != 0) {
        mField2C |= 0xA00000;
        return;
    }
    u32 mask3 = getPadConfigEntry(23);
    u32 mf4b = getActivePad()->mPressedButtonFlags;
    if ((mf4b & mask3) != 0) {
        mField2C |= 0x400000;
    }
}

// Tail-call wrapper: report whether the [0x800,0x1000) flag range is set on
// the player actor's +0x3ED4 flag object (virtual slot 0x40).
int cf::CtrlRemote::vfunc10()
{
    return player()->mSubObj38->hasAnyFlags(0x800);
}

// Returns 1 when the 0x800 flag range is set, else 1 when the 0x1000 range is
// clear (inverse of the second query).
u32 cf::CtrlRemote::vfunc14()
{
    if (player()->mSubObj38->hasAnyFlags(0x800) != 0) {
        return 1;
    }
    return !player()->mSubObj38->hasAnyFlags(0x1000);
}
