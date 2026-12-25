#include "kyoshin/harness_catalog.hpp"
#include "monolib/lod/CTaskLOD.hpp"
#include "monolib/scn/CScn.hpp"
#include "kyoshin/cf/CfGameManager.hpp"
#include "kyoshin/cf/CfTFile.hpp" // getPlayClockHour (owner)
#include "kyoshin/cf/object/CfObject.hpp"
#include "kyoshin/cf/object/CfObjectActor.hpp"
#include "kyoshin/cf/object/CfObjectMove.hpp"
#include "kyoshin/cf/object/CfObjectEff.hpp"
#include "kyoshin/CTaskGame.hpp"
#include "kyoshin/cf/CfGimmickObject.hpp"
#include "kyoshin/cf/CItem.hpp"
#include "kyoshin/cf/CfBdat.hpp"

static float delta = 0.0f;
#include "kyoshin/cf/CfGameManagerData.hpp"  // H3 label-owner decl (gmScene; gmGameFlags)
#include "monolib/scn/code_804BC9EC.hpp"
#include "kyoshin/cf/CtrlObjectParam.hpp"
#include "kyoshin/cf/CtrlPc.hpp"
#include "kyoshin/CFlagBuffer.hpp"
#include "kyoshin/cf/CfCamEventManager.hpp"

// .data 0xD8: PMF dispatch tables and column-name pointer tables (the
// column names are unpooled literals: long ones in .rodata 80507AA0-80507B3C,
// those of 8 bytes or fewer in .sdata2; the loader patches their digit). They
// come before the code so MWCC's compiler-generated applyClearType dispatch
// table lands after them at 0xD8, exactly like retail (zeros + section
// relocs in the .o). Every object sits on an aligned offset.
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

// getBdatStringColumnValue: canonical decl in plugin/ocBdat.hpp (pulled in
// by harness_catalog.hpp) with the s32(long) row parameter.

