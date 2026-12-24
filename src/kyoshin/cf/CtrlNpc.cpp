#include "kyoshin/cf/CActParamAnimGame.hpp"
#include "kyoshin/action/CActParamAnim.hpp"
// Auto-scaffolded catalog TU for kyoshin/cf/CtrlNpc
#include "kyoshin/code_800A3B24.hpp"
// Replace stubs with high-level C/C++ during decomp.

#include "kyoshin/harness_catalog.hpp"
#include "monolib/scn/CScn.hpp"

#include <cstdio>
#include <cmath>

#include <monolib/math/CVec3.hpp>
#include <revolution/mtx/vec.h>  // PSVECMag
#include <monolib/math/Random.hpp>
#include <nw4r/math/math_arithmetic.h>
#include <nw4r/math/math_triangular.h>

#include "kyoshin/cf/CtrlNpc.hpp"
#include "kyoshin/cf/object/CfObjectActor.hpp"
#include "kyoshin/cf/CfGameManager.hpp"  // real C++ CfGameManager declarations
#include "kyoshin/cfsys/CfObjectImplMove.hpp"
#include "kyoshin/cf/CfTFile.hpp"
#include "kyoshin/cf/CfGameManagerData.hpp"
#include "kyoshin/plugin/ocBdat.hpp"
#include "kyoshin/CUIWindowManager.hpp"
#include "kyoshin/CFlagBuffer.hpp"
#include "libs/monolib/src/scn/CScnItemModelNw4r.hpp"
// CfT_PlayRateGet is declared in CfGameManager.hpp as extern "C" float.


// Sets the heading and turns the move object to it.
void cf::CtrlBase::commitHeadAngle(f32 angle) {
    mFieldC = angle;
    if (mField28 != nullptr) {
        mField28->setRotY(angle);
        if (mField28->isReady() != 0) {
            mField28->startAct(3, 0, -1, 1);
        }
    }
}

// 0x80093D74: build the CtrlBase part, then the +0x30 NPC move controller,
// then reset the target/talk state.
cf::CtrlNpc::CtrlNpc(void* owner) : CtrlBase(owner), mMove(this) {
    mSavedPos.x = 0.0f;
    mSavedPos.y = 0.0f;
    mSavedPos.z = 0.0f;
    mWaitTimer = 0;
    mWanderTimer = 0;
    mBusyState = 0;
    mMoveMode = 0;
    mCarryArmFlag = 0;
    mCarryFlag = 0;
    mWaypointIdx = 0;
    mWalkRadius = 10.0f;
    mArrivedFlag = 0;
    mWalkIdleTime = 0x1e;
    mHeadingTrackFlag = 0;
    mSavedAnimPage = 0;
    mSavedHeadAngle = 0.0f;
}

// Sets the action. Leaving a walk action (4 or 5) within reach of the saved position counts as an
// arrival; otherwise the walk is broken off with the idle animation.
void cf::CtrlNpc::setMoveMode(u32 param) {
    mField28->CObjectParam_getObjectName();
    mArrivedFlag = 0;
    if (param != mMoveMode && (mMoveMode == 4 || mMoveMode == 5)) {
        ml::CVec3 diff = mSavedPos - *mField28->getPosVector();
        if (mField28->isVisible() != 0 && (gmPauseFlags & 0x04000000) == 0 && diff.lenSq() < 4.0f) {
            mArrivedFlag++;
            if (mMoveMode == 4) {
                mField28->setActBranch(0);
                mField2C |= 0x10;
            } else if (mMoveMode == 5) {
                mField2C |= 0x8;
            }
        } else if (param <= 3) {
            mField28->startAct(1, 1, -1, 1);
        }
    }
    mSavedAnimPage = 0;
    mHeadingTrackFlag = 0;
    mMoveMode = param;
    mField14 = 0.0f;
    mBusyState = 0;
}

// TU-local view of the CfObjectMove +0xC4 target word written by
// CfObjectMove::setActBranch (exact layout; the target class is unnamed).
struct CtrlNpcC4Target {
    u8 _pad[0x37C];            // 0x00-0x37B
    unsigned long field_37C;  // 0x37C-0x37F
};
void cf::CfObjectMove::setActBranch(u32 val) {
    CtrlNpcC4Target* ptr = reinterpret_cast<CtrlNpcC4Target*>(this->mTarget[0]);
    if (ptr != 0)
        ptr->field_37C = val;
}

// 0x80094310: clear the input flags, then run the action and talk updates.
void cf::CtrlNpc::updateInput() {
    mField4 = 0;
    updateAction();
    updateTalk();
}

// 0x8009398C: per-frame NPC action-state dispatcher. Gates on the
// presentation flag probe and the character's busy/lock virtuals, then runs
// the per-action handler table (mBusyState-indexed member-pointer tables) and
// the shared search-helper progress check (inlined per action, as in retail);
// finally, if the character reports a heading update is due, re-feeds
// field_0C into it.
// Search-helper settle check (inlined after every busy-state dispatch): while
// either progress float of the character's model sits strictly inside (0, 1),
// restart its dynamics.
inline void cf::CtrlNpc::settleSearchModel() {
    if (this->mField28->mModel != 0 &&
        ((0.0f < this->mField28->getAppearAlpha() &&
          this->mField28->getAppearAlpha() < 1.0f) ||
         (0.0f < this->mField28->getTransparency() &&
          this->mField28->getTransparency() < 1.0f)))
        scnImN4DynStart(this->mField28->mModel);
}

