#include "kyoshin/cf/CActParamAnimGame.hpp"
#include "kyoshin/action/CActParamAnim.hpp"
#include "kyoshin/cf/CfGeometry.hpp"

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
#include "kyoshin/cf/CfObjectManager.hpp"
#include "kyoshin/cf/CfGameFlag.hpp"
#include "libs/monolib/src/scn/CScnItemModelNw4r.hpp"


// Sets the heading and turns the move object to it.
void cf::CtrlBase::commitHeadAngle(f32 angle) {
    mMoveAngle = angle;
    if (mMoveObj != nullptr) {
        mMoveObj->setRotY(angle);
        if (mMoveObj->isReady()) {
            mMoveObj->startAct(cf::ACTION_TURN, 0, -1, 1);
        }
    }
}

cf::CtrlNpc::CtrlNpc(CfObject* owner) : CtrlBase(owner), mMove(this) {
    mSavedPos.x = 0.0f;
    mSavedPos.y = 0.0f;
    mSavedPos.z = 0.0f;
    mWalkTimer = 0;
    mWallTimer = 0;
    mStep = 0;
    mMoveMode = 0;
    mScheduleType = 0;
    mStartsPathNow = 0;
    mPointIndex = 0;
    mWalkRadius = 10.0f;
    mIsNearSavedPos = 0;
    mWalkIdleTime = 0x1e;
    mIsHeadingSaved = 0;
    mSavedActId = 0;
    mSavedHeadAngle = 0.0f;
}

// Sets how the NPC moves. When it leaves a motion of the script near the place where that began, the motion ends by
// itself; otherwise it stands at once.
void cf::CtrlNpc::setMoveMode(u32 mode) {
    mMoveObj->getObjectName();
    mIsNearSavedPos = 0;
    if (mode != mMoveMode &&
        (mMoveMode == CfObjectMove::MOVE_MODE_LOOP_MOTION || mMoveMode == CfObjectMove::MOVE_MODE_CORP_MOTION)) {
        ml::CVec3 diff = mSavedPos - *mMoveObj->getPosVector();
        if (mMoveObj->isVisible() && (gmPauseFlags & PAUSE_FLAG_TIME_SKIP) == 0 && diff.lenSq() < 4.0f) {
            mIsNearSavedPos++;
            if (mMoveMode == CfObjectMove::MOVE_MODE_LOOP_MOTION) {
                mMoveObj->setActBranch(0);
                mCtrlFlags |= CTRL_MOTION_ENDS;
            } else if (mMoveMode == CfObjectMove::MOVE_MODE_CORP_MOTION) {
                mCtrlFlags |= CTRL_CORP_MOTION_ENDS;
            }
        } else if (mode <= CfObjectMove::MOVE_MODE_POINTS) {
            mMoveObj->startAct(cf::ACTION_IDLE, 1, -1, 1);
        }
    }
    mSavedActId = 0;
    mIsHeadingSaved = 0;
    mMoveMode = mode;
    mMoveRate = 0.0f;
    mStep = 0;
}

void cf::CfObjectMove::setActBranch(u32 id) {
    cf::CActParamAnimGame* target = mTarget[0];
    if (target != nullptr)
        target->mActBranch = id;
}

// Clears the input, then runs the movement and the talk of the frame.
void cf::CtrlNpc::updateInput() {
    mInputFlags = 0;
    updateAction();
    updateTalk();
}

