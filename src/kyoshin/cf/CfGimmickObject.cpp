#include "kyoshin/harness_catalog.hpp"
#include "monolib/lod/CTaskLOD.hpp"
#include "monolib/scn/CScn.hpp"
#include "kyoshin/cf/CfGameManager.hpp"
#include "kyoshin/cf/CfTFile.hpp"
#include "kyoshin/cf/object/CfObject.hpp"
#include "kyoshin/cf/object/CfObjectActor.hpp"
#include "kyoshin/cf/object/CfObjectMove.hpp"
#include "kyoshin/cf/object/CfObjectObj.hpp"
#include "kyoshin/cf/object/CfObjectEff.hpp"
#include "kyoshin/CTaskGame.hpp"
#include "kyoshin/cf/CfGimmickObject.hpp"
#include "kyoshin/cf/CItem.hpp"
#include "kyoshin/cf/CfBdat.hpp"

static float delta = 0.0f;
#include "kyoshin/cf/CfGameManagerData.hpp"
#include "monolib/scn/CScnColiHandle.hpp"
#include "kyoshin/cf/CtrlObjectParam.hpp"
#include "kyoshin/cf/CtrlPc.hpp"
#include "kyoshin/CFlagBuffer.hpp"
#include "kyoshin/cf/CfCamEventManager.hpp"

// State functions and column names; the digits in the names are replaced before use. They stand in front of the code,
// as the jump table of applyClearType follows them.
cf::CfGimmickObjectPMF cf::CfGimmickObject::sWaitFuncs[6] = {
    &cf::CfGimmickObject::waitStep1,
    &cf::CfGimmickObject::waitStep2,
    &cf::CfGimmickObject::waitStep3,
    &cf::CfGimmickObject::waitStep4,
    &cf::CfGimmickObject::waitStep5,
    &cf::CfGimmickObject::waitNext,
};
cf::CfGimmickObjectPMF cf::CfGimmickObject::sRunFuncs[6] = {
    &cf::CfGimmickObject::runStep1And2,
    &cf::CfGimmickObject::runStep1And2,
    &cf::CfGimmickObject::runStep3,
    &cf::CfGimmickObject::runStep4,
    &cf::CfGimmickObject::runStep5,
    &cf::CfGimmickObject::runNext,
};




using namespace cf;

// A column as u16 or u8.
static inline u16 ctorCol16(BdatHeader* table, const char* col, s32 row) {
    return getBdatStringColumnValue(table, col, row).h;
}
static inline u8 ctorCol8(BdatHeader* table, const char* col, s32 row) {
    return getBdatStringColumnValue(table, col, row).b;
}

// `tail` / `count`: the gimmicks made so far. `flagWords`: a bit for each LOD model that a gimmick already uses.
cf::CfGimmickObject::CfGimmickObject(s32 row, CfGimmickObject** tail, int count,
                                     u32* flagWords) {
    mGimmickType = GIMMICK_OBJECT;
    mLodSub = 0;

    CBdat* mgr = CBdat::getInstance();
    BdatHeader* holder = CfBdat::spCurGimListFileData;
    mRowId = row;

    mRectype = ctorCol8(holder, "rectype", row);

    LoadBdatAreaPos(&mPos.x, mgr, &holder);
    LoadBdatAreaExtents(&mCollider, mgr, &holder);
    LoadBdatClAreaExtents(&mClCollider, mgr, &holder);
    LoadBdatAreaRotation(&mRot.x, mgr, &holder);
    updateColliderMatrix();

    mCt = ctorCol8(holder, "ct", row);
    mVisible = ctorCol8(holder, "visible", row);
    mQuestId = ctorCol16(holder, gGimmickBdatColumns[15], row);
    mQuestState = ctorCol16(holder, gGimmickBdatColumns[16], row);
    mStoryMin = ctorCol16(holder, gGimmickBdatColumns[13], row);
    mStoryMax = ctorCol16(holder, gGimmickBdatColumns[14], row);
    mGimId = ctorCol16(holder, gGimmickBdatColumns[11], row);
    mNamedId = ctorCol16(holder, "named_FLG", row);
    mPopStartHour = ctorCol8(holder, "popSTIME", row);
    mPopEndHour = ctorCol8(holder, "popETIME", row);
    mMapObjId = ctorCol16(holder, "mapOBJ", row);
    mLod[0] = ctorCol8(holder, "LODOBJ", row);
    mLod[1] = ctorCol8(holder, "LODOBJ2", row);
    mMsgId = ctorCol16(holder, "s1MSGID", row);
    mStep2MsgId = ctorCol16(holder, "s2MSGID", row);
    mStep3ClearType = ctorCol8(holder, "s3cleartype", row);
    mStep4ClearType = ctorCol8(holder, "s4cleartype", row);
    mStep3EneSkip = ctorCol8(holder, "s3gimENskip", row);
    mStep3EneIds[0] = ctorCol16(holder, "s3gimENID1", row);
    mStep3EneIds[1] = ctorCol16(holder, "s3gimENID2", row);
    mStep3EneIds[2] = ctorCol16(holder, "s3gimENID3", row);
    mStep5EneIds[0] = ctorCol16(holder, "s5gimENID1", row);
    mStep5EneIds[1] = ctorCol16(holder, "s5gimENID2", row);
    mStep5EneIds[2] = ctorCol16(holder, "s5gimENID3", row);
    mTouchSe = ctorCol16(holder, "s3touchSE", row);
    mStep3Wait = ctorCol16(holder, "s3wait", row);
    mStep4Wait = ctorCol16(holder, "s4wait", row);

    if (mStep3EneIds[0] != 0 || mStep3EneIds[1] != 0 ||
        mStep3EneIds[2] != 0)
        mStateFlags |= FLAG_HAS_STEP3_ENEMIES;
    if (mStep5EneIds[0] != 0 || mStep5EneIds[1] != 0 ||
        mStep5EneIds[2] != 0)
        mStateFlags |= FLAG_HAS_STEP5_ENEMIES;

    mNextQuestId = ctorCol16(holder, "nextqFLG", row);
    mNextQuestState = ctorCol8(holder, "nextqstFLG", row);
    mNextWait = ctorCol16(holder, "nextwait", row);

    // The two sets of conditions: the digit in the names is replaced before each group of eight columns. A static of
    // the function: a global is read again after each write.
    static char* areaColumns[8] = {
        "r1_quest_FLG", "r1_quest_STFLG", "r1_S_FLG_MIN", "r1_S_FLG_MAX",
        "r1_gimID", "r1_named_FLG", "r1_item", "r1_item_lost",
    };
    for (int i = 0; i < 2; ++i) {
        char digit = (char)('1' + i);
        for (int k = 0; k < 8; ++k)
            areaColumns[k][1] = digit;
        mConds[i].mQuestId = ctorCol16(holder, areaColumns[0], row);
        mConds[i].mQuestState = ctorCol16(holder, areaColumns[1], row);
        mConds[i].mStoryMin = ctorCol16(holder, areaColumns[2], row);
        mConds[i].mStoryMax = ctorCol16(holder, areaColumns[3], row);
        mConds[i].mGimId = ctorCol16(holder, areaColumns[4], row);
        mConds[i].mNamedId = ctorCol16(holder, areaColumns[5], row);
        mConds[i].mItemId = ctorCol16(holder, areaColumns[6], row);
        mConds[i].mItemLost = ctorCol8(holder, areaColumns[7], row);
    }

    mStep2LockPc = ctorCol16(holder, "s2lockPC", row);

    // The five steps. Only steps 2 to 4 have a pcwait column.
    static char* stepColumns[10] = {
        "s1pcwait", "s1camID", "s1ACT", "s1LODtype", "s1LODsub",
        "s1EF", "s1EFATR", "s1SE", "s1SEATR", "s1LODSTOP",
    };
    for (int i = 0; i < 5; ++i) {
        char digit = (char)('1' + i);
        for (int k = 0; k < 10; ++k)
            stepColumns[k][1] = digit;
        if (i >= 1 && i <= 3)
            mSteps[i].mPcWait = ctorCol16(holder, stepColumns[0], row);
        else
            mSteps[i].mPcWait = 0;
        mSteps[i].mCamId = ctorCol16(holder, stepColumns[1], row);
        mSteps[i].mAct = ctorCol8(holder, stepColumns[2], row);
        mSteps[i].mLodType = ctorCol8(holder, stepColumns[3], row);
        mSteps[i].mLodSub = ctorCol8(holder, stepColumns[4], row);
        mSteps[i].mEffect = ctorCol8(holder, stepColumns[5], row);
        mSteps[i].mEffectAttr = ctorCol8(holder, stepColumns[6], row);
        mSteps[i].mSe = ctorCol16(holder, stepColumns[7], row);
        mSteps[i].mSeAttr = ctorCol8(holder, stepColumns[8], row);
        mSteps[i].mLodStop = ctorCol16(holder, stepColumns[9], row);
    }

    // The two LOD tasks of the gimmick. Another gimmick that shares a task may have it already, the flag tells.
    for (int i = 0; i < 2; ++i) {
        u8 lod = mLod[i];
        if (lod == 0)
            continue;
        if ((flagWords[lod >> 5] & (1 << (lod & 31))) != 0)
            continue;
        if ((mVisible & VISIBLE_HIDDEN) != 0) {
            CTaskLOD::setLODVisible(lod, 0);
            getScnHandle()->disableVolume(lod);
        } else if (mStep3ClearType != 0 || mStep4ClearType != 0) {
            CTaskLOD::setLODVisible(lod, 1);
            getScnHandle()->enableVolume(lod);
        }
        CTaskLOD::setLODPlaying(lod, 0);
        CTaskLOD::setLODFrame(lod, 0.0f);
        CTaskLOD::setLODAlpha(lod, 1.0f);
        flagWords[lod >> 5] |= 1 << (lod & 31);
    }

    if ((mSteps[2].mLodType & LOD_WEATHER) != 0)
        mStateFlags |= FLAG_WEATHER;

    // Active-mode seeding: reset the step machine, and when either high mode
    // bit is set force mode 3 and clear the working state.
    int stepInit = 1;
    mStep = STEP_1;
    mEneIdIndex = 0;
    mEffectFadeTimer = 0.0f;
    if ((mCt & (CT_SCRIPT_ACT | CT_SCRIPT)) != 0) {
        if ((mCt & CT_SCRIPT_ACT) != 0) {
            mStateFlags |= FLAG_SCRIPT_ACT;
            stepInit = 0;
        }
        u16 rectype = mRectype | RECT_SET;
        mCt = 3;
        u32 stateFlags = mStateFlags | FLAG_SCRIPT_ONLY;
        mStateFlags = stateFlags;
        mCollider.kind = 0;
        mClCollider.kind = 0;
        mRectype = rectype & 0xFFDE; // without RECT_TRIGGER_TOUCH
    }
    if ((mRectype & (RECT_TOUCH | RECT_TOGGLE | RECT_ENEMIES | RECT_SET)) == 0 && mCollider.kind != 0 &&
        mClCollider.kind != 0)
        mRectype |= RECT_SET;

    if ((mRectype & RECT_TOGGLE) != 0) {
        // Collision-gated: run the availability chain and jump straight to
        // step 3 when the map object and both checks pass.
        if (CfGimmick::isFlagSet(mRowId) != 0 &&
            waitStep1() != 0 && waitStep2() != 0) {
            applyStepResults(0, 3);
            mStep = STEP_4;
        }
    } else if (mCt == 3) {
        mStateFlags |= FLAG_FORBIDS_SAVE;
        if (CfGimmick::isFlagSet(mRowId) != 0) {
            mStateFlags &= ~(FLAG_FORBIDS_SAVE | FLAG_SCRIPT_ONLY);
            // Duplicate-area suppression: another spawned object sharing our
            // LOD id and any area/effect id blocks the initial step-5 start.
            int uniq = 1;
            if (mLod[0] != 0) {
                int lod = mLod[0];
                for (int j = 0; j < count; ++j) {
                    if (lod != tail[j]->mLod[0])
                        continue;
                    if (mRowId == tail[j]->mGimId ||
                        mRowId == tail[j]->mConds[0].mGimId ||
                        mRowId == tail[j]->mConds[1].mGimId) {
                        uniq = 0;
                        break;
                    }
                }
            }
            if (uniq != 0 && stepInit != 0)
                applyStepResults(0, 5);
            else
                mStep = STEP_FINISHED;
        }
    }

    // Link with the first gimmick that has the same first LOD model.
    mPeer = nullptr;
    int lod = mLod[0];
    if (lod != 0) {
        for (int j = 0; j < count; ++j) {
            if (lod == tail[j]->mLod[0]) {
                mPeer = tail[j];
                tail[j]->mPeer = this;
                break;
            }
        }
    }

    // Neither special-effect bit set means the per-frame driver starts busy.
    if ((mVisible & VISIBLE_NO_MARKER) == 0 && (mVisible & VISIBLE_MARKER_AFTER_STEP1) == 0)
        mStateFlags |= FLAG_MARKER_ON;
}