void cf::CtrlNpc::updateAction() {
    if (cf::CfGameManager::getInstance()->isGlobalCamFlagSet(0x1000000) ||
        this->mField28->checkStateFlags8(1) != 0 ||
        this->mField28->checkStateFlags8(0x4000) != 0) {
        this->mField14 = 0.0f;
        return;
    }
    if ((this->mField28->mFlags68 & 0x00100000) == 0 &&
        this->mField28->checkStateFlags(1) != 0) {
        this->mField28->setStateBitFlag(1);
        this->mField28->lookAtNode(nullptr, "JUhead");
    }

    if ((this->mField2C & 0x08) != 0) {
        this->mField14 = 0.0f;
        CScnItemModel* search = this->mField28->mModel;
        if (search == 0 || search->getLeafAnimDist() < 1.0f ||
            this->mField28->mTarget[0] == 0) {
            this->mField2C &= ~0x08;
            if (search != 0 && this->mAnimAlt2 >= 1) {
                this->mField28->startAct(this->mAnimAlt2, 1, -1, 1);
                this->mField2C |= 0x10;
            }
        }
    } else if ((this->mField2C & 0x10) != 0) {
        // retail keeps this as an int tested with cmpi, not a bool.
        int ready = this->mField28->isActIdle();
        if (ready == 0) {
            CScnItemModel* s = this->mField28->mModel;
            if (s != 0 && s->flags7A4.test(0x00010000))
                ready = 1;
        }
        if (ready != 0) {
            this->mField2C &= ~0x10;
            this->mField28->mActId = 1;
        }
    } else {
        u16 act = this->mMoveMode;
        if ((u16)(act + 0xFFFF) <= 1) {
            // actions 1..2: movement/walk handlers.
            if (this->mField28 != 0 &&
                (this->mField28->isVisible() != 0 ||
                 (this->mField28->mFlags68 & 0x2000) != 0)) {
                int be = this->mBusyState;
                if (be >= 0) {
                    if (be < sizeof(gNpcActionState1Handlers) / sizeof(gNpcActionState1Handlers[0]))
                        (this->*gNpcActionState1Handlers[be])();
                }
            } else {
                this->mField14 = 0.0f;
            }
        } else if (act == 3 && this->mTargetCount != 0) {
            int be = this->mBusyState;
            if (be >= 0) {
                if (be < sizeof(gNpcActionState2Handlers) / sizeof(gNpcActionState2Handlers[0]))
                    (this->*gNpcActionState2Handlers[be])();
            }
            this->settleSearchModel();
        } else if (act == 6) {
            this->advanceBehavior();
        } else if (act == 4) {
            int be = this->mBusyState;
            if (be >= 0) {
                if (be < sizeof(gNpcAnimMode16Handlers) / sizeof(gNpcAnimMode16Handlers[0]))
                    (this->*gNpcAnimMode16Handlers[be])();
            }
            this->settleSearchModel();
        } else if (act == 5) {
            int be = this->mBusyState;
            if (be >= 0) {
                if (be < sizeof(gNpcAnimModeHandlers) / sizeof(gNpcAnimModeHandlers[0]))
                    (this->*gNpcAnimModeHandlers[be])();
            }
            this->settleSearchModel();
        } else {
            this->mBusyState = 0;
            this->mField14 = 0.0f;
        }
    }

    if (this->mField28->checkStateFlags(4) != 0 && this->mField28->mTarget[0] != 0) {
        this->mField14 = 0.0f;
        this->mField28->setRotY(this->mFieldC);
        this->mField28->startAct(3, 0, -1, 1);
        this->mField28->setStateBitFlag(4);
    }
}