// Resets the swinging parts of the model while it is half transparent. Inlined after every step.
inline void cf::CtrlNpc::resetFadingModel() {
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
        CScnItemModel* model = this->mMoveObj->mModel;
        if (model == nullptr || model->getAnimFrame() < 1.0f ||
            this->mMoveObj->mTarget[0] == nullptr) {
            this->mCtrlFlags &= ~CTRL_CORP_MOTION_ENDS;
            if (model != nullptr && this->mAnimAlt2 >= 1) {
                this->mMoveObj->startAct(this->mAnimAlt2, 1, -1, 1);
                this->mCtrlFlags |= CTRL_MOTION_ENDS;
            }
        }
    } else if ((this->mCtrlFlags & CTRL_MOTION_ENDS) != 0) {
        // An int, a bool changes the code.
        bool ready = this->mMoveObj->isMoveAllowed();
        if (!ready) {
            CScnItemModel* model = this->mMoveObj->mModel;
            if (model != nullptr && model->mFlags.test(SCN_MODEL_CULLED))
                ready = true;
        }
        if (ready) {
            this->mCtrlFlags &= ~CTRL_MOTION_ENDS;
            this->mMoveObj->mActId = cf::ACTION_IDLE;
        }
    } else {
        u16 mode = this->mMoveMode;
        if (mode == CfObjectMove::MOVE_MODE_WALK || mode == CfObjectMove::MOVE_MODE_WALK_AND_STAND) {
            if (this->mMoveObj != nullptr &&
                (this->mMoveObj->isVisible() ||
                 (this->mMoveObj->mObjectFlags & cf::CfObject::OBJ_APPEAR) != 0)) {
                int step = this->mStep;
                if (step >= 0) {
                    if (step < sizeof(gNpcWalkSteps) / sizeof(gNpcWalkSteps[0]))
                        (this->*gNpcWalkSteps[step])();
                }
            } else {
                this->mMoveRate = 0.0f;
            }
        } else if (mode == CfObjectMove::MOVE_MODE_POINTS && this->mPointCount != 0) {
            int step = this->mStep;
            if (step >= 0) {
                if (step < sizeof(gNpcMovePointsSteps) / sizeof(gNpcMovePointsSteps[0]))
                    (this->*gNpcMovePointsSteps[step])();
            }
            this->resetFadingModel();
        } else if (mode == CfObjectMove::MOVE_MODE_TO_POINT) {
            this->updateMoveTo();
        } else if (mode == CfObjectMove::MOVE_MODE_LOOP_MOTION) {
            int step = this->mStep;
            if (step >= 0) {
                if (step < sizeof(gNpcLoopMotionSteps) / sizeof(gNpcLoopMotionSteps[0]))
                    (this->*gNpcLoopMotionSteps[step])();
            }
            this->resetFadingModel();
        } else if (mode == CfObjectMove::MOVE_MODE_CORP_MOTION) {
            int step = this->mStep;
            if (step >= 0) {
                if (step < sizeof(gNpcCorpMotionSteps) / sizeof(gNpcCorpMotionSteps[0]))
                    (this->*gNpcCorpMotionSteps[step])();
            }
            this->resetFadingModel();
        } else {
            this->mStep = 0;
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
        } else if (mIsHeadingSaved != 0) {
            f32 d = mSavedHeadAngle - mMoveObj->getRotY();
            if (ml::math::abs(d) <= 0.1f) {
                mIsHeadingSaved = 0;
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
                    CScnItemModel* model = mMoveObj->mModel;
                    if (model != nullptr) {
                        if ((u32)model->getNodeId("JUhead") != 0xFFFFFFFF) {
                            mMoveObj->lookAtNode(
                                static_cast<cf::CfObjectActor*>(target), "JUhead");
                        }
                    }
                }
                if (animId < 0x21 || 0x26 < animId) {
                    if (mSavedActId == 0) {
                        mSavedActId = animId;
                    }
                    if (mIsHeadingSaved == 0) {
                        mSavedHeadAngle = mMoveObj->getRotY();
                    }
                    const ml::CVec3* selfPos = mMoveObj->getPosVector();
                    const ml::CVec3* tgtPos = target->getPosVector();
                    ml::CVec3 toTarget = *tgtPos - *selfPos;
                    f32 h = nw4r::math::Atan2Rad(toTarget.x, toTarget.z);
                    mMoveObj->setRotY(h);
                    mMoveObj->startAct(cf::ACTION_TURN, 0, -1, 1);
                } else {
                    mSavedActId = 0;
                }
            }
            if (mMoveObj->checkObjState(cf::ACTOR_STATE_TURNS) == 0) {
                mMoveObj->clearObjFlags(cf::ACTOR_WANTS_TALK);
                mMoveObj->setObjState(cf::ACTOR_STATE_TALK);
                if (target != nullptr) {
                    mIsHeadingSaved = 1;
                }
            }
        }

        // Not in the talk state: put the heading and animation back.
        if (mMoveObj->checkObjFlags(cf::ACTOR_WANTS_TALK) == 0) {
            if (mMoveObj->isObjStateChanged(cf::ACTOR_STATE_TALK, 0) && mSavedActId != 0) {
                mMoveObj->setRotY(mSavedHeadAngle);
                mMoveObj->startAct(cf::ACTION_TURN, 0, -1, 1);
                if (mMoveObj->checkObjState(cf::ACTOR_STATE_TURNS) == 0) {
                    mMoveObj->startAct(mSavedActId, 0, -1, 1);
                    mSavedActId = 0;
                }
            }
            if (mSavedActId != 0 && mMoveObj->checkObjState(cf::ACTOR_STATE_TURNS) == 0 &&
                mMoveObj->checkObjState(cf::ACTOR_STATE_TALK) == 0) {
                mMoveObj->startAct(mSavedActId, 0, -1, 1);
                mSavedActId = 0;
            }
        }

        CBdat::getInstance();
        BdatHeader* npcList = CBdat::getInstance()->getFP("FLD_npclist");
        char listName[0x20] = {0};
        sprintf(listName, "autotalklist%02d%02d", gmMapId,
                gmAreaId);
        BdatHeader* talkList = CBdat::getInstance()->getFP(listName);

        if (mMoveObj->isObjStateChanged(cf::ACTOR_STATE_MUTTERS, 1)) {
            mMutterRow = 0;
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
                mMutterRow = row;
                break;
            }
        } else if (mMoveObj->checkObjState(cf::ACTOR_STATE_MUTTERS) != 0) {
            int row = mMutterRow;
            if (row != 0) {
                const char* time =
                    gNpcTimeColumnNamesAlt[(u16)cf::CfGameManager::getClockHour() / 3];
                if (getBdatStringColumnValue(talkList, time, row).b == 0) {
                    mMoveObj->clearObjState(cf::ACTOR_STATE_MUTTERS);
                    mMoveObj->clearObjFlags(cf::ACTOR_WANTS_MUTTER);
                }
            }
        }

        if (mMoveObj->isObjStateChanged(cf::ACTOR_STATE_MUTTERS, 0)) {
            CUIWindowManager::closeTalkWhenDone(mMoveObj->mObjectId);
        }
    }
}