cf::CfGimmickObject::~CfGimmickObject() {
    releaseEffectObj();
    mMarker.UnregisterSpawnedObject();
}

// Runs the steps: waits for the current one, runs it, and goes on until one has to wait.
void cf::CfGimmickObject::update() {
    while (mStep < STEP_FINISHED) {
        if (isFlag(FLAG_MARKER_ON))
            setFlag(FLAG_SHOW_MARKER);
        if (!isFlag(FLAG_STEP_READY)) {
            if (updateTimers() != 0) {
                if (isFlag(FLAG_FORBIDS_SAVE))
                    CfGimmick::forbidSave();
                break;
            }
            if ((this->*sWaitFuncs[mStep])() == 0)
                break;
            setFlag(FLAG_STEP_READY);
        } else {
            if ((this->*sRunFuncs[mStep])() == 0)
                break;
        }
    }
    updateMarkerAndSound();
}

void cf::CfGimmickObject::scriptStart() {
    mStateFlags |= FLAG_SCRIPT_STARTED;
}

void cf::CfGimmickObject::scriptStop() {
    mStateFlags &= ~(FLAG_SCRIPT_ONLY | FLAG_SCRIPT_STARTED);
}

void cf::CfGimmickObject::scriptFinish() {
    mStep = STEP_FINISHED;
    mStateFlags = 0;
}