// 0x80094900: per-frame NPC talk/page controller update. Runs while the scene
// clock is running: adjusts the character's action flags, tracks the current
// event page against the saved heading, then (when the character is not busy)
// looks up the NPC's talk row in the bdat tables and drives the heading toward
// the talk target.
void cf::CtrlNpc::updateTalk() {
    if (gmScene->getFrameDelta() > 0.0f) {
        ml::FixStr<256> message;

        if (mField28->checkStateFlags(8) != 0) {
            mField28->applyStateFlags(0x2000);
        } else {
            mField28->clearStateFlags8(0x2000);
        }

        if (mField28->checkStateFlags8(1) != 0) {
            mField28->setStateBitFlag(1);
        } else if (mHeadingTrackFlag != 0) {
            f32 d = mSavedHeadAngle - mField28->getRotY();
            if (ml::math::abs(d) <= 0.1f) {
                mHeadingTrackFlag = 0;
            }
        }

        if (mField28->checkStateFlags(1) != 0 &&
            mField28->checkStateFlags8(0x1000) == 0) {
            cf::CfObject* target =
                findObjectById(mField28->CObjectParam_getTargetId());
            if (target != 0 && mField28->mTarget[0] != 0) {
                int animId = mField28->mTarget[0]->getAnimModelId();
                u16 npcId = mField28->mDataIndex;
                bool turnHead = true;
                if ((npcId == 1 || npcId == 8 || npcId == 0x13) && 0x21 <= animId &&
                    animId <= 0x26) {
                    turnHead = false;
                }
                if (turnHead) {
                    CScnItemModel* search = mField28->mModel;
                    if (search != 0) {
                        if ((u32)search->vfunc44("JUhead") != 0xFFFFFFFF) {
                            mField28->lookAtNode(
                                static_cast<cf::CfObjectActor*>(target), "JUhead");
                        }
                    }
                }
                if (animId < 0x21 || 0x26 < animId) {
                    if (mSavedAnimPage == 0) {
                        mSavedAnimPage = animId;
                    }
                    if (mHeadingTrackFlag == 0) {
                        mSavedHeadAngle = mField28->getRotY();
                    }
                    const ml::CVec3* selfPos = mField28->getPosVector();
                    const ml::CVec3* tgtPos = target->getPosVector();
                    ml::CVec3 toTarget = *tgtPos - *selfPos;
                    f32 h = nw4r::math::Atan2Rad(toTarget.x, toTarget.z);
                    mField28->setRotY(h);
                    mField28->startAct(3, 0, -1, 1);
                } else {
                    mSavedAnimPage = 0;
                }
            }
            if (mField28->checkStateFlags8(0x1000) == 0) {
                mField28->setStateBitFlag(1);
                mField28->applyStateFlags(1);
                if (target != 0) {
                    mHeadingTrackFlag = 1;
                }
            }
        }

        // Not in the talk state: put the heading and animation back.
        if (mField28->checkStateFlags(1) == 0) {
            if (mField28->setStateBitMask0(1, 0) != 0 && mSavedAnimPage != 0) {
                mField28->setRotY(mSavedHeadAngle);
                mField28->startAct(3, 0, -1, 1);
                if (mField28->checkStateFlags8(0x1000) == 0) {
                    mField28->startAct(mSavedAnimPage, 0, -1, 1);
                    mSavedAnimPage = 0;
                }
            }
            if (mSavedAnimPage != 0 && mField28->checkStateFlags8(0x1000) == 0 &&
                mField28->checkStateFlags8(1) == 0) {
                mField28->startAct(mSavedAnimPage, 0, -1, 1);
                mSavedAnimPage = 0;
            }
        }

        Bdat_GetTable_AA34();
        Bdat_GetTable_AA34();
        BdatHeader* npcList = getFP("FLD_npclist");
        char listName[0x20] = {0};
        sprintf(listName, "autotalklist%02d%02d", gmGlobalFlag42,
                gmGlobalFlag44);
        Bdat_GetTable_AA34();
        BdatHeader* talkList = getFP(listName);

        if (mField28->setStateBitMask0(0x2000, 1) != 0) {
            mBdatRowIndex = 0;
            // First of the character's six talk rows whose conditions all hold.
            for (u32 i = 0; i < 6; i++) {
                int row = getBdatStringColumnValue(npcList, gNpcAutotalkColumnNames[i], mField28->mDataIndex).b;
                if (row == 0) {
                    continue;
                }

                u16 scenarioS = getBdatStringColumnValue(talkList, "scenario_s", row).h;
                int scenarioE = getBdatStringColumnValue(talkList, "scenario_e", row).h;
                int cur = CtrlRemote_TouchBitByArg(UIWin_PackHiLo(0x200001, 0));
                if (cur < scenarioS) {
                    continue;
                }
                if (scenarioE < cur) {
                    continue;
                }

                const char* time = gNpcTimeColumnNames[(u16)cf::CfGameManager::getClockHour() / 3];
                u8 open = getBdatStringColumnValue(talkList, time, row).b;
                if (open == 0) {
                    continue;
                }

                u16 questNo = getBdatStringColumnValue(talkList, "quest_no", row).h;
                if (questNo != 0) {
                    int value = CtrlRemote_TouchBitByArg(UIWin_PackHiLo(0x022003E8, questNo));
                    if (value != 0xFE && value != 0xFF) {
                        continue;
                    }
                }

                u16 relateNo = getBdatStringColumnValue(talkList, "relate_no", row).h;
                if (relateNo != 0) {
                    int value = CtrlRemote_TouchBitByArg(UIWin_PackHiLo(0x06080190, relateNo));
                    u8 relate = getBdatStringColumnValue(talkList, "relate", row).b;
                    if (value != relate) {
                        continue;
                    }
                }

                u8 selectNo = getBdatStringColumnValue(talkList, "select_no", row).b;
                if (selectNo != 0) {
                    int value = CtrlRemote_TouchBitByArg(UIWin_PackHiLo(0x07980064, selectNo));
                    u8 select = getBdatStringColumnValue(talkList, "select", row).b;
                    if (value != select) {
                        continue;
                    }
                }

                u8 popularNo = getBdatStringColumnValue(talkList, "popular_no", row).b;
                if (popularNo != 0) {
                    int value = CtrlRemote_TouchBitByArg(UIWin_PackHiLo(0x210007, popularNo));
                    u16 popular = getBdatStringColumnValue(talkList, "popular", row).h;
                    if (value < popular) {
                        continue;
                    }
                }

                u16 npcmeetNo = getBdatStringColumnValue(talkList, "npcmeet_no", row).h;
                if (npcmeetNo != 0) {
                    int value = CtrlRemote_TouchBitByArg(UIWin_PackHiLo(0x0A20012C, npcmeetNo));
                    if (value == 0) {
                        continue;
                    }
                }

                u8 col6HNo = getBdatStringColumnValue(talkList, "col6_h_no", row).b;
                if (col6HNo != 0) {
                    int value = CtrlRemote_TouchBitByArg(UIWin_PackHiLo(0x07FC0008, col6HNo));
                    u16 col6H = getBdatStringColumnValue(talkList, "col6_h", row).h;
                    if (value < col6H) {
                        continue;
                    }
                }

                u8 col6KNo = getBdatStringColumnValue(talkList, "col6_k_no", row).b;
                if (col6KNo != 0) {
                    int value = CtrlRemote_TouchBitByArg(UIWin_PackHiLo(0x2578001E, col6KNo));
                    u8 col6K = getBdatStringColumnValue(talkList, "col6_k", row).b;
                    if (value != col6K) {
                        continue;
                    }
                }

                const char* text = getBdatStringColumnValue(talkList, "auto_mes", row).str;
                message = text;
                CUIWindowManager::createTalk(mField28->mObjectId, message.c_str(), 0);
                mBdatRowIndex = row;
                break;
            }
        } else if (mField28->checkStateFlags8(0x2000) != 0) {
            int row = mBdatRowIndex;
            if (row != 0) {
                const char* time =
                    gNpcTimeColumnNamesAlt[(u16)cf::CfGameManager::getClockHour() / 3];
                u8 open = getBdatStringColumnValue(talkList, time, row).b;
                if (open == 0) {
                    mField28->clearStateFlags8(0x2000);
                    mField28->setStateBitFlag(8);
                }
            }
        }

        if (mField28->setStateBitMask0(0x2000, 0) != 0) {
            CUIWindowManager::closeTalkWhenDone(mField28->mObjectId);
        }
    }
}

