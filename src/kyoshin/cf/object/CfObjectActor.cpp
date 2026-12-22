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
#include "kyoshin/cf/CfGameManagerData.hpp"  // H3 label-owner decl (gmScene; gmGameFlags)

#include "kyoshin/cf/CfMapItemManager.hpp"  // dispatchItemLoad / testActorStatus
#include "kyoshin/cf/object/CBattleState.hpp"
#include "kyoshin/cfsys/CfObjectImpl.hpp"
#include "kyoshin/action/CActParamData.hpp"
#include "kyoshin/cf/CActParamAnimGame.hpp"

// Dead-stripped helper: retail's .sdata2 pool keeps this helper's 0.0f
// before the first surviving float literal (CBattleState_notifyEntryUpdated).
f32 CfObjectActor_PoolAnchor(f32 value) {
    return value < 0.0f ? 0.0f : value;
}

namespace cf {

CfObjectActor::CfObjectActor() : CActorParam(static_cast<CfObjectMove*>(this), NULL) {
    dispatchItemLoad(3);
    CAIAction_setOwner(this);
    mActionSrcHandle = 0;
    mActionSrcId = -1;
}

// Both bases carry a name slot (CBattleState via CActorParam, and
// CObjectParam via CfObjectMove); the override picks the object's name.
void* CfObjectActor::CObjectParam_getParamPtr() {
    return CfObjectMove::CObjectParam_getParamPtr();
}

} // namespace cf