// Puts everything into the state it has after the steps `first` to `end` - 1, without playing them.
void cf::CfGimmickObject::applyStepResults(int first, int end) {
    if (this->mCt == 1)
        this->mStep = STEP_1;
    else
        this->mStep = STEP_FINISHED;
    this->mStateFlags &= ~FLAG_STEP_READY;

    if (this->mStep3ClearType == 9) {
        setMapVisible(1);
    } else {
        // Shown unless the last clear type hides it (4 to 6 and 8).
        int sel = 1;
        u8 mode = this->mStep3ClearType;
        // The ranges are written as u8 differences: with `>=` and `<=` the code changes.
        if ((u8)(mode + 0xfc) <= 2 || mode == 8) {
            u8 sub = this->mStep4ClearType;
            sel = ((u8)(sub + 0xff) <= 2 || sub == 7) ? 1 : 0;
        } else {
            u8 sub = this->mStep4ClearType;
            if ((u8)(sub + 0xfc) <= 2 || sub == 8)
                sel = 0;
        }

        if (sel == 0) {
            setMapVisible(0);
            return;
        }
        if ((this->mVisible & VISIBLE_HIDDEN) != 0)
            setMapVisible(1);
    }

    // Last map object status of the steps `first` to `end` - 1. It counts from mSteps[0], not from mSteps[first].
    if (this->mMapObjId != 0) {
        int statusId = 0;
        int lodId = 0;
        CfGimmickObjectStep* step = this->mSteps;
        for (int k = first; k < end; ++k, ++step) {
            if (step->mAct != 0) {
                statusId = step->mAct;
                lodId = step->mLodSub;
            }
        }
        if (statusId != 0) {
            cf::CfObjectMove* obj = cf::CfMapObjList::getEntry(this->mMapObjId);
            if (obj != nullptr) {
                // Started by a script with FLAG_SCRIPT_ACT: action 0x24 in place of the one from the table.
                u32 f = this->mStateFlags;
                if ((f & FLAG_SCRIPT_STARTED) != 0 && (f & FLAG_SCRIPT_ONLY) != 0 &&
                    (f & FLAG_SCRIPT_ACT) != 0)
                    obj->startAct(0x24, 0, lodId, 1);
                else
                    obj->startAct(statusId, 0, lodId, 1);
            }
        }
    }

    int mgrId = 0;     // mEffect
    int effFlags = 0;  // mEffectAttr of the step that has it
    int sndId = 0;     // sound id (mSe)
    int sndFlag = 0;   // sound flag byte of the picked step
    int effClear = 0;  // a later step releases the effect
    int sndStop = 0;   // a later step stops the sound
    {
        for (int k = first; k < end; ++k) {
            if (this->mSteps[k].mEffect != 0) {
                if ((this->mSteps[k].mEffectAttr & EFFECT_STAYS) != 0) {
                    mgrId = this->mSteps[k].mEffect;
                    effFlags = this->mSteps[k].mEffectAttr;
                    effClear = 0;
                } else {
                    effClear = 1;
                    mgrId = 0;
                }
            } else if ((this->mSteps[k].mEffectAttr & (EFFECT_RELEASE | EFFECT_FADE_OUT)) != 0) {
                mgrId = 0;
                effClear = 1;
            }
            if (this->mSteps[k].mSe != 0) {
                if ((this->mSteps[k].mSeAttr & SE_LOOP) != 0) {
                    sndId = this->mSteps[k].mSe;
                    sndFlag = this->mSteps[k].mSeAttr;
                    sndStop = 0;
                } else {
                    sndStop = 1;
                    sndId = 0;
                }
            } else if ((this->mSteps[k].mSeAttr & SE_STOP_ALL) != 0) {
                sndStop = 1;
                sndId = 0;
            }
        }
    }

    if (mgrId != 0) {
        this->releaseEffectObj();
        cf::CfObjectEff* eff =
            static_cast<cf::CfObjectEff*>(cf::CfGameManager::createMapEffect(mgrId, 0));
        this->mEffectObj = eff;
        if (eff != nullptr)
            eff->mListener = this;
        if ((effFlags & EFFECT_AT_GIMMICK) != 0) {
            this->mEffectObj->setPos(&this->mPos);
            this->mEffectObj->setRotY(this->mRot.y);
        }
    } else if (effClear != 0) {
        this->releaseEffectObj();
    }

    // Started by a script: the pending sound is dropped.
    if (this->isFlag(FLAG_SCRIPT_STARTED) && this->isFlag(FLAG_SCRIPT_ONLY)) {
        sndId = 0;
        sndStop = 1;
    }
    if (sndId != 0) {
        // Defer the start: record id/kind for the step driver to fire later.
        this->mPendingSe = sndId;
        this->mStateFlags |= FLAG_SE_WAITING | FLAG_SE_LOOPS;
        if ((sndFlag & SE_NOT_POSITIONED) != 0)
            this->mPendingSeKind = 3;
        else if ((sndFlag & SE_RANGE_240) != 0)
            this->mPendingSeKind = 2;
        else if ((sndFlag & SE_RANGE_120) != 0)
            this->mPendingSeKind = 1;
        else
            this->mPendingSeKind = 0;
    } else if (sndStop != 0) {
        if (this->mSoundHandle != 0) {
            CfSoundMan::applySlotStop(1, this->mSoundHandle, 0xa);
            this->mSoundHandle = 0;
        }
        this->mStateFlags &= ~FLAG_SE_WAITING;
    }

    // For both LOD tasks: last control value and frame of the steps, then update the task.
    for (int i = 0; i < 2; i++) {
        u8 lod = this->mLod[i];
        if (lod == 0)
            continue;
        u8 lastId = 0;
        int frames = 0;
        int flags = 0;
        CfGimmickObjectStep* step = this->mSteps;
        int k = first;
        if (k < end) {
            for (; k < end; ++k, ++step) {
                if ((step->mLodType & ~LOD_WEATHER) != 0)
                    flags = step->mLodType;
                if (step->mLodStop != 0)
                    frames = step->mLodStop;
            }
            // Last iterated step's LOD id byte.
            lastId = step[-1].mLodSub;
        }
        if (lastId != 0)
            CTaskLOD::setLODGroup(lod, lastId);
        if (frames != 0)
            CTaskLOD::setLODEndFrame(lod, frames);
        if (flags == 0)
            continue;
        if ((flags & LOD_JUMP) != 0) {
            if ((flags & LOD_PLAY_BACK) != 0)
                CTaskLOD::setLODFrame(lod, 0.0f);
            else
                CTaskLOD::setLODLastFrame(lod);
            CTaskLOD::setLODPlaying(lod, 0);
        } else if ((flags & LOD_PLAY) != 0) {
            CTaskLOD::setLODLastFrame(lod);
            CTaskLOD::setLODReverse(lod, 0);
            if ((flags & LOD_NO_LOOP) != 0) {
                CTaskLOD::setLODLoop(lod, 0);
                CTaskLOD::setLODPlaying(lod, 0);
            } else {
                CTaskLOD::setLODLoop(lod, 1);
                CTaskLOD::setLODPlaying(lod, 1);
            }
        } else if ((flags & LOD_PLAY_BACK) != 0) {
            CTaskLOD::setLODFrame(lod, 0.0f);
            CTaskLOD::setLODReverse(lod, 1);
            if ((flags & LOD_NO_LOOP) != 0) {
                CTaskLOD::setLODLoop(lod, 0);
                CTaskLOD::setLODPlaying(lod, 0);
            } else {
                CTaskLOD::setLODLoop(lod, 1);
                CTaskLOD::setLODPlaying(lod, 1);
            }
        } else if ((flags & (LOD_STOP | LOD_SCROLL)) != 0) {
            // Called twice.
            CTaskLOD::setLODPlaying(lod, 0);
            CTaskLOD::setLODPlaying(lod, 0);
        }
    }
}

// name-guess, stripped. Evidence: a 20.0f stands in the pool between the constants of applyStepResults and all other
// uses of it (applyClearType).
f32 GimObjPoolTwenty() { return 20.0f; }


// Shows or hides both LOD models and the map object.
void cf::CfGimmickObject::setMapVisible(int mode) {
    for (int i = 0; i < 2; i++) {
        if (this->mLod[i] != 0) {
            CTaskLOD::setLODVisible(this->mLod[i], mode);
            if (mode != 0) {
                getScnHandle()->enableVolume(this->mLod[i]);
            } else {
                getScnHandle()->disableVolume(this->mLod[i]);
            }
        }
    }

    if (this->mMapObjId != 0) {
        cf::CfObjectMove* mapObj = cf::CfMapObjList::getEntry(this->mMapObjId);
        if (mapObj != nullptr) {
            mapObj->setVisible(mode);
            mapObj->mColi.setEnabled(mode);
        }
    }
}

// Starts the timer for the rest of the LOD animation when the next step has to wait for it.
// `forward`: played towards the end level, else back to 0.
void cf::CfGimmickObject::startLodTimer(u8 lod, int forward) {
    if ((this->mStateFlags & FLAG_FORCE_LOD_WAIT) == 0) {
        if ((this->mRectype & RECT_TOGGLE) == 0)
            return;
        if (this->mStep != STEP_3) {
            if (this->mStep != STEP_4)
                return;
        }
    }
    if ((this->mStateFlags & FLAG_LOD_PLAYS) != 0)
        return;
    if (forward != 0) {
        f32 base = CTaskLOD::getLODFrame(lod);
        f32 v = CTaskLOD::getLODEndFrame(lod);
        this->mLodTimer = v - base;
        if (this->isFlag(FLAG_REWIND_WANTED))
            this->setFlag(FLAG_REWIND);
    } else {
        this->mLodTimer = CTaskLOD::getLODFrame(lod);
    }
    this->mStateFlags |= FLAG_LOD_PLAYS;
}

// Fade both LODs to `alpha`.
inline void cf::CfGimmickObject::refreshLods(f32 alpha) {
    for (int i = 0; i < 2; i++) {
        if (mLod[i] != 0)
            CTaskLOD::setLODAlpha(mLod[i], alpha);
    }
}

// Move both LODs on by `step`; past the end level they start over.
inline void cf::CfGimmickObject::scrollLods(f32 step) {
    for (int i = 0; i < 2; i++) {
        if (mLod[i] != 0) {
            f32 dist = CTaskLOD::getLODFrame(mLod[i]);
            f32 level = CTaskLOD::getLODEndFrame(mLod[i]);
            f32 next = dist + step;
            if (level <= next)
                next -= level;
            CTaskLOD::setLODFrame(mLod[i], next);
        }
    }
}

// Rewind and stop both LODs.
inline void cf::CfGimmickObject::resetLods() {
    for (int i = 0; i < 2; i++) {
        if (mLod[i] != 0) {
            CTaskLOD::setLODFrame(mLod[i], 0.0f);
            CTaskLOD::setLODPlaying(mLod[i], 0);
        }
    }
}

