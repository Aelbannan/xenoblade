#include "kyoshin/cf/CfBdat.hpp"
#include "kyoshin/cf/object/CfObjectEff.hpp"
#include "monolib/lod/CTaskLOD.hpp"
#include "kyoshin/cf/CfGimmickItem.hpp"
#include "kyoshin/cf/CItem.hpp"
#include "kyoshin/cf/CfGameManager.hpp"
#include "kyoshin/cf/CfCamEventManager.hpp"

// Bits of mStateFlags. name-guess
enum {
    kItemFlagLoseA = 0x1,   // A_Lost: the item is used up; the next two bits stand for B and C
    kItemFlagEffect = 0x8,  // the effect has started
    kItemFlagWork = 0x10,   // the conditions hold: show the marker
    kItemFlagBusy = 0x20,   // a message of this item is on screen
};

// Indexed by the current state (mState).
cf::CfGimmickItem::StateFunc cf::CfGimmickItem::sStateFuncs[6] = {
    &cf::CfGimmickItem::waitUse,
    &cf::CfGimmickItem::showFailMessage,
    &cf::CfGimmickItem::runEffect,
    &cf::CfGimmickItem::finishUse,
    &cf::CfGimmickItem::waitLeaveArea,
    &cf::CfGimmickItem::noop,
};

cf::CfGimmickItem::CfGimmickItem(int rowId) {
    // Column names, the first letter is replaced for each slot ('A' to 'C'). A static of the function: a table at file
    // scope is read again after each write.
    static char* sGimmickBdatColumnNames[2] = { "A_Item", "A_Lost" };

    this->mGimmickType = GIMMICK_ITEM;

    CBdat* mgr = CBdat::getInstance();
    // The handle is read again for every column, its address is passed on below.
    BdatHeader* bdat = ::cf::CfBdat::spCurItemGmFileData;
    this->mRowId = rowId;

    // Area position / extents (collider view) / rotation.
    LoadBdatAreaPos(&this->mPos.x, mgr, &bdat);
    LoadBdatAreaExtents(&this->mCollider, mgr, &bdat);
    LoadBdatAreaRotation(&this->mRot.x, mgr, &bdat);

    this->mRectype = getBdatStringColumnValue(bdat, "rectype", rowId).b;
    for (int i = 0; i < 3; ++i) {
        sGimmickBdatColumnNames[0][0] = sGimmickBdatColumnNames[1][0] = 'A' + i;
        this->mItemIds[i] = getBdatStringColumnValue(bdat, sGimmickBdatColumnNames[0], rowId).h;
        if (getBdatStringColumnValue(bdat, sGimmickBdatColumnNames[1], rowId).b != 0) {
            this->mStateFlags |= kItemFlagLoseA << i;
        }
    }

    this->mGetItemId = getBdatStringColumnValue(bdat, "geItem", rowId).h;
    this->mMsgId = getBdatStringColumnValue(bdat, "MSG1", rowId).h;
    this->mMsgId2 = getBdatStringColumnValue(bdat, "MSG2", rowId).h;
    this->mTime = getBdatStringColumnValue(bdat, "time", rowId).b;
    this->mLod[0] = getBdatStringColumnValue(bdat, "LODObj", rowId).b;
    this->mLodSub = getBdatStringColumnValue(bdat, "LODSub", rowId).b;
    this->mLodType = getBdatStringColumnValue(bdat, "LODType", rowId).b;
    this->mEffect = getBdatStringColumnValue(bdat, "EFF", rowId).b;
    this->mCamId = getBdatStringColumnValue(bdat, "camID", rowId).h;
    this->mSwitchSe = getBdatStringColumnValue(bdat, "swtSE", rowId).h;
    this->mFinishSe = getBdatStringColumnValue(bdat, "finSE", rowId).h;
    this->mCt = getBdatStringColumnValue(bdat, "ct", rowId).b;
    this->mStoryMin = getBdatStringColumnValue(bdat, gGimmickBdatColumns[13], rowId).h;
    this->mStoryMax = getBdatStringColumnValue(bdat, gGimmickBdatColumns[14], rowId).h;
    this->mQuestId = getBdatStringColumnValue(bdat, gGimmickBdatColumns[15], rowId).h;
    this->mQuestMax = getBdatStringColumnValue(bdat, "quest_Max", rowId).b;
    this->mQuestMin = getBdatStringColumnValue(bdat, "quest_Min", rowId).b;

    updateColliderMatrix();

    this->mState = STATE_WAIT_USE;
    this->mTimer = 0;
    if (this->mLod[0] != 0) {
        CTaskLOD::setLODPlaying(this->mLod[0], 0);
        CTaskLOD::setLODFrame(this->mLod[0], 0.0f);
    }

    if (CfGimmick::isFlagSet(this->mRowId) && this->mCt == 3) {
        this->mState = STATE_DONE;
    }
}

cf::CfGimmickItem::~CfGimmickItem() {
    releaseEffectObj();
    this->mMarker.remove();
}

void cf::CfGimmickItem::update() {
    (this->*sStateFuncs[mState])();

    if (mStateFlags & kItemFlagWork) {
        if (mRectype & RECT_TOUCH) {
            mMarker.updateNearPlayer(&mPos, mMsgId,
                          5.0f, 0, 0);
        }
        mStateFlags &= ~kItemFlagWork;
    } else {
        mMarker.remove();
    }
}