// Walks along `count` points between two hours of the day (script movePoint), then turns to `angle` (degrees,
// 360 = leave it).
void cf::CtrlNpc::movePoints(u32 begin, u32 end, int count, const ml::CVec3* points, f32 angle) {
    // Computed before anything is stored.
    mWindowMinutes = (s16)((end - begin) * 60);
    mWindowBegin = begin;
    mWindowEnd = end;
    mStep = 0;
    mMoveMode = CfObjectMove::MOVE_MODE_POINTS;
    mPointIndex = 1;
    mEndHeading = angle;
    mPointCount = (s16)count;
    for (int i = 0; i < count; i++) {
        ml::CVec3& dst = mPoints[i];
        dst = points[i];
    }
}

// Takes a point to run to within `time` seconds: sets the rate for it and turns to the point.
void cf::CtrlNpc::startRun(const ml::CVec3* vec, f32 time, f32 angle) {
    ml::CVec3* pos = this->mMoveObj->getPosVector();
    this->mPoints[0] = *pos;
    this->mPoints[1] = *vec;
    this->mEndHeading = angle;
    this->mWindowBegin = cf::CfGameManager::getSceneFrameCount();
    this->mPointIndex = 1;
    this->mPointCount = 2;
    ml::CVec3 v;
    ml::CVec3 toTarget;
    ml::CVec3 diff;
    ml::CVec3 diff2;
    nw4r::math::VEC3Sub(diff, *vec, *pos);
    v.set(diff);
    f32 len2 = v.x * v.x + v.z * v.z;
    f32 len = nw4r::math::FSqrt(len2);
    f32 rate = (3.6f * len) / time; // km/h
    rate = rate / *this->mMoveObj->getRunSpeed();
    f32 clampedRate = rate < 0.1f ? 0.1f
             : (rate > 1.0f ? 1.0f : rate);
    this->mMoveRate = 0.0f;
    this->mMoveFactor = clampedRate;
    nw4r::math::VEC3Sub(diff2, *vec, *pos);
    toTarget.set(diff2);
    f32 heading = nw4r::math::Atan2Rad(toTarget.x, toTarget.z);
    commitHeadAngle(heading);
}