// Counts the timers of state flags 0x1 to 0x20 and fades the LOD models. Returns 1 while the step has to wait.
int cf::CfGimmickObject::updateTimers() {
    if ((this->mStateFlags & FLAG_TIMER_ALL) != 0) {
        int result = 0;
        f32 dt = gmScene->getFrameDelta();

        // the player is held
        if (this->isFlag(FLAG_PC_HELD)) {
            if ((this->mPcWaitTimer -= dt) <= 0.0f) {
                this->clrFlag(FLAG_PC_HELD);
            } else {
                CfGimmick::freezeActors();
                result = 1;
            }
        }

        // fade-in
        if (this->isFlag(FLAG_FADE_IN)) {
            f32 v = this->mFadeTimer -= dt;
            if (v <= 0.0f) {
                this->clrFlag(FLAG_FADE_IN);
                refreshLods(1.0f);
            } else if (v / (f32)this->mFadeFrames < 1.0f) {
                f32 alpha = 1.0f - v / (f32)this->mFadeFrames;
                refreshLods(alpha);
            } else {
                refreshLods(0.0f);
            }
            result = 1;
        }

        // fade-out, skipped while the peer fades in
        if (this->isFlag(FLAG_FADE_OUT)) {
            int idle;
            if (this->mPeer != nullptr && this->mPeer->isFlag(FLAG_FADE_IN))
                idle = 0;
            else
                idle = 1;
            if (idle) {
                f32 v = this->mFadeTimer -= dt;
                if (v <= 0.0f) {
                    this->clrFlag(FLAG_FADE_OUT);
                    setMapVisible(0);
                    refreshLods(1.0f);
                } else {
                    f32 alpha = v / (f32)this->mFadeFrames;
                    refreshLods(alpha);
                }
            } else {
                this->clrFlag(FLAG_FADE_OUT);
            }
            result = 1;
        }

        // the LOD animation runs out within 120 frames
        if (this->isFlag(FLAG_LOD_SCROLLS)) {
            f32 v = this->mScrollTimer -= dt;
            if (v <= 0.0f) {
                this->clrFlag(FLAG_LOD_SCROLLS);
            } else {
                f32 step = v / 120.0f * dt;
                scrollLods(step);
                result = 1;
            }
        }

        // the LOD animation plays; with FLAG_REWIND it is rewound at the end
        if (this->isFlag(FLAG_LOD_PLAYS)) {
            if ((this->mLodTimer -= dt) <= 0.0f) {
                u32 flags = this->mStateFlags;
                u32 cleared = flags & ~FLAG_LOD_PLAYS;
                this->mStateFlags = cleared;
                if (flags & FLAG_REWIND) {
                    resetLods();
                    this->clrFlag(FLAG_REWIND);
                }
            }
            result = 1;
            this->clrFlag(FLAG_SHOW_MARKER);
        }

        // s3wait
        if (this->isFlag(FLAG_STEP3_WAITS)) {
            CfGimmick::forbidMenu();
            if ((this->mStepTimer -= dt) <= 0.0f)
                this->clrFlag(FLAG_STEP3_WAITS);
            result = 1;
            this->clrFlag(FLAG_SHOW_MARKER);
        }
        return result;
    }
    return 0;
}

// Does what the columns of the current step ask for.
void cf::CfGimmickObject::applyStep() {
    CfGimmickObjectStep* step = &this->mSteps[this->mStep];
    if (!this->isFlag(FLAG_STEP_BACK)) {
        if (step->mPcWait != 0) {
            this->setFlag(FLAG_PC_HELD);
            this->mPcWaitTimer = step->mPcWait;
        }
        if (step->mCamId != 0) {
            CfCamEventManager::programEventCam(step->mCamId);
            if (this->mVisible & VISIBLE_HIDE_PARTY)
                CfGimmick::hidePartyInCamEvent();
        }
    }

    for (int i = 0; i < 2; i++) {
        u8 lod = this->mLod[i];
        if (lod != 0)
            applyStepLod(lod, step);
    }

    if (step->mAct != 0 && this->mMapObjId != 0) {
        cf::CfObjectMove* obj = cf::CfMapObjList::getEntry(this->mMapObjId);
        if (obj != nullptr)
            obj->startAct(step->mAct, 0, step->mLodSub, 1);
    }

    if (step->mEffectAttr & EFFECT_RELEASE) {
        this->releaseEffectObj();
    } else if ((step->mEffectAttr & EFFECT_FADE_OUT) && this->mEffectObj != nullptr) {
        this->mEffectFadeTimer = 30.0f;
    }
    if (step->mEffectAttr & EFFECT_SHOW_MARKER)
        this->setFlag(FLAG_MARKER_ON);
    else if (step->mEffectAttr & EFFECT_HIDE_MARKER)
        this->clrFlag(FLAG_MARKER_ON);

    if (step->mEffectAttr & EFFECT_RESET_PARTY_MOVES) {
        for (int i = 1; i < 3; i++) {
            cf::CfObjectMove* pc = cf::CfGameManager::getPlayer(i);
            if (pc != nullptr) {
                cf::CtrlPc* ctrl = (cf::CtrlPc*)pc->getController();
                if (ctrl != nullptr)
                    ctrl->mMovePc.condFullReset(1);
            }
        }
    }

    if (step->mEffect != 0) {
        this->releaseEffectObj();
        cf::CfObjectEff* eff =
            static_cast<cf::CfObjectEff*>(cf::CfGameManager::createMapEffect(step->mEffect, 0));
        this->mEffectObj = eff;
        if (eff != nullptr) {
            eff->mListener = this;
            if (step->mEffectAttr & EFFECT_AT_GIMMICK) {
                this->mEffectObj->setPos(&this->mPos);
                this->mEffectObj->setRotY(this->mRot.y);
            }
        }
    }

    u8 sndFlags = step->mSeAttr;
    if (sndFlags & SE_STOP_ALL) {
        if (this->mSoundHandle != 0) {
            if (sndFlags & SE_STOP_10)
                CfSoundMan::applySlotStop(1, this->mSoundHandle, 0xa);
            else if (sndFlags & SE_STOP_30)
                CfSoundMan::applySlotStop(1, this->mSoundHandle, 0x1e);
            else if (sndFlags & SE_STOP_60)
                CfSoundMan::applySlotStop(1, this->mSoundHandle, 0x3c);
            this->mSoundHandle = 0;
        }
        this->clrFlag(FLAG_SE_WAITING);
    }

    if (step->mSe != 0) {
        if (this->mSoundHandle != 0)
            CfSoundMan::applySlotStop(1, this->mSoundHandle, 0xa);
        if (CfSoundMan::isRecordActive(1) != 0) {
            u8 f = step->mSeAttr;
            if (f & SE_NOT_POSITIONED) {
                this->mSoundHandle = cf::CfSoundMan::playActorSound(1, step->mSe, 0, 0, 1.0f);
            } else {
                if (f & SE_RANGE_240)
                    this->mSoundHandle = CfGimmick::playSoundAtPosScaled(step->mSe, &this->mPos, 240.0f);
                else if (f & SE_RANGE_120)
                    this->mSoundHandle = CfGimmick::playSoundAtPosScaled(step->mSe, &this->mPos, 120.0f);
                else
                    this->mSoundHandle = CfGimmick::playSoundAtPos(step->mSe, &this->mPos);
                if (this->mSoundHandle != 0xFFFF && (step->mSeAttr & SE_LOOP))
                    CfSoundMan::writeSlotGain(1, this->mSoundHandle, 0x10);
            }
            if (gGimmickPartyFlags & GIMMICK_PARTY_SCREEN_FADED)
                this->setFlag(FLAG_SE_MUTED);
        } else {
            this->clrFlag(FLAG_SE_LOOPS | FLAG_ENV_SE_WAITING);
            this->mPendingSe = step->mSe;
            this->setFlag(FLAG_SE_WAITING);
            u8 f = step->mSeAttr;
            if (f & SE_NOT_POSITIONED) {
                this->mPendingSeKind = 3;
            } else {
                if (f & SE_RANGE_240)
                    this->mPendingSeKind = 2;
                else if (f & SE_RANGE_120)
                    this->mPendingSeKind = 1;
                else
                    this->mPendingSeKind = 0;
                if (step->mSeAttr & SE_LOOP)
                    this->setFlag(FLAG_SE_LOOPS);
            }
        }
    }
    this->clrFlag(FLAG_REWIND_WANTED);
}

