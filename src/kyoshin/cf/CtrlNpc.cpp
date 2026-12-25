#include "kyoshin/cf/CActParamAnimGame.hpp"
#include "kyoshin/action/CActParamAnim.hpp"
#include "kyoshin/code_800A3B24.hpp"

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
#include "kyoshin/cf/CfGameManager.hpp"
#include "kyoshin/cfsys/CfObjectImplMove.hpp"
#include "kyoshin/cf/CfTFile.hpp"
#include "kyoshin/cf/CfGameManagerData.hpp"
#include "kyoshin/plugin/ocBdat.hpp"
#include "kyoshin/CUIWindowManager.hpp"
#include "kyoshin/CFlagBuffer.hpp"
#include "libs/monolib/src/scn/CScnItemModelNw4r.hpp"


// Sets the heading and turns the move object to it.
void cf::CtrlBase::commitHeadAngle(f32 angle) {
    mMoveAngle = angle;
    if (mMoveObj != nullptr) {
        mMoveObj->setRotY(angle);
        if (mMoveObj->isReady() != 0) {
            mMoveObj->startAct(cf::ACTION_TURN, 0, -1, 1);
        }
    }
}

cf::CtrlNpc::CtrlNpc(CfObject* owner) : CtrlBase(owner), mMove(this) {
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
void cf::CtrlNpc::setMoveMode(u32 mode) {
    mMoveObj->getObjectName();
    mArrivedFlag = 0;
    if (mode != mMoveMode && (mMoveMode == 4 || mMoveMode == 5)) {
        ml::CVec3 diff = mSavedPos - *mMoveObj->getPosVector();
        if (mMoveObj->isVisible() != 0 && (gmPauseFlags & PAUSE_FLAG_TIME_SKIP) == 0 && diff.lenSq() < 4.0f) {
            mArrivedFlag++;
            if (mMoveMode == 4) {
                mMoveObj->setActBranch(0);
                mCtrlFlags |= CTRL_MOTION_ENDS;
            } else if (mMoveMode == 5) {
                mCtrlFlags |= CTRL_CORP_MOTION_ENDS;
            }
        } else if (mode <= 3) {
            mMoveObj->startAct(cf::ACTION_IDLE, 1, -1, 1);
        }
    }
    mSavedAnimPage = 0;
    mHeadingTrackFlag = 0;
    mMoveMode = mode;
    mMoveRate = 0.0f;
    mBusyState = 0;
}

void cf::CfObjectMove::setActBranch(u32 id) {
    cf::CActParamAnimGame* target = mTarget[0];
    if (target != nullptr)
        target->mActBranch = id;
}

// Clear the input, then run the talk and the action of the frame.
void cf::CtrlNpc::updateInput() {
    mInputFlags = 0;
    updateAction();
    updateTalk();
}

// Starts the search model again while one of its two rates is between 0 and 1. Inlined after every step.
inline void cf::CtrlNpc::settleSearchModel() {
    if (this->mMoveObj->mModel != nullptr &&
        ((0.0f < this->mMoveObj->getAppearAlpha() &&
          this->mMoveObj->getAppearAlpha() < 1.0f) ||
         (0.0f < this->mMoveObj->getTransparency() &&
          this->mMoveObj->getTransparency() < 1.0f)))
        this->mMoveObj->mModel->resetDynamics();
}

void cf::CtrlNpc::updateAction() {
    if (cf::CfGameManager::getInstance()->testGameFlags(GAME_FLAG_TALK_EVENT) ||
        this->mMoveObj->checkObjState(cf::ACTOR_STATE_TALK) != 0 ||
        this->mMoveObj->checkObjState(cf::ACTOR_STATE_HELD) != 0) {
        this->mMoveRate = 0.0f;
        return;
    }
    if ((this->mMoveObj->mObjectFlags & cf::CfObject::OBJ_VISIBLE) == 0 &&
        this->mMoveObj->checkObjFlags(cf::ACTOR_WANTS_TALK) != 0) {
        this->mMoveObj->clearObjFlags(cf::ACTOR_WANTS_TALK);
        this->mMoveObj->lookAtNode(nullptr, "JUhead");
    }

    if ((this->mCtrlFlags & CTRL_CORP_MOTION_ENDS) != 0) {
        this->mMoveRate = 0.0f;
        CScnItemModel* search = this->mMoveObj->mModel;
        if (search == nullptr || search->getAnimFrame() < 1.0f ||
            this->mMoveObj->mTarget[0] == nullptr) {
            this->mCtrlFlags &= ~CTRL_CORP_MOTION_ENDS;
            if (search != nullptr && this->mAnimAlt2 >= 1) {
                this->mMoveObj->startAct(this->mAnimAlt2, 1, -1, 1);
                this->mCtrlFlags |= CTRL_MOTION_ENDS;
            }
        }
    } else if ((this->mCtrlFlags & CTRL_MOTION_ENDS) != 0) {
        // An int, a bool changes the code.
        int ready = this->mMoveObj->isMoveAllowed();
        if (ready == 0) {
            CScnItemModel* s = this->mMoveObj->mModel;
            if (s != nullptr && s->mFlags.test(SCN_MODEL_CULLED))
                ready = 1;
        }
        if (ready != 0) {
            this->mCtrlFlags &= ~CTRL_MOTION_ENDS;
            this->mMoveObj->mActId = 1;
        }
    } else {
        u16 act = this->mMoveMode;
        if ((u16)(act + 0xFFFF) <= 1) {
            // actions 1..2: movement/walk handlers.
            if (this->mMoveObj != nullptr &&
                (this->mMoveObj->isVisible() != 0 ||
                 (this->mMoveObj->mObjectFlags & cf::CfObject::OBJ_APPEAR) != 0)) {
                int be = this->mBusyState;
                if (be >= 0) {
                    if (be < sizeof(gNpcActionState1Handlers) / sizeof(gNpcActionState1Handlers[0]))
                        (this->*gNpcActionState1Handlers[be])();
                }
            } else {
                this->mMoveRate = 0.0f;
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
            this->mMoveRate = 0.0f;
        }
    }

    if (this->mMoveObj->checkObjFlags(cf::ACTOR_WANTS_TURN) != 0 && this->mMoveObj->mTarget[0] != nullptr) {
        this->mMoveRate = 0.0f;
        this->mMoveObj->setRotY(this->mMoveAngle);
        this->mMoveObj->startAct(cf::ACTION_TURN, 0, -1, 1);
        this->mMoveObj->clearObjFlags(cf::ACTOR_WANTS_TURN);
    }
}

// Talking: turn to the player while talking, and look up the line the NPC says on its own.
void cf::CtrlNpc::updateTalk() {
    if (gmScene->getFrameDelta() > 0.0f) {
        ml::FixStr<256> message;

        if (mMoveObj->checkObjFlags(cf::ACTOR_WANTS_MUTTER) != 0) {
            mMoveObj->setObjState(cf::ACTOR_STATE_MUTTERS);
        } else {
            mMoveObj->clearObjState(cf::ACTOR_STATE_MUTTERS);
        }

        if (mMoveObj->checkObjState(cf::ACTOR_STATE_TALK) != 0) {
            mMoveObj->clearObjFlags(cf::ACTOR_WANTS_TALK);
        } else if (mHeadingTrackFlag != 0) {
            f32 d = mSavedHeadAngle - mMoveObj->getRotY();
            if (ml::math::abs(d) <= 0.1f) {
                mHeadingTrackFlag = 0;
            }
        }

        if (mMoveObj->checkObjFlags(cf::ACTOR_WANTS_TALK) != 0 &&
            mMoveObj->checkObjState(cf::ACTOR_STATE_TURNS) == 0) {
            cf::CfObject* target = findObjectById(mMoveObj->getTargetId());
            if (target != nullptr && mMoveObj->mTarget[0] != nullptr) {
                int animId = mMoveObj->mTarget[0]->getCurrentActionId();
                u16 npcId = mMoveObj->mDataIndex;
                bool turnHead = true;
                if ((npcId == 1 || npcId == 8 || npcId == 0x13) && 0x21 <= animId &&
                    animId <= 0x26) {
                    turnHead = false;
                }
                if (turnHead) {
                    CScnItemModel* search = mMoveObj->mModel;
                    if (search != nullptr) {
                        if ((u32)search->getNodeId("JUhead") != 0xFFFFFFFF) {
                            mMoveObj->lookAtNode(
                                static_cast<cf::CfObjectActor*>(target), "JUhead");
                        }
                    }
                }
                if (animId < 0x21 || 0x26 < animId) {
                    if (mSavedAnimPage == 0) {
                        mSavedAnimPage = animId;
                    }
                    if (mHeadingTrackFlag == 0) {
                        mSavedHeadAngle = mMoveObj->getRotY();
                    }
                    const ml::CVec3* selfPos = mMoveObj->getPosVector();
                    const ml::CVec3* tgtPos = target->getPosVector();
                    ml::CVec3 toTarget = *tgtPos - *selfPos;
                    f32 h = nw4r::math::Atan2Rad(toTarget.x, toTarget.z);
                    mMoveObj->setRotY(h);
                    mMoveObj->startAct(cf::ACTION_TURN, 0, -1, 1);
                } else {
                    mSavedAnimPage = 0;
                }
            }
            if (mMoveObj->checkObjState(cf::ACTOR_STATE_TURNS) == 0) {
                mMoveObj->clearObjFlags(cf::ACTOR_WANTS_TALK);
                mMoveObj->setObjState(cf::ACTOR_STATE_TALK);
                if (target != nullptr) {
                    mHeadingTrackFlag = 1;
                }
            }
        }

        // Not in the talk state: put the heading and animation back.
        if (mMoveObj->checkObjFlags(cf::ACTOR_WANTS_TALK) == 0) {
            if (mMoveObj->isObjStateChanged(cf::ACTOR_STATE_TALK, 0) != 0 && mSavedAnimPage != 0) {
                mMoveObj->setRotY(mSavedHeadAngle);
                mMoveObj->startAct(cf::ACTION_TURN, 0, -1, 1);
                if (mMoveObj->checkObjState(cf::ACTOR_STATE_TURNS) == 0) {
                    mMoveObj->startAct(mSavedAnimPage, 0, -1, 1);
                    mSavedAnimPage = 0;
                }
            }
            if (mSavedAnimPage != 0 && mMoveObj->checkObjState(cf::ACTOR_STATE_TURNS) == 0 &&
                mMoveObj->checkObjState(cf::ACTOR_STATE_TALK) == 0) {
                mMoveObj->startAct(mSavedAnimPage, 0, -1, 1);
                mSavedAnimPage = 0;
            }
        }

        CBdat::getInstance();
        BdatHeader* npcList = CBdat::getInstance()->getFP("FLD_npclist");
        char listName[0x20] = {0};
        sprintf(listName, "autotalklist%02d%02d", gmMapId,
                gmAreaId);
        BdatHeader* talkList = CBdat::getInstance()->getFP(listName);

        if (mMoveObj->isObjStateChanged(cf::ACTOR_STATE_MUTTERS, 1) != 0) {
            mBdatRowIndex = 0;
            // First of the character's six talk rows whose conditions all hold.
            for (u32 i = 0; i < 6; i++) {
                int row = getBdatStringColumnValue(npcList, gNpcAutotalkColumnNames[i], mMoveObj->mDataIndex).b;
                if (row == 0) {
                    continue;
                }

                u16 scenarioS = getBdatStringColumnValue(talkList, "scenario_s", row).h;
                int scenarioE = getBdatStringColumnValue(talkList, "scenario_e", row).h;
                int cur = getGameFlag(getFlagInRange(FLAG_RANGE_SCENARIO, 0));
                if (cur < scenarioS) {
                    continue;
                }
                if (scenarioE < cur) {
                    continue;
                }

                const char* time = gNpcTimeColumnNames[(u16)cf::CfGameManager::getClockHour() / 3];
                if (getBdatStringColumnValue(talkList, time, row).b == 0) {
                    continue;
                }

                u16 questNo = getBdatStringColumnValue(talkList, "quest_no", row).h;
                if (questNo != 0) {
                    int value = getGameFlag(getFlagInRange(FLAG_RANGE_QUEST, questNo));
                    if (value != 0xFE && value != 0xFF) {
                        continue;
                    }
                }

                u16 relateNo = getBdatStringColumnValue(talkList, "relate_no", row).h;
                if (relateNo != 0) {
                    int value = getGameFlag(getFlagInRange(FLAG_RANGE_RELATE, relateNo));
                    u8 relate = getBdatStringColumnValue(talkList, "relate", row).b;
                    if (value != relate) {
                        continue;
                    }
                }

                u8 selectNo = getBdatStringColumnValue(talkList, "select_no", row).b;
                if (selectNo != 0) {
                    int value = getGameFlag(getFlagInRange(FLAG_RANGE_SELECT, selectNo));
                    u8 select = getBdatStringColumnValue(talkList, "select", row).b;
                    if (value != select) {
                        continue;
                    }
                }

                u8 popularNo = getBdatStringColumnValue(talkList, "popular_no", row).b;
                if (popularNo != 0) {
                    int value = getGameFlag(getFlagInRange(FLAG_RANGE_POPULAR, popularNo));
                    u16 popular = getBdatStringColumnValue(talkList, "popular", row).h;
                    if (value < popular) {
                        continue;
                    }
                }

                u16 npcmeetNo = getBdatStringColumnValue(talkList, "npcmeet_no", row).h;
                if (npcmeetNo != 0) {
                    if (getGameFlag(getFlagInRange(FLAG_RANGE_NPC_MEET, npcmeetNo)) == 0) {
                        continue;
                    }
                }

                u8 col6HNo = getBdatStringColumnValue(talkList, "col6_h_no", row).b;
                if (col6HNo != 0) {
                    int value = getGameFlag(getFlagInRange(FLAG_RANGE_COL6, col6HNo));
                    u16 col6H = getBdatStringColumnValue(talkList, "col6_h", row).h;
                    if (value < col6H) {
                        continue;
                    }
                }

                u8 col6KNo = getBdatStringColumnValue(talkList, "col6_k_no", row).b;
                if (col6KNo != 0) {
                    int value = getGameFlag(getFlagInRange(FLAG_RANGE_COL6_K, col6KNo));
                    u8 col6K = getBdatStringColumnValue(talkList, "col6_k", row).b;
                    if (value != col6K) {
                        continue;
                    }
                }

                const char* text = getBdatStringColumnValue(talkList, "auto_mes", row).str;
                message = text;
                CUIWindowManager::createTalk(mMoveObj->mObjectId, message.c_str(), 0);
                mBdatRowIndex = row;
                break;
            }
        } else if (mMoveObj->checkObjState(cf::ACTOR_STATE_MUTTERS) != 0) {
            int row = mBdatRowIndex;
            if (row != 0) {
                const char* time =
                    gNpcTimeColumnNamesAlt[(u16)cf::CfGameManager::getClockHour() / 3];
                if (getBdatStringColumnValue(talkList, time, row).b == 0) {
                    mMoveObj->clearObjState(cf::ACTOR_STATE_MUTTERS);
                    mMoveObj->clearObjFlags(cf::ACTOR_WANTS_MUTTER);
                }
            }
        }

        if (mMoveObj->isObjStateChanged(cf::ACTOR_STATE_MUTTERS, 0) != 0) {
            CUIWindowManager::closeTalkWhenDone(mMoveObj->mObjectId);
        }
    }
}

// Walk along `count` points between two times of the day (script movePoint), then turn to `angle` (degrees,
// 360 = leave it).
void cf::CtrlNpc::movePoints(u32 begin, u32 end, int count, const ml::CVec3* points, f32 angle) {
    // Computed before anything is stored.
    mWindowFrames = (s16)((end - begin) * 60);
    mWindowBegin = begin;
    mWindowEnd = end;
    mBusyState = 0;
    mMoveMode = 3;
    mWaypointIdx = 1;
    mEndHeading = angle;
    mTargetCount = (s16)count;
    for (int i = 0; i < count; i++) {
        ml::CVec3& dstElem = mTargets[i];
        dstElem = points[i];
    }
}

// Set a target to walk to and turn toward it, with some variation, or go on turning when it is close.
void cf::CtrlNpc::setupMoveAction(const ml::CVec3* vec, f32 scale, f32 paramB) {
    ml::CVec3* pos = this->mMoveObj->getPosVector();
    this->mTargets[0] = *pos;
    this->mTargets[1] = *vec;
    this->mEndHeading = paramB;
    this->mWindowBegin = cf::CfGameManager::getEventFrameCount();
    this->mWaypointIdx = 1;
    this->mTargetCount = 2;
    ml::CVec3 v;
    ml::CVec3 toTarget;
    ml::CVec3 diff;
    ml::CVec3 diff2;
    nw4r::math::VEC3Sub(diff, *vec, *pos);
    v.set(diff);
    f32 len2 = v.x * v.x + v.z * v.z;
    f32 len = nw4r::math::FSqrt(len2);
    f32 rate = (3.6f * len) / scale;
    rate = rate / *this->mMoveObj->getRunSpeed();
    f32 clampedRate = rate < 0.1f ? 0.1f
             : (rate > 1.0f ? 1.0f : rate);
    this->mMoveRate = 0.0f;
    this->mMoveFactor = clampedRate;
    nw4r::math::VEC3Sub(diff2, *vec, *pos);
    toTarget.set(diff2);
    f32 heading = nw4r::math::Atan2FIdx(toTarget.x, toTarget.z) * 0.024543693f;
    commitHeadAngle(heading);
}

// Walk or run to a point.
void cf::CtrlNpc::moveTo(const ml::CVec3* vec, f32 scale, f32 paramB, bool run) {
    this->mMoveMode = 6;
    this->mActC6.mAction = run;
    this->mEndHeading = paramB;
    this->mBusyState = 1;
    if (run)
        this->setupMoveAction(vec, scale, paramB);
    else
        mMove.beginMove(vec, scale, paramB);
}

// Whether the current action is over.
int cf::CtrlNpc::isMoveEnd() const {
    int result = 0;
    u32 moveMode = this->mMoveMode;
    if (moveMode == 3) {
        if ((gmPauseFlags & PAUSE_FLAG_TIME_SKIP) != 0) {
            if (this->mBusyState == 2)
                result = 1;
        } else {
            if (this->mBusyState == 2) {
                if (this->mMoveObj->checkObjState(cf::ACTOR_STATE_TALK) != 0 || this->mMoveObj->checkObjFlags(cf::ACTOR_WANTS_TALK) != 0)
                    result = 0;
                else
                    result = 1;
            }
        }
    } else if (moveMode == 6) {
        if (this->mBusyState == 4)
            result = 1;
    } else {
        result = 1;
    }
    return result;
}

// Set the point the NPC wanders around.
void cf::CtrlNpc::initWalk(const ml::CVec3* vec) {
    this->mMoveRate = 0.0f;
    this->mTargetPos = *vec;
    this->mBusyState = 1;
    this->mSavedAnimPage = 0;
    cf::CfObjectMove* obj = this->mMoveObj;
    if (obj->mActId < 0x21)
        return;
    if (obj->mActId > 0x2a)
        return;
    obj->mActId = 1;
}

// Play a motion in a loop.
void cf::CtrlNpc::loopMotion(u32 val) {
    this->mMoveRate = 0.0f;
    this->mBusyState = 0;
    this->mMoveMode = 4;
    this->mAnimMain = val;
    this->mAnimAlt1 = val;
    this->mAnimAlt2 = val;
    this->mSavedPos = *this->mMoveObj->getPosVector();
    this->mSavedAnimPage = 0;
    this->mMoveObj->mActId = val;
}

// Lie down as a corpse with up to three motions; numbers outside the table become 0.
void cf::CtrlNpc::corpMotion(int animMain, int animAlt1, int animAlt2) {
    this->mMoveRate = 0.0f;
    this->mBusyState = 0;
    this->mMoveMode = 5;
    this->mAnimMain = animMain;
    int isValid1 = (animAlt1 >= 0) && !(animAlt1 >= 0x68);
    this->mAnimAlt1 = isValid1 ? animAlt1 : 0;
    int isValid2 = (animAlt2 >= 0) && !(animAlt2 >= 0x68);
    this->mAnimAlt2 = isValid2 ? animAlt2 : 0;
    this->mSavedPos = *this->mMoveObj->getPosVector();
    this->mSavedAnimPage = 0;
    s16 state = this->mAnimMain != 0 ? this->mAnimMain : this->mAnimAlt1;
    this->mMoveObj->mActId = state;
}

// Set the kind of schedule the NPC follows.
void cf::CtrlNpc::setScheduleType(u8 val) {
    this->mCarryArmFlag = val;
    cf::CfObjectMove* obj = this->mMoveObj;
    if (obj->mActId < 0x21)
        return;
    if (obj->mActId > 0x2a)
        return;
    obj->mActId = 1;
}

float cf::CfObjectModel::getAppearAlpha() { return this->mAppearAlpha; }

float cf::CfObjectModel::getTransparency() { return this->mTransparency; }

// Start the main motion.
void cf::CtrlNpc::startMainMotion() {
    cf::CfObjectMove* obj = this->mMoveObj;
    if (obj->mTarget[0] != nullptr) {
        obj->startAct(this->mAnimMain, 0, -1, 1);
        this->mBusyState += 1;
    }
}

// Start the main motion, or skip to the first alternative when there is none.
void cf::CtrlNpc::startMainOrAltMotion() {
    cf::CfObjectMove* obj = this->mMoveObj;
    if (obj->mTarget[0] != nullptr) {
        if (this->mAnimMain != 0) {
            obj->startAct(this->mAnimMain, 1, -1, 1);
        } else {
            obj->startAct(this->mAnimAlt1, 1, -1, 1);
            this->mBusyState += 1;
        }
        this->mBusyState += 1;
    }
}

// Start the first alternative motion once the main one is over.
void cf::CtrlNpc::startAltMotion() {
    cf::CfObjectMove* obj = this->mMoveObj;
    CActParamAnim* flag = obj->mTarget[0];
    if (flag != nullptr && (obj->isActEnd() != 0 || flag->getCurrentActionId() == 1)) {
        if (this->mAnimAlt1 != 0) {
            int zero = (this->mMoveObj->getPrevMoveMode() == 0);
            this->mMoveObj->startAct(this->mAnimAlt1, zero, -1, 1);
        }
        this->mBusyState += 1;
    }
}

void cf::CtrlNpc::noop() {}

// Take the current position as the target; go on when the NPC does not have to move.
void cf::CtrlNpc::syncTargetFromPos() {
    this->mTargetPos = *this->mMoveObj->getPosVector();
    this->mWanderTimer = 0;
    if (this->mMoveObj->mTarget[0] != nullptr)
        this->mBusyState += 1;
    else
        this->mMoveRate = 0.0f;
}

// Turn to the target. Far away it aims at it with some variation, close to it it takes a random turn or goes on
// with the last one.
void cf::CtrlNpc::turnToTarget() {
    cf::CfObjectMove* obj = this->mMoveObj;
    if (obj->mTarget[0] != nullptr && obj->checkObjState(cf::ACTOR_STATE_TURNS) != 0)
        return;
    const ml::CVec3* posf =
        this->mMoveObj->getPosVector();
    const ml::CVec3* tgt = &this->mTargetPos;
    ml::CVec3 v = *tgt - *posf;
    f32 heading;
    // Far: aim at the target; close: wander.
    f32 radSq = 0.8f * (this->mWalkRadius * this->mWalkRadius);
    if (v.x * v.x + v.z * v.z >= radSq) {
        // The angle stays alive over the call of the random function.
        f32 ang = 0.024543693f * nw4r::math::Atan2FIdx(v.x, v.z);
        f32 jitA = ml::pi * ml::math::mtRand(-30, 30);
        this->mTurnTimer = 0x10;
        f32 jitB = 0.01f * jitA;
        heading = ang + jitB;
    } else {
        // Continue the current turn while the timer runs.
        if (this->mWanderTimer != 0) {
            // The random number is converted before the call.
            f32 rnd = ml::math::mtRand(60);
            f32 base = 180.0f + this->mMoveObj->getRotYDeg();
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

// Walk to the target and wait there.
void cf::CtrlNpc::updateMovement() {
    const ml::CVec3* posf =
        this->mMoveObj->getPosVector();
    ml::CVec3 diff =
        this->mTargetPos - *posf;
    f32 rangeSq = this->mWalkRadius * this->mWalkRadius;
    if (diff.x * diff.x + diff.z * diff.z > rangeSq) {
        if (this->mTurnTimer < 0)
            this->mWaitTimer = 0;
    }
    if (this->mMoveObj->mTarget[0] != nullptr &&
        this->mMoveObj->checkObjState(cf::ACTOR_STATE_TURNS) != 0) {
        this->mMoveRate = 0.0f;
        return;
    }
    if (this->mWanderTimer > 0)
        this->mWanderTimer -= 1;
    cf::CfObjectMove* obj = this->mMoveObj;
    if (obj->mTarget[0] != nullptr) {
        if ((obj->mTarget[0]->mMoveFlags & cf::CActParamAnimGame::MOVE_HIT_WALL) != 0) {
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
    this->mMoveRate = this->mMoveObj->getMoveSpeedRate();
    if (this->mWaitTimer <= 0) {
        // One local for the store and the test.
        s16 de = this->mWalkIdleTime;
        this->mTurnTimer = de;
        this->mWaitTimer = 0;
        this->mBusyState += 1;
        this->mMoveRate = 0.0f;
        if (this->mMoveMode == 1 || de == 0) {
            this->mTurnTimer = 0;
            this->mBusyState = 1;
        }
    }
}

void cf::CtrlNpc::tickTimer() {
    if (--this->mTurnTimer <= 0) {
        this->mBusyState = 1;
    }
}


static inline int testPauseFlags(u32 mask) {
    return (gmPauseFlags & mask) != 0;
}

// Place the NPC on its path by the time of the day: finds the segment that belongs to the time and puts the NPC
// there, or at the last point when the time is over.
void cf::CtrlNpc::restartMoveTimer() {
    if (mTargetCount == 0 || mWindowFrames == 0) {
        return;
    }

    mMoveRate = 0.0f;
    u16 hour;
    u16 minute;
    cf::CfGameManager::getClockTime(&hour, &minute);
    cf::CfGameManager::getTimeSpeed();
    u32 tick = cf::CfGameManager::getEventFrameCount();
    if (hour < mWindowBegin || hour >= mWindowEnd) {
        return;
    }

    // Outside a skip, characters take turns: one in four per tick.
    bool skip = testPauseFlags(PAUSE_FLAG_TIME_SKIP);
    if (!skip && (tick & 3) != (mMoveObj->mObjectId & 3)) {
        return;
    }
    const char* name = mMoveObj->getObjectName();
    if (name == nullptr) {
        name = "no name";
    }

    f32 total = 0.0f;
    f32 lengths[10];
    for (u32 i = 0; i < mTargetCount - 1; i++) {
        ml::CVec3 leg = mTargets[i + 1] - mTargets[i];
        lengths[i] = lengthXZ(leg);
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
    f32 scale = *mMoveObj->getRunSpeed();
    f32 speed = mMoveObj->getMoveSpeedRate();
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
    f32 heading = mMoveObj->getRotY();
    bool place = testPauseFlags(PAUSE_FLAG_TIME_SKIP);

    if (ratio >= 1.0f) {
        u32 last = mTargetCount - 1;
        u32 prev = mTargetCount - 2;
        pos = mTargets[last];
        ml::CVec3 leg = mTargets[last] - mTargets[prev];
        heading = nw4r::math::Atan2Rad(leg.x, leg.z);
        mMoveObj->warpToGround(&pos, 50.0f);
        CColiNode& coli = mMoveObj->mColi;
        coli.setPos(mMoveObj->getPosVector());
        if ((int)mEndHeading != 360) {
            mMoveObj->snapRotY(mEndHeading * ml::deg2rad);
        }
        mBusyState++;
        advanceWaypoint();
        if (skip) {
            mWalkRadius = 0.0f;
        }
        mBusyState = 2;
        mMoveRate = 0.0f;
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

    ml::CVec3 diff = pos - *mMoveObj->getPosVector();
    if (diff.x * diff.x + diff.z * diff.z > 9.0f || ml::math::abs(diff.y) >= 5.9f) {
        u32 wordA = cf::CfGameManager::getClockHour();
        cf::CfGameManager::getClockMinute();
        if (gmMapId == 1 && mMoveObj->mDataIndex == 0x91 && (u16)wordA == 4) {
            if (skip) {
                pos.y = -0.21f;
                mMoveObj->warp(&pos);
            } else {
                pos.y += 2.0f;
                mMoveObj->warpToGround(&pos, 1000.0f);
            }
        } else if (gmMapId == 10 && mMoveObj->mDataIndex == 0x2fa) {
            pos.y += 2.0f;
            ml::CVec3 ground = pos;
            probeGroundDual(&pos, &ground, 0x44A09, 100.0f, 0.0f);
            mMoveObj->warp(&ground);
        } else {
            mMoveObj->warpToGround(&pos, 1000.0f);
        }
        mWaypointIdx = next;
        if (place) {
            mMoveObj->snapRotY(heading);
        } else {
            commitHeadAngle(heading);
        }
    } else {
        if (place) {
            mMoveObj->snapRotY(heading);
        } else {
            commitHeadAngle(heading);
        }
        mWaypointIdx = next;
    }

    mMoveFactor = mMoveObj->getMoveSpeedRate();
    if (mMoveFactor < 0.1f) {
        mMoveFactor = 0.1f;
    }
}

// Walk to the next point of the path; after the last one the action ends. The distance that counts as arrival
// grows with the frame time.
void cf::CtrlNpc::advanceWaypoint() {
    const ml::CVec3& target = mTargets[mWaypointIdx];
    ml::CVec3 diff = target - *mMoveObj->getPosVector();
    f32 distSq = diff.x * diff.x + diff.z * diff.z;

    if (mMoveObj->getAnimTarget() != nullptr && mMoveObj->checkObjState(cf::ACTOR_STATE_TURNS) != 0) {
        mMoveRate = 0.0f;
        mActC6.mPending = 1;
        return;
    }
    if (mActC6.mPending != 0) {
        mMoveRate = mMoveFactor;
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
    if (mMoveObj->getAnimTarget() != nullptr) {
        if ((mMoveObj->getAnimTarget()->mMoveFlags & cf::CActParamAnimGame::MOVE_HIT_WALL) != 0 && mTargetCount <= 2) {
            f32 speed = PSVECMag(*mMoveObj->getMoveDelta());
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
         isNearSegmentXZ(mSavedPos, *mMoveObj->getPosVector(), target, reachSq))) {
        mWaypointIdx++;
        if (mWaypointIdx >= mTargetCount) {
            mMoveRate = 0.0f;
            mMoveObj->setPosOnGround(&target, 50.0f);
            mMoveObj->getRotYDeg();
            if ((int)mEndHeading != 360) {
                commitHeadAngle(mEndHeading * ml::deg2rad);
            }
            if (gmPauseFlags & PAUSE_FLAG_TIME_SKIP) {
                mWalkRadius = 0.0f;
            } else {
                mWalkRadius = 5.0f;
            }
            mBusyState++;
            return;
        }
        diff = mTargets[mWaypointIdx] - *mMoveObj->getPosVector();
    } else {
        mMoveFactor = mMoveObj->getMoveSpeedRate();
        if (isLast) {
            // Slow down on the way in.
            f32 range = 1.0f;
            f32 slowest = 0.3f * mMoveObj->getMoveSpeedRate();
            if (slowest < 0.1f) {
                slowest = 0.1f;
            }
            if (mMoveObj->getMoveSpeedRate() >= 1.0f) {
                slowest = 0.09f * mMoveObj->getMoveSpeedRate();
                if (slowest < 0.1f) {
                    slowest = 0.1f;
                }
                range = 2.0f;
            }
            if (distSq < range * range) {
                mMoveFactor = slowest + (mMoveObj->getMoveSpeedRate() - slowest) *
                                            (1.0f - (range - safeSqrtF(distSq)) / range);
            }
        }
    }

    mMoveAngle = nw4r::math::Atan2Rad(diff.x, diff.z);
    mMoveRate = mMoveFactor * (f32)frames;
    mSavedPos = *mMoveObj->getPosVector();
}

// Start the path again when the time of the day has left its window.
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

// Walk toward the target; when it is close, wait until the time is over.
int cf::CtrlNpc::approachTarget() {
    ml::CVec3* posf = this->mMoveObj->getPosVector();
    ml::CVec3* tgt = &this->mTargets[1];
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
        // z is computed before x.
        f32 vz = diff.z;
        f32 idx = nw4r::math::Atan2FIdx(diff.x, vz);
        this->mMoveRate = target;
        this->mMoveAngle = 0.024543693f * idx;
        if (isCircleOverlapXZ(posf, tgt,
                          this->mMoveFactor, 0.2f) == 0)
            return 1;
    }
    this->mMoveRate = 0.0f;
    this->mWalkRadius = 0.0f;
    if (this->mEndHeading < 360.0f) {
        commitHeadAngle(this->mEndHeading * ml::deg2rad);
    }
    return 0;
}

// Steps of the action set by the script: start, wait for its end, wait the remaining time.
void cf::CtrlNpc::advanceBehavior() {
    if (this->mBusyState == 1) {
        int armed;
        if (this->mActC6.mAction != 0)
            armed = this->approachTarget();
        else
            armed = mMove.dispatchState();
        if (armed != 0) {
            this->mBusyState = 1;
        } else if (this->mEndHeading < 360.0f) {
            this->mBusyState = 2;
        } else {
            this->mWalkRadius = 5.0f;
            this->mBusyState = 3;
        }
    } else if (this->mBusyState == 2) {
        if (this->mMoveObj->mTarget[0] == nullptr ||
            this->mMoveObj->checkObjState(cf::ACTOR_STATE_TURNS) == 0) {
            this->mWalkRadius = 5.0f;
            this->mBusyState = 3;
        }
    } else if (this->mBusyState == 3) {
        this->mWalkRadius -= getPlayClockRate();
        if (this->mWalkRadius <= 0.0f) {
            this->mWalkRadius = 0.0f;
            this->mBusyState = 4;
        }
    }
}

// Whether the NPC does something: its busy flag, or an action of the object.
int cf::CtrlNpc::isActive() {
    if (this->mSavedAnimPage != 0 ||
        this->mMoveObj->checkObjState(cf::ACTOR_STATE_TURNS) != 0)
        return 1;
    return 0;
}

int cf::CtrlNpc::isMoveAngleAbsolute() { return 1; }

int cf::CtrlBase::isMoveAngleAbsolute() { return 0; }

cf::CtrlNpc::~CtrlNpc() {}

// Column names of the table with the lines NPCs say on their own.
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
    &cf::CtrlNpc::startMainMotion,
    &cf::CtrlNpc::noop,
};
cf::CtrlNpc::Handler gNpcAnimModeHandlers[] = {
    &cf::CtrlNpc::startMainOrAltMotion,
    &cf::CtrlNpc::startAltMotion,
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