// Walks to a point along the walk map, or runs straight to it, within `time` seconds.
void cf::CtrlNpc::moveTo(const ml::CVec3* vec, f32 time, f32 angle, bool run) {
    this->mMoveMode = CfObjectMove::MOVE_MODE_TO_POINT;
    this->mRuns = run;
    this->mEndHeading = angle;
    this->mStep = 1;
    if (run)
        this->startRun(vec, time, angle);
    else
        mMove.beginMove(vec, time, angle);
}

// Whether the current movement is over.
bool cf::CtrlNpc::isMoveEnd() const {
    bool result = false;
    u32 moveMode = this->mMoveMode;
    if (moveMode == CfObjectMove::MOVE_MODE_POINTS) {
        if ((gmPauseFlags & PAUSE_FLAG_TIME_SKIP) != 0) {
            if (this->mStep == 2)
                result = true;
        } else {
            if (this->mStep == 2) {
                if (this->mMoveObj->checkObjState(cf::ACTOR_STATE_TALK) != 0 || this->mMoveObj->checkObjFlags(cf::ACTOR_WANTS_TALK) != 0)
                    result = false;
                else
                    result = true;
            }
        }
    } else if (moveMode == CfObjectMove::MOVE_MODE_TO_POINT) {
        if (this->mStep == 4)
            result = true;
    } else {
        result = true;
    }
    return result;
}

// Set the point the NPC wanders around.
void cf::CtrlNpc::initWalk(const ml::CVec3* vec) {
    this->mMoveRate = 0.0f;
    this->mWalkCenter = *vec;
    this->mStep = 1;
    this->mSavedActId = 0;
    cf::CfObjectMove* obj = this->mMoveObj;
    if (obj->mActId < 0x21)
        return;
    if (obj->mActId > 0x2a)
        return;
    obj->mActId = cf::ACTION_IDLE;
}

// Play a motion in a loop.
void cf::CtrlNpc::loopMotion(u32 val) {
    this->mMoveRate = 0.0f;
    this->mStep = 0;
    this->mMoveMode = CfObjectMove::MOVE_MODE_LOOP_MOTION;
    this->mAnimMain = val;
    this->mAnimAlt1 = val;
    this->mAnimAlt2 = val;
    this->mSavedPos = *this->mMoveObj->getPosVector();
    this->mSavedActId = 0;
    this->mMoveObj->mActId = val;
}

// Lie down as a corpse with up to three motions; numbers outside the table become 0.
void cf::CtrlNpc::corpMotion(int animMain, int animAlt1, int animAlt2) {
    this->mMoveRate = 0.0f;
    this->mStep = 0;
    this->mMoveMode = CfObjectMove::MOVE_MODE_CORP_MOTION;
    this->mAnimMain = animMain;
    int isValid1 = (animAlt1 >= 0) && !(animAlt1 >= CActParamData::ACTION_COUNT);
    this->mAnimAlt1 = isValid1 ? animAlt1 : 0;
    int isValid2 = (animAlt2 >= 0) && !(animAlt2 >= CActParamData::ACTION_COUNT);
    this->mAnimAlt2 = isValid2 ? animAlt2 : 0;
    this->mSavedPos = *this->mMoveObj->getPosVector();
    this->mSavedActId = 0;
    s16 state = this->mAnimMain != 0 ? this->mAnimMain : this->mAnimAlt1;
    this->mMoveObj->mActId = state;
}

// Whether a path begins at the present minute (script). The next movePoints takes the value over for the path
// after it.
void cf::CtrlNpc::setScheduleType(u8 val) {
    this->mScheduleType = val;
    cf::CfObjectMove* obj = this->mMoveObj;
    if (obj->mActId < 0x21)
        return;
    if (obj->mActId > 0x2a)
        return;
    obj->mActId = cf::ACTION_IDLE;
}

float cf::CfObjectModel::getAppearAlpha() { return this->mAppearAlpha; }

float cf::CfObjectModel::getTransparency() { return this->mTransparency; }