// Applies the LOD columns of a step to one LOD model.
void cf::CfGimmickObject::applyStepLod(u8 lod, const CfGimmickObjectStep* step) {
    if (step->mLodStop != 0)
        CTaskLOD::setLODEndFrame(lod, (f32)step->mLodStop);
    if ((step->mLodType & ~LOD_WEATHER) != 0) {
        u8 flags = step->mLodType;
        if (flags & LOD_JUMP) {
            if (flags & LOD_PLAY_BACK)
                CTaskLOD::setLODFrame(lod, 0.0f);
            else
                CTaskLOD::setLODLastFrame(lod);
            CTaskLOD::setLODPlaying(lod, 0);
        } else if (flags & LOD_PLAY) {
            CTaskLOD::setLODReverse(lod, 0);
            CTaskLOD::setLODPlaying(lod, 1);
            startLodTimer(lod, 1);
        } else if (flags & LOD_PLAY_BACK) {
            CTaskLOD::setLODReverse(lod, 1);
            CTaskLOD::setLODPlaying(lod, 1);
            startLodTimer(lod, 0);
        } else if (flags & (LOD_STOP | LOD_SCROLL)) {
            CTaskLOD::setLODPlaying(lod, 0);
            if (flags & LOD_SCROLL) {
                this->setFlag(FLAG_LOD_SCROLLS);
                this->mScrollTimer = 120.0f;
                scrollLods(1.0f);
            }
        }
        if (flags & LOD_NO_LOOP)
            CTaskLOD::setLODLoop(lod, 0);
        else
            CTaskLOD::setLODLoop(lod, 1);
    }
    if (this->mLodSub != step->mLodSub) {
        this->mLodSub = step->mLodSub;
        CTaskLOD::setLODGroup(lod, step->mLodSub);
    }
}

// Whether the party lacks one of the characters of s2lockPC; with LOCK_PC_ABSENT whether it has one of them.
int cf::CfGimmickObject::isPcLocked() {
    u16 flags = this->mStep2LockPc;
    if (flags != 0) {
        if ((flags & LOCK_PC_ABSENT) != 0) {
            for (int i = 0; i < 15; i++) {
                if ((this->mStep2LockPc & (1 << i)) != 0 &&
                    CtrlObjectParamWork::getSlots()->hasValue(i + 1) != 0)
                    return 1;
            }
        } else {
            for (int i = 0; i < 15; i++) {
                if ((this->mStep2LockPc & (1 << i)) != 0 &&
                    CtrlObjectParamWork::getSlots()->hasValue(i + 1) == 0)
                    return 1;
            }
        }
    }
    return 0;
}

// Shows or hides the object by a ClearType.
void cf::CfGimmickObject::applyClearType(u8 clearType) {
    if (clearType == 0)
        return;
    switch (clearType) {
    case CLEAR_FADE_IN_30:
    case CLEAR_FADE_IN_30_B:
        this->mFadeFrames = 30;
        this->mStateFlags |= FLAG_FADE_IN;
        if (this->mMapObjId != 0) {
            cf::CfObjectMove* obj = cf::CfMapObjList::getEntry(this->mMapObjId);
            if (obj != nullptr) {
                obj->setTransparency(1.0f);
                obj->fadeIn(20.0f);
            }
        }
        setMapVisible(1);
        this->mFadeTimer = this->mFadeFrames + 5.0f;
        break;
    case CLEAR_FADE_IN_60:
        this->mFadeFrames = 60;
        this->mStateFlags |= FLAG_FADE_IN;
        if (this->mMapObjId != 0) {
            cf::CfObjectMove* obj = cf::CfMapObjList::getEntry(this->mMapObjId);
            if (obj != nullptr) {
                obj->setTransparency(1.0f);
                obj->fadeIn(20.0f);
            }
        }
        setMapVisible(1);
        this->mFadeTimer = this->mFadeFrames + 5.0f;
        break;
    case CLEAR_FADE_IN_90:
        this->mFadeFrames = 90;
        this->mStateFlags |= FLAG_FADE_IN;
        if (this->mMapObjId != 0) {
            cf::CfObjectMove* obj = cf::CfMapObjList::getEntry(this->mMapObjId);
            if (obj != nullptr) {
                obj->setTransparency(1.0f);
                obj->fadeIn(20.0f);
            }
        }
        setMapVisible(1);
        this->mFadeTimer = this->mFadeFrames + 5.0f;
        break;
    case CLEAR_FADE_OUT_30:
        if (this->isPeerIdle()) {
            this->mFadeFrames = 30;
            this->mStateFlags |= FLAG_FADE_OUT;
            if (this->mMapObjId != 0) {
                cf::CfObjectMove* obj = cf::CfMapObjList::getEntry(this->mMapObjId);
                if (obj != nullptr) {
                    obj->setTransparency(1.0f);
                    obj->fadeOut(20.0f);
                }
            }
            setMapVisible(1);
            this->mFadeTimer = this->mFadeFrames;
        }
        break;
    case CLEAR_FADE_OUT_60:
        if (this->isPeerIdle()) {
            this->mFadeFrames = 60;
            this->mStateFlags |= FLAG_FADE_OUT;
            if (this->mMapObjId != 0) {
                cf::CfObjectMove* obj = cf::CfMapObjList::getEntry(this->mMapObjId);
                if (obj != nullptr) {
                    obj->setTransparency(1.0f);
                    obj->fadeOut(20.0f);
                }
            }
            setMapVisible(1);
            this->mFadeTimer = this->mFadeFrames;
        }
        break;
    case CLEAR_FADE_OUT_90:
        if (this->isPeerIdle()) {
            this->mFadeFrames = 90;
            this->mStateFlags |= FLAG_FADE_OUT;
            if (this->mMapObjId != 0) {
                cf::CfObjectMove* obj = cf::CfMapObjList::getEntry(this->mMapObjId);
                if (obj != nullptr) {
                    obj->setTransparency(1.0f);
                    obj->fadeOut(20.0f);
                }
            }
            setMapVisible(1);
            this->mFadeTimer = this->mFadeFrames;
        }
        break;
    case CLEAR_SHOW:
        setMapVisible(1);
        break;
    case CLEAR_HIDE:
        if (this->isPeerIdle())
            setMapVisible(0);
        break;
    }
}

// Counts the enemies of a group.
static int countGroupEnemies(u32 id) {
    reslist<cf::CfObject*>* list = getEneObjList();
    int count = 0;
    for (reslist<cf::CfObject*>::iterator it = list->begin(); it != list->end(); ++it) {
        cf::CfObjectActor* base = static_cast<cf::CfObjectActor*>(*it);
        if ((u32)(base->mGroupId >> 4) == id)
            count++;
    }
    return count;
}

// Lets the enemy groups of `ids` appear one after the other and waits until each is beaten; returns 1 after the
// last one. When an enemy left the field without dying the whole group appears again.
int cf::CfGimmickObject::fightEneGroups(u16* ids) {
    u32 flags = this->mStateFlags;
    if ((flags & FLAG_ENEMIES_BEATEN) != 0)
        return 1;

    int id = 0;
    for (int i = this->mEneIdIndex; i < 3; i++) {
        if (ids[i] != 0) {
            id = ids[i];
            break;
        }
    }
    if (id != 0) {
        if ((flags & FLAG_ENEMIES_SPAWNED) != 0) {
            if (this->mEneLeft <= 0) {
                int count = countGroupEnemies(id);
                this->mEneLeft = count;
                this->mEneCount = count;
                this->mDeadEneBits = 0;
                return 0;
            }
            reslist<cf::CfObject*>* list = getEneObjList();
            reslist<cf::CfObject*>::iterator it = list->begin();
            int remaining = this->mEneLeft;
            for (; it != list->end(); ++it) {
                cf::CfObjectActor* base = static_cast<cf::CfObjectActor*>(*it);
                u16 pid, slot;
                base->getGroupId(pid, slot);
                if (pid == id) {
                    remaining--;
                    if (base->getHp() <= 0.0f) {
                        u32 bits = this->mDeadEneBits;
                        u32 bit = 1 << slot;
                        if ((bits & bit) == 0) {
                            this->mDeadEneBits = bits | bit;
                            this->mEneLeft--;
                        }
                    }
                }
            }
            if (remaining > 0)
                this->setFlag(FLAG_ENEMY_MISSING);
            if (this->mEneLeft < 1) {
                int done = 1;
                for (int i = this->mEneIdIndex + 1; i < 3; i++) {
                    if (ids[i] != 0) {
                        this->mEneIdIndex = i;
                        done = 0;
                        id = ids[i];
                        break;
                    }
                }
                if (done) {
                    this->mEneIdIndex = 0;
                    this->mDeadEneBits = 0;
                    this->mStateFlags = (this->mStateFlags & ~(FLAG_ENEMIES_SPAWNED | FLAG_ENEMY_MISSING)) |
                        FLAG_ENEMIES_BEATEN;
                    return 1;
                }
            } else {
                if (this->mEneCount != this->mEneLeft && remaining == this->mEneLeft) {
                    CfPopManager::tryResetPoint(id);
                    this->mEneLeft = this->mEneCount;
                    this->mDeadEneBits = 0;
                    return 0;
                }
                return 0;
            }
        }
        this->setFlag(FLAG_ENEMIES_SPAWNED);
        if (CfPopManager::spawnById(id) != 0) {
            int count = countGroupEnemies(id);
            this->mEneLeft = count;
            this->mEneCount = count;
            this->mDeadEneBits = 0;
            return 0;
        }
    }
    this->mEneIdIndex = 0;
    this->mStateFlags = (this->mStateFlags & ~(FLAG_ENEMIES_SPAWNED | FLAG_ENEMY_MISSING)) | FLAG_ENEMIES_BEATEN;
    return 1;
}