// 0x800952D0: walk along `count` points between two times of the day (script
// movePoint), then turn to `angle` (degrees, 360 = leave it).
void cf::CtrlNpc::movePoints(u32 begin, u32 end, int count, const ml::CVec3* points, f32 angle) {
    // Retail evaluates the frame-count expression before any stores.
    mWindowFrames = (s16)((end - begin) * 60);
    mWindowBegin = begin;
    mWindowEnd = end;
    mBusyState = 0;
    mMoveMode = 3;
    mWaypointIdx = 1;
    mEndHeading = angle;
    mTargetCount = (s16)count;
    // Retail's 8-way unroll + overflow guard comes from MWCC itself here.
    for (int i = 0; i < count; i++) {
        ml::CVec3& dstElem = mTargets[i];
        dstElem = points[i];
    }
}

// 0x80095474: record the movement target words (current position from the
// character object + the new target vec), then compute the heading toward the
// a distance check picks a turn amount (jittered/continued), the
// heading is stored to field_0C, and the character is kicked if it is idle.
void cf::CtrlNpc::setupMoveAction(const ml::CVec3* vec, f32 scale, f32 paramB) {
    ml::CVec3* pos = this->mField28->getPosVector();
    this->mTargets[0] = *pos;
    this->mTargets[1] = *vec;
    this->mEndHeading = paramB;
    this->mWindowBegin = cf::CfGameManager::getFieldD90Value();
    this->mWaypointIdx = 1;
    this->mTargetCount = 2;
    ml::CVec3 v;
    ml::CVec3 v2;
    ml::CVec3 diff;
    ml::CVec3 diff2;
    nw4r::math::VEC3Sub(diff, *vec, *pos);
    v.set(diff);
    f32 len2 = v.x * v.x + v.z * v.z;
    f32 len = nw4r::math::FSqrt(len2);
    f32 rate = (3.6f * len) / scale;
    rate = rate / *this->mField28->getRunSpeed();
    f32 clampedRate = rate < 0.1f ? 0.1f
             : (rate > 1.0f ? 1.0f : rate);
    this->mField14 = 0.0f;
    this->mMoveFactor = clampedRate;
    nw4r::math::VEC3Sub(diff2, *vec, *pos);
    v2.set(diff2);
    f32 heading = nw4r::math::Atan2FIdx(v2.x, v2.z) * 0.024543693f;
    commitHeadAngle(heading);
}

// 0x800956C0: store the action-setup fields, then dispatch: a zero action id
// arms the movement sub-object (CtrlMoveNpc at +0x30), anything else runs
// the generic action setup.
void cf::CtrlNpc::moveTo(const ml::CVec3* vec, f32 scale, f32 paramB, bool run) {
    this->mMoveMode = 6;
    this->mActC6.mAction = run;
    this->mEndHeading = paramB;
    this->mBusyState = 1;
    if (run)
        this->setupMoveAction(vec, scale, paramB);
    else
        beginNpcMove(&this->mMove, vec, scale, paramB);
}

// 0x800956F4: action-advance query - whether the NPC may advance from its
// current busy state (mBusyState) given the action kind (mMoveMode).
int cf::CtrlNpc::isMoveEnd() const {
    int result = 0;
    u32 c0 = this->mMoveMode;
    if (c0 == 3) {
        if ((gmPauseFlags & 0x04000000) != 0) {
            if (this->mBusyState == 2)
                result = 1;
        } else {
            if (this->mBusyState == 2) {
                if (this->mField28->checkStateFlags8(1) != 0 || this->mField28->checkStateFlags(1) != 0)
                    result = 0;
                else
                    result = 1;
            }
        }
    } else if (c0 == 6) {
        if (this->mBusyState == 4)
            result = 1;
    } else {
        result = 1;
    }
    return result;
}

// 0x800957CC: store the target position words and flags, then activate the
// character object if it is in one of the "in action" states (0x21..0x2A).
void cf::CtrlNpc::initWalk(const ml::CVec3* vec) {
    this->mField14 = 0.0f;
    this->mTargetPos = *vec;
    this->mBusyState = 1;
    this->mSavedAnimPage = 0;
    cf::CfObjectMove* obj = this->mField28;
    if (obj->mActId < 0x21)
        return;
    if (obj->mActId > 0x2a)
        return;
    obj->mActId = 1;
}

// 0x8009581C: reset the movement target to the character's current position
// and arm the action fields (kind 4) with the given id.
void cf::CtrlNpc::loopMotion(u32 val) {
    this->mField14 = 0.0f;
    this->mBusyState = 0;
    this->mMoveMode = 4;
    this->mAnimMain = val;
    this->mAnimAlt1 = val;
    this->mAnimAlt2 = val;
    this->mSavedPos = *this->mField28->getPosVector();
    this->mSavedAnimPage = 0;
    this->mField28->mActId = val;
}

// 0x800958B4: reset the movement target to the character's current position
// and arm the action fields (kind 5); the 0x16E/0x170 ids are clamped into
// [0, 0x68) (out-of-range ids become 0).
void cf::CtrlNpc::corpMotion(int animMain, int animAlt1, int animAlt2) {
    this->mField14 = 0.0f;
    this->mBusyState = 0;
    this->mMoveMode = 5;
    this->mAnimMain = animMain;
    int ok5 = (animAlt1 >= 0) && !(animAlt1 >= 0x68);
    this->mAnimAlt1 = ok5 ? animAlt1 : 0;
    int ok6 = (animAlt2 >= 0) && !(animAlt2 >= 0x68);
    this->mAnimAlt2 = ok6 ? animAlt2 : 0;
    this->mSavedPos = *this->mField28->getPosVector();
    this->mSavedAnimPage = 0;
    s16 state = this->mAnimMain != 0 ? this->mAnimMain : this->mAnimAlt1;
    this->mField28->mActId = state;
}