// Start the main motion.
void cf::CtrlNpc::startMainMotion() {
    cf::CfObjectMove* obj = this->mMoveObj;
    if (obj->mTarget[0] != nullptr) {
        obj->startAct(this->mAnimMain, 0, -1, 1);
        this->mStep += 1;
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
            this->mStep += 1;
        }
        this->mStep += 1;
    }
}

// Start the first alternative motion once the main one is over.
void cf::CtrlNpc::startAltMotion() {
    cf::CfObjectMove* obj = this->mMoveObj;
    CActParamAnim* anim = obj->mTarget[0];
    if (anim != nullptr && (obj->isActEnd() || anim->getCurrentActionId() == cf::ACTION_IDLE)) {
        if (this->mAnimAlt1 != 0) {
            int fromIdle = (this->mMoveObj->getPrevMoveMode() == 0);
            this->mMoveObj->startAct(this->mAnimAlt1, fromIdle, -1, 1);
        }
        this->mStep += 1;
    }
}

void cf::CtrlNpc::noop() {}

// First step of a walk: the current position is its centre.
void cf::CtrlNpc::setWalkCenter() {
    this->mWalkCenter = *this->mMoveObj->getPosVector();
    this->mWallTimer = 0;
    if (this->mMoveObj->mTarget[0] != nullptr)
        this->mStep += 1;
    else
        this->mMoveRate = 0.0f;
}

// Turns before the next walk: back to the centre when it is far from it, away from a wall it met, or anywhere.
void cf::CtrlNpc::turnToWalk() {
    cf::CfObjectMove* obj = this->mMoveObj;
    if (obj->mTarget[0] != nullptr && obj->checkObjState(cf::ACTOR_STATE_TURNS) != 0)
        return;
    const ml::CVec3* posf =
        this->mMoveObj->getPosVector();
    const ml::CVec3* tgt = &this->mWalkCenter;
    ml::CVec3 v = *tgt - *posf;
    f32 heading;
    // Far: aim at the centre; close: anywhere.
    f32 radSq = 0.8f * (this->mWalkRadius * this->mWalkRadius);
    if (v.x * v.x + v.z * v.z >= radSq) {
        // The angle stays alive over the call of the random function.
        f32 ang = nw4r::math::Atan2Rad(v.x, v.z);
        f32 jitA = ml::pi * ml::math::mtRand(-30, 30);
        this->mIdleTimer = 0x10;
        f32 jitB = 0.01f * jitA;
        heading = ang + jitB;
    } else {
        // Met a wall: turn around.
        if (this->mWallTimer != 0) {
            // The random number is converted before the call.
            f32 rnd = ml::math::mtRand(60);
            f32 base = 180.0f + this->mMoveObj->getRotYDeg();
            heading = base + rnd;
            heading *= ml::deg2rad;
        } else {
            heading = ml::math::mtRand(360);
            heading *= ml::deg2rad;
        }
        this->mIdleTimer = 0;
    }
    commitHeadAngle(heading);
    this->mStep = 2;
    this->mWalkTimer = (s16)(ml::math::mtRand(128) + 64);
}

// Walks until the time is over, or the NPC is too far from the centre or meets a wall again.
void cf::CtrlNpc::walkAround() {
    const ml::CVec3* posf =
        this->mMoveObj->getPosVector();
    ml::CVec3 diff =
        this->mWalkCenter - *posf;
    f32 rangeSq = this->mWalkRadius * this->mWalkRadius;
    if (diff.x * diff.x + diff.z * diff.z > rangeSq) {
        if (this->mIdleTimer < 0)
            this->mWalkTimer = 0;
    }
    if (this->mMoveObj->mTarget[0] != nullptr &&
        this->mMoveObj->checkObjState(cf::ACTOR_STATE_TURNS) != 0) {
        this->mMoveRate = 0.0f;
        return;
    }
    if (this->mWallTimer > 0)
        this->mWallTimer -= 1;
    cf::CfObjectMove* obj = this->mMoveObj;
    if (obj->mTarget[0] != nullptr) {
        if ((obj->mTarget[0]->mMoveFlags & cf::CActParamAnimGame::MOVE_HIT_WALL) != 0) {
            if (this->mWallTimer <= 0) {
                this->mWalkTimer = 0;
                this->mIdleTimer = 0;
                this->mWallTimer = 15;
            } else {
                this->mWalkTimer -= 1;
                this->mIdleTimer -= 1;
            }
        } else {
            this->mWalkTimer -= 1;
            this->mIdleTimer -= 1;
        }
    } else {
        this->mWalkTimer -= 1;
        this->mIdleTimer -= 1;
    }
    this->mMoveRate = this->mMoveObj->getMoveSpeedRate();
    if (this->mWalkTimer <= 0) {
        // One local for the store and the test.
        s16 idleTime = this->mWalkIdleTime;
        this->mIdleTimer = idleTime;
        this->mWalkTimer = 0;
        this->mStep += 1;
        this->mMoveRate = 0.0f;
        if (this->mMoveMode == CfObjectMove::MOVE_MODE_WALK || idleTime == 0) {
            this->mIdleTimer = 0;
            this->mStep = 1;
        }
    }
}