// Plays s3touchSE and waits 30 frames.
int cf::CfGimmickObject::waitTouchSe() {
    if (this->mTouchSe != 0) {
        CfGimmick::forbidMenu();
        if (this->isFlag(FLAG_TOUCH_SE_WAITS)) {
            this->mPcWaitTimer -= gmScene->getFrameDelta();
            if (this->mPcWaitTimer > 0.0f)
                return 1;
            this->clrFlag(FLAG_TOUCH_SE_WAITS);
        } else {
            this->setFlag(FLAG_TOUCH_SE_WAITS);
            this->mPcWaitTimer = 30.0f;
            if (this->mSoundHandle != 0xFFFF)
                CfSoundMan::applySlotStop(1, this->mSoundHandle, 0xa);
            this->mSoundHandle = CfGimmick::playSoundAtPos(this->mTouchSe, &this->mPos);
            if (gGimmickPartyFlags & GIMMICK_PARTY_SCREEN_FADED)
                this->setFlag(FLAG_SE_MUTED);
            return 1;
        }
    }
    return 0;
}

// Updates the marker, fades out the effect and starts a sound that had to wait. Sounds are mute while the screen
// is faded.
void cf::CfGimmickObject::updateMarkerAndSound() {
    if (this->isFlag(FLAG_SHOW_MARKER) && !(gGimmickPartyFlags & GIMMICK_PARTY_SCREEN_FADED)) {
        this->mMarker.UpdateProximity(&this->mPos, this->mMsgId, 5.0f, 0, 0);
        this->clrFlag(FLAG_SHOW_MARKER);
    } else {
        this->mMarker.UnregisterSpawnedObject();
    }

    if (this->mEffectFadeTimer) {
        if (this->mEffectObj != nullptr) {
            this->mEffectFadeTimer -= gmScene->getFrameDelta();
            if (this->mEffectFadeTimer <= 0.0f) {
                this->mEffectFadeTimer = 0.0f;
                this->releaseEffectObj();
            } else {
                this->mEffectObj->setColor(&ml::CCol4(1.0f, 1.0f, 1.0f, this->mEffectFadeTimer / 30.0f));
            }
        } else {
            this->mEffectFadeTimer = 0.0f;
        }
    }

    if (this->isFlag(FLAG_SE_WAITING) && CfSoundMan::isRecordActive(1) != 0) {
        u32 flags = this->mStateFlags;
        u32 cleared = flags & ~FLAG_SE_WAITING;
        this->mStateFlags = cleared;
        if (flags & FLAG_ENV_SE_WAITING) {
            this->mStateFlags = cleared & ~FLAG_ENV_SE_WAITING;
            if (gGimmickEnvSound == 0)
                gGimmickEnvSound = cf::CfSoundMan::playActorSound(1, 0xcb, 0, 0, 1.0f);
        } else {
            switch ((u32)this->mPendingSeKind) {
            case 3:
                this->mSoundHandle = cf::CfSoundMan::playActorSound(1, this->mPendingSe, 0, 0, 1.0f);
                break;
            default:
                if (this->mPendingSeKind == 2)
                    this->mSoundHandle = CfGimmick::playSoundAtPosScaled(this->mPendingSe, &this->mPos, 240.0f);
                else if (this->mPendingSeKind == 1)
                    this->mSoundHandle = CfGimmick::playSoundAtPosScaled(this->mPendingSe, &this->mPos, 120.0f);
                else
                    this->mSoundHandle = CfGimmick::playSoundAtPos(this->mPendingSe, &this->mPos);
                if (this->isFlag(FLAG_SE_LOOPS) && this->mSoundHandle != 0xFFFF)
                    CfSoundMan::writeSlotGain(1, this->mSoundHandle, 0x10);
                break;
            }
        }
        if (gGimmickPartyFlags & GIMMICK_PARTY_SCREEN_FADED)
            this->setFlag(FLAG_SE_MUTED);
    }

    if (this->isFlag(FLAG_SE_MUTED)) {
        if (this->mSoundHandle != 0) {
            cf::CfSoundSlot* slot = CfSoundMan::touchSlotById(this->mSoundHandle);
            if (slot != nullptr) {
                if (gGimmickPartyFlags & GIMMICK_PARTY_SCREEN_FADED) {
                    slot->mVolume = 0.0f;
                } else {
                    slot->mVolume = 1.0f;
                    this->clrFlag(FLAG_SE_MUTED);
                }
            } else {
                this->mSoundHandle = 0;
                this->clrFlag(FLAG_SE_MUTED);
            }
        } else {
            this->clrFlag(FLAG_SE_MUTED);
        }
    }
}
// Shows message `id` when the player touches the marker; true while it is on screen.
inline bool cf::CfGimmickObject::pollNamePost(u16 id) {
    if (isFlag(FLAG_MESSAGE)) {
        if (CfGimmick::isMessageSystemBusy() != 0)
            return true;
        clrFlag(FLAG_MESSAGE);
    } else if (isTouched(mMarker.mObject) != 0) {
        CfGimmick::postName(id);
        setFlag(FLAG_MESSAGE);
        return true;
    }
    return false;
}

void cf::CfGimmickObject::updateColliderMatrix() {
    mCollider.BuildColliderMtx(&mPos, &mRot);
    mClCollider.BuildColliderMtx(&mPos, &mRot);
}

// Step 1: the conditions of the gimmick itself.
int cf::CfGimmickObject::waitStep1() {
    if (mMsgId != 0 && isFlag(FLAG_MARKER_ON) && pollNamePost(mMsgId))
        return 0;
    if (mStoryMax != 0) {
        u32 seq = cf::CfGameManager::getStoryProgress();
        if (mStoryMin > seq || seq > mStoryMax)
            return 0;
    }
    if (mQuestId != 0 && mQuestState != cf::CfGameManager::getQuestProgress(mQuestId))
        return 0;
    if (mGimId != 0 && CfGimmick::isFlagSet(mGimId) == 0)
        return 0;
    if (mNamedId != 0 && CfGimmick::isNamedDefeated(mNamedId) == 0)
        return 0;
    if (mPopStartHour != 0 || mPopEndHour != 0) {
        u16 t = getPlayClockHour();
        if (mPopStartHour > mPopEndHour) {
            if (mPopEndHour < t && t < mPopStartHour)
                return 0;
        } else {
            if (mPopStartHour > t && t > mPopEndHour)
                return 0;
        }
    }
    if ((mVisible & VISIBLE_MARKER_AFTER_STEP1) && !(mVisible & VISIBLE_NO_MARKER))
        setFlag(FLAG_MARKER_ON);
    return 1;
}