// 0x800959A0: record the flag byte, then activate the character object if it
// is in one of the "in action" states (0x21..0x2A).
void cf::CtrlNpc::setScheduleType(u8 val) {
    this->mCarryArmFlag = val;
    cf::CfObjectMove* obj = this->mField28;
    if (obj->mActId < 0x21)
        return;
    if (obj->mActId > 0x2a)
        return;
    obj->mActId = 1;
}

float cf::CfObjectModel::getAppearAlpha() { return this->mAppearAlpha; }

float cf::CfObjectModel::getTransparency() { return this->mTransparency; }

// 0x800959D8: when the character object's primary anim target (mTarget0) is set, feed the
// halfword mAnimMain into the battle-status helper and bump the busy counter.
void cf::CtrlNpc::fireAnimMode16C() {
    cf::CfObjectMove* obj = this->mField28;
    if (obj->mTarget[0] != 0) {
        obj->startAct(this->mAnimMain, 0, -1, 1);
        this->mBusyState += 1;
    }
}

// 0x80095A34: when mTarget0 is set, dispatch the battle-status helper with
// mAnimMain (or mAnimAlt1 when it is zero); the zero branch bumps the busy
// counter one extra time.
void cf::CtrlNpc::fireAnimMode16CorE() {
    cf::CfObjectMove* obj = this->mField28;
    if (obj->mTarget[0] != 0) {
        if (this->mAnimMain != 0) {
            obj->startAct(this->mAnimMain, 1, -1, 1);
        } else {
            obj->startAct(this->mAnimAlt1, 1, -1, 1);
            this->mBusyState += 1;
        }
        this->mBusyState += 1;
    }
}

// 0x80095AC0: advance the NPC action - when the character object's mTarget0
// pointer is set and it is idle (or the page helper says so), feed mAnimAlt1
// into the battle-status helper and bump the busy counter.
void cf::CtrlNpc::fireAnimModeIdleE() {
    cf::CfObjectMove* obj = this->mField28;
    CActParamAnim* flag = obj->mTarget[0];
    if (flag != 0 && (obj->isActEnd() != 0 || flag->getAnimModelId() == 1)) {
        if (this->mAnimAlt1 != 0) {
            int zero = (this->mField28->getPrevMoveMode() == 0);
            this->mField28->startAct(this->mAnimAlt1, zero, -1, 1);
        }
        this->mBusyState += 1;
    }
}

void cf::CtrlNpc::noop() {}

// 0x80095B78: pull the movement target from the character object's position
// getter (vtable +0xac), record it, and either bump the busy counter or reset
// the movement flag.
void cf::CtrlNpc::syncTargetFromPos() {
    this->mTargetPos = *this->mField28->getPosVector();
    this->mWanderTimer = 0;
    if (this->mField28->mTarget[0] != 0)
        this->mBusyState += 1;
    else
        this->mField14 = 0.0f;
}

// 0x80095BFC: turn the NPC toward its current movement target (or wander when
// close enough). The heading is stored into field_0C; when far away it aims at
// the target with a random jitter, otherwise it picks a random turn (continuing
// the previous turn while the wander timer mWanderTimer is still running).
void cf::CtrlNpc::turnToTarget() {
    cf::CfObjectMove* obj = this->mField28;
    if (obj->mTarget[0] != 0 && obj->checkStateFlags8(0x1000) != 0)
        return;
    const ml::CVec3* posf =
        this->mField28->getPosVector();
    const ml::CVec3* tgt = &this->mTargetPos;
    // Inline VEC3Sub into a stack temp, then a component copy, like retail.
    ml::CVec3* posm = const_cast<ml::CVec3*>(posf);
    ml::CVec3 v = *tgt - *posm;
    f32 heading;
    // Far: aim at the target; close: wander.
    f32 radSq = 0.8f * (this->mWalkRadius * this->mWalkRadius);
    if (v.x * v.x + v.z * v.z >= radSq) {
        // Jittered aim; the angle stays in a callee-saved float across the
        // rand call, and the rand int promotes straight to double like
        // retail's __cvt_s2d sequence.
        f32 ang = 0.024543693f * nw4r::math::Atan2FIdx(v.x, v.z);
        f32 jitA = ml::pi * ml::math::mtRand(-30, 30);
        this->mTurnTimer = 0x10;
        f32 jitB = 0.01f * jitA;
        heading = ang + jitB;
    } else {
        // Continue the current turn while the timer runs.
        if (this->mWanderTimer != 0) {
            // Retail evaluates the rand int-to-float conversion before the
            // _vD8() virtual call (the value lives in f31 across the call).
            f32 rnd = ml::math::mtRand(60);
            f32 base = 180.0f + this->mField28->getRotYDeg();
            heading = base + rnd;
            heading *= ml::deg2rad;
        } else {
            heading = ml::math::mtRand(360);
            heading *= ml::deg2rad;
        }
        this->mTurnTimer = 0;
    }
    commitHeadAngle(heading);
    this->mBusyState = 2;
    this->mWaitTimer = (s16)(ml::math::mtRand(128) + 64);
}