// The vision keeps a copy of every battle actor (CVision::unk20D4): the first
// function saves the actor when the vision opens, the second restores it when
// the vision ends. Called from CVision.cpp.
void Vision_CopyEngageActor(cf::CfObjectActor* obj, cf::CVisionSlot* dst) {
    dst->mState = *obj;
    dst->mBattleState = *obj;
    dst->f_15E8 = *obj->CActorParam_UnkVirtualFunc104();
    dst->h_15EC = obj->CActorParam_getGauge();
    dst->h_15EE = obj->CActorParam_getSecondGauge();
    dst->unk15F0 = *obj->CActorParam_getArtsDataBlock();
    dst->unk1668 = *obj->CActorParam_getBattleParams();
    dst->unk16E0 = *obj->CBattleState_getEntryArray();
    dst->mHateTable = *obj->CActorParam_UnkVirtualFunc147();
    dst->w_2CC0 = obj->CObjectParam_getSelfObjectId();
    dst->w_2CC4 = obj->CActorParam_UnkVirtualFunc139();
    dst->mArtsSet = *obj->CActorParam_getArtsSetBlock();
    dst->mAttackSet = *obj->CActorParam_getAtkSetBlock();
    dst->mPos = *obj->CfObject_getPosVector();
    dst->f_3D6C = obj->CfObject_getMoveHeadAngle();
    dst->mAnimPos = obj->mTarget[0]->mVec3C0;
    obj->CAIAction_UnkVirtualFunc1(&dst->unk3F9C, &dst->unk3D8C);
    dst->w_3FC4 = obj->mTarget[0]->field374;
    dst->w_3FBC = obj->mTarget[0]->mData.mSubA.mField0C;
    dst->f_3FC0 = obj->mTarget[0]->getAttachedAnimTime();
    dst->w_47E8 = obj->CActorParam_getStagingStats()->unk4C;
    if (obj->mTarget[0]->field0C & 0x1000) {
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
    dst->block4720 = *obj->CActorParam_getStagingStats();
    memcpy(dst->items, obj->unk2A84, sizeof(dst->items));
    dst->w_47DC = obj->unk3354;
    dst->w_47E0 = obj->CfObject_getCurrentTarget()->mField18;
    dst->w_47E4 = obj->CfObject_getCurrentTarget()->mField1C;
    dst->mTension = *obj->CActorParam_getTensionGauge();
}

void Vision_CopyFxActor(cf::CfObjectActor* obj, cf::CVisionSlot* src) {
    static_cast<cf::CObjectState&>(*obj) = src->mState;
    static_cast<cf::CBattleState&>(*obj) = src->mBattleState;
    for (int i = 0; i < 0x68; i++) {
        cf::CBattleStateEntry* entry = &obj->mStatus.entries[i];
        if (entry->unk0C != 0) {
            obj->mSubObj38->dispatch204(entry->unk0C);
        }
    }
    obj->CActorParam_UnkVirtualFunc105(src->f_15E8);
    obj->CActorParam_UnkVirtualFunc53(src->h_15EC);
    obj->CActorParam_UnkVirtualFunc59(src->h_15EE);
    obj->unk1650 = src->unk15F0;
    obj->unk17E4 = src->unk1668;
    obj->CBattleState_copyStatusEntries(&src->unk16E0);
    obj->CActorParam_UnkVirtualFunc146(&src->mHateTable);
    obj->CObjectParam_signalActionEnd(src->w_2CC0);
    obj->CActorParam_UnkVirtualFunc181(src->w_2CC4);
    obj->CActorParam_copyArtsSetBlock(&src->mArtsSet);
    obj->CActorParam_copyAtkSetBlock(&src->mAttackSet);
    obj->trailer = src->unk3F9C;
    obj->CAIAction_UnkVirtualFunc2(&src->unk3F9C, &src->unk3D8C);
    *obj->CActorParam_getStagingStats() = src->block4720;
    memcpy(obj->unk2A84, src->items, sizeof(src->items));
    obj->unk3354 = src->w_47DC;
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
        *obj->CActorParam_getMoveRecord() = src->block4720;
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
            obj->mTarget[0]->field0C |= 0x1000;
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
    obj->CfObject_setMoveYaw(src->f_3D6C);
    obj->CfObject_syncModelRate(0.0f);
    obj->resetMoveSpeed();
}

namespace cf {

void CfObjectActor::CActorParam_addHate(CfObjectActor* arg, float a, float b, float c) {
    if (arg == 0) return;
    u32 selfId = field_0x74;
    if (selfId == arg->field_0x74) return;
    // Non-virtual call of the CActorParam base (retail: tail-branch).
    this->cf::CActorParam::CActorParam_addHate(arg, a, b, c);
}

void CfObjectActor::CBattleState_notifyEntryUpdated(CBattleStateEntry* arg) {
    CActorParam::CBattleState_notifyEntryUpdated(arg);
    switch (arg->unk0C) {
    case 0xE5:
        CfObject_syncModelRate(0.5f);
        break;
    case 0x10: {
        if ((unk3374 & 0x40000) != 0 && unk1634 != 0) {
            cf::CBattleStateEntry buf;
            std::memset(&buf, 0, 0x34);
            buf.unk00 = field_0x74;
            buf.unk04 = 0;
            buf.unk0C = (u16)unk1634;
            buf.unk10 = unk163C;
            buf.unk14 = (u16)unk1638;
            buf.unk16 = (u16)unk1640;
            buf.unk18 = (u16)unk1644;
            buf.unk20 = 0.0f;
            buf.unk30 = 0x10001;
            CBattleState_enterStatusEntry(&buf);
        }
        break;
    }
    default:
        break;
    }
    mSubObj38->dispatchStart(arg);
}

void CfObjectActor::CBattleState_getLinkedActorId(CBattleStateEntry* arg) {
    CActorParam::CBattleState_getLinkedActorId(arg);
    int v = arg->unk0C;
    switch (v) {
    case 0xE5:
        CfObject_syncModelRate(0.0f);
        break;
    case 0x10: {
        if ((unk3374 & 0x40000) != 0 && unk1634 != 0) {
            CBattleState_clearStatusId((int)unk1634);
        }
        break;
    }
    default:
        break;
    }
    mSubObj38->dispatchEvent(arg);
}

void CfObjectActor::CfObjectActor_clearStatusPair() {
    // Two virtual calls on the CBattleState subobject vtable (this+0x8),
    // slot +0x20 (CBattleState_clearStatusId; retail fake-Fv ABI passes
    // the status id in r4). Calling through `this` directly lets MWCC keep
    // `this` in r31 and recompute the +8 adjusted-this per call (retail
    // shape); the reinterpret_cast form CSEs this+8 into r31.
    this->CBattleState_clearStatusId(0xf);
    this->CBattleState_clearStatusId(0x10);
}

void CfObjectActor::CfObjectActor_flushStatusPair() {
    // Two calls to the CBattleState subobject vtable slot +0x20 (retail
    // passes an int through the slot; fake-Fv ABI). Same shape as
    // CfObjectActor_clearStatusPair: calling through `this` keeps this in
    // r31 and recomputes the +8 adjusted-this per call.
    this->CBattleState_clearStatusId(0xf);
    this->CBattleState_clearStatusId(0x10);
}

void CfObjectActor::CActorParam_setHp(float val) {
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
        unk17E4.field_04 = f;
        releaseVisionSlot(this, 0);
    }
}

void CfObjectActor::CActorParam_applyDamage(float value, int a, int b, int c) {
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

    c &= 0x3FFFFFFF;   // top 2 flag bits are cleared in place (retail clrlwi r31, r31, 2)
    if (f > 0.0f) {
        BtlDmg_SetField779((c & (0x80000000 | 0x200)) != 0);
        BtlDmg_SetByte778(0);
        BtlDmg_SetByte777(0);
    } else {
        BtlDmg_SetField779((c & (0x80000000 | 0x100)) != 0);
        BtlDmg_SetByte778((c & (0x80000000 | 0x400)) != 0);
        if ((c & 0x80500000) != 0) {
            BtlDmg_SetByte777(1);
        } else if ((c & 0x80A00000) != 0) {
            BtlDmg_SetByte777(2);
        } else {
            BtlDmg_SetByte777(0);
        }
    }
    if (f < 0.0f && this->CBattleState_isStatusActive(1) != 0) {
        f = 0.0f;
    }
    // Status 0x33: adjust the gauge value inside the status entry. `ep` is
    // one register reused across every status block (retail keeps the entry
    // pointers in a single callee-saved register).
    cf::CfStatusEntry* ep = 0;
    if (this->CBattleState_isStatusActive(0x33) != 0) {
        if ((c & 0x90000000) == 0) {
            ep = (cf::CfStatusEntry*)this->CBattleState_findStatusEntry(0x33);
            if (ep != 0) {
                if ((c & (0x80000000 | 0x8000)) != 0) {
                    BtlDmg_FilterNotifyDamage(field_0x74, 3, 0x10);
                    if (f > 0.0f) {
                        ep->field_0x14 = (s16)(s32)f;
                        releaseVisionSlot(this, 0);
                        return;
                    }
                    CBattleState_applyEventEntry((cf::CBattleStateEntry*)ep);
                    if (0.0f == f) return;
                } else {
                    if (f <= 0.0f) {
                        ep->field_0x14 -= -f;
                        BtlDmg_FilterNotifyDamage(field_0x74, 3, 0x10);
                        if (ep->field_0x14 <= 0) {
                            f = (float)ep->field_0x14;
                            CBattleState_applyEventEntry((cf::CBattleStateEntry*)ep);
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
    if (f > 0.0f && this->CBattleState_isStatusActive(0x120) != 0) return;
    // Round the gauge to the nearest int (half away from zero), then clamp.
    unk17E4.field_04 += f;
    unk17E4.field_04 = ml::math::round(unk17E4.field_04);
    if (unk17E4.field_04 < 1.0f) {
        unk17E4.field_04 = 0.0f;
    }
    float v = unk17E4.field_04;
    float mx = unk17E4.field_10;
    if (v < 0.0f) {
        unk17E4.field_04 = 0.0f;
    } else if (v > mx) {
        unk17E4.field_04 = mx;
    }
    BtlDmg_SetDamageType((u8)a);
    BtlDmg_SetDamageDir((u8)b);
    if (f <= 0.0f) {
        BtlDmg_NotifyDamage(field_0x74, (u32)(s32)-f);
        (*(&cf::CBattleManager::getInstance()->mChain)).AccumGaugeDelta((cf::CChainFlag*)this, -f);
    } else {
        BtlDmg_NotifyDamage(field_0x74, (u32)(s32)f);
    }
    if (f <= 0.0f) {
        // Status 0xC3: scale a ratio from the entry value.
        if (this->CBattleState_isStatusActive(0xC3) != 0) {
            ep = (cf::CfStatusEntry*)this->CBattleState_findStatusEntry(0xC3);
            if (ep != 0) {
                f = 1.0f;
                if (ep->field_0x10 != 0) {
                    f = (float)ep->field_0x10 * (this->CActorParam_getDamageScale() / 100.0f);
                }
                if (this->CActorParam_getHp() < f) {
                    this->CActorParam_setHp(f);
                }
            }
        }
        // Status 0x92: party-list length gated proc.
        if (this->CBattleState_isStatusActive(0x92) != 0) {
            if (cf::CBattleManager::getInstance()->mActorList1.size() != 0) {
                int v27b = 0;
                if (this->CBattleState_isStatusActive(0xA1) != 0) {
                    v27b = ((cf::CfStatusEntry*)this->CBattleState_findStatusEntry(0xA1))->field_0x10;
                }
                ep = (cf::CfStatusEntry*)this->CBattleState_findStatusEntry(0x92);
                if (ep != 0) {
                    if (this->CActorParam_getHp() < 1.0f) {
                        s32 val = ep->field_0x10;
                        if (ep->field_0x8 == 0x2000) val += v27b;
                        if ((c & 0xA0000000) != 0) {
                            this->CActorParam_setHp(1.0f);
                        } else if (rand() % 100 < val) {
                            this->CActorParam_setHp(1.0f);
                        }
                    }
                }
            }
        }
        // Status 0xFC: gauge drain block.
        if (this->CBattleState_isStatusActive(0xFC) != 0) {
            ep = (cf::CfStatusEntry*)this->CBattleState_findStatusEntry(0xFC);
            if (ep != 0) {
                if (this->CActorParam_getHp() < 1.0f) {
                    float g = this->CActorParam_getDamageScale();
                    f = 0.01f * ((float)ep->field_0x10 * g);
                    cf::CBattleManager::getInstance();
                    f *= calcBattleDamage(0, this, 0);
                    this->CActorParam_addHp(f);
                    CBattleState_clearStatusId(0xFC);
                    cf::CBattleManager::getInstance()->unk194.addClamped(0x32);
                }
            }
        }
        // Status 0x100: same drain block plus a decay add and flag.
        if (this->CBattleState_isStatusActive(0x100) != 0) {
            ep = (cf::CfStatusEntry*)this->CBattleState_findStatusEntry(0x100);
            if (ep != 0) {
                if (this->CActorParam_getHp() < 1.0f) {
                    float g = this->CActorParam_getDamageScale();
                    f = 0.01f * ((float)ep->field_0x10 * g);
                    cf::CBattleManager::getInstance();
                    f *= calcBattleDamage(0, this, 0);
                    this->CActorParam_addHp(f);
                    CBattleState_clearStatusId(0x100);
                    this->CActorParam_addArtsGauge(50.0f);
                    cf::CBattleManager::getInstance()->clearEventNotify(this, (u16)0x93);
                }
            }
        }
        if (this->CActorParam_getHp() < 1.0f) {
            if ((*(&cf::CBattleManager::getInstance()->mChain)).ProbeActorReady(this) != 0) {
                this->CActorParam_setHp(1.0f);
            }
        }
    }
    releaseVisionSlot(this, 0);
}

void CfObjectActor::CActorParam_addHp(float value) {
    if (value <= 0.0f) {
        this->CActorParam_applyDamage(value, 0, 0, 0);
    } else {
        this->CActorParam_applyDamage(value, 3, 0, 0);
    }
}

void CfObjectActor::CfObjectActor_takeDamageValue(float value, int arg) {
    if (value <= 0.0f) {
        this->CActorParam_applyDamage(value, 0, 0, arg);
    } else {
        this->CActorParam_applyDamage(value, 3, 0, arg);
    }
}

void CfObjectActor::CActorParam_addGauge(int delta) {
    s16 cur = unk160C;
    s16 max = unk160E;
    // Explicit (s16) truncation of the int param -> retail's extsh r0, r4
    // (an s16-typed param lets MWCC fold the sign-extension into the add).
    int sum = cur + (s16)delta;
    unk160C = (u16)sum;
    if ((s16)sum < 0) {
        unk160C = 0;
    } else if ((s16)sum > max) {
        unk160C = (u16)max;
    }
    u32* idPtr = reinterpret_cast<cf::CObjectState*>(
            reinterpret_cast<cf::CActorState*>(this)->unk4)
            ->getStateData();
    u32 id = *idPtr;
    if (testActorStatus(this, &id, 0x802) != 0) {
        // MWCC evaluates == right-to-left: retail calls 0x178 first, 0x174 second.
        if (this->CActorParam_getGauge() == this->CActorParam_getGaugeMax()) {
            int mx = this->CActorParam_getGaugeMax();
            this->CActorParam_setGauge(mx - 1);
        }
    }
}

void CfObjectActor::CActorParam_addSecondGauge(int delta) {
    s16 cur = unk1614;
    s16 max = unk1616;
    // Explicit (s16) truncation of the int param -> retail's extsh r0, r4
    // (an s16-typed param lets MWCC fold the sign-extension into the add).
    int sum = cur + (s16)delta;
    unk1614 = (u16)sum;
    if ((s16)sum < 0) {
        unk1614 = 0;
    } else if ((s16)sum > max) {
        unk1614 = (u16)max;
    }
    u32* idPtr = reinterpret_cast<cf::CObjectState*>(
            reinterpret_cast<cf::CActorState*>(this)->unk4)
            ->getStateData();
    u32 id = *idPtr;
    if (testActorStatus(this, &id, 0x802) != 0) {
        s16 cur2 = unk1614;
        s16 max2 = unk1616;
        int sum2 = cur2 + (s16)delta;
        unk1614 = (u16)sum2;
        if ((s16)sum2 < 0) {
            unk1614 = 0;
        } else if ((s16)sum2 > max2) {
            unk1614 = (u16)max2;
        }
        // MWCC evaluates == right-to-left: retail calls 0x190 first, 0x18C second.
        if (this->CActorParam_getSecondGauge() == this->CActorParam_getSecondGaugeMax()) {
            int mx = this->CActorParam_getSecondGaugeMax();
            this->CActorParam_setSecondGauge(mx - 1);
        }
    }
}

void CfObjectActor::CActorParam_UnkVirtualFunc6(int val) {
    this->cf::CActorParam::CActorParam_UnkVirtualFunc6(val);
    u32* idPtr = reinterpret_cast<cf::CObjectState*>(
            reinterpret_cast<cf::CActorState*>(this)->unk4)
            ->getStateData();
    u32 id = *idPtr;
    if (testActorStatus(this, &id, 0x1c) != 0) {
        setAnimModeArgs(0x2f, 1, -1, 1);  // +0x3E9C: CfObjectMove subobject
    }
}

void CfObjectActor::CActorParam_setScale(float v) {
    *(float*)((u8*)this + 0x15e8) = v;
    static_cast<cf::CfObject*>((cf::CfObjectMove*)((u8*)this + 0x3e9c))->CfObject_setObjScale(v);
}

float CfObjectActor::CActorParam_getScale() {
    return static_cast<cf::CfObject*>((cf::CfObjectMove*)((u8*)this + 0x3e9c))->CfObject_getObjScale();
}

float CfObjectActor::CfObject_getMoveHeadAngle() {
    return mRot.y;
}

float CfObjectActor::CfObjectActor_getAdjustedFacing() {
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

float CfObjectActor::CfObjectActor_readActionScale() {
    cf::CAttackParam* p = trailer.unk18;
    if (p == 0) return -1.0f;
    return p->unk7C;
}

int CfObjectActor::CfObjectActor_sharesMoveFlags(cf::CfObjectActor* arg) {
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