// Stands for a while between two walks.
void cf::CtrlNpc::standAround() {
    if (--this->mIdleTimer <= 0) {
        this->mStep = 1;
    }
}


static inline int testPauseFlags(u32 mask) {
    return (gmPauseFlags & mask) != 0;
}

// Place the NPC on its path by the time of the day: finds the segment that belongs to the time and puts the NPC
// there, or at the last point when the time is over.
void cf::CtrlNpc::placeOnPath() {
    if (mPointCount == 0 || mWindowMinutes == 0) {
        return;
    }

    mMoveRate = 0.0f;
    u16 hour;
    u16 minute;
    cf::CfGameManager::getClockTime(&hour, &minute);
    cf::CfGameManager::getTimeSpeed();
    u32 tick = cf::CfGameManager::getSceneFrameCount();
    if (hour < mWindowBegin || hour >= mWindowEnd) {
        return;
    }

    // Outside a time skip the NPCs take turns, one in four per update.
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
    for (u32 i = 0; i < mPointCount - 1; i++) {
        ml::CVec3 leg = mPoints[i + 1] - mPoints[i];
        lengths[i] = lengthXZ(leg);
        total += lengths[i];
    }

    u16 startMinute = 0;
    if (mIsNearSavedPos != 0) {
        mIsNearSavedPos = 0;
        startMinute = minute;
    } else if (mStartsPathNow != 0) {
        mStartsPathNow = 0;
        startMinute = minute;
    }
    if (mScheduleType != 0) {
        mScheduleType = 0;
        mStartsPathNow = 1;
    } else {
        mStartsPathNow = 0;
    }

    if (skip) {
        mElapsedMinutes = (hour - mWindowBegin) * 60;
        mStartsPathNow = 0;
    } else {
        mElapsedMinutes = (hour - mWindowBegin) * 60 + (minute - startMinute);
    }
    mWallTimer = 0;
    mIsWalkPaused = 0;

    // Part of the route covered by now: by the clock, or more if the walking speed allows.
    f32 ratio = (f32)(u32)mElapsedMinutes / (f32)(int)mWindowMinutes;
    if (ratio > 1.0f) {
        ratio = 1.0f;
    } else if (ratio < 0.0f) {
        ratio = 0.0f;
    }
    f32 scale = *mMoveObj->getRunSpeed();
    f32 speed = mMoveObj->getMoveSpeedRate();
    speed *= scale;
    f32 walked = 1000.0f * ((f32)(u32)mElapsedMinutes * speed) / 3600.0f;
    walked = walked > ml::epsilon ? walked / total : 0.0f;
    if (ratio < walked) {
        ratio = walked;
    }

    mStep++;
    mWalkRadius = 0.0f;
    ml::CVec3 pos = mPoints[0];
    int next = 1;
    f32 heading = mMoveObj->getRotY();
    bool place = testPauseFlags(PAUSE_FLAG_TIME_SKIP);

    if (ratio >= 1.0f) {
        u32 last = mPointCount - 1;
        u32 prev = mPointCount - 2;
        pos = mPoints[last];
        ml::CVec3 leg = mPoints[last] - mPoints[prev];
        heading = nw4r::math::Atan2Rad(leg.x, leg.z);
        mMoveObj->warpToGround(&pos, 50.0f);
        CColiNode& coli = mMoveObj->mColi;
        coli.setPos(mMoveObj->getPosVector());
        if ((int)mEndHeading != 360) {
            mMoveObj->snapRotY(mEndHeading * ml::deg2rad);
        }
        mStep++;
        followPath();
        if (skip) {
            mWalkRadius = 0.0f;
        }
        mStep = 2;
        mMoveRate = 0.0f;
        return;
    }

    for (u32 i = 0; i < mPointCount - 1; i++) {
        f32 part = lengths[i] / total;
        if (ratio <= part) {
            ml::CVec3 leg = mPoints[i + 1] - mPoints[i];
            f32 t = part > ml::epsilon ? ratio / part : 1.0f;
            pos = leg * t + mPoints[i];
            next = i + 1;
            heading = nw4r::math::Atan2Rad(leg.x, leg.z);
            break;
        }
        ratio -= part;
    }

    ml::CVec3 diff = pos - *mMoveObj->getPosVector();
    if (diff.x * diff.x + diff.z * diff.z > 9.0f || ml::math::abs(diff.y) >= 5.9f) {
        u32 hour = cf::CfGameManager::getClockHour();
        cf::CfGameManager::getClockMinute();
        if (gmMapId == 1 && mMoveObj->mDataIndex == 0x91 && (u16)hour == 4) {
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
            probeGroundDual(&pos, &ground, SCN_COLI_SKIP_NPC | SCN_COLI_WATER, 100.0f, 0.0f);
            mMoveObj->warp(&ground);
        } else {
            mMoveObj->warpToGround(&pos, 1000.0f);
        }
        mPointIndex = next;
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
        mPointIndex = next;
    }

    mMoveFactor = mMoveObj->getMoveSpeedRate();
    if (mMoveFactor < 0.1f) {
        mMoveFactor = 0.1f;
    }
}