// 0x80095E28: per-frame movement/action update - check the distance to the
// target, tick the action timers, and advance the busy state.
void cf::CtrlNpc::updateMovement() {
    // CVec3::sub lowers to the VEC3Sub paired-single kernel into an inner
    // temp plus component copy; retail keeps both stack regions alive.
    const ml::CVec3* posf =
        this->mField28->getPosVector();
    ml::CVec3 diff =
        this->mTargetPos - *posf;
    f32 rangeSq = this->mWalkRadius * this->mWalkRadius;
    if (diff.x * diff.x + diff.z * diff.z > rangeSq) {
        if (this->mTurnTimer < 0)
            this->mWaitTimer = 0;
    }
    if (this->mField28->mTarget[0] != 0 &&
        this->mField28->checkStateFlags8(0x1000) != 0) {
        this->mField14 = 0.0f;
        return;
    }
    if (this->mWanderTimer > 0)
        this->mWanderTimer -= 1;
    cf::CfObjectMove* obj = this->mField28;
    if (obj->mTarget[0] != 0) {
        if ((obj->mTarget[0]->field4EC & 0x02000000) != 0) {
            if (this->mWanderTimer <= 0) {
                this->mWaitTimer = 0;
                this->mTurnTimer = 0;
                this->mWanderTimer = 15;
            } else {
                this->mWaitTimer -= 1;
                this->mTurnTimer -= 1;
            }
        } else {
            this->mWaitTimer -= 1;
            this->mTurnTimer -= 1;
        }
    } else {
        this->mWaitTimer -= 1;
        this->mTurnTimer -= 1;
    }
    this->mField14 = this->mField28->getMoveSpeedRate();
    if (this->mWaitTimer <= 0) {
        // Retail loads mWalkIdleTime once and reuses it for both the store and
        // the zero test.
        s16 de = this->mWalkIdleTime;
        this->mTurnTimer = de;
        this->mWaitTimer = 0;
        this->mBusyState += 1;
        this->mField14 = 0.0f;
        if (this->mMoveMode == 1 || de == 0) {
            this->mTurnTimer = 0;
            this->mBusyState = 1;
        }
    }
}

void cf::CtrlNpc::tickTimer() {
    s16 v = this->mTurnTimer - 1;
    this->mTurnTimer = v;
    if (v <= 0) {
        this->mBusyState = 1;
    }
}


static inline int testPauseFlags(u32 mask) {
    return (gmPauseFlags & mask) != 0;
}

// 0x8009565C: movement-timer restart. Validates the current event window
// ([mWindowBegin, mWindowEnd)), rebuilds waypoint segment lengths, converts the
// game-clock delta into normalized travel progress, then either snaps to the
// final waypoint or interpolates along the containing segment, steering /
// teleporting the character accordingly.
void cf::CtrlNpc::restartMoveTimer() {
    if (mTargetCount == 0 || mWindowFrames == 0) {
        return;
    }

    mField14 = 0.0f;
    u16 hour;
    u16 minute;
    cf::CfGameManager::getClockTime(&hour, &minute);
    cf::CfGameManager::getTimeSpeed();
    u32 tick = cf::CfGameManager::getFieldD90Value();
    if (hour < mWindowBegin || hour >= mWindowEnd) {
        return;
    }

    // Outside a skip, characters take turns: one in four per tick.
    bool skip = testPauseFlags(0x04000000);
    if (!skip && (tick & 3) != (mField28->mObjectId & 3)) {
        return;
    }
    const char* name = mField28->CObjectParam_getObjectName();
    if (name == NULL) {
        name = "no name";
    }

    f32 total = 0.0f;
    f32 lengths[10];
    for (u32 i = 0; i < mTargetCount - 1; i++) {
        ml::CVec3 leg = mTargets[i + 1] - mTargets[i];
        lengths[i] = VecMath_LengthXZ(leg);
        total += lengths[i];
    }

    u16 startMinute = 0;
    if (mArrivedFlag != 0) {
        mArrivedFlag = 0;
        startMinute = minute;
    } else if (mCarryFlag != 0) {
        mCarryFlag = 0;
        startMinute = minute;
    }
    if (mCarryArmFlag != 0) {
        mCarryArmFlag = 0;
        mCarryFlag = 1;
    } else {
        mCarryFlag = 0;
    }

    if (skip) {
        mElapsedFrames = (hour - mWindowBegin) * 60;
        mCarryFlag = 0;
    } else {
        mElapsedFrames = (hour - mWindowBegin) * 60 + (minute - startMinute);
    }
    mWanderTimer = 0;
    mActC6.mPending = 0;

    // Part of the route covered by now: by the clock, or more if the walking speed allows.
    f32 ratio = (f32)(u32)mElapsedFrames / (f32)(int)mWindowFrames;
    if (ratio > 1.0f) {
        ratio = 1.0f;
    } else if (ratio < 0.0f) {
        ratio = 0.0f;
    }
    f32 scale = *mField28->getRunSpeed();
    f32 speed = mField28->getMoveSpeedRate();
    speed *= scale;
    f32 walked = 1000.0f * ((f32)(u32)mElapsedFrames * speed) / 3600.0f;
    walked = walked > ml::epsilon ? walked / total : 0.0f;
    if (ratio < walked) {
        ratio = walked;
    }

    mBusyState++;
    mWalkRadius = 0.0f;
    ml::CVec3 pos = mTargets[0];
    int next = 1;
    f32 heading = mField28->getRotY();
    bool place = testPauseFlags(0x04000000);

    if (ratio >= 1.0f) {
        u32 last = mTargetCount - 1;
        u32 prev = mTargetCount - 2;
        pos = mTargets[last];
        ml::CVec3 leg = mTargets[last] - mTargets[prev];
        heading = nw4r::math::Atan2Rad(leg.x, leg.z);
        mField28->warpToGround(&pos, 50.0f);
        CColiNode& coli = mField28->mColi;
        coli.SetPos(mField28->getPosVector());
        if ((int)mEndHeading != 360) {
            mField28->snapRotY(mEndHeading * ml::deg2rad);
        }
        mBusyState++;
        advanceWaypoint();
        if (skip) {
            mWalkRadius = 0.0f;
        }
        mBusyState = 2;
        mField14 = 0.0f;
        return;
    }

    for (u32 i = 0; i < mTargetCount - 1; i++) {
        f32 part = lengths[i] / total;
        if (ratio <= part) {
            ml::CVec3 leg = mTargets[i + 1] - mTargets[i];
            f32 t = part > ml::epsilon ? ratio / part : 1.0f;
            pos = leg * t + mTargets[i];
            next = i + 1;
            heading = nw4r::math::Atan2Rad(leg.x, leg.z);
            break;
        }
        ratio -= part;
    }

    ml::CVec3 diff = pos - *mField28->getPosVector();
    if (diff.x * diff.x + diff.z * diff.z > 9.0f || ml::math::abs(diff.y) >= 5.9f) {
        u32 wordA = cf::CfGameManager::getClockHour();
        cf::CfGameManager::getClockMinute();
        if (gmGlobalFlag42 == 1 && mField28->mDataIndex == 0x91 && (u16)wordA == 4) {
            if (skip) {
                pos.y = -0.21f;
                mField28->warp(&pos);
            } else {
                pos.y += 2.0f;
                mField28->warpToGround(&pos, 1000.0f);
            }
        } else if (gmGlobalFlag42 == 10 && mField28->mDataIndex == 0x2fa) {
            pos.y += 2.0f;
            ml::CVec3 ground = pos;
            VecMath_GroundProbeDual(&pos, &ground, 0x44A09, 100.0f, 0.0f);
            mField28->warp(&ground);
        } else {
            mField28->warpToGround(&pos, 1000.0f);
        }
        mWaypointIdx = next;
        if (place) {
            mField28->snapRotY(heading);
        } else {
            commitHeadAngle(heading);
        }
    } else {
        if (place) {
            mField28->snapRotY(heading);
        } else {
            commitHeadAngle(heading);
        }
        mWaypointIdx = next;
    }

    mMoveFactor = mField28->getMoveSpeedRate();
    if (mMoveFactor < 0.1f) {
        mMoveFactor = 0.1f;
    }
}