// Step 2: the two sets of conditions and the characters. A gimmick started by a script skips to the end.
int cf::CfGimmickObject::waitStep2() {
    if (mStep2MsgId != 0 && isFlag(FLAG_MARKER_ON) && pollNamePost(mStep2MsgId))
        return 0;
    for (int i = 0; i < 2; i++) {
        CfGimmickObjectCond* area = &mConds[i];
        if (area->mStoryMax != 0) {
            u32 seq = cf::CfGameManager::getStoryProgress();
            if (area->mStoryMin > seq || seq > area->mStoryMax)
                return 0;
        }
        if (area->mQuestId != 0 && area->mQuestState != cf::CfGameManager::getQuestProgress(area->mQuestId))
            return 0;
        if (area->mGimId != 0 && CfGimmick::isFlagSet(area->mGimId) == 0)
            return 0;
        if (area->mNamedId != 0 && CfGimmick::isNamedDefeated(area->mNamedId) == 0)
            return 0;
        if (area->mItemId != 0 && CItemBlock::findItemByFamily(area->mItemId) == nullptr)
            return 0;
    }
    if (isPcLocked() != 0)
        return 0;
    if (isFlag(FLAG_SCRIPT_ONLY)) {
        if (isFlag(FLAG_SCRIPT_STARTED) && !(gGimmickPartyFlags & GIMMICK_PARTY_EVENT)) {
            applyStepResults(0, 5);
            clrFlag(FLAG_SCRIPT_ONLY | FLAG_SCRIPT_STARTED);
            CfGimmick::setFlag(mRowId, 1);
        }
        return 0;
    }
    return 1;
}

// Step 3: until the player uses the gimmick; back to an earlier step when its conditions no longer hold.
int cf::CfGimmickObject::waitStep3() {
    if (isPcLocked() != 0) {
        mStep = STEP_2;
        return 0;
    }
    if (mCt == 1) {
        if (mStoryMax != 0) {
            u32 seq = cf::CfGameManager::getStoryProgress();
            if (mStoryMin > seq || seq > mStoryMax) {
                mStep = STEP_1;
                return 0;
            }
        }
        for (int i = 0; i < 2; i++) {
            CfGimmickObjectCond* area = &mConds[i];
            if (area->mStoryMax != 0) {
                u32 seq = cf::CfGameManager::getStoryProgress();
                if (area->mStoryMin > seq || seq > area->mStoryMax) {
                    mStep = STEP_1;
                    return 0;
                }
            }
        }
    }
    if (CfGimmick::queryTrigger(mRectype, &mCollider, &mPos, &mRot.x,
                               mMarker.mObject) != 0) {
        for (int i = 0; i < 2; i++) {
            CfGimmickObjectCond* area = &mConds[i];
            if (area->mItemId != 0 && area->mItemLost != 0)
                CItemBlock::consumeFamily(area->mItemId, 1);
        }
        if (mVisible & VISIBLE_MARKER_OFF_AFTER_USE)
            clrFlag(FLAG_SHOW_MARKER | FLAG_MARKER_ON);
        if (mRectype & RECT_TOGGLE)
            CfGimmick::setFlag(mRowId, 1);
        return 1;
    }
    if (mRectype & RECT_FACING) {
        if (mMsgId != 0 && isFlag(FLAG_MARKER_ON))
            pollNamePost(mMsgId);
    }
    return 0;
}
// Step 4: until nobody is in the collider any more, or the enemies of s3gimENID are dealt with.
int cf::CfGimmickObject::waitStep4() {
    if (isPcLocked() != 0)
        return 1;

    int result = 1;
    u16 mode = mRectype;
    if (mode & RECT_TOGGLE) {
        if (CfGimmick::queryTrigger(mode, &mCollider, &mPos, &mRot.x,
                                   mMarker.mObject) != 0) {
            result = 1;
            CfGimmick::setFlag(mRowId, 0);
        } else {
            result = 0;
        }
    } else if (mode != 0 && mClCollider.kind != 0) {
        if (mode & RECT_TOUCH) {
            if (gGimmickCheckers[mClCollider.kind](&mClCollider, &gGimmickPlayerPos,
                                                     &mPos) != 0)
                result = 0;
        } else if (mode & (RECT_ENEMIES | RECT_ENEMIES_AND_PARTY)) {
            reslist<cf::CfObject*>* list = getEneObjList();
            for (reslist<cf::CfObject*>::iterator it = list->begin(); it != list->end(); ++it) {
                if (gGimmickCheckers[mClCollider.kind](&mClCollider, (*it)->getPosVector(),
                                                         &mPos) != 0) {
                    result = 0;
                    break;
                }
            }
            if ((mRectype & RECT_ENEMIES_AND_PARTY) && result != 0) {
                if (mRectype & RECT_LEADER) {
                    cf::CfObjectMove* pc = cf::CfGameManager::getPlayer(0);
                    if (pc != nullptr &&
                        gGimmickCheckers[mClCollider.kind](&mClCollider, pc->getPosVector(),
                                                             &mPos) != 0)
                        result = 0;
                } else {
                    for (int i = 0; i < 3; i++) {
                        cf::CfObjectMove* pc = cf::CfGameManager::getPlayer(i);
                        if (pc != nullptr &&
                            gGimmickCheckers[mClCollider.kind](&mClCollider, pc->getPosVector(),
                                                                 &mPos) != 0) {
                            result = 0;
                            break;
                        }
                    }
                }
            }
        } else if (gGimmickPartyFlags & GIMMICK_PARTY_EVENT) {
            reslist<cf::CfObject*>* list = getNpcObjList();
            for (reslist<cf::CfObject*>::iterator it = list->begin(); it != list->end(); ++it) {
                if (gGimmickCheckers[mClCollider.kind](&mClCollider, (*it)->getPosVector(),
                                                         &mPos) != 0) {
                    result = 0;
                    break;
                }
            }
        } else if (mode & RECT_LEADER) {
            cf::CfObjectMove* pc = cf::CfGameManager::getPlayer(0);
            if (pc != nullptr &&
                gGimmickCheckers[mClCollider.kind](&mClCollider, pc->getPosVector(),
                                                     &mPos) != 0)
                result = 0;
        } else {
            for (int i = 0; i < 3; i++) {
                cf::CfObjectMove* pc = cf::CfGameManager::getPlayer(i);
                if (pc != nullptr &&
                    gGimmickCheckers[mClCollider.kind](&mClCollider, pc->getPosVector(),
                                                         &mPos) != 0) {
                    result = 0;
                    break;
                }
            }
        }
    }

    if (isFlag(FLAG_HAS_STEP3_ENEMIES)) {
        if (gmPauseFlags & PAUSE_FLAG_WAIT_NEAR_POP)
            return 0;
        if (mStep3EneSkip == 1) {
            if (fightEneGroups(mStep3EneIds) == 0) {
                if (isFlag(FLAG_ENEMY_MISSING) && result != 0) {
                    u8 kind = mSteps[2].mLodType;
                    u32 cleared = mStateFlags & ~FLAG_ENEMY_MISSING;
                    mStateFlags = cleared;
                    if (kind & ~LOD_WEATHER) {
                        mStateFlags = cleared | FLAG_STEP_BACK | FLAG_FORCE_LOD_WAIT | FLAG_REWIND_WANTED;
                        return 1;
                    }
                    mStep--;
                }
                return 0;
            }
            clrFlag(FLAG_ENEMIES_BEATEN);
            result = 1;
        } else if (mStep3EneSkip == 2) {
            if (!isFlag(FLAG_ENEMIES_CALLED)) {
                mEneIdIndex = 0;
                for (int i = 0; i < 3; i++) {
                    if (mStep3EneIds[i] != 0)
                        CfPopManager::spawnById(mStep3EneIds[i]);
                }
                setFlag(FLAG_ENEMIES_CALLED);
                return 0;
            }
            if (mStoryMax != 0) {
                u32 seq = cf::CfGameManager::getStoryProgress();
                if (mStoryMin <= seq && seq <= mStoryMax)
                    return 0;
            }
            if (mQuestId != 0 && mQuestState == cf::CfGameManager::getQuestProgress(mQuestId))
                return 0;
            for (int i = 0; i < 2; i++) {
                CfGimmickObjectCond* area = &mConds[i];
                if (area->mStoryMax != 0) {
                    u32 seq = cf::CfGameManager::getStoryProgress();
                    if (area->mStoryMin <= seq && seq <= area->mStoryMax)
                        return 0;
                }
                if (area->mQuestId != 0 && area->mQuestState == cf::CfGameManager::getQuestProgress(area->mQuestId))
                    return 0;
            }
            cf::CfObjectActor* found[10];
            u32 id;
            for (int i = 0; i < 3; i++) {
                if ((id = mStep3EneIds[i]) != 0) {
                    int count = 0;
                    cf::CfObjectActor* base;
                    reslist<cf::CfObject*>* list = getEneObjList();
                    for (reslist<cf::CfObject*>::iterator it = list->begin(); it != list->end(); ++it) {
                        base = static_cast<cf::CfObjectActor*>(*it);
                        if (base->mGroupId >> 4 == id) {
                            found[count++] = base;
                            if (count >= 10)
                                break;
                        }
                    }
                    for (int j = 0; j < count; j++) {
                        cf::CfObjectActor* base = found[j];
                        base->mObjectFlags |= cf::CfObject::OBJ_REMOVE;
                        base->mLoadFlags |= cf::CfObject::LOAD_DEFEATED;
                        cf::CfGameManager::releaseObject(base);
                    }
                }
            }
        } else if (!isFlag(FLAG_ENEMIES_CALLED)) {
            mEneIdIndex = 0;
            for (int i = 0; i < 3; i++) {
                if (mStep3EneIds[i] != 0)
                    CfPopManager::spawnById(mStep3EneIds[i]);
            }
            setFlag(FLAG_ENEMIES_CALLED);
        }
    }
    return result;
}

