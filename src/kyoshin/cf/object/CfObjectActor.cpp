#include "kyoshin/action/CActParamAnim.hpp"
#include "kyoshin/action/CActInput.hpp"
#include "kyoshin/cf/CVision.hpp"
#include "monolib/math/Utility.hpp"
#include "kyoshin/cf/CBattleManager.hpp"
#include "kyoshin/menu/code_8018C5FC.hpp"
#include "kyoshin/cf/chain/CChainApi.hpp"
#include "kyoshin/cf/object/CfObjectActor.hpp"
#include "kyoshin/code_802B8A3C.hpp"  // findObjectById imports
#include "kyoshin/cf/CfGameManager.hpp"  // cf::CfGameManager::isGlobalCamFlagSet (static member)
#include "kyoshin/cf/CfGameManagerData.hpp"

#include "kyoshin/cf/CfMapItemManager.hpp"  // dispatchItemLoad / testActorStatus
#include "kyoshin/cf/object/CBattleState.hpp"
#include "kyoshin/cfsys/CfObjectImpl.hpp"
#include "kyoshin/action/CActParamData.hpp"
#include "kyoshin/cf/CActParamAnimGame.hpp"

// Dead-stripped helper: retail's .sdata2 pool keeps this helper's 0.0f
// before the first surviving float literal (notifyEntryUpdated).
f32 CfObjectActor_PoolAnchor(f32 value) {
    return value < 0.0f ? 0.0f : value;
}

namespace cf {

CfObjectActor::CfObjectActor() : CActorParam(static_cast<CfObjectMove*>(this), NULL) {
    dispatchItemLoad(3);
    setOwner(this);
    mActionSrcHandle = 0;
    mActionSrcId = -1;
}

// Both bases carry a name slot (CBattleState via CActorParam, and
// CObjectParam via CfObjectMove); the override picks the object's name.
const char* CfObjectActor::CObjectParam_getObjectName() {
    return CfObjectMove::CObjectParam_getObjectName();
}

} // namespace cf

// The vision keeps a copy of every battle actor (CVision::unk20D4): the first
// function saves the actor when the vision opens, the second restores it when
// the vision ends. Called from CVision.cpp.
void Vision_CopyEngageActor(cf::CfObjectActor* obj, cf::CVisionSlot* dst) {
    dst->mState = *obj;
    dst->mBattleState = *obj;
    dst->mAttackTimer = *obj->getAttackTimer();
    dst->mDownGauge = obj->getDownGauge();
    dst->mFaintGauge = obj->getFaintGauge();
    dst->mTableStats = *obj->getTableStats();
    dst->mCurrentStats = *obj->getCurrentStats();
    dst->mStatusEntries = *obj->getEntryArray();
    dst->mHateTable = *obj->getHateTable();
    dst->mTargetId = obj->CObjectParam_getTargetId();
    dst->mLastTargetId = obj->getLastTargetId();
    dst->mArtsSet = *obj->getArtsSet2();
    dst->mAttackSet = *obj->getAttackSet2();
    dst->mPos = *obj->CfObject_getPosVector();
    dst->mHeadAngle = obj->CfObject_getMoveHeadAngle();
    dst->mAnimPos = obj->mTarget[0]->mVec3C0;
    obj->saveQueue(&dst->unk3F9C, &dst->unk3D8C);
    dst->w_3FC4 = obj->mTarget[0]->field374;
    dst->w_3FBC = obj->mTarget[0]->mData.mSubA.mField0C;
    dst->f_3FC0 = obj->mTarget[0]->getAttachedAnimTime();
    dst->w_47E8 = obj->getMoveSnapshot()->unk4C;
    if (obj->mTarget[0]->field0C.test(0x1000)) {
        dst->mGroundNormal = obj->mTarget[0]->mGroundNormal;
    } else {
        dst->mGroundNormal.set(0.0f, 0.0f, 0.0f);
    }
    dst->f_3D88 = obj->mTarget[0]->field488;
    for (int i = 0; i < 2; i++) {
        cf::CActParamAnimGame* anim = obj->getSubAnimTarget(i);
        if (anim != NULL) {
            dst->w_4800[i] = anim->mData.mSubA.mField0C;
            dst->f_4808[i] = anim->getAttachedAnimTime();
            dst->w_4810[i] = anim->field374;
        }
    }
    dst->block4720 = *obj->getMoveSnapshot();
    memcpy(dst->items, obj->mMoves, sizeof(dst->items));
    dst->w_47DC = obj->mMoveIndex;
    dst->w_47E0 = obj->CfObject_getCurrentTarget()->mField18;
    dst->w_47E4 = obj->CfObject_getCurrentTarget()->mField1C;
    dst->mTension = *obj->getTensionGauge();
}