// Walks to the next point of the path; after the last one the path is over. The distance that counts as arrival
// grows with the frame time.
void cf::CtrlNpc::followPath() {
    const ml::CVec3& target = mPoints[mPointIndex];
    ml::CVec3 diff = target - *mMoveObj->getPosVector();
    f32 distSq = diff.x * diff.x + diff.z * diff.z;

    if (mMoveObj->getAnimTarget() != nullptr && mMoveObj->checkObjState(cf::ACTOR_STATE_TURNS) != 0) {
        mMoveRate = 0.0f;
        mIsWalkPaused = 1;
        return;
    }
    if (mIsWalkPaused != 0) {
        mMoveRate = mMoveFactor;
        mIsWalkPaused = 0;
    }

    u32 frames = cf::CfGameManager::getTimeSpeed();
    f32 cap = (f32)frames > 8.0f ? 8.0f : (f32)frames;

    // Squared arrival distance per frame; tighter at the last point.
    bool isLast = mPointIndex == mPointCount - 1;
    f32 reach = 0.0625f;
    if (isLast) {
        reach = 0.0121f;
    }
    if (mMoveFactor >= 1.0f) {
        reach *= 2.0f;
    }

    // An NPC that has been held by a wall for 30 updates on a short path counts as arrived.
    if (mMoveObj->getAnimTarget() != nullptr) {
        if ((mMoveObj->getAnimTarget()->mMoveFlags & cf::CActParamAnimGame::MOVE_HIT_WALL) != 0 && mPointCount <= 2) {
            f32 speed = PSVECMag(*mMoveObj->getMoveDelta());
            if (mWallTimer < 30 && speed < 0.1f) {
                mWallTimer++;
            } else {
                distSq = 0.0f;
            }
        } else {
            mWallTimer = 0;
        }
    }

    f32 reachSq = cap * (reach * (f32)frames);
    f32 gap = reachSq - distSq;
    if (distSq <= reachSq ||
        (ml::math::abs(gap) < 0.3f &&
         isNearSegmentXZ(mSavedPos, *mMoveObj->getPosVector(), target, reachSq))) {
        mPointIndex++;
        if (mPointIndex >= mPointCount) {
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
            mStep++;
            return;
        }
        diff = mPoints[mPointIndex] - *mMoveObj->getPosVector();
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

// At the end of the path: starts it again when the time of the day has left its hours.
void cf::CtrlNpc::waitPathEnd() {
    u16 hour;
    u16 minute;
    cf::CfGameManager::getClockTime(&hour, &minute);
    cf::CfGameManager::getTimeSpeed();
    if (hour < this->mWindowBegin || hour >= this->mWindowEnd) {
        this->mStep = 0;
        this->placeOnPath();
    }
}

// Runs to the point of startRun, slower on the last two units. 0 once it is there.
int cf::CtrlNpc::runToPoint() {
    ml::CVec3* posf = this->mMoveObj->getPosVector();
    ml::CVec3* tgt = &this->mPoints[1];
    ml::CVec3 diff = *tgt - *posf;
    f32 len2 = diff.x * diff.x + diff.z * diff.z;
    if (len2 > 0.2f * 0.2f) {
        f32 rate = this->mMoveFactor;
        if (len2 < 4.0f) {
            f32 len = nw4r::math::FSqrt(len2);
            rate = (this->mMoveFactor - 0.1f) * ((len - 0.2f) / 2.0f) + 0.1f;
        }
        // z is computed before x.
        f32 vz = diff.z;
        f32 heading = nw4r::math::Atan2Rad(diff.x, vz);
        this->mMoveRate = rate;
        this->mMoveAngle = heading;
        if (!isCircleOverlapXZ(posf, tgt,
                          this->mMoveFactor, 0.2f))
            return 1;
    }
    this->mMoveRate = 0.0f;
    this->mWalkRadius = 0.0f;
    if (this->mEndHeading < 360.0f) {
        commitHeadAngle(this->mEndHeading * ml::deg2rad);
    }
    return 0;
}

// Steps of moveTo: moves, turns to the wanted heading, stands for five frames, is done.
void cf::CtrlNpc::updateMoveTo() {
    if (this->mStep == 1) {
        int moving;
        if (this->mRuns != 0)
            moving = this->runToPoint();
        else
            moving = mMove.dispatchState();
        if (moving != 0) {
            this->mStep = 1;
        } else if (this->mEndHeading < 360.0f) {
            this->mStep = 2;
        } else {
            this->mWalkRadius = 5.0f;
            this->mStep = 3;
        }
    } else if (this->mStep == 2) {
        if (this->mMoveObj->mTarget[0] == nullptr ||
            this->mMoveObj->checkObjState(cf::ACTOR_STATE_TURNS) == 0) {
            this->mWalkRadius = 5.0f;
            this->mStep = 3;
        }
    } else if (this->mStep == 3) {
        this->mWalkRadius -= getPlayClockRate();
        if (this->mWalkRadius <= 0.0f) {
            this->mWalkRadius = 0.0f;
            this->mStep = 4;
        }
    }
}

// Whether the NPC turns, or has an action to go back to after a talk.
bool cf::CtrlNpc::isActive() {
    if (this->mSavedActId != 0 ||
        this->mMoveObj->checkObjState(cf::ACTOR_STATE_TURNS) != 0)
        return true;
    return false;
}

bool cf::CtrlNpc::isMoveAngleAbsolute() { return true; }

bool cf::CtrlBase::isMoveAngleAbsolute() { return false; }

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
// Steps of the movements, by mStep.
cf::CtrlNpc::Handler gNpcLoopMotionSteps[] = {
    &cf::CtrlNpc::startMainMotion,
    &cf::CtrlNpc::noop,
};
cf::CtrlNpc::Handler gNpcCorpMotionSteps[] = {
    &cf::CtrlNpc::startMainOrAltMotion,
    &cf::CtrlNpc::startAltMotion,
    &cf::CtrlNpc::noop,
};
cf::CtrlNpc::Handler gNpcWalkSteps[] = {
    &cf::CtrlNpc::setWalkCenter,
    &cf::CtrlNpc::turnToWalk,
    &cf::CtrlNpc::walkAround,
    &cf::CtrlNpc::standAround,
};
cf::CtrlNpc::Handler gNpcMovePointsSteps[] = {
    &cf::CtrlNpc::placeOnPath,
    &cf::CtrlNpc::followPath,
    &cf::CtrlNpc::waitPathEnd,
};