int cf::CfGimmickObject::waitStep5() {
    return 1;
}

// Lets the enemies of s3gimENID appear again. name-guess
inline void cf::CfGimmickObject::respawnStep3Enemies() {
    for (int i = 0; i < 3; i++) {
        u16 id = mStep3EneIds[i];
        if (id != 0)
            cf::CfPopManager::tryResetPoint(id);
    }
}

// After the last step: until the enemies of s5gimENID are beaten.
int cf::CfGimmickObject::waitNext() {
    if (mStateFlags & FLAG_HAS_STEP5_ENEMIES) {
        if (gmPauseFlags & PAUSE_FLAG_WAIT_NEAR_POP)
            return 0;
        if (fightEneGroups(mStep5EneIds) == 0)
            return 0;
    }
    return 1;
}

// Runs step 1 or 2. State flag 0x08000000 sends the gimmick one step back.
int cf::CfGimmickObject::runStep1And2() {
    applyStep();
    if (isFlag(FLAG_STEP_BACK)) {
        clrFlag(FLAG_STEP_BACK);
        mStep--;
        if (mStep < 0)
            mStep = STEP_1;
    } else {
        mStep++;
        if (mStep > STEP_FINISHED)
            mStep = STEP_FINISHED;
    }
    clrFlag(FLAG_STEP_READY);
    return 1;
}

// Runs step 3: touch sound, s3wait, s3cleartype and the weather area.
int cf::CfGimmickObject::runStep3() {
    if (waitTouchSe() != 0) {
        if (mSteps[2].mPcWait != 0)
            CfGimmick::forbidControl();
        return 0;
    }
    if (mStep3Wait != 0) {
        mStepTimer = mStep3Wait;
        setFlag(FLAG_STEP3_WAITS);
    }
    applyClearType(mStep3ClearType);
    applyStep();
    if (isFlag(FLAG_WEATHER)) {
        setWeatherArea(1, 1);
        setFlag(FLAG_SE_WAITING | FLAG_ENV_SE_WAITING);
    }
    u32 flags = mStateFlags;
    if ((flags & FLAG_FORBIDS_SAVE) && !(flags & FLAG_STEP_BACK) && (flags & FLAG_TIMER_ALL) != 0)
        CfGimmick::forbidSave();
    if (isFlag(FLAG_STEP_BACK)) {
        clrFlag(FLAG_STEP_BACK);
        mStep--;
        if (mStep < 0)
            mStep = STEP_1;
    } else {
        mStep++;
        if (mStep > STEP_FINISHED)
            mStep = STEP_FINISHED;
    }
    clrFlag(FLAG_STEP_READY);
    return 1;
}

// Runs step 4 after s4wait.
int cf::CfGimmickObject::runStep4() {
    if (mStep4Wait != 0) {
        CfGimmick::forbidMenu();
        if (isFlag(FLAG_STEP4_WAITS)) {
            mStepTimer -= gmScene->getFrameDelta();
            if (mStepTimer > 0.0f) {
                if ((mStateFlags & FLAG_FORBIDS_SAVE) && !(mStateFlags & FLAG_STEP_BACK))
                    CfGimmick::forbidSave();
                return 0;
            }
            mStepTimer = 0.0f;
        } else {
            mStepTimer = mStep4Wait;
            setFlag(FLAG_STEP4_WAITS);
            if ((mStateFlags & FLAG_FORBIDS_SAVE) && !(mStateFlags & FLAG_STEP_BACK))
                CfGimmick::forbidSave();
            return 0;
        }
    }
    if ((mRectype & RECT_TOGGLE) && waitTouchSe() != 0)
        return 0;
    applyClearType(mStep4ClearType);
    if ((mVisible & VISIBLE_SKIP_IN_EVENT) && (gGimmickPartyFlags & GIMMICK_PARTY_EVENT)) {
        applyStepResults(0, 5);
        clrFlag(FLAG_STEP4_WAITS | FLAG_STEP_READY | FLAG_ENEMIES_CALLED);
        return 0;
    }
    applyStep();
    if (isFlag(FLAG_WEATHER)) {
        setWeatherArea(0, 0);
        if (gGimmickEnvSound != 0) {
            CfSoundMan::applySlotStop(1, gGimmickEnvSound, 0xa);
            gGimmickEnvSound = 0;
        }
    }
    u32 flags = mStateFlags;
    if ((flags & FLAG_FORBIDS_SAVE) && !(flags & FLAG_STEP_BACK) && (flags & FLAG_TIMER_ALL) != 0)
        CfGimmick::forbidSave();
    if (isFlag(FLAG_STEP_BACK)) {
        clrFlag(FLAG_STEP_BACK);
        mStep--;
        if (mStep < 0)
            mStep = STEP_1;
    } else {
        mStep++;
        if (mStep > STEP_FINISHED)
            mStep = STEP_FINISHED;
    }
    clrFlag(FLAG_STEP4_WAITS | FLAG_STEP_READY | FLAG_ENEMIES_CALLED);
    return 1;
}

// Runs step 5 after nextwait, sets the save flag and starts over or goes on.
int cf::CfGimmickObject::runStep5() {
    if (mNextWait != 0) {
        CfGimmick::forbidMenu();
        if (isFlag(FLAG_FORBIDS_SAVE))
            CfGimmick::forbidSave();
        if (isFlag(FLAG_NEXT_WAITS)) {
            if (--mNextTimer <= 0)
                clrFlag(FLAG_NEXT_WAITS);
            else
                return 0;
        } else {
            mNextTimer = (s16)mNextWait;
            setFlag(FLAG_NEXT_WAITS);
            return 0;
        }
    }
    if (CfGimmick::isFlagSet(mRowId) == 0) {
        CFlagBuffer::updateRecord(QUEST_GOAL_GIMMICK, mRowId, 0);
        CItemFour::createBoxContents(mRowId);
    }
    if (mRowId != 0 && !(mRectype & RECT_TOGGLE))
        CfGimmick::setFlag(mRowId, 1);
    applyStep();
    int result = 0;
    if (isFlag(FLAG_HAS_STEP5_ENEMIES)) {
        if (isFlag(FLAG_STEP_BACK)) {
            clrFlag(FLAG_STEP_BACK);
            mStep--;
            if (mStep < 0)
                mStep = STEP_1;
        } else {
            mStep++;
            if (mStep > STEP_FINISHED)
                mStep = STEP_FINISHED;
        }
        result = 1;
    } else if (mCt == 1) {
        if (mVisible & VISIBLE_RESTART_AT_STEP3)
            mStep = STEP_3;
        else
            mStep = STEP_1;
        if (isFlag(FLAG_HAS_STEP3_ENEMIES) && mStep3EneSkip == 1)
            respawnStep3Enemies();
    } else {
        mStep = STEP_FINISHED;
    }
    clrFlag(FLAG_FORBIDS_SAVE | FLAG_STEP_READY | FLAG_SCRIPT_ONLY | FLAG_SCRIPT_STARTED);
    return result;
}

// After the enemies of s5gimENID: starts over or ends.
int cf::CfGimmickObject::runNext() {
    if (mCt == 1) {
        if (mVisible & VISIBLE_RESTART_AT_STEP3)
            mStep = STEP_3;
        else
            mStep = STEP_1;
        if (mStateFlags & FLAG_HAS_STEP5_ENEMIES) {
            for (int i = 0; i < 3; i++) {
                u16 id = mStep5EneIds[i];
                if (id != 0)
                    CfPopManager::tryResetPoint(id);
            }
        }
        if ((mStateFlags & FLAG_HAS_STEP3_ENEMIES) && mStep3EneSkip == 1)
            respawnStep3Enemies();
    } else {
        mStep = STEP_FINISHED;
    }
    mStateFlags &= ~(FLAG_STEP_READY | FLAG_ENEMIES_BEATEN);
    return 0;
}