void Vision_CopyFxActor(cf::CfObjectActor* obj, cf::CVisionSlot* src) {
    static_cast<cf::CObjectState&>(*obj) = src->mState;
    static_cast<cf::CBattleState&>(*obj) = src->mBattleState;
    for (int i = 0; i < 0x68; i++) {
        cf::CBattleStateEntry* entry = &obj->mStatus.entries[i];
        if (entry->mId != 0) {
            obj->mSubObj38->dispatch204(entry->mId);
        }
    }
    obj->setAttackTimer(src->mAttackTimer);
    obj->setDownGauge(src->mDownGauge);
    obj->setFaintGauge(src->mFaintGauge);
    obj->mTableStats = src->mTableStats;
    obj->mCurrentStats = src->mCurrentStats;
    obj->copyStatusEntries(&src->mStatusEntries);
    obj->setHateTable(&src->mHateTable);
    obj->CObjectParam_setTargetId(src->mTargetId);
    obj->setLastTargetId(src->mLastTargetId);
    obj->setArtsSet(&src->mArtsSet);
    obj->setAttackSet(&src->mAttackSet);
    obj->trailer = src->unk3F9C;
    obj->restoreQueue(&src->unk3F9C, &src->unk3D8C);
    *obj->getMoveSnapshot() = src->block4720;
    memcpy(obj->mMoves, src->items, sizeof(src->items));
    obj->mMoveIndex = src->w_47DC;
    obj->CfObject_getCurrentTarget()->mField18 = src->w_47E0;
    obj->CfObject_getCurrentTarget()->mField1C = src->w_47E4;
    obj->mTension = src->mTension;
    obj->mTarget[0]->setAnimCount(src->w_3FC4);
    if (src->w_3FBC == 6) {
        obj->mTarget[0]->setBlendGate(1);
    }
    obj->CfObject_setMoveTargetVec(&src->mPos);
    obj->mTarget[0]->field488 = src->f_3D88;
    if (obj->mTarget[0]->field4C0 != 0) {
        obj->mTarget[0]->clrAnimEff();
        *obj->getSelectedMove() = src->block4720;
    }
    if (src->w_3FBC == 0x1B) {
        obj->setAnimModeArgs(1, 1, -1, 1);
    } else if (src->w_3FBC == 2) {
        if (obj->unk64 & 2) {
            if (obj->unk8C_3 == 2) {
                if (obj->mTarget[0]->field374 == 12) {
                    obj->mTarget[0]->setAnimCount(11);
                }
            } else if (obj->unk8C_3 == 5) {
                if (12 <= obj->mTarget[0]->field374 && obj->mTarget[0]->field374 <= 14) {
                    obj->mTarget[0]->setAnimCount(11);
                }
            }
        }
        obj->setAnimModeArgs(src->w_3FBC, 1, src->w_47E8, 1);
    } else {
        obj->setAnimModeArgs(src->w_3FBC, 1, -1, 1);
    }
    obj->mTarget[0]->setAttachRate(src->f_3FC0);
    setAnimPosVec(obj->mTarget[0], &src->mAnimPos);
    if (src->w_3FBC == 6) {
        if (src->mGroundNormal.x || src->mGroundNormal.y || src->mGroundNormal.z) {
            obj->mTarget[0]->field0C.set(0x1000);
            obj->mTarget[0]->mGroundNormal = src->mGroundNormal;
        }
    }
    for (int i = 0; i < 2; i++) {
        cf::CActParamAnimGame* anim = obj->getSubAnimTarget(i);
        if (anim != NULL) {
            anim->setAttachRate(src->f_4808[i]);
        }
    }
    if (src->w_3FC4 == 0) {
        obj->mSubObj38->actParamNop0(NULL, 1, 0);
        obj->mSubObj38->actParamNop0(NULL, 1, 1);
    }
    obj->CfObject_setMoveTargetVec(&src->mPos);
    obj->CfObject_setMoveYaw(src->mHeadAngle);
    obj->CfObject_syncModelRate(0.0f);
    obj->resetMoveSpeed();
}