// 0x80095F44: per-frame movement update. Steers the NPC toward its current
// waypoint (mTargets[mWaypointIdx]); on arrival bumps the waypoint counter, and
// when the last waypoint is reached kicks the character's end-of-move virtuals
// and advances the busy state. The elapsed-frame count from the game manager
// scales the arrival radius; close-range slowdown blends the character's
// movement progress into the turn speed.
void cf::CtrlNpc::advanceWaypoint() {
    const ml::CVec3& target = mTargets[mWaypointIdx];
    ml::CVec3 diff = target - *mField28->getPosVector();
    f32 distSq = diff.x * diff.x + diff.z * diff.z;

    if (mField28->getAnimTarget() != nullptr && mField28->checkStateFlags8(0x1000) != 0) {
        mField14 = 0.0f;
        mActC6.mPending = 1;
        return;
    }
    if (mActC6.mPending != 0) {
        mField14 = mMoveFactor;
        mActC6.mPending = 0;
    }

    u32 frames = cf::CfGameManager::getTimeSpeed();
    f32 cap = (f32)frames > 8.0f ? 8.0f : (f32)frames;

    // Squared arrival distance per frame; tighter at the last waypoint.
    bool isLast = mWaypointIdx == mTargetCount - 1;
    f32 reach = 0.0625f;
    if (isLast) {
        reach = 0.0121f;
    }
    if (mMoveFactor >= 1.0f) {
        reach *= 2.0f;
    }

    // A character that has not moved for 30 updates on a short route counts as arrived.
    if (mField28->getAnimTarget() != nullptr) {
        if ((mField28->getAnimTarget()->field4EC & 0x02000000) != 0 && mTargetCount <= 2) {
            f32 speed = PSVECMag(*mField28->getMoveDelta());
            if (mWanderTimer < 30 && speed < 0.1f) {
                mWanderTimer++;
            } else {
                distSq = 0.0f;
            }
        } else {
            mWanderTimer = 0;
        }
    }

    f32 reachSq = cap * (reach * (f32)frames);
    f32 gap = reachSq - distSq;
    if (distSq <= reachSq ||
        (ml::math::abs(gap) < 0.3f &&
         VecMath_IsNearSegXZ(mSavedPos, *mField28->getPosVector(), target, reachSq))) {
        mWaypointIdx++;
        if (mWaypointIdx >= mTargetCount) {
            mField14 = 0.0f;
            mField28->setPosOnGround(&target, 50.0f);
            mField28->getRotYDeg();
            if ((int)mEndHeading != 360) {
                commitHeadAngle(mEndHeading * ml::deg2rad);
            }
            if (gmPauseFlags & 0x04000000) {
                mWalkRadius = 0.0f;
            } else {
                mWalkRadius = 5.0f;
            }
            mBusyState++;
            return;
        }
        diff = mTargets[mWaypointIdx] - *mField28->getPosVector();
    } else {
        mMoveFactor = mField28->getMoveSpeedRate();
        if (isLast) {
            // Slow down on the way in.
            f32 range = 1.0f;
            f32 slowest = 0.3f * mField28->getMoveSpeedRate();
            if (slowest < 0.1f) {
                slowest = 0.1f;
            }
            if (mField28->getMoveSpeedRate() >= 1.0f) {
                slowest = 0.09f * mField28->getMoveSpeedRate();
                if (slowest < 0.1f) {
                    slowest = 0.1f;
                }
                range = 2.0f;
            }
            if (distSq < range * range) {
                mMoveFactor = slowest + (mField28->getMoveSpeedRate() - slowest) *
                                            (1.0f - (range - VecMath_SafeSqrtF(distSq)) / range);
            }
        }
    }

    mFieldC = nw4r::math::Atan2Rad(diff.x, diff.z);
    mField14 = mMoveFactor * (f32)frames;
    mSavedPos = *mField28->getPosVector();
}