// Column fetch helpers mirroring retail's (u16)/(u8) truncation round-trip
// through the ctor frame (same shape as the matched CfGimmickItem ctor).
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

    // Scalar columns (pooled literals) and the gGimmickBdatColumns pointer
    // table, read in the exact retail order.
    mRectype = ctorCol8(holder, "rectype", row);

    LoadBdatAreaPos(&mPos.x, mgr, &holder);
    LoadBdatAreaExtents(&mCollider, mgr, &holder);
    LoadBdatClAreaExtents(&mClCollider, mgr, &holder);
    LoadBdatAreaRotation(&mRot.x, mgr, &holder);
    CfGimmick_UpdateColliderMatrix();

    // Scalar columns (pooled literals) and the gGimmickBdatColumns pointer
    // table. Retail interleaves each call with the next column address, so
    // the reads/writes below are kept in the exact retail order.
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
        mStateFlags |= 0x800;
    if (mStep5EneIds[0] != 0 || mStep5EneIds[1] != 0 ||
        mStep5EneIds[2] != 0)
        mStateFlags |= 0x1000;

    mNextQuestId = ctorCol16(holder, "nextqFLG", row);
    mNextQuestState = ctorCol8(holder, "nextqstFLG", row);
    mNextWait = ctorCol16(holder, "nextwait", row);

    // The two sets of conditions: the digit in the column names is patched before each
    // batch of eight columns is read. A function-local static: retail does not
    // reload the name pointers after the char stores.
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

    // Register both configured LOD tasks unless their shared flag bit is
    // already claimed by another gimmick; registration claims the bit.
    for (int i = 0; i < 2; ++i) {
        u8 lod = mLod[i];
        if (lod == 0)
            continue;
        if ((flagWords[lod >> 5] & (1 << (lod & 31))) != 0)
            continue;
        if ((mVisible & 0x2) != 0) {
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

    if ((mSteps[2].mLodType & 0x40) != 0)
        mStateFlags |= 0x100;

    // Active-mode seeding: reset the step machine, and when either high mode
    // bit is set force mode 3 and clear the working state.
    int stepInit = 1;
    mStep = 0;
    mEneIdIndex = 0;
    mEffectFadeTimer = 0.0f;
    if ((mCt & 0xC0) != 0) {
        if ((mCt & 0x40) != 0) {
            mStateFlags |= 0x01000000;
            stepInit = 0;
        }
        u16 f66 = mRectype | 0x8000;
        mCt = 3;
        u32 f74 = mStateFlags | 0x8000;
        mStateFlags = f74;
        mCollider.kind = 0;
        mClCollider.kind = 0;
        mRectype = f66 & 0xFFDE;
    }
    if ((mRectype & 0x8061) == 0 && mCollider.kind != 0 &&
        mClCollider.kind != 0)
        mRectype |= 0x8000;

    if ((mRectype & 0x20) != 0) {
        // Collision-gated: run the availability chain and jump straight to
        // step 3 when the map object and both checks pass.
        if (CfGimmick::isFlagSet(mRowId) != 0 &&
            waitStep1() != 0 && waitStep2() != 0) {
            applyStepResults(0, 3);
            mStep = 3;
        }
    } else if (mCt == 3) {
        mStateFlags |= 0x200;
        if (CfGimmick::isFlagSet(mRowId) != 0) {
            mStateFlags &= ~0x8200u;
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
                mStep = 6;
        }
    }

    // Link with the first gimmick that has the same first LOD model.
    mPeer = 0;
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
    if ((mVisible & 0x4) == 0 && (mVisible & 0x10) == 0)
        mStateFlags |= 0x80000;
}

cf::CfGimmickObject::~CfGimmickObject() {
    releaseEffectObj();
    mMarker.UnregisterSpawnedObject();
}

// Runs the steps: waits for the current one, runs it, and goes on until one has to wait.
void cf::CfGimmickObject::CfGimmick_Update() {
    while (mStep < 6) {
        if (isFlag(0x80000))
            setFlag(0x40000);
        if (!isFlag(0x400)) {
            if (updateTimers() != 0) {
                if (isFlag(0x200))
                    CfGimmick::forbidSave();
                break;
            }
            if ((this->*sWaitFuncs[mStep])() == 0)
                break;
            setFlag(0x400);
        } else {
            if ((this->*sRunFuncs[mStep])() == 0)
                break;
        }
    }
    updateMarkerAndSound();
}

void cf::CfGimmickObject::scriptStart() {
    mStateFlags |= 0x10000;
}

void cf::CfGimmickObject::scriptStop() {
    mStateFlags &= ~0x18000;
}

void cf::CfGimmickObject::scriptFinish() {
    mStep = 6;
    mStateFlags = 0;
}

// Puts everything into the state it has after the steps a to b - 1, without playing them.
void cf::CfGimmickObject::applyStepResults(int a, int b) {
    if (this->mCt == 1)
        this->mStep = 0;
    else
        this->mStep = 6;
    this->mStateFlags &= ~0x400u;

    if (this->mStep3ClearType == 9) {
        setMapVisible(1);
    } else {
        // Shown unless the last clear type hides it (4 to 6 and 8).
        int sel = 1;
        u8 mode = this->mStep3ClearType;
        // Range tests written as +0xfc wraps so MWCC emits addi/clrlwi/cmplwi.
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
        if ((this->mVisible & 0x2) != 0)
            setMapVisible(1);
    }

    // Scan b - a steps for the last map-object status. Retail walks this scan
    // (and the per-LOD scan below) from mSteps[0], not mSteps[a].
    if (this->mMapObjId != 0) {
        int statusId = 0;
        int lodId = 0;
        CfGimmickObjectStep* step = this->mSteps;
        for (int k = a; k < b; ++k, ++step) {
            if (step->mAct != 0) {
                statusId = step->mAct;
                lodId = step->mLodSub;
            }
        }
        if (statusId != 0) {
            cf::CfObjectMove* obj = static_cast<cf::CfObjectMove*>(cf::CfMapObjList::getEntry(this->mMapObjId));
            if (obj != 0) {
                // With flags 0x10000|0x8000|0x01000000 all raised the status
                // is forced to 0x24 (hidden-state override).
                u32 f = this->mStateFlags;
                if ((f & 0x10000) != 0 && (f & 0x8000) != 0 &&
                    (f & 0x01000000) != 0)
                    obj->startAct(0x24, 0, lodId, 1);
                else
                    obj->startAct(statusId, 0, lodId, 1);
            }
        }
    }

    // Declaration order mirrors retail's register allocation sequence.
    int mgrId = 0;     // mEffect
    int effFlags = 0;  // mEffectAttr of the step that has it
    int sndId = 0;     // sound id (mSe)
    int sndFlag = 0;   // sound flag byte of the picked step
    int effClear = 0;  // a later step releases the effect
    int sndStop = 0;   // a later step stops the sound
    {
        for (int k = a; k < b; ++k) {
            if (this->mSteps[k].mEffect != 0) {
                if ((this->mSteps[k].mEffectAttr & 0x20) != 0) {
                    mgrId = this->mSteps[k].mEffect;
                    effFlags = this->mSteps[k].mEffectAttr;
                    effClear = 0;
                } else {
                    effClear = 1;
                    mgrId = 0;
                }
            } else if ((this->mSteps[k].mEffectAttr & 0x44) != 0) {
                mgrId = 0;
                effClear = 1;
            }
            if (this->mSteps[k].mSe != 0) {
                if ((this->mSteps[k].mSeAttr & 0x2) != 0) {
                    sndId = this->mSteps[k].mSe;
                    sndFlag = this->mSteps[k].mSeAttr;
                    sndStop = 0;
                } else {
                    sndStop = 1;
                    sndId = 0;
                }
            } else if ((this->mSteps[k].mSeAttr & 0x1C) != 0) {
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
        if (eff != 0)
            eff->mListener = this;
        if ((effFlags & 0x10) != 0) {
            this->mEffectObj->setPos(&this->mPos);
            this->mEffectObj->setRotY(this->mRot.y);
        }
    } else if (effClear != 0) {
        this->releaseEffectObj();
    }

    // The 0x18000 flag pair forces the pending sound to be dropped.
    if (this->isFlag(0x10000) && this->isFlag(0x8000)) {
        sndId = 0;
        sndStop = 1;
    }
    if (sndId != 0) {
        // Defer the start: record id/kind for the step driver to fire later.
        this->mPendingSe = sndId;
        this->mStateFlags |= 0x300000;
        if ((sndFlag & 1) != 0)
            this->mPendingSeKind = 3;
        else if ((sndFlag & 0x20) != 0)
            this->mPendingSeKind = 2;
        else if ((sndFlag & 0x40) != 0)
            this->mPendingSeKind = 1;
        else
            this->mPendingSeKind = 0;
    } else if (sndStop != 0) {
        if (this->mSoundHandle != 0) {
            CfSoundMan::applySlotStop(1, this->mSoundHandle, 0xa);
            this->mSoundHandle = 0;
        }
        this->mStateFlags &= ~0x100000u;
    }

    // Per-LOD refresh: scan [a, b) for the last LOD control byte / frame
    // count, then dispatch the task updates on both registered LOD slots.
    for (int i = 0; i < 2; i++) {
        u8 lod = this->mLod[i];
        if (lod == 0)
            continue;
        u8 lastId = 0;
        int frames = 0;
        int flags = 0;
        CfGimmickObjectStep* step = this->mSteps;
        int k = a;
        if (k < b) {
            for (; k < b; ++k, ++step) {
                if ((step->mLodType & ~0x40) != 0)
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
        if ((flags & 0x4) != 0) {
            if ((flags & 0x2) != 0)
                CTaskLOD::setLODFrame(lod, 0.0f);
            else
                CTaskLOD::setLODLastFrame(lod);
            CTaskLOD::setLODPlaying(lod, 0);
        } else if ((flags & 0x1) != 0) {
            CTaskLOD::setLODLastFrame(lod);
            CTaskLOD::setLODReverse(lod, 0);
            if ((flags & 0x8) != 0) {
                CTaskLOD::setLODLoop(lod, 0);
                CTaskLOD::setLODPlaying(lod, 0);
            } else {
                CTaskLOD::setLODLoop(lod, 1);
                CTaskLOD::setLODPlaying(lod, 1);
            }
        } else if ((flags & 0x2) != 0) {
            CTaskLOD::setLODFrame(lod, 0.0f);
            CTaskLOD::setLODReverse(lod, 1);
            if ((flags & 0x8) != 0) {
                CTaskLOD::setLODLoop(lod, 0);
                CTaskLOD::setLODPlaying(lod, 0);
            } else {
                CTaskLOD::setLODLoop(lod, 1);
                CTaskLOD::setLODPlaying(lod, 1);
            }
        } else if ((flags & 0x30) != 0) {
            // Retail issues the rebuild call twice back-to-back.
            CTaskLOD::setLODPlaying(lod, 0);
            CTaskLOD::setLODPlaying(lod, 0);
        }
    }
}

// Dead-stripped float-pool stand-in: retail pools 20.0f right after the
// ctor's 0.0f/1.0f and applyStepResults's int->float magic, ahead of
// every live 20.0f user (applyClearType), so a stripped function
// defined here used it first.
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
        cf::CfObjectMove* mapObj = (cf::CfObjectMove*)cf::CfMapObjList::getEntry(this->mMapObjId);
        if (mapObj != 0) {
            mapObj->setVisible(mode);
            mapObj->mColi.setEnabled(mode);
        }
    }
}

// Starts the timer for the rest of the LOD animation when the next step has to wait for it.
// `forward`: played towards the end level, else back to 0.
void cf::CfGimmickObject::startLodTimer(u8 lod, int forward) {
    if ((this->mStateFlags & 0x10000000) == 0) {
        if ((this->mRectype & 0x20) == 0)
            return;
        if (this->mStep != 2) {
            if (this->mStep != 3)
                return;
        }
    }
    if ((this->mStateFlags & 0x10) != 0)
        return;
    if (forward != 0) {
        f32 base = CTaskLOD::getLODFrame(lod);
        f32 v = CTaskLOD::getLODEndFrame(lod);
        this->mLodTimer = v - base;
        if (this->isFlag(0x20000000))
            this->setFlag(0x40000000);
    } else {
        this->mLodTimer = CTaskLOD::getLODFrame(lod);
    }
    this->mStateFlags |= 0x10;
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
    if ((this->mStateFlags & 0x3F) != 0) {
        int result = 0;
        f32 dt = gmScene->getFrameDelta();

        // the player is held
        if (this->isFlag(0x1)) {
            if ((this->mPcWaitTimer -= dt) <= 0.0f) {
                this->clrFlag(0x1);
            } else {
                CfGimmick::setGlobalFlagC0042();
                result = 1;
            }
        }

        // fade-in
        if (this->isFlag(0x2)) {
            f32 v = this->mFadeTimer -= dt;
            if (v <= 0.0f) {
                this->clrFlag(0x2);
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
        if (this->isFlag(0x4)) {
            int idle;
            if (this->mPeer != 0 && this->mPeer->isFlag(0x2))
                idle = 0;
            else
                idle = 1;
            if (idle) {
                f32 v = this->mFadeTimer -= dt;
                if (v <= 0.0f) {
                    this->clrFlag(0x4);
                    setMapVisible(0);
                    refreshLods(1.0f);
                } else {
                    f32 alpha = v / (f32)this->mFadeFrames;
                    refreshLods(alpha);
                }
            } else {
                this->clrFlag(0x4);
            }
            result = 1;
        }

        // the LOD animation runs out within 120 frames
        if (this->isFlag(0x8)) {
            f32 v = this->mScrollTimer -= dt;
            if (v <= 0.0f) {
                this->clrFlag(0x8);
            } else {
                f32 step = v / 120.0f * dt;
                scrollLods(step);
                result = 1;
            }
        }

        // the LOD animation plays; with 0x40000000 it is rewound at the end
        if (this->isFlag(0x10)) {
            if ((this->mLodTimer -= dt) <= 0.0f) {
                u32 flags = this->mStateFlags;
                u32 cleared = flags & ~0x10;
                this->mStateFlags = cleared;
                if (flags & 0x40000000) {
                    resetLods();
                    this->clrFlag(0x40000000);
                }
            }
            result = 1;
            this->clrFlag(0x40000);
        }

        // s3wait
        if (this->isFlag(0x20)) {
            CfGimmick::forbidMenu();
            if ((this->mStepTimer -= dt) <= 0.0f)
                this->clrFlag(0x20);
            result = 1;
            this->clrFlag(0x40000);
        }
        return result;
    }
    return 0;
}

// Does what the columns of the current step ask for.
void cf::CfGimmickObject::applyStep() {
    CfGimmickObjectStep* step = &this->mSteps[this->mStep];
    if (!this->isFlag(0x08000000)) {
        if (step->mPcWait != 0) {
            this->setFlag(0x1);
            this->mPcWaitTimer = step->mPcWait;
        }
        if (step->mCamId != 0) {
            CfCamEventManager::programEventCam(step->mCamId);
            if (this->mVisible & 0x20)
                CfGimmick::hidePartyInCamEvent();
        }
    }

    for (int i = 0; i < 2; i++) {
        u8 lod = this->mLod[i];
        if (lod != 0)
            applyStepLod(lod, step);
    }

    if (step->mAct != 0 && this->mMapObjId != 0) {
        cf::CfObjectMove* obj = static_cast<cf::CfObjectMove*>(cf::CfMapObjList::getEntry(this->mMapObjId));
        if (obj != 0)
            obj->startAct(step->mAct, 0, step->mLodSub, 1);
    }

    if (step->mEffectAttr & 0x4) {
        this->releaseEffectObj();
    } else if ((step->mEffectAttr & 0x40) && this->mEffectObj != 0) {
        this->mEffectFadeTimer = 30.0f;
    }
    if (step->mEffectAttr & 0x1)
        this->setFlag(0x80000);
    else if (step->mEffectAttr & 0x2)
        this->clrFlag(0x80000);

    if (step->mEffectAttr & 0x80) {
        for (int i = 1; i < 3; i++) {
            cf::CfObjectMove* pc = cf::CfGameManager::getPlayer(i);
            if (pc != NULL) {
                cf::CtrlPc* ctrl = (cf::CtrlPc*)pc->getController();
                if (ctrl != NULL)
                    ctrl->mMovePc.condFullReset(1);
            }
        }
    }

    if (step->mEffect != 0) {
        this->releaseEffectObj();
        cf::CfObjectEff* eff =
            static_cast<cf::CfObjectEff*>(cf::CfGameManager::createMapEffect(step->mEffect, 0));
        this->mEffectObj = eff;
        if (eff != 0) {
            eff->mListener = this;
            if (step->mEffectAttr & 0x10) {
                this->mEffectObj->setPos(&this->mPos);
                this->mEffectObj->setRotY(this->mRot.y);
            }
        }
    }

    u8 sndFlags = step->mSeAttr;
    if (sndFlags & 0x1C) {
        if (this->mSoundHandle != 0) {
            if (sndFlags & 0x4)
                CfSoundMan::applySlotStop(1, this->mSoundHandle, 0xa);
            else if (sndFlags & 0x8)
                CfSoundMan::applySlotStop(1, this->mSoundHandle, 0x1e);
            else if (sndFlags & 0x10)
                CfSoundMan::applySlotStop(1, this->mSoundHandle, 0x3c);
            this->mSoundHandle = 0;
        }
        this->clrFlag(0x100000);
    }

    if (step->mSe != 0) {
        if (this->mSoundHandle != 0)
            CfSoundMan::applySlotStop(1, this->mSoundHandle, 0xa);
        if (CfSoundMan::isRecordActive(1) != 0) {
            u8 f = step->mSeAttr;
            if (f & 0x1) {
                this->mSoundHandle = cf::CfSoundMan::playActorSound(1, step->mSe, 0, 0, 1.0f);
            } else {
                if (f & 0x20)
                    this->mSoundHandle = CfGimmick::playSoundAtPosScaled(step->mSe, &this->mPos, 240.0f);
                else if (f & 0x40)
                    this->mSoundHandle = CfGimmick::playSoundAtPosScaled(step->mSe, &this->mPos, 120.0f);
                else
                    this->mSoundHandle = CfGimmick::playSoundAtPos(step->mSe, &this->mPos);
                if (this->mSoundHandle != 0xFFFF && (step->mSeAttr & 0x2))
                    CfSoundMan::writeSlotGain(1, this->mSoundHandle, 0x10);
            }
            if (gGimmickPartyFlags & 0x8)
                this->setFlag(0x800000);
        } else {
            this->clrFlag(0x600000);
            this->mPendingSe = step->mSe;
            this->setFlag(0x100000);
            u8 f = step->mSeAttr;
            if (f & 0x1) {
                this->mPendingSeKind = 3;
            } else {
                if (f & 0x20)
                    this->mPendingSeKind = 2;
                else if (f & 0x40)
                    this->mPendingSeKind = 1;
                else
                    this->mPendingSeKind = 0;
                if (step->mSeAttr & 0x2)
                    this->setFlag(0x200000);
            }
        }
    }
    this->clrFlag(0x20000000);
}

// Applies the LOD columns of a step to one LOD model.
void cf::CfGimmickObject::applyStepLod(u8 lod, const CfGimmickObjectStep* step) {
    if (step->mLodStop != 0)
        // u16 -> f32 via the direct cast: MWCC emits the retail 2^52
        // double-magic idiom (lis 0x4330 stack-slot pair + lfd + fsubs).
        CTaskLOD::setLODEndFrame(lod, (f32)step->mLodStop);
    if ((step->mLodType & ~0x40) != 0) {
        u8 flags = step->mLodType;
        if (flags & 0x4) {
            if (flags & 0x2)
                CTaskLOD::setLODFrame(lod, 0.0f);
            else
                CTaskLOD::setLODLastFrame(lod);
            CTaskLOD::setLODPlaying(lod, 0);
        } else if (flags & 0x1) {
            CTaskLOD::setLODReverse(lod, 0);
            CTaskLOD::setLODPlaying(lod, 1);
            startLodTimer(lod, 1);
        } else if (flags & 0x2) {
            CTaskLOD::setLODReverse(lod, 1);
            CTaskLOD::setLODPlaying(lod, 1);
            startLodTimer(lod, 0);
        } else if (flags & 0x30) {
            CTaskLOD::setLODPlaying(lod, 0);
            if (flags & 0x20) {
                this->setFlag(0x8);
                this->mScrollTimer = 120.0f;
                scrollLods(1.0f);
            }
        }
        if (flags & 0x8)
            CTaskLOD::setLODLoop(lod, 0);
        else
            CTaskLOD::setLODLoop(lod, 1);
    }
    if (this->mLodSub != step->mLodSub) {
        this->mLodSub = step->mLodSub;
        CTaskLOD::setLODGroup(lod, step->mLodSub);
    }
}

// s2lockPC: whether the party lacks one of the characters; with 0x8000 whether it has one of them.
int cf::CfGimmickObject::isPcLocked() {
    u16 flags = this->mStep2LockPc;
    if (flags != 0) {
        if ((flags & 0x8000) != 0) {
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

// s3cleartype / s4cleartype: 1 to 3 (and 9) fade in over 30, 60 or 90 frames, 4 to 6 fade out, 7 show, 8 hide.
void cf::CfGimmickObject::applyClearType(u8 clearType) {
    if (clearType == 0)
        return;
    switch (clearType) {
    case 1:
    case 9:
        this->mFadeFrames = 30;
        this->mStateFlags |= 2;
        if (this->mMapObjId != 0) {
            cf::CfObjectMove* obj = (cf::CfObjectMove*)cf::CfMapObjList::getEntry(this->mMapObjId);
            if (obj != 0) {
                obj->setTransparency(1.0f);
                obj->fadeIn(20.0f);
            }
        }
        setMapVisible(1);
        this->mFadeTimer = this->mFadeFrames + 5.0f;
        break;
    case 2:
        this->mFadeFrames = 60;
        this->mStateFlags |= 2;
        if (this->mMapObjId != 0) {
            cf::CfObjectMove* obj = (cf::CfObjectMove*)cf::CfMapObjList::getEntry(this->mMapObjId);
            if (obj != 0) {
                obj->setTransparency(1.0f);
                obj->fadeIn(20.0f);
            }
        }
        setMapVisible(1);
        this->mFadeTimer = this->mFadeFrames + 5.0f;
        break;
    case 3:
        this->mFadeFrames = 90;
        this->mStateFlags |= 2;
        if (this->mMapObjId != 0) {
            cf::CfObjectMove* obj = (cf::CfObjectMove*)cf::CfMapObjList::getEntry(this->mMapObjId);
            if (obj != 0) {
                obj->setTransparency(1.0f);
                obj->fadeIn(20.0f);
            }
        }
        setMapVisible(1);
        this->mFadeTimer = this->mFadeFrames + 5.0f;
        break;
    case 4:
        if (this->isPeerIdle()) {
            this->mFadeFrames = 30;
            this->mStateFlags |= 4;
            if (this->mMapObjId != 0) {
                cf::CfObjectMove* obj = (cf::CfObjectMove*)cf::CfMapObjList::getEntry(this->mMapObjId);
                if (obj != 0) {
                    obj->setTransparency(1.0f);
                    obj->fadeOut(20.0f);
                }
            }
            setMapVisible(1);
            this->mFadeTimer = this->mFadeFrames;
        }
        break;
    case 5:
        if (this->isPeerIdle()) {
            this->mFadeFrames = 60;
            this->mStateFlags |= 4;
            if (this->mMapObjId != 0) {
                cf::CfObjectMove* obj = (cf::CfObjectMove*)cf::CfMapObjList::getEntry(this->mMapObjId);
                if (obj != 0) {
                    obj->setTransparency(1.0f);
                    obj->fadeOut(20.0f);
                }
            }
            setMapVisible(1);
            this->mFadeTimer = this->mFadeFrames;
        }
        break;
    case 6:
        if (this->isPeerIdle()) {
            this->mFadeFrames = 90;
            this->mStateFlags |= 4;
            if (this->mMapObjId != 0) {
                cf::CfObjectMove* obj = (cf::CfObjectMove*)cf::CfMapObjList::getEntry(this->mMapObjId);
                if (obj != 0) {
                    obj->setTransparency(1.0f);
                    obj->fadeOut(20.0f);
                }
            }
            setMapVisible(1);
            this->mFadeTimer = this->mFadeFrames;
        }
        break;
    case 7:
        setMapVisible(1);
        break;
    case 8:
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
    if ((flags & 0x80000000) != 0)
        return 1;

    int id = 0;
    for (int i = this->mEneIdIndex; i < 3; i++) {
        if (ids[i] != 0) {
            id = ids[i];
            break;
        }
    }
    if (id != 0) {
        if ((flags & 0x2000) != 0) {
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
                this->setFlag(0x04000000);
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
                    this->mStateFlags = (this->mStateFlags & ~0x04002000) | 0x80000000;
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
        this->setFlag(0x2000);
        if (CfPopManager::spawnById(id) != 0) {
            int count = countGroupEnemies(id);
            this->mEneLeft = count;
            this->mEneCount = count;
            this->mDeadEneBits = 0;
            return 0;
        }
    }
    this->mEneIdIndex = 0;
    this->mStateFlags = (this->mStateFlags & ~0x04002000) | 0x80000000;
    return 1;
}

// Plays s3touchSE and waits 30 frames.
int cf::CfGimmickObject::waitTouchSe() {
    if (this->mTouchSe != 0) {
        CfGimmick::forbidMenu();
        if (this->isFlag(0x4000)) {
            this->mPcWaitTimer -= gmScene->getFrameDelta();
            if (this->mPcWaitTimer > 0.0f)
                return 1;
            this->clrFlag(0x4000);
        } else {
            this->setFlag(0x4000);
            this->mPcWaitTimer = 30.0f;
            if (this->mSoundHandle != 0xFFFF)
                CfSoundMan::applySlotStop(1, this->mSoundHandle, 0xa);
            this->mSoundHandle = CfGimmick::playSoundAtPos(this->mTouchSe, &this->mPos);
            if (gGimmickPartyFlags & 0x8)
                this->setFlag(0x800000);
            return 1;
        }
    }
    return 0;
}

// Updates the marker, fades out the effect and starts a sound that had to wait. Sounds are mute while the screen
// is faded.
void cf::CfGimmickObject::updateMarkerAndSound() {
    if (this->isFlag(0x40000) && !(gGimmickPartyFlags & 0x8)) {
        this->mMarker.UpdateProximity(&this->mPos, this->mMsgId, 5.0f, 0, 0);
        this->clrFlag(0x40000);
    } else {
        this->mMarker.UnregisterSpawnedObject();
    }

    if (this->mEffectFadeTimer) {
        if (this->mEffectObj != 0) {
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

    if (this->isFlag(0x100000) && CfSoundMan::isRecordActive(1) != 0) {
        u32 flags = this->mStateFlags;
        u32 cleared = flags & ~0x100000;
        this->mStateFlags = cleared;
        if (flags & 0x400000) {
            this->mStateFlags = cleared & ~0x400000;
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
                if (this->isFlag(0x200000) && this->mSoundHandle != 0xFFFF)
                    CfSoundMan::writeSlotGain(1, this->mSoundHandle, 0x10);
                break;
            }
        }
        if (gGimmickPartyFlags & 0x8)
            this->setFlag(0x800000);
    }

    if (this->isFlag(0x800000)) {
        if (this->mSoundHandle != 0) {
            cf::CfSoundSlot* slot = CfSoundMan::touchSlotById(this->mSoundHandle);
            if (slot != 0) {
                if (gGimmickPartyFlags & 0x8) {
                    slot->mVolume = 0.0f;
                } else {
                    slot->mVolume = 1.0f;
                    this->clrFlag(0x800000);
                }
            } else {
                this->mSoundHandle = 0;
                this->clrFlag(0x800000);
            }
        } else {
            this->clrFlag(0x800000);
        }
    }
}
// Shows message `id` when the player touches the marker; true while it is on screen.
inline bool cf::CfGimmickObject::pollNamePost(u16 id) {
    if (isFlag(0x20000)) {
        if (CfGimmick::isMessageSystemBusy() != 0)
            return true;
        clrFlag(0x20000);
    } else if (isTouched(mMarker.mObject) != 0) {
        CfGimmick::postGimmickName(id);
        setFlag(0x20000);
        return true;
    }
    return false;
}

void cf::CfGimmickObject::CfGimmick_UpdateColliderMatrix() {
    mCollider.BuildColliderMtx(&mPos.x, &mRot);
    mClCollider.BuildColliderMtx(&mPos.x, &mRot);
}

// Step 1: the conditions of the gimmick itself.
int cf::CfGimmickObject::waitStep1() {
    u16 id = mMsgId;
    if (id != 0 && isFlag(0x80000) && pollNamePost(id))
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
    u8 f = mVisible;
    if ((f & 0x10) && !(f & 0x4))
        setFlag(0x80000);
    return 1;
}

// Step 2: the two sets of conditions and the characters. A gimmick started by a script skips to the end.
int cf::CfGimmickObject::waitStep2() {
    u16 id = mStep2MsgId;
    if (id != 0 && isFlag(0x80000) && pollNamePost(id))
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
        if (area->mItemId != 0 && CItemBlock::findItemByFamily(area->mItemId) == 0)
            return 0;
    }
    if (isPcLocked() != 0)
        return 0;
    if (isFlag(0x8000)) {
        if (isFlag(0x10000) && !(gGimmickPartyFlags & 0x4)) {
            applyStepResults(0, 5);
            clrFlag(0x18000);
            CfGimmick::setGimmickFlag(mRowId, 1);
        }
        return 0;
    }
    return 1;
}

// Step 3: until the player uses the gimmick; back to an earlier step when its conditions no longer hold.
int cf::CfGimmickObject::waitStep3() {
    if (isPcLocked() != 0) {
        mStep = 1;
        return 0;
    }
    if (mCt == 1) {
        if (mStoryMax != 0) {
            u32 seq = cf::CfGameManager::getStoryProgress();
            if (mStoryMin > seq || seq > mStoryMax) {
                mStep = 0;
                return 0;
            }
        }
        for (int i = 0; i < 2; i++) {
            CfGimmickObjectCond* area = &mConds[i];
            if (area->mStoryMax != 0) {
                u32 seq = cf::CfGameManager::getStoryProgress();
                if (area->mStoryMin > seq || seq > area->mStoryMax) {
                    mStep = 0;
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
        if (mVisible & 0x8)
            clrFlag(0xC0000);
        if (mRectype & 0x20)
            CfGimmick::setGimmickFlag(mRowId, 1);
        return 1;
    }
    if (mRectype & 0x4) {
        if (mMsgId != 0 && isFlag(0x80000))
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
    if (mode & 0x20) {
        if (CfGimmick::queryTrigger(mode, &mCollider, &mPos, &mRot.x,
                                   mMarker.mObject) != 0) {
            result = 1;
            CfGimmick::setGimmickFlag(mRowId, 0);
        } else {
            result = 0;
        }
    } else if (mode != 0 && mClCollider.kind != 0) {
        if (mode & 0x1) {
            if (gGimmickCheckers[mClCollider.kind](&mClCollider, &gGimmickPlayerPos,
                                                     &mPos) != 0)
                result = 0;
        } else if (mode & 0xC0) {
            reslist<cf::CfObject*>* list = getEneObjList();
            for (_reslist_node<cf::CfObject*>* n = list->mStartNodePtr->mNext; n != list->mStartNodePtr; n = n->mNext) {
                if (gGimmickCheckers[mClCollider.kind](&mClCollider, n->mItem->getPosVector(),
                                                         &mPos) != 0) {
                    result = 0;
                    break;
                }
            }
            if ((mRectype & 0x80) && result != 0) {
                if (mRectype & 0x10) {
                    cf::CfObjectMove* pc = cf::CfGameManager::getPlayer(0);
                    if (pc != 0 &&
                        gGimmickCheckers[mClCollider.kind](&mClCollider, pc->getPosVector(),
                                                             &mPos) != 0)
                        result = 0;
                } else {
                    for (int i = 0; i < 3; i++) {
                        cf::CfObjectMove* pc = cf::CfGameManager::getPlayer(i);
                        if (pc != 0 &&
                            gGimmickCheckers[mClCollider.kind](&mClCollider, pc->getPosVector(),
                                                                 &mPos) != 0) {
                            result = 0;
                            break;
                        }
                    }
                }
            }
        } else if (gGimmickPartyFlags & 0x4) {
            reslist<cf::CfObject*>* list = getNpcObjList();
            for (_reslist_node<cf::CfObject*>* n = list->mStartNodePtr->mNext; n != list->mStartNodePtr; n = n->mNext) {
                if (gGimmickCheckers[mClCollider.kind](&mClCollider, n->mItem->getPosVector(),
                                                         &mPos) != 0) {
                    result = 0;
                    break;
                }
            }
        } else if (mode & 0x10) {
            cf::CfObjectMove* pc = cf::CfGameManager::getPlayer(0);
            if (pc != 0 &&
                gGimmickCheckers[mClCollider.kind](&mClCollider, pc->getPosVector(),
                                                     &mPos) != 0)
                result = 0;
        } else {
            for (int i = 0; i < 3; i++) {
                cf::CfObjectMove* pc = cf::CfGameManager::getPlayer(i);
                if (pc != 0 &&
                    gGimmickCheckers[mClCollider.kind](&mClCollider, pc->getPosVector(),
                                                         &mPos) != 0) {
                    result = 0;
                    break;
                }
            }
        }
    }

    if (isFlag(0x800)) {
        if (gmPauseFlags & 0x20)
            return 0;
        if (mStep3EneSkip == 1) {
            if (fightEneGroups(mStep3EneIds) == 0) {
                if (isFlag(0x4000000) && result != 0) {
                    u8 kind = mSteps[2].mLodType;
                    u32 flags = mStateFlags;
                    u32 cleared = flags & ~0x4000000;
                    mStateFlags = cleared;
                    if (kind & ~0x40) {
                        mStateFlags = cleared | 0x38000000;
                        return 1;
                    }
                    mStep--;
                }
                return 0;
            }
            clrFlag(0x80000000);
            result = 1;
        } else if (mStep3EneSkip == 2) {
            if (!isFlag(0x2000000)) {
                mEneIdIndex = 0;
                for (int i = 0; i < 3; i++) {
                    if (mStep3EneIds[i] != 0)
                        CfPopManager::spawnById(mStep3EneIds[i]);
                }
                setFlag(0x2000000);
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
                    _reslist_node<cf::CfObject*>* head = getEneObjList()->mStartNodePtr;
                    for (_reslist_node<cf::CfObject*>* n = head->mNext; n != head; n = n->mNext) {
                        base = static_cast<cf::CfObjectActor*>(n->mItem);
                        if (base->mGroupId >> 4 == id) {
                            found[count++] = base;
                            if (count >= 10)
                                break;
                        }
                    }
                    for (int j = 0; j < count; j++) {
                        cf::CfObjectActor* base = found[j];
                        base->mObjectFlags |= cf::CfObject::OBJ_REMOVE;
                        base->mLoadFlags |= 0x08000000;
                        cf::CfGameManager::releaseObject(base);
                    }
                }
            }
        } else if (!isFlag(0x2000000)) {
            mEneIdIndex = 0;
            for (int i = 0; i < 3; i++) {
                if (mStep3EneIds[i] != 0)
                    CfPopManager::spawnById(mStep3EneIds[i]);
            }
            setFlag(0x2000000);
        }
    }
    return result;
}

int cf::CfGimmickObject::waitStep5() {
    return 1;
}

// Lets the enemies of s3gimENID appear again. name-guess
static inline void respawnStep3Enemies(cf::CfGimmickObject* o) {
    for (int i = 0; i < 3; i++) {
        u16 id = o->mStep3EneIds[i];
        if (id != 0)
            cf::CfPopManager::tryResetPoint(id);
    }
}

// After the last step: until the enemies of s5gimENID are beaten.
int cf::CfGimmickObject::waitNext() {
    if (mStateFlags & 0x1000) {
        if (gmPauseFlags & 0x20)
            return 0;
        if (fightEneGroups(mStep5EneIds) == 0)
            return 0;
    }
    return 1;
}

// Runs step 1 or 2. State flag 0x08000000 sends the gimmick one step back.
int cf::CfGimmickObject::runStep1And2() {
    applyStep();
    if (isFlag(0x08000000)) {
        clrFlag(0x08000000);
        mStep--;
        if (mStep < 0)
            mStep = 0;
    } else {
        mStep++;
        if (mStep > 6)
            mStep = 6;
    }
    clrFlag(0x400);
    return 1;
}

// Runs step 3: touch sound, s3wait, s3cleartype and the weather area.
int cf::CfGimmickObject::runStep3() {
    if (waitTouchSe() != 0) {
        if (mSteps[2].mPcWait != 0)
            CfGimmick::setGlobalFlagC0002();
        return 0;
    }
    if (mStep3Wait != 0) {
        mStepTimer = mStep3Wait;
        setFlag(0x20);
    }
    applyClearType(mStep3ClearType);
    applyStep();
    if (isFlag(0x100)) {
        setWeatherArea(1, 1);
        setFlag(0x500000);
    }
    u32 flags = mStateFlags;
    if ((flags & 0x200) && !(flags & 0x08000000) && (flags & 0x3F) != 0)
        CfGimmick::forbidSave();
    if (isFlag(0x08000000)) {
        clrFlag(0x08000000);
        mStep--;
        if (mStep < 0)
            mStep = 0;
    } else {
        mStep++;
        if (mStep > 6)
            mStep = 6;
    }
    clrFlag(0x400);
    return 1;
}

// Runs step 4 after s4wait.
int cf::CfGimmickObject::runStep4() {
    if (mStep4Wait != 0) {
        CfGimmick::forbidMenu();
        if (isFlag(0x80)) {
            mStepTimer -= gmScene->getFrameDelta();
            if (mStepTimer > 0.0f) {
                u32 flags = mStateFlags;
                if ((flags & 0x200) && !(flags & 0x08000000))
                    CfGimmick::forbidSave();
                return 0;
            }
            mStepTimer = 0.0f;
        } else {
            mStepTimer = mStep4Wait;
            setFlag(0x80);
            u32 flags = mStateFlags;
            if ((flags & 0x200) && !(flags & 0x08000000))
                CfGimmick::forbidSave();
            return 0;
        }
    }
    if ((mRectype & 0x20) && waitTouchSe() != 0)
        return 0;
    applyClearType(mStep4ClearType);
    if ((mVisible & 0x40) && (gGimmickPartyFlags & 0x4)) {
        applyStepResults(0, 5);
        clrFlag(0x02000480);
        return 0;
    }
    applyStep();
    if (isFlag(0x100)) {
        setWeatherArea(0, 0);
        if (gGimmickEnvSound != 0) {
            CfSoundMan::applySlotStop(1, gGimmickEnvSound, 0xa);
            gGimmickEnvSound = 0;
        }
    }
    u32 flags = mStateFlags;
    if ((flags & 0x200) && !(flags & 0x08000000) && (flags & 0x3F) != 0)
        CfGimmick::forbidSave();
    if (isFlag(0x08000000)) {
        clrFlag(0x08000000);
        mStep--;
        if (mStep < 0)
            mStep = 0;
    } else {
        mStep++;
        if (mStep > 6)
            mStep = 6;
    }
    clrFlag(0x02000480);
    return 1;
}

// Runs step 5 after nextwait, sets the save flag and starts over or goes on.
int cf::CfGimmickObject::runStep5() {
    if (mNextWait != 0) {
        CfGimmick::forbidMenu();
        if (isFlag(0x200))
            CfGimmick::forbidSave();
        if (isFlag(0x40)) {
            if (--mNextTimer <= 0)
                clrFlag(0x40);
            else
                return 0;
        } else {
            mNextTimer = (s16)mNextWait;
            setFlag(0x40);
            return 0;
        }
    }
    if (CfGimmick::isFlagSet(mRowId) == 0) {
        CFlagBuffer::updateRecord(6, mRowId, 0);
        CItemFour::createBoxContents(mRowId);
    }
    if (mRowId != 0 && !(mRectype & 0x20))
        CfGimmick::setGimmickFlag(mRowId, 1);
    applyStep();
    int result = 0;
    if (isFlag(0x1000)) {
        if (isFlag(0x08000000)) {
            clrFlag(0x08000000);
            mStep--;
            if (mStep < 0)
                mStep = 0;
        } else {
            mStep++;
            if (mStep > 6)
                mStep = 6;
        }
        result = 1;
    } else if (mCt == 1) {
        if (mVisible & 0x80)
            mStep = 2;
        else
            mStep = 0;
        if (isFlag(0x800) && mStep3EneSkip == 1)
            respawnStep3Enemies(this);
    } else {
        mStep = 6;
    }
    clrFlag(0x18600);
    return result;
}

// After the enemies of s5gimENID: starts over or ends.
int cf::CfGimmickObject::runNext() {
    if (mCt == 1) {
        if (mVisible & 0x80)
            mStep = 2;
        else
            mStep = 0;
        if (mStateFlags & 0x1000) {
            for (int i = 0; i < 3; i++) {
                u16 id = mStep5EneIds[i];
                if (id != 0)
                    CfPopManager::tryResetPoint(id);
            }
        }
        if ((mStateFlags & 0x800) && mStep3EneSkip == 1)
            respawnStep3Enemies(this);
    } else {
        mStep = 6;
    }
    mStateFlags &= ~0x80000400;
    return 0;
}