namespace cf {

void CfObjectActor::addHate(CfObjectActor* arg, float a, float b, float c) {
    if (arg == 0) return;
    u32 selfId = mObjectId;
    if (selfId == arg->mObjectId) return;
    // Non-virtual call of the CActorParam base (retail: tail-branch).
    this->cf::CActorParam::addHate(arg, a, b, c);
}

void CfObjectActor::notifyEntryUpdated(CBattleStateEntry* arg) {
    CActorParam::notifyEntryUpdated(arg);
    switch (arg->mId) {
    case 0xE5:
        CfObject_syncModelRate(0.5f);
        break;
    case 0x10: {
        if ((mActorFlags & 0x40000) != 0 && mSpikeElem != 0) {
            cf::CBattleStateEntry buf;
            std::memset(&buf, 0, 0x34);
            buf.mGiverId = mObjectId;
            buf.mSourceKey = 0;
            buf.mId = (u16)mSpikeElem;
            buf.mValue = mSpikeDmg;
            buf.mValue2 = (u16)mSpikeRange;
            buf.mValue3 = (u16)mSpikeState;
            buf.mMaxValue = (u16)mSpikeStateVal;
            buf.mTimeLeft = 0.0f;
            buf.mFlags = 0x10001;
            enterStatusEntry(&buf);
        }
        break;
    }
    default:
        break;
    }
    mSubObj38->dispatchStart(arg);
}

void CfObjectActor::notifyEntryRemoved(CBattleStateEntry* arg) {
    CActorParam::notifyEntryRemoved(arg);
    int v = arg->mId;
    switch (v) {
    case 0xE5:
        CfObject_syncModelRate(0.0f);
        break;
    case 0x10: {
        if ((mActorFlags & 0x40000) != 0 && mSpikeElem != 0) {
            clearStatusId((int)mSpikeElem);
        }
        break;
    }
    default:
        break;
    }
    mSubObj38->dispatchEvent(arg);
}

void CfObjectActor::clearStatusPair() {
    // Two virtual calls on the CBattleState subobject vtable (this+0x8),
    // slot +0x20 (clearStatusId; retail fake-Fv ABI passes
    // the status id in r4). Calling through `this` directly lets MWCC keep
    // `this` in r31 and recompute the +8 adjusted-this per call (retail
    // shape); the reinterpret_cast form CSEs this+8 into r31.
    this->clearStatusId(0xf);
    this->clearStatusId(0x10);
}

void CfObjectActor::flushStatusPair() {
    // Two calls to the CBattleState subobject vtable slot +0x20 (retail
    // passes an int through the slot; fake-Fv ABI). Same shape as
    // clearStatusPair: calling through `this` keeps this in
    // r31 and recomputes the +8 adjusted-this per call.
    this->clearStatusId(0xf);
    this->clearStatusId(0x10);
}

void CfObjectActor::setHp(float val) {
    // The direct cast makes MWCC synthesize the shared 2^52 magic double;
    // the decomp pools an @N entry of the same value at the same reloc site
    // (name-only drift - accepted, cf. getAdjustedFacing).
    float f = (float)(int)val;
    if ((gmGameFlags & 0x10000000) == 0 && (gmPauseFlags & 0x800) == 0) {
        if (f < 1.0f) {
            if ((*(&cf::CBattleManager::getInstance()->mChain)).ProbeActorReady(this) != 0) {
                f = 1.0f;
            }
        }
        mCurrentStats.hp = f;
        releaseVisionSlot(this, 0);
    }
}

void CfObjectActor::applyDamage(float value, DamageType type, int dir, int flags) {
    float f = (float)(int)value;   // f31: rounded gauge delta
    if ((gmGameFlags & 0x10000000) != 0) return;
    if ((gmPauseFlags & 0x800) != 0) return;
    int v27 = 0;
    if (cf::CfGameManager::getInstance()->isGlobalCamFlagSet(0x04000000) != 0) {
        if (cf::CBattleManager::isVisionState(&cf::CVision::openVisionPairEngage)) {
            v27 = 1;
        }
    }
    if (v27 != 0) return;

    flags &= 0x3FFFFFFF;   // top 2 flag bits are cleared in place (retail clrlwi r31, r31, 2)
    if (f > 0.0f) {
        BtlDmg_SetField779((flags & (0x80000000 | 0x200)) != 0);
        BtlDmg_SetByte778(0);
        BtlDmg_SetByte777(0);
    } else {
        BtlDmg_SetField779((flags & (0x80000000 | 0x100)) != 0);
        BtlDmg_SetByte778((flags & (0x80000000 | 0x400)) != 0);
        if ((flags & 0x80500000) != 0) {
            BtlDmg_SetByte777(1);
        } else if ((flags & 0x80A00000) != 0) {
            BtlDmg_SetByte777(2);
        } else {
            BtlDmg_SetByte777(0);
        }
    }
    if (f < 0.0f && this->isStatusActive(1) != 0) {
        f = 0.0f;
    }
    // Status 0x33: adjust the gauge value inside the status entry. `ep` is
    // one register reused across every status block (retail keeps the entry
    // pointers in a single callee-saved register).
    cf::CBattleStateEntry* ep = 0;
    if (this->isStatusActive(0x33) != 0) {
        if ((flags & 0x90000000) == 0) {
            ep = this->findStatusEntry(0x33);
            if (ep != 0) {
                if ((flags & (0x80000000 | 0x8000)) != 0) {
                    BtlDmg_FilterNotifyDamage(mObjectId, 3, 0x10);
                    if (f > 0.0f) {
                        ep->mValue2 = (s16)(s32)f;
                        releaseVisionSlot(this, 0);
                        return;
                    }
                    removeStatusEntry(ep);
                    if (0.0f == f) return;
                } else {
                    if (f <= 0.0f) {
                        ep->mValue2 -= -f;
                        BtlDmg_FilterNotifyDamage(mObjectId, 3, 0x10);
                        if (ep->mValue2 <= 0) {
                            f = (float)ep->mValue2;
                            removeStatusEntry(ep);
                            if (0.0f == f) return;
                        } else {
                            releaseVisionSlot(this, 0);
                            return;
                        }
                    }
                }
            }
        }
    }
    if (f > 0.0f && this->isStatusActive(0x120) != 0) return;
    // Round the gauge to the nearest int (half away from zero), then clamp.
    mCurrentStats.hp += f;
    mCurrentStats.hp = ml::math::round(mCurrentStats.hp);
    if (mCurrentStats.hp < 1.0f) {
        mCurrentStats.hp = 0.0f;
    }
    float v = mCurrentStats.hp;
    float mx = mCurrentStats.maxHp;
    if (v < 0.0f) {
        mCurrentStats.hp = 0.0f;
    } else if (v > mx) {
        mCurrentStats.hp = mx;
    }
    BtlDmg_SetDamageType(type);
    BtlDmg_SetDamageDir(dir);
    if (f <= 0.0f) {
        BtlDmg_NotifyDamage(mObjectId, (u32)(s32)-f);
        (*(&cf::CBattleManager::getInstance()->mChain)).AccumGaugeDelta((cf::CChainFlag*)this, -f);
    } else {
        BtlDmg_NotifyDamage(mObjectId, (u32)(s32)f);
    }
    if (f <= 0.0f) {
        // Status 0xC3: scale a ratio from the entry value.
        if (this->isStatusActive(0xC3) != 0) {
            ep = this->findStatusEntry(0xC3);
            if (ep != 0) {
                f = 1.0f;
                if (ep->mValue != 0) {
                    f = (float)ep->mValue * (this->getMaxHp() / 100.0f);
                }
                if (this->getHp() < f) {
                    this->setHp(f);
                }
            }
        }
        // Status 0x92: party-list length gated proc.
        if (this->isStatusActive(0x92) != 0) {
            if (cf::CBattleManager::getInstance()->mActorList1.size() != 0) {
                int v27b = 0;
                if (this->isStatusActive(0xA1) != 0) {
                    v27b = this->findStatusEntry(0xA1)->mValue;
                }
                ep = this->findStatusEntry(0x92);
                if (ep != 0) {
                    if (this->getHp() < 1.0f) {
                        s32 val = ep->mValue;
                        if (ep->mSource == 0x2000) val += v27b;
                        if ((flags & 0xA0000000) != 0) {
                            this->setHp(1.0f);
                        } else if (rand() % 100 < val) {
                            this->setHp(1.0f);
                        }
                    }
                }
            }
        }
        // Status 0xFC: gauge drain block.
        if (this->isStatusActive(0xFC) != 0) {
            ep = this->findStatusEntry(0xFC);
            if (ep != 0) {
                if (this->getHp() < 1.0f) {
                    float g = this->getMaxHp();
                    f = 0.01f * ((float)ep->mValue * g);
                    f *= cf::CBattleManager::getInstance()->calcBattleDamage(0, this, 0);
                    this->addHp(f);
                    clearStatusId(0xFC);
                    cf::CBattleManager::getInstance()->unk194.addClamped(0x32);
                }
            }
        }
        // Status 0x100: same drain block plus a decay add and flag.
        if (this->isStatusActive(0x100) != 0) {
            ep = this->findStatusEntry(0x100);
            if (ep != 0) {
                if (this->getHp() < 1.0f) {
                    float g = this->getMaxHp();
                    f = 0.01f * ((float)ep->mValue * g);
                    f *= cf::CBattleManager::getInstance()->calcBattleDamage(0, this, 0);
                    this->addHp(f);
                    clearStatusId(0x100);
                    this->addTp(50.0f);
                    cf::CBattleManager::getInstance()->clearEventNotify(this, (u16)0x93);
                }
            }
        }
        if (this->getHp() < 1.0f) {
            if ((*(&cf::CBattleManager::getInstance()->mChain)).ProbeActorReady(this) != 0) {
                this->setHp(1.0f);
            }
        }
    }
    releaseVisionSlot(this, 0);
}

void CfObjectActor::addHp(float value) {
    if (value <= 0.0f) {
        this->applyDamage(value, DAMAGE_TYPE_HIT, 0, 0);
    } else {
        this->applyDamage(value, DAMAGE_TYPE_RECOVERY, 0, 0);
    }
}

void CfObjectActor::takeDamageValue(float value, int arg) {
    if (value <= 0.0f) {
        this->applyDamage(value, DAMAGE_TYPE_HIT, 0, arg);
    } else {
        this->applyDamage(value, DAMAGE_TYPE_RECOVERY, 0, arg);
    }
}

void CfObjectActor::addDownGauge(int delta) {
    s16 cur = mDownGauge;
    s16 max = mDownGaugeMax;
    // Explicit (s16) truncation of the int param -> retail's extsh r0, r4
    // (an s16-typed param lets MWCC fold the sign-extension into the add).
    int sum = cur + (s16)delta;
    mDownGauge = (u16)sum;
    if ((s16)sum < 0) {
        mDownGauge = 0;
    } else if ((s16)sum > max) {
        mDownGauge = (u16)max;
    }
    u32* idPtr = this->mObjectState->getStateData();
    u32 id = *idPtr;
    if (testActorStatus(this, &id, 0x802) != 0) {
        // MWCC evaluates == right-to-left: retail calls 0x178 first, 0x174 second.
        if (this->getDownGauge() == this->getDownGaugeMax()) {
            int mx = this->getDownGaugeMax();
            this->setDownGauge(mx - 1);
        }
    }
}

void CfObjectActor::addFaintGauge(int delta) {
    s16 cur = mFaintGauge;
    s16 max = mFaintGaugeMax;
    // Explicit (s16) truncation of the int param -> retail's extsh r0, r4
    // (an s16-typed param lets MWCC fold the sign-extension into the add).
    int sum = cur + (s16)delta;
    mFaintGauge = (u16)sum;
    if ((s16)sum < 0) {
        mFaintGauge = 0;
    } else if ((s16)sum > max) {
        mFaintGauge = (u16)max;
    }
    u32* idPtr = this->mObjectState->getStateData();
    u32 id = *idPtr;
    if (testActorStatus(this, &id, 0x802) != 0) {
        s16 cur2 = mFaintGauge;
        s16 max2 = mFaintGaugeMax;
        int sum2 = cur2 + (s16)delta;
        mFaintGauge = (u16)sum2;
        if ((s16)sum2 < 0) {
            mFaintGauge = 0;
        } else if ((s16)sum2 > max2) {
            mFaintGauge = (u16)max2;
        }
        // MWCC evaluates == right-to-left: retail calls 0x190 first, 0x18C second.
        if (this->getFaintGauge() == this->getFaintGaugeMax()) {
            int mx = this->getFaintGaugeMax();
            this->setFaintGauge(mx - 1);
        }
    }
}

void CfObjectActor::revive(int val) {
    this->cf::CActorParam::revive(val);
    u32* idPtr = this->mObjectState->getStateData();
    u32 id = *idPtr;
    if (testActorStatus(this, &id, 0x1c) != 0) {
        setAnimModeArgs(0x2f, 1, -1, 1);  // +0x3E9C: CfObjectMove subobject
    }
}

void CfObjectActor::setScale(float v) {
    mScale = v;
    CfObject_setObjScale(v);
}

float CfObjectActor::getScale() {
    return CfObject_getObjScale();
}

float CfObjectActor::CfObject_getMoveHeadAngle() {
    return mRot.y;
}

float CfObjectActor::getAdjustedFacing() {
    // Base height at 0x3EE8; if the move target (0x3F60) is set, add the
    // signed short value the CActParamData helper returns (s16 -> float via
    // MWCC's 2^52 double-trick, which emits the retail fsubs sequence).
    CActParamAnim* p = mTarget[0];
    if (p != 0) {
        float base = mRot.y;
        return base + (float)(s16)p->mData.getParamSelS16(0);
    }
    return mRot.y;
}

float CfObjectActor::readActionScale() {
    cf::CAttackParam* p = trailer.unk18;
    if (p == 0) return -1.0f;
    return p->unk7C;
}

int CfObjectActor::sharesMoveFlags(cf::CfObjectActor* arg) {
    if (arg == 0) return 0;
    if (arg == this) return 0;
    u32 selfFlags = unk64;
    if ((selfFlags & 2) != 0 && (arg->unk64 & 2) != 0) return 1;
    if ((selfFlags & 4) != 0 && (arg->unk64 & 4) != 0) return 1;
    return 0;
}

void CfObjectActor::CfObject_pushRefreshValue(float value) {
    // Forward to the CfObjectMove base, then re-dispatch on the actor behind
    // the action-source handle when its +0x64 flags select it.
    CfObjectMove::CfObject_pushRefreshValue(value);
    u32 p = mActionSrcHandle;
    if (p != 0) {
        cf::CfObjectMove* src = static_cast<cf::CfObjectMove*>(findObjectById(p));
        // Merged condition: both false paths share one zeroing block. The
        // true arm is the null-guarded static_cast downcast (retail re-checks
        // src before the guarded subi 16028; CfObjectMove sits at +0x3E9C).
        // The re-dispatch is VIRTUAL through slot +0x5C4 (retail bcctrl with
        // f1 carried through); a direct call lets MWCC auto-inline and
        // duplicate the body.
        cf::CfObjectActor* actor;
        if (src != 0 &&
            ((src->unk64 & 2) != 0 ||
             (src->unk64 & 4) != 0)) {
            actor = static_cast<cf::CfObjectActor*>(src);
        } else {
            actor = 0;
        }
        if (actor != 0) {
            actor->CfObject_pushRefreshValue(value);
        }
    }
}

void CfObjectActor::CfObjectMove_setTargetC4Arg(u32 id) {
    if (mTarget[0] != 0) {
        mTarget[0]->field37C = id;
    }
    mActionSrcId = id;
}

} // namespace cf