// 0x80096E60: query the game manager's current id halfword; when it falls
// outside [mWindowBegin, mWindowEnd), clear the busy flag and restart the
// movement timer.
void cf::CtrlNpc::restartTimerGated() {
    u16 id;
    u16 dummy;
    cf::CfGameManager::getClockTime(&id, &dummy);
    cf::CfGameManager::getTimeSpeed();
    if (id < this->mWindowBegin || id >= this->mWindowEnd) {
        this->mBusyState = 0;
        this->restartMoveTimer();
    }
}

// 0x80096EC4: movement-approach update. When the horizontal distance to the
// movement target is large enough, steer the heading toward it and drive the
// move helper; otherwise decay the remaining-duration timer and advance the
// action state.
int cf::CtrlNpc::approachTarget() {
    ml::CVec3* posf = this->mField28->getPosVector();
    ml::CVec3* tgt = &this->mTargets[1];
    // operator- emits the paired-single diff kernel matching retail.
    ml::CVec3 diff = *tgt - *posf;
    f32 len2 = diff.x * diff.x + diff.z * diff.z;
    if (len2 > 0.040000003f) {
        f32 target = this->mMoveFactor;
        if (len2 < 4.0f) {
            // nw4r FSqrt: warn on negative input, else sqrt via FrSqrt.
            f32 len = nw4r::math::FSqrt(len2);
            // Ease from the current movement speed toward the target,
            // halving the remaining distance correction.
            target = (this->mMoveFactor - 0.1f) * ((len - 0.2f) / 2.0f) + 0.1f;
        }
        // Retail computes the angle first so 'target' stays live in a
        // callee-saved float across the Atan2FIdx call.
        // Leading scoped temp forces right-to-left arg evaluation (z first),
        // matching retail's load order.
        f32 vz = diff.z;
        f32 idx = nw4r::math::Atan2FIdx(diff.x, vz);
        this->mField14 = target;
        this->mFieldC = 0.024543693f * idx;
        if (VecMath_CircleOverlapXZ(posf, tgt,
                          this->mMoveFactor, 0.2f) == 0)
            return 1;
    }
    this->mField14 = 0.0f;
    this->mWalkRadius = 0.0f;
    if (this->mEndHeading < 360.0f) {
        commitHeadAngle(this->mEndHeading * ml::deg2rad);
    }
    return 0;
}

// 0x800970C0: per-frame NPC action update. Dispatches on the busy counter
// (mBusyState): state 1 arms the movement/character action (depending on the
// packed action byte in mActC6), state 2 waits for the character to become
// idle, state 3 counts the movement timer down to 0.
void cf::CtrlNpc::advanceBehavior() {
    if (this->mBusyState == 1) {
        int armed;
        if (this->mActC6.mAction != 0)
            armed = this->approachTarget();
        else
            armed = NpcMove_DispatchState(&this->mMove);
        if (armed != 0) {
            this->mBusyState = 1;
        } else if (this->mEndHeading < 360.0f) {
            this->mBusyState = 2;
        } else {
            this->mWalkRadius = 5.0f;
            this->mBusyState = 3;
        }
    } else if (this->mBusyState == 2) {
        if (this->mField28->mTarget[0] == 0 ||
            this->mField28->checkStateFlags8(0x1000) == 0) {
            this->mWalkRadius = 5.0f;
            this->mBusyState = 3;
        }
    } else if (this->mBusyState == 3) {
        // CfT_PlayRateGet's float return is declared in CfTFile.hpp.
        f32 v = this->mWalkRadius - CfT_PlayRateGet();
        this->mWalkRadius = v;
        if (v <= 0.0f) {
            this->mWalkRadius = 0.0f;
            this->mBusyState = 4;
        }
    }
}

// 0x800971D0: returns whether the NPC is active - either the "busy" flag is
// set, or the character object's state query (vtable +0x24) reports active.
int cf::CtrlNpc::isActive() {
    if (this->mSavedAnimPage != 0 ||
        this->mField28->checkStateFlags8(0x1000) != 0)
        return 1;
    return 0;
}

int cf::CtrlNpc::vfunc10() { return 1; }

int cf::CtrlBase::vfunc10() { return 0; }

cf::CtrlNpc::~CtrlNpc() {}

// absorb: split1 retail data sections - generated (pointer tables via relocs)
const char* gNpcAutotalkColumnNames[6] = {
    "autotalk1", "autotalk2", "autotalk3",
    "autotalk4", "autotalk5", "autotalk6"
};
const char* gNpcTimeColumnNames[8] = {
    "OCLOCK_0", "OCLOCK_3", "OCLOCK_6", "OCLOCK_9",
    "OCLOCK_12", "OCLOCK_15", "OCLOCK_18", "OCLOCK_21"
};
const char* gNpcTimeColumnNamesAlt[8] = {
    "OCLOCK_0", "OCLOCK_3", "OCLOCK_6", "OCLOCK_9",
    "OCLOCK_12", "OCLOCK_15", "OCLOCK_18", "OCLOCK_21"
};
// Per-busy-state handler tables (pointer-to-member arrays, called through __ptmf_scall).
cf::CtrlNpc::Handler gNpcAnimMode16Handlers[] = {
    &cf::CtrlNpc::fireAnimMode16C,
    &cf::CtrlNpc::noop,
};
cf::CtrlNpc::Handler gNpcAnimModeHandlers[] = {
    &cf::CtrlNpc::fireAnimMode16CorE,
    &cf::CtrlNpc::fireAnimModeIdleE,
    &cf::CtrlNpc::noop,
};
cf::CtrlNpc::Handler gNpcActionState1Handlers[] = {
    &cf::CtrlNpc::syncTargetFromPos,
    &cf::CtrlNpc::turnToTarget,
    &cf::CtrlNpc::updateMovement,
    &cf::CtrlNpc::tickTimer,
};
cf::CtrlNpc::Handler gNpcActionState2Handlers[] = {
    &cf::CtrlNpc::restartMoveTimer,
    &cf::CtrlNpc::advanceWaypoint,
    &cf::CtrlNpc::restartTimerGated,
};