void cf::CfGimmickItem::waitUse() {
    if (mStoryMin != 0 || mStoryMax != 0) {
        u32 seq = cf::CfGameManager::getStoryProgress();
        if (mStoryMin > seq || seq > mStoryMax)
            return;
    }

    if (mQuestId != 0) {
        int count = (int)cf::CfGameManager::getQuestProgress(mQuestId);
        if (mQuestMin > count || mQuestMax < count)
            return;
    }

    mStateFlags |= kItemFlagWork;
    if (CfGimmick::checkTriggerGated((u32)mRectype, &mCollider, &mPos,
                      &mRot.x, mMarker.mObject) == 0)
        return;

    // The player must hold every item.
    int ok = 0;
    for (int i = 0; i < 3; ++i) {
        if (mItemIds[i] != 0) {
            if (CItemBlock::findItem(mItemIds[i]) == nullptr) {
                ok = 0;
                break;
            }
            ok = 1;
        }
    }

    if (mRectype & RECT_TOUCH) {
        if (mSwitchSe != 0) {
            CfGimmick::playSoundAtPos(mSwitchSe, &mPos);
        }
    }

    if (ok) {
        mState = STATE_RUN_EFFECT;
    } else {
        mState = STATE_SHOW_FAIL_MESSAGE;
    }
}

inline bool cf::CfGimmickItem::showMessage(u16 id) {
    if (mStateFlags & kItemFlagBusy) {
        if (CfGimmick::isMessageSystemBusy()) {
            return true;
        }
        mStateFlags &= ~kItemFlagBusy;
    } else {
        CfGimmick::postName(id);
        mStateFlags |= kItemFlagBusy;
        return true;
    }
    return false;
}

// State 1: an item is missing. Posts MSG1 and waits until it has been read.
void cf::CfGimmickItem::showFailMessage() {
    CfGimmick::freezeActors();
    if (mMsgId == 0 || !showMessage(mMsgId)) {
        mState = STATE_WAIT_LEAVE_AREA;
    }
}

void cf::CfGimmickItem::runEffect() {
    CfGimmick::freezeActors();

    // Once: LOD model, sound, effect and camera event.
    if ((mStateFlags & kItemFlagEffect) == 0) {
        u8 ct;
        u8 lod;
        if ((lod = mLod[0]) != 0 && (ct = mCt) != 0) {
            if ((ct & LOD_JUMP) != 0) {
                if ((ct & LOD_PLAY_BACK) != 0) {
                    CTaskLOD::setLODFrame(lod, 0.0f);
                } else {
                    CTaskLOD::setLODLastFrame(lod);
                }
                CTaskLOD::setLODPlaying(lod, 0);
            } else if ((ct & LOD_PLAY) != 0) {
                CTaskLOD::setLODReverse(lod, 0);
                CTaskLOD::setLODPlaying(lod, 1);
            } else if ((ct & LOD_PLAY_BACK) != 0) {
                CTaskLOD::setLODReverse(lod, 1);
                CTaskLOD::setLODPlaying(lod, 1);
            }
            if ((ct & LOD_NO_LOOP) != 0) {
                CTaskLOD::setLODLoop(lod, 0);
            } else {
                CTaskLOD::setLODLoop(lod, 1);
            }
            CTaskLOD::setLODGroup(lod, mLodSub);
        }

        mStateFlags |= kItemFlagEffect;
        if (mFinishSe != 0) {
            CfGimmick::playSoundAtPos(mFinishSe, &mPos);
        }

        if (mEffect != 0) {
            cf::CfObjectEff* obj =
                static_cast<cf::CfObjectEff*>(cf::CfGameManager::createMapEffect(mEffect, 0));
            mEffectObj = obj;
            if (obj != nullptr) {
                obj->mListener = this;
            }
        }

        if (mCamId != 0) {
            CfCamEventManager::playGimmickCam(mCamId);
        }
    }

    // After mTime frames show the closing message, then go to state 3.
    if (mTimer < mTime) {
        mTimer++;
    } else if (mMsgId2 == 0 || !showMessage(mMsgId2)) {
        mStateFlags &= ~kItemFlagEffect;
        mTimer = 0;
        mState = STATE_FINISH_USE;
    }
}

void cf::CfGimmickItem::finishUse() {
    for (int i = 0; i < 3; ++i) {
        if (mItemIds[i] != 0 && (mStateFlags & (kItemFlagLoseA << i))) {
            CItemBlock::removeItem(mItemIds[i], 1);
        }
    }

    if (mGetItemId != 0) {
        CItemBlock::addItem(mGetItemId, 1);
    }

    if (mCt == 3) {
        mState = STATE_DONE;
    } else if (mCt == 2) {
        mState = STATE_DONE;
    } else {
        mState = STATE_WAIT_LEAVE_AREA;
    }

    if (mRowId != 0) {
        CfGimmick::setFlag(mRowId, 1);
    }
}

void cf::CfGimmickItem::waitLeaveArea() {
    if ((mRectype & RECT_TOUCH) != 0 ||
        gGimmickCheckers[mCollider.kind](
            &mCollider, &gGimmickPlayerPos, &mPos) == 0) {
        mState = STATE_WAIT_USE;
    }
}

void cf::CfGimmickItem::noop() {}
