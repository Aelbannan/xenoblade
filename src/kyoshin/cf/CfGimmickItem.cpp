#include "kyoshin/cf/CfBdat.hpp"
#include "kyoshin/cf/object/CfObjectEff.hpp"
#include "monolib/lod/CTaskLOD.hpp"
#include "kyoshin/cf/CfGimmickItem.hpp"
#include "kyoshin/cf/CItem.hpp"
#include "kyoshin/cf/CfGameManager.hpp"
#include "kyoshin/cf/CfCamEventManager.hpp"

enum {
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
    // Per-slot column names; the leading letter is rewritten for each slot
    // ('A'..'C'). Function scope matters: MWCC lets stores through a pointer
    // alias a file-scope table, but not a local static, and retail keeps both
    // name pointers live across the letter stores.
    static char* sGimmickBdatColumnNames[2] = { "A_Item", "A_Lost" };

    this->mGimmickType = GIMMICK_ITEM;

    CBdat* mgr = CBdat::getInstance();
    // Retail keeps the bdat table handle in a dedicated frame slot and
    // reloads it for every column read (its address escapes below).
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
            this->mStateFlags |= (1u << i);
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

    CfGimmick_UpdateColliderMatrix();

    this->mState = 0;
    this->mTimer = 0;
    if (this->mLod[0] != 0) {
        CTaskLOD::setLODPlaying(this->mLod[0], 0);
        CTaskLOD::setLODFrame(this->mLod[0], 0.0f);
    }

    if (CfGimmick::isFlagSet(this->mRowId) != 0 && this->mCt == 3) {
        this->mState = 5;
    }
}

cf::CfGimmickItem::~CfGimmickItem() {
    releaseEffectObj();
    this->mMarker.UnregisterSpawnedObject();
}

void cf::CfGimmickItem::CfGimmick_Update() {
    // Dispatch the current state through the 12-byte PTMF table.
    (this->*sStateFuncs[mState])();

    if (mStateFlags & kItemFlagWork) {
        if (mRectype & 1) {
            mMarker.UpdateProximity(&mPos, mMsgId,
                          5.0f, 0, 0);
        }
        mStateFlags &= ~kItemFlagWork;
    } else {
        mMarker.UnregisterSpawnedObject();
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

    mStateFlags |= 0x10;
    if (CfGimmick::checkTriggerGated((u32)mRectype, &mCollider, &mPos,
                      &mRot.x, mMarker.mObject) == 0)
        return;

    // The player must hold every item.
    int ok = 0;
    for (int i = 0; i < 3; ++i) {
        if (mItemIds[i] != 0) {
            if (CItemBlock::findItemByFamily(mItemIds[i]) == 0) {
                ok = 0;
                break;
            }
            ok = 1;
        }
    }

    if (mRectype & 1) {
        if (mSwitchSe != 0) {
            CfGimmick::playSoundAtPos(mSwitchSe, &mPos);
        }
    }

    if (ok) {
        mState = 2;
    } else {
        mState = 1;
    }
}

inline bool cf::CfGimmickItem::showMessage(u16 id) {
    if (mStateFlags & kItemFlagBusy) {
        if (CfGimmick::isMessageSystemBusy() != 0) {
            return true;
        }
        mStateFlags &= ~kItemFlagBusy;
    } else {
        CfGimmick::postGimmickName(id);
        mStateFlags |= kItemFlagBusy;
        return true;
    }
    return false;
}

// State 1: posts the message of the item and waits until it has been read.
void cf::CfGimmickItem::showFailMessage() {
    CfGimmick::setGlobalFlagC0042();
    if (mMsgId == 0 || !showMessage(mMsgId)) {
        mState = 4;
    }
}

void cf::CfGimmickItem::runEffect() {
    CfGimmick::setGlobalFlagC0042();

    // Once: LOD model, sound, effect and camera event.
    if ((mStateFlags & 8) == 0) {
        u8 fc;
        u8 lod;
        if ((lod = mLod[0]) != 0 && (fc = mCt) != 0) {
            // 1 play, 2 play backwards, 4 jump to an end, 8 not looped.
            if ((fc & 4) != 0) {
                if ((fc & 2) != 0) {
                    CTaskLOD::setLODFrame(lod, 0.0f);
                } else {
                    CTaskLOD::setLODLastFrame(lod);
                }
                CTaskLOD::setLODPlaying(lod, 0);
            } else if ((fc & 1) != 0) {
                CTaskLOD::setLODReverse(lod, 0);
                CTaskLOD::setLODPlaying(lod, 1);
            } else if ((fc & 2) != 0) {
                CTaskLOD::setLODReverse(lod, 1);
                CTaskLOD::setLODPlaying(lod, 1);
            }
            if ((fc & 8) != 0) {
                CTaskLOD::setLODLoop(lod, 0);
            } else {
                CTaskLOD::setLODLoop(lod, 1);
            }
            CTaskLOD::setLODGroup(lod, mLodSub);
        }

        mStateFlags |= 8;
        if (mFinishSe != 0) {
            CfGimmick::playSoundAtPos(mFinishSe, &mPos);
        }

        if (mEffect != 0) {
            cf::CfObjectEff* obj =
                static_cast<cf::CfObjectEff*>(cf::CfGameManager::createMapEffect(mEffect, 0));
            mEffectObj = obj;
            if (obj != 0) {
                obj->mListener = this;
            }
        }

        if (mCamId != 0) {
            CfCamEventManager::programEventCam(mCamId);
        }
    }

    // After mTime frames show the closing message, then go to state 3.
    if (mTimer < mTime) {
        mTimer++;
    } else if (mMsgId2 == 0 || !showMessage(mMsgId2)) {
        mStateFlags &= ~8;
        mTimer = 0;
        mState = 3;
    }
}

void cf::CfGimmickItem::finishUse() {
    for (int i = 0; i < 3; ++i) {
        if (mItemIds[i] != 0 && (mStateFlags & (1 << i))) {
            CItemBlock::consumeFamily(mItemIds[i], 1);
        }
    }

    if (mGetItemId != 0) {
        CItemBlock::addItem(mGetItemId, 1);
    }

    if (mCt == 3) {
        mState = 5;
    } else if (mCt == 2) {
        mState = 5;
    } else {
        mState = 4;
    }

    if (mRowId != 0) {
        CfGimmick::setGimmickFlag(mRowId, 1);
    }
}

void cf::CfGimmickItem::waitLeaveArea() {
    if ((mRectype & 1) != 0 ||
        gGimmickCheckers[mCollider.kind](
            &mCollider, &gGimmickPlayerPos, &mPos) == 0) {
        mState = 0;
    }
}

void cf::CfGimmickItem::noop() {}
