// Auto-scaffolded catalog TU for kyoshin/action/CActParamData
// Replace stubs with high-level C/C++ during decomp.

// updateBattleManager has a single shared decl on kyoshin/cf/CBattleManager.hpp;
// CfGameManager.hpp carries no local copy.
#include "kyoshin/harness_catalog.hpp"
#include "kyoshin/action/CActParamData.hpp"
#include "kyoshin/cf/IActParamEvent.hpp"
#include "kyoshin/action/CActParamAnim.hpp"

#include "libs/monolib/src/scn/CScnItemAnim.hpp"
#include "libs/monolib/src/scn/CScnItemModel.hpp"
#include "monolib/util/FixStr.hpp"
#include <stdarg.h>
#include <string.h>

// name-guess: runtime-populated dispatch tables written by
// CActParamData::initParamStatics.  Declaration order is the retail order:
// sActParamTbl19 (0x805705F0, 0x198) then sActParamTbl1 (0x80570788, 0xA8);
// their 101/42 entries are the function relocations in the retail initializer.
ActParamTbl19Fn sActParamTbl19[0x66];
ActParamTbl1Fn sActParamTbl1[0x2A];

// Stream-reset entry: one canonical C-linkage declaration in
// kyoshin/action/CActParamData.hpp (no TU-local duplicate).

// ============================================================
// Constructor
// ============================================================
CActParamData::CActParamData() {
    this->_pad215 = 0;
    initActParamData(0, 0, 0, 0);
}

// ============================================================
// Destructor
// ============================================================
CActParamData::~CActParamData() {}

// Real owner is CActParamAnim (compiler-emitted __vt__13CActParamAnim). These
// wrappers dispatch through its real virtuals.

void actAnimVt40(CActParamAnim* anim, u32 a);
void actAnimVt38(CActParamAnim* anim, u32 a);
void actAnimVt3C(CActParamAnim* anim, u32 a);
void actAnimVt44(CActParamAnim* anim, u32 a);
void actAnimVt48(CActParamAnim* anim, u32 a);
void actAnimVt4C(CActParamAnim* anim, u32 a);
void actAnimVt50(CActParamAnim* anim, u32 a);
void actAnimVt58(CActParamAnim* anim, u32 a);
void actAnimVt20(CActParamAnim* anim, u32 a);
void actAnimVt24(CActParamAnim* anim, u32 a);
void actAnimVt28(CActParamAnim* anim, u32 a);
void actAnimVt2C(CActParamAnim* anim, u32 a);
void actAnimVt5C(CActParamAnim* anim, u32 a, s32 b);
void actAnimVt60(CActParamAnim* anim, u32 a, s32 b);
void actAnimVt64(CActParamAnim* anim, u32 a);
void actAnimVt68(CActParamAnim* anim, u32 a);
void actAnimVt6C(CActParamAnim* anim, u32 a);
void actAnimVt70(CActParamAnim* anim, u32 a);
void actAnimVt74(CActParamAnim* anim, u32 a);
void actAnimVt78(CActParamAnim* anim, u32 a);
void actAnimVt9C(CActParamAnim* anim, u32 a, s32 b);
void callAnimFrame(CActParamAnim* anim, u32 a);
void callAnimTrans(CActParamAnim* anim, u32 a);
void callAnimEffect(CActParamAnim* anim, u32 a);
void actAnimVtC8(CActParamAnim* anim, u32 a);
void actAnimVtCC(CActParamAnim* anim, u32 a);
void callAnimChain(CActParamAnim* anim, u32 a);
void callAnimLoop(CActParamAnim* anim, u32 a);
void callAnimMotion(CActParamAnim* anim, u32 a);
void callAnimBlend(CActParamAnim* anim);
void callAnimBlendW(CActParamAnim* anim, u32 a, u32 b);
void actAnimSlot01(CActParamAnim* anim, u32 a);
void actAnimSlot02(CActParamAnim* anim, u32 a);
void actAnimSlot32(CActParamAnim* anim, u32 a);
void actAnimSlot33(CActParamAnim* anim, u32 a);
void actAnimSlot34(CActParamAnim* anim, u32 a);
void actAnimSlot35(CActParamAnim* anim, u32 a);
void actAnimSlot36(CActParamAnim* anim, u32 a);
void actAnimSlot37(CActParamAnim* anim, u32 a);
void actAnimSlot38(CActParamAnim* anim, u32 a);
void actAnimSlot39(CActParamAnim* anim, u32 a);
void actAnimSlot40(CActParamAnim* anim, u32 a);
void actAnimSlot41(CActParamAnim* anim, u32 a);
void actAnimSlot42(CActParamAnim* anim, u32 a);
void actAnimSlot43(CActParamAnim* anim, u32 a);
void actAnimSlot44(CActParamAnim* anim, u32 a);
void actAnimSlot45(CActParamAnim* anim, u32 a);
void actAnimSlot46(CActParamAnim* anim, u32 a);
void actAnimSlot47(CActParamAnim* anim, u32 a);
void callAnimMode0(CActParamAnim* anim, u32 a);
void callAnimMode1(CActParamAnim* anim, u32 a);
void callAnimMode2(CActParamAnim* anim, u32 a);
void callAnimScale0(CActParamAnim* anim, u32 a);
void callAnimScale1(CActParamAnim* anim, u32 a);
void callAnimScale2(CActParamAnim* anim, u32 a);
void callAnimScale3(CActParamAnim* anim, u32 a);
void callAnimRot0(CActParamAnim* anim, u32 a);
void callAnimRot1(CActParamAnim* anim, u32 a);
void callAnimUpdate0(CActParamAnim* anim, u32 a);
void callAnimUpdate1(CActParamAnim* anim, u32 a);


void actAnimVt40(CActParamAnim* anim, u32 a) { anim->fireSpeedOkGt(a); }
void actAnimVt38(CActParamAnim* anim, u32 a) { anim->startUnfinishedAnim(a); }
void actAnimVt3C(CActParamAnim* anim, u32 a) { anim->startFinishedAnim(a); }
void actAnimVt44(CActParamAnim* anim, u32 a) { anim->fireAnimParam(a); }
void actAnimVt48(CActParamAnim* anim, u32 a) { anim->isActionReady(a); }
void actAnimVt4C(CActParamAnim* anim, u32 a) { anim->startOwnerFlag8Anim(a); }
void actAnimVt50(CActParamAnim* anim, u32 a) { anim->startOwnerFlag2Anim(a); }
void actAnimVt58(CActParamAnim* anim, u32 a) { anim->stepAnimState(a); }
void actAnimVt20(CActParamAnim* anim, u32 a) { anim->startFlag2000Anim(a); }
void actAnimVt24(CActParamAnim* anim, u32 a) { anim->startFlag0800Anim(a); }
void actAnimVt28(CActParamAnim* anim, u32 a) { anim->startFlag0400Anim(a); }
void actAnimVt2C(CActParamAnim* anim, u32 a) { anim->startFlag1000Anim(a); }
void actAnimVt5C(CActParamAnim* anim, u32 a, s32 b) { anim->fireCountGate(a, b); }
void actAnimVt60(CActParamAnim* anim, u32 a, s32 b) { anim->fireWord378Gt(a, b); }
void actAnimVt64(CActParamAnim* anim, u32 a) { anim->fireBlendFwd(a); }
void actAnimVt68(CActParamAnim* anim, u32 a) { anim->fireBlendDflt(a); }
void actAnimVt6C(CActParamAnim* anim, u32 a) { anim->fireParamGate(a); }
void actAnimVt70(CActParamAnim* anim, u32 a) { anim->fireBlendCust(a); }
void actAnimVt74(CActParamAnim* anim, u32 a) { anim->startIfActive(a); }
void actAnimVt78(CActParamAnim* anim, u32 a) { anim->clearFlag80000(a); }
void actAnimVt9C(CActParamAnim* anim, u32 a, s32 b) { anim->fireTwinCount(a, b); }
void callAnimFrame(CActParamAnim* anim, u32 a) { (void)anim->checkHeightThreshold(a); }
void callAnimTrans(CActParamAnim* anim, u32 a) { (void)anim->checkHeightBelow(a); }
void callAnimEffect(CActParamAnim* anim, u32 a) { (void)anim->dashStartGate(a); }
void actAnimVtC8(CActParamAnim* anim, u32 a) { anim->fireFlag4D4Gt(a); }
void actAnimVtCC(CActParamAnim* anim, u32 a) { anim->fire4D4ZeroGt(a); }
void callAnimChain(CActParamAnim* anim, u32 a) { (void)anim->isAnimChainActive(a); }
void callAnimLoop(CActParamAnim* anim, u32 a) { (void)anim->scanActorList(a); }
void callAnimMotion(CActParamAnim* anim, u32 a) { (void)anim->tryLinkActive(a); }
void callAnimBlend(CActParamAnim* anim) { (void)anim->isAnimBlendActive(); }

void callAnimBlendW(CActParamAnim* anim, u32 a, u32 b) { anim->startRandAnim(a, (u32)(u16)b); }
void actAnimSlot01(CActParamAnim* anim, u32 a) { anim->fireTimerGate(a, 1); }
void actAnimSlot02(CActParamAnim* anim, u32 a) { anim->fireTimerGate(a, 2); }
void actAnimSlot32(CActParamAnim* anim, u32 a) { anim->fireTimerGate(a, 0x20); }
void actAnimSlot33(CActParamAnim* anim, u32 a) { anim->fireTimerGate(a, 0x21); }
void actAnimSlot34(CActParamAnim* anim, u32 a) { anim->fireTimerGate(a, 0x22); }
void actAnimSlot35(CActParamAnim* anim, u32 a) { anim->fireTimerGate(a, 0x23); }
void actAnimSlot36(CActParamAnim* anim, u32 a) { anim->fireTimerGate(a, 0x24); }
void actAnimSlot37(CActParamAnim* anim, u32 a) { anim->fireTimerGate(a, 0x25); }
void actAnimSlot38(CActParamAnim* anim, u32 a) { anim->fireTimerGate(a, 0x26); }
void actAnimSlot39(CActParamAnim* anim, u32 a) { anim->fireTimerGate(a, 0x27); }
void actAnimSlot40(CActParamAnim* anim, u32 a) { anim->fireTimerGate(a, 0x28); }
void actAnimSlot41(CActParamAnim* anim, u32 a) { anim->fireTimerGate(a, 0x29); }
void actAnimSlot42(CActParamAnim* anim, u32 a) { anim->fireTimerGate(a, 0x2a); }
void actAnimSlot43(CActParamAnim* anim, u32 a) { anim->fireTimerGate(a, 0x2b); }
void actAnimSlot44(CActParamAnim* anim, u32 a) { anim->fireTimerGate(a, 0x2c); }
void actAnimSlot45(CActParamAnim* anim, u32 a) { anim->fireTimerGate(a, 0x2d); }
void actAnimSlot46(CActParamAnim* anim, u32 a) { anim->fireTimerGate(a, 0x2e); }
void actAnimSlot47(CActParamAnim* anim, u32 a) { anim->fireTimerGate(a, 0x2f); }
void callAnimMode0(CActParamAnim* anim, u32 a) { anim->fireOwnerIdGt(a, 0); }
void callAnimMode1(CActParamAnim* anim, u32 a) { anim->fireOwnerIdGt(a, 1); }
void callAnimMode2(CActParamAnim* anim, u32 a) { anim->fireOwnerIdGt(a, 2); }
// Boolean getters; retail still materializes a selector in r5 before the
// virtual call (vt+0xB0 scale / 0xB4 rotate / 0xAC update).
void callAnimScale0(CActParamAnim* anim, u32 a) { anim->fireStateGate(a, 0); }
void callAnimScale1(CActParamAnim* anim, u32 a) { anim->fireStateGate(a, 1); }
void callAnimScale2(CActParamAnim* anim, u32 a) { anim->fireStateGate(a, 2); }
void callAnimScale3(CActParamAnim* anim, u32 a) { anim->fireStateGate(a, 3); }
void callAnimRot0(CActParamAnim* anim, u32 a) { anim->tryGroundStep(a, 0); }
void callAnimRot1(CActParamAnim* anim, u32 a) { anim->tryGroundStep(a, 1); }
void callAnimUpdate0(CActParamAnim* anim, u32 a) { anim->startMoveGate(a, 0); }
void callAnimUpdate1(CActParamAnim* anim, u32 a) { anim->startMoveGate(a, 1); }

void actAnimVt90(CActParamAnim* anim, u32 a) { anim->fireAngleBand(a); }
void actAnimVt94(CActParamAnim* anim, u32 a) { anim->fireAngleHiGt(a); }
void actAnimVt30(CActParamAnim* anim, u32 a) { anim->fireSpeedGate(a); }
int actAnimSlot03(CActParamAnim* anim, u32 a) { return anim->fireTimerGate(a, 3); }
int actAnimSlot04(CActParamAnim* anim, u32 a) { return anim->fireTimerGate(a, 4); }
int actAnimSlot05(CActParamAnim* anim, u32 a) { return anim->fireTimerGate(a, 5); }
int actAnimSlot06(CActParamAnim* anim, int a) { return anim->fireTimerGate((u32)a, 6); }
int actAnimSlot07(CActParamAnim* anim, u32 a) { return anim->fireTimerGate(a, 7); }
int actAnimSlot08(CActParamAnim* anim, u32 a) { return anim->fireTimerGate(a, 8); }
int actAnimSlot09(CActParamAnim* anim, u32 a) { return anim->fireTimerGate(a, 9); }
int actAnimSlot10(CActParamAnim* anim, u32 a) { return anim->fireTimerGate(a, 10); }
int actAnimSlot11(CActParamAnim* anim, u32 a) { return anim->fireTimerGate(a, 11); }
int actAnimSlot12(CActParamAnim* anim, u32 a) { return anim->fireTimerGate(a, 12); }
int actAnimSlot13(CActParamAnim* anim, u32 a) { return anim->fireTimerGate(a, 13); }
int actAnimSlot14(CActParamAnim* anim, u32 a) { return anim->fireTimerGate(a, 14); }
int actAnimSlot15(CActParamAnim* anim, u32 a) { return anim->fireTimerGate(a, 15); }
int actAnimSlot16(CActParamAnim* anim, u32 a) { return anim->fireTimerGate(a, 16); }
int actAnimSlot17(CActParamAnim* anim, u32 a) { return anim->fireTimerGate(a, 17); }
int actAnimSlot19(CActParamAnim* anim, u32 a) { return anim->fireTimerGate(a, 19); }
int actAnimSlot20(CActParamAnim* anim, u32 a) { return anim->fireTimerGate(a, 20); }
int actAnimSlot21(CActParamAnim* anim, u32 a) { return anim->fireTimerGate(a, 21); }
int actAnimSlot22(CActParamAnim* anim, u32 a) { return anim->fireTimerGate(a, 22); }
int actAnimSlot23(CActParamAnim* anim, u32 a) { return anim->fireTimerGate(a, 23); }
int actAnimSlot24(CActParamAnim* anim, u32 a) { return anim->fireTimerGate(a, 24); }
int actAnimSlot25(CActParamAnim* anim, u32 a) { return anim->fireTimerGate(a, 25); }
int actAnimSlot26(CActParamAnim* anim, u32 a) { return anim->fireTimerGate(a, 26); }
int actAnimSlot27(CActParamAnim* anim, u32 a) { return anim->fireTimerGate(a, 27); }
int actAnimSlot28(CActParamAnim* anim, u32 a) { return anim->fireTimerGate(a, 28); }
int actAnimSlot29(CActParamAnim* anim, u32 a) { return anim->fireTimerGate(a, 29); }
int actAnimSlot30(CActParamAnim* anim, int a) { return anim->fireTimerGate((u32)a, 30); }
int actAnimSlot31(CActParamAnim* anim, u32 a) { return anim->fireTimerGate(a, 31); }

void actAnimVt34(CActParamAnim* anim, u32 a) { anim->fireBlendGate(a); }
void actAnimVt98(CActParamAnim* anim, u32 a) { anim->fireOpenGate1(a); }
void actAnimVt88(CActParamAnim* anim, u32 a) { anim->fireAngleGate(a); }
void actAnimVt8C(CActParamAnim* anim, u32 a) { anim->fireAngleLoGt(a); }


// Ref-entry reads: sub-object A's entry wins when set, else B's.
int CActParamData::getParamRefS16A() {
    CActParamDataSub* block = &this->mSubA;
    if (this->mSubA.mRef74 == 0)
        block = &this->mSubB;
    CActParamDataRef* entry = block->mRef74;
    if (entry == NULL)
        return -1;
    return entry->mShort08;
}

int CActParamData::getParamRefS16B() {
    CActParamDataSub* block = &this->mSubA;
    if (this->mSubA.mRef74 == 0)
        block = &this->mSubB;
    CActParamDataRef* entry = block->mRef74;
    if (entry == NULL)
        return -1;
    return entry->mShort0A;
}

int actParamZero0(CActParamAnim*, u32, u32) {
    return 0;
}




void IActParamEvent::actParamNop0(CActParamAnim*, int, int) {}

int CActParamData::getParamByteSel(u32 sel) {
    if (sel != 0) {
        return this->mSubB.mByte64;
    }
    return this->mSubA.mByte64;
}



void IActParamEvent::onBattleEntry(CActParamAnim*) {}
void IActParamEvent::driveRequest(CActParamAnim*, const CfMoveParam*) {}
void IActParamEvent::dispatchRequest(CActParamAnim*, const CfMoveReqParam*) {}
void IActParamEvent::driveMoveSounds(CActParamAnim*, const CfMoveSndParam*) {}


void IActParamEvent::matchIdSetRegion(CActParamAnim*, u32) {}
void IActParamEvent::driveTransition(CActParamAnim*, u32, u32, u32, u32) {}
void IActParamEvent::triggerCamShake(CActParamAnim*, CfMoveCd460Arg*) {}


char* CActParamData::getSubObjPlus14() {
    CActParamRec* rec = this->mSubB.mRec14;
    return rec ? rec->mName14 : 0;
}








// Former actCallVt pads removed - callers now use typed CActParamAnim methods directly.

// Former former pad pad removed - wrappers now forward to CActParamAnim.
void actAnimVt90(CActParamAnim* anim, u32 a);
void actAnimVt94(CActParamAnim* anim, u32 a);
void actAnimVt30(CActParamAnim* anim, u32 a);
int actAnimSlot03(CActParamAnim* anim, u32 a);
int actAnimSlot04(CActParamAnim* anim, u32 a);
int actAnimSlot05(CActParamAnim* anim, u32 a);
int actAnimSlot06(CActParamAnim* anim, int a);
int actAnimSlot07(CActParamAnim* anim, u32 a);
int actAnimSlot08(CActParamAnim* anim, u32 a);
int actAnimSlot09(CActParamAnim* anim, u32 a);
int actAnimSlot10(CActParamAnim* anim, u32 a);
int actAnimSlot11(CActParamAnim* anim, u32 a);
int actAnimSlot12(CActParamAnim* anim, u32 a);
int actAnimSlot13(CActParamAnim* anim, u32 a);
int actAnimSlot14(CActParamAnim* anim, u32 a);
int actAnimSlot15(CActParamAnim* anim, u32 a);
int actAnimSlot16(CActParamAnim* anim, u32 a);
int actAnimSlot17(CActParamAnim* anim, u32 a);
int actAnimSlot19(CActParamAnim* anim, u32 a);
int actAnimSlot20(CActParamAnim* anim, u32 a);
int actAnimSlot21(CActParamAnim* anim, u32 a);
int actAnimSlot22(CActParamAnim* anim, u32 a);
int actAnimSlot23(CActParamAnim* anim, u32 a);
int actAnimSlot24(CActParamAnim* anim, u32 a);
int actAnimSlot25(CActParamAnim* anim, u32 a);
int actAnimSlot26(CActParamAnim* anim, u32 a);
int actAnimSlot27(CActParamAnim* anim, u32 a);
int actAnimSlot28(CActParamAnim* anim, u32 a);
int actAnimSlot29(CActParamAnim* anim, u32 a);
int actAnimSlot30(CActParamAnim* anim, int a);
int actAnimSlot31(CActParamAnim* anim, u32 a);

// getLiveParamPtr: sub-object selector: prefers the A-side pointer when the A
// gate byte and pointer are both live, otherwise falls back to the B side.
CActParamHitEffect* CActParamData::getLiveParamPtr() {
    if (mSubA.mRec14 != 0) {
        CActParamHitEffect* p = mSubA.mPtr78;
        if (p != 0) {
            return p;
        }
    }
    if (mSubB.mRec14 != 0) {
        CActParamHitEffect* p = mSubB.mPtr78;
        if (p != 0) {
            return p;
        }
    }
    return 0;
}

// flushParamPair: flush the pending tag/value pair of sub-object A (sel == 0)
// or B (sel != 0), then notify the callback object at 0x24 via its vt+0x28
// slot with the data object, the two vals words, and the getAnimTick tick.
void CActParamData::flushParamPair(u32 sel) {
    CActParamData* paramData = this;
    // Word view of the selected 0x80-byte reset block (A at 0x260, B at 0x2E0).
    u32* blk = sel != 0 ? (&paramData->mSubB.mField00.mFlags) : (&paramData->mSubA.mField00.mFlags);
    if ((blk[0] & 0x80000) != 0) {
        return;
    }
    if (sel != 0) {
        // Rotate the shadowed value words at 0x268/0x26C.
        if (blk[3] == 0) {
            blk[3] = paramData->mSubA.mField0C;
            paramData->mSubA.mField0C = paramData->mSubA.mField08;
        } else {
            blk[2] = blk[3];
            blk[3] = 0;
        }
        if (blk[3] == 0) {
            return;
        }
        if (blk[3] == 2 && blk[2] == 2) {
            blk[2] = 0;
        }
    } else {
        // Adopt the saved tag word at 0x2F0 once.
        if (paramData->mSubB.mField10 != 0) {
            blk[2] = paramData->mSubB.mField10;
            paramData->mSubB.mField10 = 0;
        }
    }
    if (blk[5] == 0) {
        return;
    }
    if (paramData->mEvent == 0) {
        return;
    }
    u32 tick = paramData->mOwner->getAnimTick();
    paramData->mEvent
        ->driveTransition(paramData->mOwner, blk[3], blk[5], blk[2],
                          tick);
}


// Former actCallVt* stubs removed.



// Flag-gated setters: when bit 2 of `flags` is set, store `val` into the
// destination field; always return 0.
int setParamWord25C(u32 flags, CActParamData* host, CActParamDataSub* sub, u8* rec) {
    if ((flags & 4) == 0) return 0;
    host->mField25C = rec;
    return 0;
}

int actParamZero1(u32, CActParamData*, CActParamDataSub*, ActParamT1Rec*) {
    return 0;
}

int actParamZero2(u32, CActParamData*, CActParamDataSub*, ActParamT1Rec*) {
    return 0;
}

int actParamZero3(u32, CActParamData*, CActParamDataSub*, ActParamT1Rec*) {
    return 0;
}

int setParamWord18(u32 flags, CActParamData* host, CActParamDataSub* sub, CActParamDataEntry* rec) {
    if ((flags & 4) == 0) return 0;
    host->mEntry18 = rec;
    return 0;
}

int setParamWord74(u32 flags, CActParamData* host, CActParamDataSub* sub, CActParamDataRef* rec) {
    if ((flags & 4) == 0) return 0;
    sub->mRef74 = rec;
    return 0;
}

int setParamWord78(u32 flags, CActParamData* host, CActParamDataSub* sub, CActParamHitEffect* rec) {
    if ((flags & 4) == 0) return 0;
    sub->mPtr78 = rec;
    return 0;
}

// Flag-gated float copy: when bit 2 of `flags` is set, copy the float from
// src+0x08 to dst+0x14; always return 0.
int copyParamFlt14(u32 flags, CActParamData* host, CActParamDataSub* sub, const CActParamFloatSrc08* src) {
    if ((flags & 4) == 0) return 0;
    host->mFloat14 = src->mFloat08;
    return 0;
}


// ml::FixStr<N> is defined in monolib/util/FixStr.hpp; emit only the retail
// specialization owned by this split (format__Q22ml10FixStr<16>FPCce).
template <>
void ml::FixStr<16>::format(const char* fmt, ...) {
    char buffer[256];
    va_list va;
    va_start(va, fmt);
    vsnprintf(buffer, 256, fmt, va);
    va_end(va);
    mLength = std::strlen(buffer);
    std::strcpy(mString, buffer);
}

// Reset the 0x218 short table to -1 and clear the flag word at 0x258.
void CActParamData::resetParamShorts() {
    this->mField258 = 0;
    for (int i = 0; i < 32; i++) {
        this->mShorts218[i] = 0xFFFF;
    }
}
// True when any inline byte entry equals `value`.
bool hasParamByteVal(CActParamData* host, u8 value) {
    int count = host->mCount2C;
    for (int i = 0; i < count; i++) {
        if (value == host->mBytes28[i]) {
            return true;
        }
    }
    return false;
}
// Record at the end of `rec` (records carry their own stride).
static inline ActParamT1Rec* nextT1Rec(ActParamT1Rec* rec) {
    return reinterpret_cast<ActParamT1Rec*>(reinterpret_cast<u8*>(rec) + rec->mOffset0);
}
static inline CActParamRec* nextParamRec(CActParamRec* rec) {
    return static_cast<CActParamRec*>(nextT1Rec(rec));
}

inline CScnItemAnim* CActParamData::findRecAnim(const CActParamRec* rec) const {
    for (int i = 0; i < mCount210; i++) {
        const ActParamStackNode* node = mNodes1F0[i];
        u32 size = node->mSize04;
        if ((const u8*)node < (const u8*)rec && (const u8*)node + size > (const u8*)rec) {
            return mKeys1D0[i];
        }
    }
    return NULL;
}

inline void CActParamData::logRecord(const ActParamT1Rec* rec) {
    u16 index = rec->mIndex04;
    u32 i;
    for (i = 0; i < mCount210; i++) {
        const ActParamStackNode* node = mNodes1F0[i];
        if ((const u8*)node <= (const u8*)rec && (const u8*)node + node->mSize04 > (const u8*)rec) {
            break;
        }
    }
    u16 flag = i != 0 ? 0x8000 : 0;
    mShorts218[mField258++] = index | flag;
    if (mField258 >= 32) {
        mField258 = 0;
    }
}

// Full initializer for the parameter data object: resets every sub-object
// field to its default constant, clears the short table to -1, zeroes the
// inline record area, then optionally registers the first key/node pair.
void CActParamData::initActParamData(CActParamAnim* entry, CActParamAnim* obj, CScnItemAnim* anim,
                                     ActParamStackNode* node) {
    this->mOwner = entry;
    unlinkParamRecs(anim, node);

    // Sub-object A defaults
    this->mSubA.mField00.clear();
    this->mSubA.mField04.clear();
    this->mSubA.mField08 = 0;
    this->mSubA.mField0C = 0;
    this->mSubA.mField10 = 0;
    this->mSubA.mRec14 = 0;
    this->mSubA.mPrevRec18 = 0;
    this->mSubA.mField1C = 0;
    this->mSubA.mField20 = 0;
    this->mSubA.mFloat24 = 8.0f;
    this->mSubA.mFloat28 = -1.0f;
    this->mSubA.mFloat2C = -1.0f;
    this->mSubA.mByte30 = 0;
    this->mSubA.mByte31 = 0;
    this->mSubA.mFloat40 = 0.0f;
    this->mSubA.mFloat44 = 0.0f;
    this->mSubA.mRef48 = 0;
    this->mSubA.mAnim34 = 0;
    this->mSubA.mStr38 = 0;
    this->mSubA.mStr3C = 0;
    this->mSubA.mField4C = 0;
    this->mSubA.mFloat50 = 0.0f;
    this->mSubA.mFloat54 = 0.0f;
    this->mSubA.mField58 = 0;
    this->mSubA.mField5C = 0;
    this->mSubA.mField60 = 0;
    this->mSubA.mByte64 = 0;
    this->mSubA.mFloat68 = 0.0f;
    this->mSubA.mSavedRec6C = 0;
    this->mSubA.mFloat70 = -1.0f;
    this->mSubA.mRef74 = 0;
    this->mSubA.mPtr78 = 0;
    this->mSubA.mShort7C = -1;
    // Sub-object B defaults
    this->mSubB.mField00.clear();
    this->mSubB.mField04.clear();
    this->mSubB.mField08 = 0;
    this->mSubB.mField0C = 0;
    this->mSubB.mField10 = 0;
    this->mSubB.mRec14 = 0;
    this->mSubB.mPrevRec18 = 0;
    this->mSubB.mField1C = 0;
    this->mSubB.mField20 = 0;
    this->mSubB.mFloat24 = 8.0f;
    this->mSubB.mFloat28 = -1.0f;
    this->mSubB.mFloat2C = -1.0f;
    this->mSubB.mByte30 = 0;
    this->mSubB.mByte31 = 0;
    this->mSubB.mFloat40 = 0.0f;
    this->mSubB.mFloat44 = 0.0f;
    this->mSubB.mRef48 = 0;
    this->mSubB.mAnim34 = 0;
    this->mSubB.mStr38 = 0;
    this->mSubB.mStr3C = 0;
    this->mSubB.mField4C = 0;
    this->mSubB.mFloat50 = 0.0f;
    this->mSubB.mFloat54 = 0.0f;
    this->mSubB.mField58 = 0;
    this->mSubB.mField5C = 0;
    this->mSubB.mField60 = 0;
    this->mSubB.mByte64 = 0;
    this->mSubB.mFloat68 = 0.0f;
    this->mSubB.mSavedRec6C = 0;
    this->mSubB.mFloat70 = -1.0f;
    this->mSubB.mRef74 = 0;
    this->mSubB.mPtr78 = 0;
    this->mSubB.mShort7C = -1;
    // Top-level fields
    this->mFloat14 = 22.0f;
    this->mField1C = -1;
    this->mField20 = -1;
    this->mEvent = 0;
    this->mCount210 = 0;
    this->mNode0C = 0;
    this->mRecs08 = 0;
    this->mEntry18 = 0;
    this->mByte214 = 0;
    this->mByte216 = 0;
    this->mCount2C = 0;
    this->mField25C = 0;
    this->mField258 = 0;
    for (int i = 0; i < 32; i++) {
        this->mShorts218[i] = 0xFFFF;
    }
    for (int i = 0; i < 0x68; i++) {
        this->mSlots30[i] = NULL;
    }
    // Optional first node registration.
    this->mObj10 = obj;
    if (anim != 0 && node != 0) {
        this->mNode0C = node;
        this->mRecs08 = &node->mStrRec20;
        registerParamSlots(anim, node);
        this->mKeys1D0[this->mCount210] = anim;
        this->mNodes1F0[this->mCount210++] = node;
    }
}

u32 CActParamData::evalParamBySlot(int* out, u32 paramIdx, u8 initFlag, u32 gate) {
    if (mByte216 == 0) {
        mByte216 = initFlag;
    }
    // Sticky enable byte OR bit15 of sub-object A's mode word.
    u32 modeWord = mSubA.mField00.mFlags;
    mByte216 = (mByte216 | ((modeWord >> 15) & 1)) != 0;

    if (mRecs08 == NULL || paramIdx == 0 || paramIdx >= 0x68) {
        *out = -1;
        return 0;
    }
    if (mSlots30[paramIdx] == NULL) {
        *out = -1;
        return 0;
    }
    if ((modeWord & 0x400) != 0) {
        mByte216 = 1;
    }
    CActParamRec* rec = mSlots30[paramIdx];

    if ((rec->mFlags0C & 0x400) != 0 && gate == 0 && mByte216 == 0) {
        // Sub-object B pass.
        if (rec->mId08 != 0) {
            mSubB.mField08 = mSubB.mField0C;
            mSubB.mField0C = rec->mId08;
        }
        if (evalParamRecord(mSlots30[paramIdx], 1, 0) != 0) {
            mSubB.mFloat50 = 0.0f;
            mSubB.mFloat54 = 0.0f;
            mSubB.mField58 = 0;
            *out = -1;
            return 0;
        }
        mSubB.mAnim34 = findRecAnim(rec);
        evalParamChain(out, rec, mByte216, gate);
        mSubB.mFloat50 = 0.0f;
        mSubB.mFloat54 = 0.0f;
        mSubB.mField58 = 0;
        return 1;
    }
    // Sub-object A pass.
    if (rec->mId08 != 0) {
        mSubA.mField08 = mSubA.mField0C;
        mSubA.mField0C = rec->mId08;
    }
    if (evalParamRecord(mSlots30[paramIdx], 0, 0) != 0) {
        mSubA.mFloat50 = 0.0f;
        mSubA.mFloat54 = 0.0f;
        mSubA.mField58 = 0;
        *out = -1;
        return 0;
    }
    mSubA.mAnim34 = findRecAnim(rec);
    evalParamChain(out, rec, mByte216, gate);
    mSubA.mFloat50 = 0.0f;
    mSubA.mFloat54 = 0.0f;
    mSubA.mField58 = 0;
    return 0;
}

int CActParamData::evalParamRecord(CActParamRec* data, int sel, u32 gate) {
    CActParamDataSub* sub = sel != 0 ? &mSubB : &mSubA;
    ActParamT1Rec* rec = nextT1Rec(data);
    // Publish the sub-object being evaluated for the record handlers.
    spCurParamSub = sub;
    for (; rec->mType2 > 1; rec = nextT1Rec(rec)) {
        u16 type = rec->mType2;
        if (gate != 0 && type != 0x29 && type != 2) {
            break;
        }
        if (type == 0x29 && sActParamTbl1[type](2, this, sub, rec) != 0) {
            logRecord(rec);
            logRecord(data);
            return 1;
        }
    }
    return 0;
}

int CActParamData::evalParamChain(int* out, CActParamRec* rec, u8 initFlag, u32 gate) {
    if (mByte216 == 0) {
        mByte216 = initFlag;
    }
    // Sticky enable byte OR bit15 of sub-object A's mode word.
    mByte216 = (mByte216 | mSubA.mField00.bit(15)) != 0;

    if (rec == NULL || mRecs08 == NULL) {
        *out = -1;
        return 0;
    }
    if (rec->mType2 != 0) {
        *out = -1;
        return 0;
    }
    // bit10 of the flags word selects sub-object B, but only while the action
    // is gated off and currently disabled.
    int sub = 0;
    if ((rec->mFlags0C & 0x400) != 0 && gate == 0 && mByte216 == 0) {
        sub = 1;
    }
    if (evalParamRecord(rec, sub, 1) != 0) {
        if (sub != 0) {
            mSubB.mFloat50 = 0.0f;
            mSubB.mFloat54 = 0.0f;
            mSubB.mField58 = 0;
        } else {
            mSubA.mFloat50 = 0.0f;
            mSubA.mFloat54 = 0.0f;
            mSubA.mField58 = 0;
        }
        *out = -1;
        return 0;
    }
    if (sub != 0) {
        walkParamRecords(&mSubB);
        *out = initParamBlock(&mSubB, rec);
        if (*out >= 0) {
            mByte214 = 1;
        }
        return 1;
    }
    walkParamRecords(&mSubA);
    if ((rec->mFlags0C & 0x800) == 0) {
        walkParamRecords(&mSubB);
    }
    *out = initParamBlock(&mSubA, rec);
    mByte214 = 0;
    return 0;
}

// ============================================================
// us-80054e3c: initParamBlock
// Initialize the destination block from defaults and the previous entry,
// walk the record chain dispatching through sActParamTbl1, then locate
// which host slot's node extent contains src.
// ============================================================
int CActParamData::initParamBlock(CActParamDataSub* dst, CActParamRec* src) {
    if (src->mId08 != 0) {
        dst->mField0C = src->mId08;
    }
    if (dst->mRec14 != NULL) {
        dst->mField04.mFlags = dst->mRec14->mFlags0C;
    }
    u32 flags = src->mFlags0C;
    dst->mPrevRec18 = dst->mRec14;
    dst->mRec14 = src;
    dst->mField1C = 0;
    dst->mFloat24 = 8.0f;
    dst->mField20 = 0;
    dst->mField4C = 9999;
    dst->mField00.mFlags = flags;
    dst->mFloat2C = dst->mFloat28;
    dst->mByte31 = dst->mByte30;
    dst->mByte30 = 0;
    dst->mFloat28 = -1.0f;
    dst->mFloat44 = dst->mFloat40;
    dst->mFloat40 = 0.0f;
    dst->mRef48 = 0;
    dst->mFloat68 = 0.0f;
    dst->mPtr78 = 0;
    dst->mStr3C = dst->mStr38;
    dst->mStr38 = 0;
    dst->mShort7C = -1;
    mField1C = -1;
    mField20 = -1;
    mField25C = 0;
    mEntry18 = 0;
    dst->mField5C = 0;
    dst->mField60 = 0;
    dst->mRef74 = 0;
    mFloat14 = 22.0f;

    for (ActParamT1Rec* rec = nextT1Rec(dst->mRec14); rec->mType2 > 1; rec = nextT1Rec(rec)) {
        sActParamTbl1[rec->mType2](4, this, dst, rec);
    }
    dst->mAnim34 = findRecAnim(src);
    int anim = src->mAnimIdx10;
    mByte216 = 0;
    return anim;
}

// Per-frame update of both sub-object float blocks: shift current into the
// shadow slot, accumulate the entry's threshold float, then recompute the
// crossed-threshold flag and streak counters.
void CActParamData::updateParamFloats(float arg1, float arg2) {
    // Sub-object A
    // References keep the store program-order (retail scheduling).
    float& prevA = this->mSubA.mFloat50;
    float& curA = this->mSubA.mFloat54;
    prevA = curA;
    this->mSubA.mFloat54 = arg1;
    u32 countA = this->mSubA.mField5C + 1;
    CActParamAnim* entryA = this->mOwner;
    this->mSubA.mField5C = countA;
    float incA = entryA->field388;
    this->mSubA.mFloat68 = this->mSubA.mFloat68 + incA;
    if (this->mObj10->calcAnimBlendWeight(0)) {
        this->mSubA.mField60 = this->mSubA.mField60 + 1;
    }
    u8 fireA;
    if (this->mSubA.mField00.test(0x4000)) {
        fireA = (this->mSubA.mFloat54 < this->mSubA.mFloat50 && this->mSubA.mFloat68 > 1.0f)
                    ? 1
                    : 0;
    } else {
        fireA = 0;
    }
    this->mSubA.mByte64 = fireA;
    if (this->mSubA.mFloat54 < this->mSubA.mFloat50) {
        this->mSubA.mFloat50 = this->mSubA.mFloat54 - 1.0f;
    }
    if (this->mSubA.mFloat54 == this->mSubA.mFloat50) {
        this->mSubA.mField58 = this->mSubA.mField58 + 1;
    } else {
        this->mSubA.mField58 = 0;
    }
    // Sub-object B (mirror of A)
    float& prevB = this->mSubB.mFloat50;
    float& curB = this->mSubB.mFloat54;
    prevB = curB;
    this->mSubB.mFloat54 = arg2;
    u32 countB = this->mSubB.mField5C + 1;
    CActParamAnim* entryB = this->mOwner;
    this->mSubB.mField5C = countB;
    float incB = entryB->field388;
    this->mSubB.mFloat68 = this->mSubB.mFloat68 + incB;

    if (this->mObj10->calcAnimBlendWeight(1)) {
        this->mSubB.mField60 = this->mSubB.mField60 + 1;
    }
    u8 fireB;
    if (this->mSubB.mField00.test(0x4000)) {
        fireB = (this->mSubB.mFloat54 < this->mSubB.mFloat50 &&
                 this->mSubB.mFloat68 > 1.0f)
                    ? 1
                    : 0;
    } else {
        fireB = 0;
    }
    this->mSubB.mByte64 = fireB;
    if (this->mSubB.mFloat54 < this->mSubB.mFloat50) {
        this->mSubB.mFloat50 = this->mSubB.mFloat54 - 1.0f;
    }
    if (this->mSubB.mFloat54 == this->mSubB.mFloat50) {
        this->mSubB.mField58 = this->mSubB.mField58 + 1;
    } else {
        this->mSubB.mField58 = 0;
    }
    if (this->mSubA.mField00.test(0x1000000)) {
        CActParamAnim::setAnimGate();
    }
}
// Fire the immediate (frame 0) type-9 events of sub-object A's previous record.
void CActParamData::walkParamType9() {
    const CActParamDataSub& sub = mSubA;
    if (sub.mPrevRec18 == NULL) {
        return;
    }
    ActParamSrc5* rec = static_cast<ActParamSrc5*>(nextT1Rec(mSubA.mPrevRec18));
    // Retail shares one type-dispatch block between the loop back-edge and
    // the initial entry; express that shape directly.
    goto check;
body:
    if (rec->mShort08 == 0 && mEvent != NULL) {
        mEvent->actParamNop0(mOwner, rec->mByte0A, rec->mByte0B);
    }
next:
    rec = static_cast<ActParamSrc5*>(nextT1Rec(rec));
check:
    if (rec->mType2 > 1) {
        if (rec->mType2 == 9) {
            goto body;
        }
        goto next;
    }
}

// Run the sub-object's record chain through the per-frame (9) handlers, then
// request the anim it names. Returns 1 when something fired.
int CActParamData::walkParamContext(CActParamDataSub* ctx) {
    CActParamRec* head = ctx->mRec14;
    if (head == NULL || mObj10 == NULL) {
        return 0;
    }
    if (evalParamRecord(head, ctx == &mSubB, 0) != 0) {
        return 1;
    }
    for (ActParamT1Rec* rec = nextT1Rec(ctx->mRec14); rec->mType2 > 1; rec = nextT1Rec(rec)) {
        if (sActParamTbl1[rec->mType2](9, this, ctx, rec) != 0) {
            logRecord(rec);
            logRecord(head);
            return 1;
        }
    }

    if (ctx->mField1C != 0) {
        if (mObj10->dispatchAnimSlot(ctx->mField1C, ctx == &mSubB) != 0) {
            return 1;
        }
    } else if (ctx->mField20 != 0) {
        if (mObj10->dispatchAnimSlot(ctx->mField20, ctx == &mSubB) != 0) {
            return 1;
        }
    }
    if (ctx->mRef74 != NULL) {
        if (mObj10->checkDelayedAnim() != 0) {
            return 1;
        }
    }
    return 0;
}
int CActParamData::checkParamBlks() {
    // Walk the B reset block first, then the A block (retail order).
    int a = walkParamContext(&this->mSubB);
    int b = walkParamContext(&this->mSubA);
    return (b | a) != 0;
}
// ============================================================
// Threshold predicates shared by the bit-3-gated param evaluators: the time
// value t fires when it lies in (start, end] while the owner's rate is
// positive, or on the first hit exactly at a zero-length start == end point.
// ============================================================
static inline float actParamRate388(CActParamData* host) {
    return host->mOwner->field388;
}
static inline bool actParamPastStart(CActParamData* host, CActParamDataSub* vals, float t) {
    return t > vals->mFloat50 && actParamRate388(host) > 0.0f;
}
static inline bool actParamInWindow(CActParamData* host, CActParamDataSub* vals, float t) {
    return t <= vals->mFloat54 && actParamPastStart(host, vals, t);
}
static inline bool actParamAtStart(CActParamData* host, CActParamDataSub* vals, float t) {
    return t == vals->mFloat50 && actParamRate388(host) > 0.0f;
}
static inline bool actParamAtPoint(CActParamData* host, CActParamDataSub* vals, float t) {
    return t == vals->mFloat54 && actParamAtStart(host, vals, t);
}
static inline bool actParamFirstHit(CActParamData* host, CActParamDataSub* vals, float t) {
    return actParamAtPoint(host, vals, t) && vals->mField58 < 1;
}

static inline bool actParamShouldFire(CActParamData* host, CActParamDataSub* vals, float t) {
    if (vals->mFloat50 <= 0.0f && vals->mFloat54 >= 8.0f) {
        return false;
    }
    return actParamInWindow(host, vals, t) || actParamFirstHit(host, vals, t);
}
// Sends a request event that is due. `leaving`: the record is being replaced, so
// a request still ahead, or without a frame, goes out too.
static inline void fireRequest(CActParamData* host, CActParamDataSub* vals, ActParamSrc5* src, int leaving) {
    float t = src->mShort08;
    if (0.0f == t) {
        t = host->mOwner->getAttachedAnimRate();
    }
    if (actParamShouldFire(host, vals, t) ||
        ((src->mShort08 == 0 || vals->mFloat70 < src->mShort08) && leaving != 0)) {
        if (host->mEvent != NULL) {
            host->mEvent->dispatchRequest(host->mOwner, reinterpret_cast<CfMoveReqParam*>(src));
        }
    }
}
// `leaving`: the record is being replaced, so an event still ahead fires too.
static inline bool actParamShouldFireEnd(CActParamData* host, CActParamDataSub* vals, float t, int leaving) {
    if (leaving == 0 && vals->mFloat50 <= 0.0f && vals->mFloat54 >= 8.0f) {
        return false;
    }
    return actParamInWindow(host, vals, t) || actParamFirstHit(host, vals, t) ||
           (leaving != 0 && t >= vals->mFloat54);
}

// Fire the events the saved record (mSavedRec6C) still holds before another
// record takes over the sub-object.
void CActParamData::walkParamRecords(CActParamDataSub* member) {
    CActParamRec* head = member->mSavedRec6C;
    if (head == NULL || mObj10 == NULL) {
        return;
    }
    ActParamSrc5* rec;
    int fireBytes = (head->mFlags0C >> 9) & 1;
    rec = static_cast<ActParamSrc5*>(nextT1Rec(head));
    // Same shared type-dispatch block as walkParamType9.
    goto check;
body9:
    if (fireBytes != 0) {
        float t = rec->mShort08;
        if (0.0f == t) {
            t = mOwner->getAttachedAnimRate();
        }
        if (actParamShouldFireEnd(this, member, t, 1) && mEvent != NULL) {
            mEvent->actParamNop0(mOwner, rec->mByte0A, rec->mByte0B);
        }
    }
    goto next;
bodyF:
    fireRequest(this, member, rec, 1);
    goto next;
body14:
    evalParamTiming(member, rec, 1);
next:
    rec = static_cast<ActParamSrc5*>(nextT1Rec(rec));
check:
    if (rec->mType2 > 1) {
        if (rec->mType2 == 9) {
            goto body9;
        } else if (rec->mType2 == 0xF) {
            goto bodyF;
        } else if (rec->mType2 == 0x14) {
            goto body14;
        }
        goto next;
    }
}
// walkParamBlkB: r4 = this+0x2E0, tail-branch to walkParamRecords (retail addi r4,r3,0x2e0; b)
void CActParamData::walkParamBlkB() {
    // Tail-branch to walkParamRecords with the B reset block (retail addi).
    this->walkParamRecords(
        &this->mSubB);
}
// vtable-dispatch wrappers (retail: lwz r12,0(r3); lwz r12,N(r12); mtctr; bctr).
// A real C++ virtual call forces MWCC's r12 dispatch (fn-pointer form uses r4).
// Former former pad pads removed - actAnimVt34/B4/C4/D4 now forward to CActParamAnim virtuals (see below).
// Retail calls this out-of-line under an unmangled symbol; keep the stub
// opaque so callers emit the bl.
// Two-frame event (types 0x14): region 0 when mShort08 passes, region 1 when
// mShort0A passes. Without frame data the owner's anim state decides.
int CActParamData::evalParamTiming(CActParamDataSub* member, ActParamSrc5* rec, int leaving) {
    if (mEvent == NULL) {
        return 0;
    }
    if (rec->mShort08 == 0 && rec->mShort0A == 0) {
        if (mOwner->checkAnimDist(0)) {
            mEvent->matchIdSetRegion(mOwner, 0);
            return 1;
        }
        if (mOwner->callAttachFn(0) || leaving != 0) {
            mEvent->matchIdSetRegion(mOwner, 1);
            return 1;
        }
    } else {
        if (leaving == 0) {
            float t = rec->mShort08;
            if (0.0f == t) {
                t = mOwner->getAttachedAnimRate();
            }
            if (actParamShouldFire(this, member, t)) {
                mEvent->matchIdSetRegion(mOwner, 0);
                return 1;
            }
        }

        float t = rec->mShort0A;
        if (0.0f == t) {
            t = mOwner->getAttachedAnimRate();
        }
        if (actParamShouldFireEnd(this, member, t, leaving)) {
            mEvent->matchIdSetRegion(mOwner, 1);
            return 1;
        }
    }
    return 0;
}
// us-80057a94: if (flags & 8) call evalParamTiming(a, b, c, 0); always return 0.
// Early return keeps the call block out-of-line with li r3, 0 on both paths.
int fireParamPhaseA(u32 flags, CActParamData* host, CActParamDataSub* sub, ActParamSrc5* rec) {
    if ((flags & 8) == 0) {
        return 0;
    }
    host->evalParamTiming(sub, rec, 0);
    return 0;
}
// Clear the stream's record chain: unlink each linkable record from its table
// slot and stop after the terminator record.
void CActParamData::unlinkParamRecs(CScnItemAnim* anim, ActParamStackNode* node) {
    if (anim == 0) return;
    if (node->mCount14 == 0) return;
    ActParamStrRec* names = &node->mStrRec20;
    CActParamRec* rec = &node->mRec20;
    for (;;) {
        u16 type = rec->mType2;
        if (type == 0) {
            rec->mAnimIdx10 = -1;
            u32 sel = rec->mId08;
            if (sel != 0) {
                CActParamRec* slotVal = this->mSlots30[sel];
                if (slotVal == rec) {
                    this->mSlots30[sel] = 0;
                }
            }
        } else if (type == 1) {
            break;
        }
        rec = nextParamRec(rec);
    }
    // Tail call with both args pointing at the inline first record.
    linkParamNameRec(names, names);
}
// Register a stream node's record chain into the table slots. Each type-0
// record resolves its name tag against the anim resource, then claims its
// slot unless a type-2 record follows it. After the type-1 terminator, a
// first-time registration re-runs the payload swap over the fresh chain.
int CActParamData::registerParamSlots(CScnItemAnim* anim, ActParamStackNode* node) {
    if (node->mMode10 != 3) {
        return 0;
    }
    CActParamRec* rec;
    ActParamStrRec* names = &node->mStrRec20;
    rec = &node->mRec20;
    node->mCount14++;
    for (;;) {
        u16 type = rec->mType2;
        if (type == 0) {
            if ((s8)rec->mName14[0] != 0) {
                rec->mAnimIdx10 = anim->findChrIndex(rec->mName14);
            }
            u32 sel = rec->mId08;
            if (sel != 0) {
                CActParamRec** slot = &this->mSlots30[sel];
                CActParamRec* next = nextParamRec(rec);
                if (*slot == 0) {
                    *slot = rec;
                } else if (next->mType2 != 2) {
                    *slot = rec;
                }
            }
        } else if (type == 1) {
            break;
        }
        rec = nextParamRec(rec);
    }
    int ret = 0;
    if (node->mCount14 == 1) {
        node->mPrev08 = 0;
        node->mNext0C = 0;
        ret = copyParamNameRec(names, names);
    }
    if (node->mSelf18 == 0) {
        node->mSelf18 = node;
    }
    return ret;
}

// Push a node pair onto the stack slots, then splice b into the list after
// the last node whose payload differs from b's.
void CActParamData::pushParamNode(CScnItemAnim* a, ActParamStackNode* b) {
    registerParamSlots(a, b);
    this->mKeys1D0[this->mCount210] = a;
    // Post-increment inside the subscript: one load feeds both the address
    // and the deferred count store-back.
    this->mNodes1F0[this->mCount210++] = b;
    if (b->mCount14 <= 1) {
        // Walk toward b: only the payload swaps are skipped once we reach it;
        // the append-at-tail step runs regardless.
        ActParamStackNode* node = this->mNode0C;
        for (;;) {
            if (node != b) {
                copyParamNameRec(&node->mStrRec20, &b->mStrRec20);
                copyParamNameRec(&b->mStrRec20, &node->mStrRec20);
            }
            if (node->mNext0C == 0) {
                node->mNext0C = b;
                b->mPrev08 = node;
                break;
            }
            node = node->mNext0C;
        }
    }
}
// Unlink the node for `key` from the chain, splice the list back together,
// then re-register every remaining stream. Returns 1 when the tag matches.
int CActParamData::lookupParamByKey(CScnItemAnim* key) {
    int i;
    ActParamStackNode* cur = mNode0C;
    ActParamStackNode* headNext = cur->mNext0C;
    ActParamStackNode* node = NULL;
    for (i = 0; i < mCount210; i++) {
        if (mKeys1D0[i] == key) {
            node = mNodes1F0[i];
            break;
        }
    }
    if (node->mMode10 != 3) {
        return 1;
    }
    if (--node->mCount14 == 0) {
        for (;;) {
            if (cur == node) {
                if (cur->mPrev08 != NULL) {
                    cur->mPrev08->mNext0C = cur->mNext0C;
                }
                if (cur->mNext0C != NULL) {
                    cur->mNext0C->mPrev08 = cur->mPrev08;
                }
                cur->mPrev08 = NULL;
                cur->mNext0C = NULL;
                removeKey(key);
                break;
            }
            cur = cur->mNext0C;
            if (cur == NULL) {
                return 0;
            }
        }
        if (mNode0C == node) {
            mNode0C = headNext;
        }
        // Drop the links between this stream and every other one.
        ActParamStackNode* it = mNode0C;
        while (it != NULL) {
            if (it != node) {
                linkParamNameRec(&it->mStrRec20, &node->mStrRec20);
                linkParamNameRec(&node->mStrRec20, &it->mStrRec20);
            }
            if (it == it->mNext0C) {
                break;
            }
            it = it->mNext0C;
        }
        unlinkParamRecs(key, node);
        it = mNode0C;
        while (it != NULL) {
            linkParamSlots(it);
            if (it == it->mNext0C) {
                break;
            }
            it = it->mNext0C;
        }
        if (mSubA.mAnim34 == key) {
            mField1C = 0;
            mSubA.mAnim34 = NULL;
            mSubA.mField0C = 0;
            return 1;
        }
    }
    return 0;
}
// Float getter: read the float at +0x08 of the optional mPtr18 entry,
// falling back to the default sdata2 constant when no entry is set.
float CActParamData::getParamFloat08() {
    CActParamDataEntry* entry = mEntry18;
    if (entry == NULL) {
        return -1.0f;
    }
    return entry->mFloat08;
}
// Same shape as getParamFloat08 but reads the +0x0C float.
float CActParamData::getParamFloat0C() {
    CActParamDataEntry* entry = mEntry18;
    if (entry == NULL) {
        return -1.0f;
    }
    return entry->mFloat0C;
}

// Reset the SubObjB block: snapshot the tag word, wipe all fields to their
// defaults (three sdata2 float constants), then restore the saved tag.
void CActParamData::resetParamSubB() {
    u32 tag = mSubB.mField0C;
    if (mSubB.mField08 == 2) tag = mSubB.mField08;
    mSubB.mField00.clear();
    mSubB.mField04.clear();
    mSubB.mField08 = 0;
    mSubB.mField0C = 0;
    mSubB.mRec14 = 0;
    mSubB.mPrevRec18 = 0;
    mSubB.mField1C = 0;
    mSubB.mField20 = 0;
    mSubB.mFloat24 = 8.0f;
    mSubB.mFloat28 = -1.0f;
    mSubB.mFloat2C = -1.0f;
    mSubB.mByte30 = 0;
    mSubB.mByte31 = 0;
    mSubB.mFloat40 = 0.0f;
    mSubB.mFloat44 = 0.0f;
    mSubB.mRef48 = 0;
    mSubB.mAnim34 = 0;
    mSubB.mStr38 = 0;
    mSubB.mStr3C = 0;
    mSubB.mField4C = 0;
    mSubB.mFloat50 = 0.0f;
    mSubB.mFloat54 = 0.0f;
    mSubB.mField58 = 0;
    mSubB.mField5C = 0;
    mSubB.mField60 = 0;
    mSubB.mByte64 = 0;
    mSubB.mFloat68 = 0.0f;
    mSubB.mSavedRec6C = 0;
    mSubB.mFloat70 = -1.0f;
    mSubB.mRef74 = 0;
    mSubB.mPtr78 = 0;
    mSubB.mShort7C = -1;
    mSubB.mField10 = tag;
}

// Reset both sub-objects' saved flag/float shadow slots to defaults.
void CActParamData::clearParamShadow() {
    float defaultValue = -1.0f;
    this->mSubA.mSavedRec6C = 0;
    this->mSubA.mFloat70 = defaultValue;
    this->mSubB.mSavedRec6C = 0;
    this->mSubB.mFloat70 = defaultValue;
}
void actAnimSlot18(CActParamAnim* anim, u32 a) { anim->fireTimerGate(a, 0x12); }
// Save the SubObjA flag/float and SubObjB tag/float into their shadow slots.
void CActParamData::saveParamShadow() {
    this->mSubA.mSavedRec6C = this->mSubA.mRec14;
    this->mSubA.mFloat70 = this->mSubA.mFloat54;
    this->mSubB.mSavedRec6C = this->mSubB.mRec14;
    this->mSubB.mFloat70 = this->mSubB.mFloat54;
}

// True when SubObjB has a tag pointer, or its fallback word at +0x2F8 is set.
int CActParamData::hasParamSubObjB() {
    int result = 0;
    if (this->mSubB.mRec14 != 0 || this->mSubB.mPrevRec18 != 0)
        result = 1;
    return result;
}

void CActParamData::clearParamTags() {
    this->mSubA.mRef74 = 0;
    this->mSubB.mRef74 = 0;
}

int CActParamData::getParamSelS16(int sel) {
    CActParamDataSub* blk;
    if (sel != 0) {
        blk = &this->mSubB;
    } else {
        blk = &this->mSubA;
    }
    const CActParamDataRef* ref = blk->mRef48;
    if (ref == NULL) {
        return 0;
    }
    s16 v = ref->mShort08;
    if (v == 0) {
        return ref->mShort0C;
    }
    if ((float)v > blk->mFloat54) {
        return 0;
    }
    if ((float)v <= blk->mFloat54) {
        s16 w = ref->mShort0A;
        if (w == 0 || (float)w > blk->mFloat54) {
            return ref->mShort0C;
        }
    }
    return 0;
}

// Tail-call the vt+0xC0 lookup with a 16-bit-truncated index, guarded by the
// global table's entry count at +0x60.
int findParamWide(CActParamAnim* anim, u32 param, u32 index) {
    if (spCurParamSub->mField60 < index) {
        return 0;
    }
    return anim->fireOpenGate2(param, index);
}

// Flag-gated copies: when bit 2 of `flags` is set, copy src field into dst;
// always return 0.
int copyWord20Src(u32 flags, CActParamData* host, CActParamDataSub* sub, const CActParamWordSrc20* src) {
    if ((flags & 4) == 0) return 0;
    sub->mField20 = src->mWord20;
    return 0;
}

int copyParamFlt24(u32 flags, CActParamData* host, CActParamDataSub* sub, const CActParamFloatSrc08* src) {
    if ((flags & 4) == 0) return 0;
    sub->mFloat24 = src->mFloat08;
    return 0;
}

int copyWord1CSrc(u32 flags, CActParamData* host, CActParamDataSub* sub, const CActParamWordSrc08* src) {
    if ((flags & 4) == 0) return 0;
    host->mField1C = src->mWord08;
    return 0;
}
// Byte source zero-extended to a full word on store.
int copyByteTo4C(u32 flags, CActParamData* host, CActParamDataSub* sub, const CActParamByteSrc08* src) {
    if ((flags & 4) == 0) return 0;
    sub->mField4C = src->mByte08;
    return 0;
}
// Bit-2-gated word store into dst+0x48; always returns 0.
int setParamWord48(u32 flags, CActParamData* host, CActParamDataSub* sub, const CActParamDataRef* rec) {
    if ((flags & 4) == 0) return 0;
    sub->mRef48 = rec;
    return 0;
}
// Tail-call virtual slot 0xBC with a 16-bit-truncated index, guarded by the
// global table's entry count.
int findParamEntry(CActParamAnim* anim, u32 param, u32 index) {
    if (spCurParamSub->mField5C < index) {
        return 0;
    }
    return anim->fireOpenGate3(param, index);
}
// Flag-gated s16 copy: sign-extended load from src+0x08 stored as a halfword
// at dst+0x7C; always return 0.
int copyS16To7C(u32 flags, CActParamData* host, CActParamDataSub* sub, const CActParamDataRef* src) {
    if ((flags & 4) == 0) return 0;
    sub->mShort7C = src->mShort08;
    return 0;
}
// ============================================================
// us-80057530: evalParamCb18
// Bit-3-gated threshold check: a fired callback invokes the cb object's
// vt+0x18 with the data object and the source record.
// Open: retail also reads src->mShort08 on the not-fired path (lhz/cmpwi
// with both branches to the return); the source shape is unknown.
// ============================================================
int evalParamCb18(u32 flags, CActParamData* host, CActParamDataSub* vals, ActParamSrc5* src) {
    if ((flags & 8) == 0) {
        return 0;
    }
    fireRequest(host, vals, src, 0);
    return 0;
}

// ============================================================
// us-800576ec: applyParamMask
// Bit-3-gated threshold check (evalParamBase variant): on fire it does not
// invoke a callback object; instead the mask word at src+0x0C is OR-ed into
// (byte src+0x0A nonzero) or ANDC-ed out of the flag word at vals+0x00.
// ============================================================
int applyParamMask(u32 flags, CActParamData* host, CActParamDataSub* vals, ActParamSrc5* src) {
    if ((flags & 8) == 0) {
        return 0;
    }
    if (vals->mRec14 != 0) {
        float t = src->mShort08;
        if (0.0f == t) {
            t = host->mOwner->getAttachedAnimRate();
        }
        if (actParamShouldFire(host, vals, t)) {
            u8 set = src->mByte0A;
            u32 mask = src->mWord0C;
            if (set != 0) {
                vals->mField00.set(mask);
            } else {
                vals->mField00.reset(mask);
            }
        }
    }
    return 0;
}

// Bit-2-gated: store the slot id from src+0x08 into sub+0x1C, then walk the
// record stream from that slot's record until a type-1 terminator; the first
// type-0 record's name becomes the sub-object's current name. Returns 0.
int bindParamNode(u32 flags, CActParamData* host, CActParamDataSub* sub, const CActParamWordSrc08* src) {
    if ((flags & 4) == 0) return 0;
    u32 sel = src->mWord08;
    sub->mField1C = sel;
    CActParamRec* node = host->mSlots30[sel];
    if (node != 0) {
        while (node->mType2 != 1) {
            if (node->mType2 == 0) {
                sub->mStr38 = node->mName14;
                break;
            }
            node = nextParamRec(node);
        }
    }
    return 0;
}

// Walk the record stream at stream+0x20; each type-0 record with a nonzero
// selector claims its table slot unless the slot is already held and the next
// record is type 2. Stops after a type-1 record.
void CActParamData::linkParamSlots(ActParamStackNode* node) {
    CActParamRec* rec = &node->mRec20;
    for (;;) {
        u16 type = rec->mType2;
        if (type == 0) {
            u32 sel = rec->mId08;
            if (sel != 0) {
                CActParamRec** slot = &this->mSlots30[sel];
                CActParamRec* next = nextParamRec(rec);
                if (*slot == 0) {
                    *slot = rec;
                } else if (next->mType2 != 2) {
                    *slot = rec;
                }
            }
        } else if (type == 1) {
            return;
        }
        rec = nextParamRec(rec);
    }
}

// Bit-2-gated: append src's byte to the list if the list is empty and the
// value is not already present. Always returns 0.
int appendParamByte(u32 flags, CActParamData* host, CActParamDataSub* sub, const CActParamByteSrc08* src) {
    // Declared first so it claims src's dead argument register (r6) at the
    // tail, matching retail's allocation.
    int cnt;
    if ((flags & 4) == 0) return 0;
    if (host->mCount2C >= 1) {
        return 0;
    }
    u32 value = src->mByte08;
    for (int i = 0; i < host->mCount2C; i++) {
        if (value == host->mBytes28[i]) {
            return 0;
        }
    }
    cnt = host->getByteCount();
    host->mBytes28[cnt] = value;
    host->mCount2C = cnt + 1;
    return 0;
}
int copyWord08To20(u32 flags, CActParamData* host, CActParamDataSub* sub, const CActParamWordSrc08* src) {
    if ((flags & 4) == 0) return 0;
    host->mField20 = src->mWord08;
    return 0;
}
// Flag-gated float+byte copy from src+0x08/+0x0C to dst+0x28/+0x30.
int copyFltByte28(u32 flags, CActParamData* host, CActParamDataSub* sub, const CActParamCopySrc080C* src) {
    if ((flags & 4) == 0) return 0;
    sub->mFloat28 = src->mFloat08;
    sub->mByte30 = src->mByte0C;
    return 0;
}

// ============================================================
// us-80057af8: evalParamCb28
// Bit-3-gated threshold check gated on vals+0x14: on fire it calls the cb
// object's driveTransition with the source word, vals+0x14/+0x0C and the
// owner's anim tick.
// ============================================================
int evalParamCb28(u32 flags, CActParamData* host, CActParamDataSub* vals, ActParamSrc5* src) {
    if ((flags & 8) == 0) {
        return 0;
    }
    if (vals->mRec14 != 0) {
        float t = src->mShort08;
        if (0.0f == t) {
            t = host->mOwner->getAttachedAnimRate();
        }
        if (actParamShouldFire(host, vals, t)) {
            host->mEvent->driveTransition(
                host->mOwner, src->mWord0C,
                reinterpret_cast<u32>(vals->mRec14), vals->mField0C,
                host->mOwner->getAnimTick());
        }
    }
    return 0;
}

// ============================================================
// us-80057f04: evalParamTimed
// Bit-3-gated threshold check gated on vals+0x14: on fire it forwards the
// node name at src+0x0C and the flag byte at src+0x0A to the owner model.
// ============================================================
int evalParamTimed(u32 flags, CActParamData* host, CActParamDataSub* vals, ActParamSrc5* src) {
    if ((flags & 8) == 0) {
        return 0;
    }
    if (vals->mRec14 != 0) {
        float t = src->mShort08;
        if (0.0f == t) {
            t = host->mOwner->getAttachedAnimRate();
        }
        if (actParamShouldFire(host, vals, t)) {
            CScnItemModel* model = host->mOwner->mModel;
            if (model != NULL) {
                model->vfunc28(src->mName0C, src->mByte0A != 0);
            }
        }
    }
    return 0;
}

// us-80058344: initParamStatics
// One-time initialization of the two global handler dispatch tables used by
// the record-chain walkers. Unimplemented slot ranges default to the generic
// handlers actParamZero3 (table1) / actParamZero0 (table2).
// Defined further down in this TU.
int evalParamBase(u32 flags, CActParamData* host, CActParamDataSub* vals, ActParamSrc5* src);
int evalParamCb0C(u32 flags, CActParamData* host, CActParamDataSub* vals, ActParamSrc5* src);
int evalParamCb14(u32 flags, CActParamData* host, CActParamDataSub* vals, ActParamSrc5* src);
int evalParamByte(u32 flags, CActParamData* host, CActParamDataSub* vals, ActParamSrc5* src);
u32 copyS16ToFlt(u32 flag, CActParamData* host, CActParamDataSub* dst, const CActParamDataRef* src);
int evalParamTableOp(u32 flags, CActParamData* host, CActParamDataSub* b, ActParamT19ArgD* c);

void CActParamData::initParamStatics() {
    sActParamTbl1[0] = actParamZero1;
    sActParamTbl1[1] = actParamZero2;
    sActParamTbl1[2] = actParamZero3;
    sActParamTbl1[3] = (ActParamTbl1Fn)copyParamFlt14;
    sActParamTbl1[4] = actParamZero3;
    sActParamTbl1[5] = (ActParamTbl1Fn)bindParamNode;
    sActParamTbl1[6] = (ActParamTbl1Fn)copyWord20Src;
    sActParamTbl1[7] = (ActParamTbl1Fn)copyParamFlt24;
    sActParamTbl1[8] = (ActParamTbl1Fn)copyWord1CSrc;
    sActParamTbl1[9] = (ActParamTbl1Fn)evalParamByte;
    sActParamTbl1[10] = (ActParamTbl1Fn)evalParamBase;
    sActParamTbl1[11] = (ActParamTbl1Fn)copyByteTo4C;
    sActParamTbl1[12] = (ActParamTbl1Fn)copyFltByte28;
    sActParamTbl1[13] = (ActParamTbl1Fn)evalParamCb0C;
    sActParamTbl1[14] = (ActParamTbl1Fn)setParamWord18;
    sActParamTbl1[15] = (ActParamTbl1Fn)evalParamCb18;
    sActParamTbl1[16] = (ActParamTbl1Fn)applyParamMask;
    sActParamTbl1[17] = (ActParamTbl1Fn)copyWord08To20;
    sActParamTbl1[18] = (ActParamTbl1Fn)setParamWord74;
    sActParamTbl1[19] = (ActParamTbl1Fn)evalParamCb14;
    sActParamTbl1[20] = (ActParamTbl1Fn)fireParamPhaseA;
    sActParamTbl1[21] = (ActParamTbl1Fn)copyS16To7C;
    sActParamTbl1[22] = (ActParamTbl1Fn)evalParamCb28;
    sActParamTbl1[23] = (ActParamTbl1Fn)setParamWord78;
    sActParamTbl1[24] = (ActParamTbl1Fn)evalParamFloat;
    sActParamTbl1[25] = (ActParamTbl1Fn)appendParamByte;
    sActParamTbl1[26] = (ActParamTbl1Fn)copyS16ToFlt;
    sActParamTbl1[27] = (ActParamTbl1Fn)setParamWord48;
    sActParamTbl1[28] = (ActParamTbl1Fn)setParamWord25C;
    sActParamTbl1[29] = (ActParamTbl1Fn)evalParamTimed;
    sActParamTbl1[30] = actParamZero3;
    sActParamTbl1[31] = actParamZero3;
    sActParamTbl1[32] = actParamZero3;
    sActParamTbl1[33] = actParamZero3;
    sActParamTbl1[34] = actParamZero3;
    sActParamTbl1[35] = actParamZero3;
    sActParamTbl1[36] = actParamZero3;
    sActParamTbl1[37] = actParamZero3;
    sActParamTbl1[38] = actParamZero3;
    sActParamTbl1[39] = actParamZero3;
    sActParamTbl1[40] = (ActParamTbl1Fn)evalParamTableOp;
    sActParamTbl1[41] = (ActParamTbl1Fn)dispatchParamTable;

    sActParamTbl19[0] = actParamZero0;
    sActParamTbl19[1] = (ActParamTbl19Fn)actAnimVt38;
    sActParamTbl19[2] = (ActParamTbl19Fn)actAnimVt40;
    sActParamTbl19[3] = (ActParamTbl19Fn)actAnimVt44;
    sActParamTbl19[4] = (ActParamTbl19Fn)actAnimVt50;
    sActParamTbl19[5] = (ActParamTbl19Fn)actAnimVt48;
    sActParamTbl19[6] = (ActParamTbl19Fn)actAnimVt4C;
    sActParamTbl19[7] = (ActParamTbl19Fn)actAnimVt30;
    sActParamTbl19[8] = (ActParamTbl19Fn)actAnimVt3C;
    sActParamTbl19[9] = actParamZero0;
    sActParamTbl19[10] = actParamZero0;
    sActParamTbl19[11] = (ActParamTbl19Fn)actAnimVt58;
    sActParamTbl19[12] = (ActParamTbl19Fn)actAnimVt34;
    sActParamTbl19[13] = (ActParamTbl19Fn)actAnimVt88;
    sActParamTbl19[14] = (ActParamTbl19Fn)actAnimVt8C;
    sActParamTbl19[15] = (ActParamTbl19Fn)actAnimVt90;
    sActParamTbl19[16] = (ActParamTbl19Fn)actAnimVt94;
    sActParamTbl19[17] = (ActParamTbl19Fn)actAnimVt20;
    sActParamTbl19[18] = (ActParamTbl19Fn)actAnimVt2C;
    sActParamTbl19[19] = (ActParamTbl19Fn)actAnimVt28;
    sActParamTbl19[20] = (ActParamTbl19Fn)actAnimVt24;
    sActParamTbl19[21] = (ActParamTbl19Fn)actAnimVt5C;
    sActParamTbl19[22] = (ActParamTbl19Fn)actAnimVt70;
    sActParamTbl19[23] = (ActParamTbl19Fn)actAnimVt74;
    sActParamTbl19[24] = (ActParamTbl19Fn)actAnimSlot01;
    sActParamTbl19[25] = (ActParamTbl19Fn)actAnimSlot02;
    sActParamTbl19[26] = (ActParamTbl19Fn)actAnimSlot03;
    sActParamTbl19[27] = (ActParamTbl19Fn)actAnimSlot04;
    sActParamTbl19[28] = (ActParamTbl19Fn)actAnimSlot05;
    sActParamTbl19[29] = (ActParamTbl19Fn)actAnimSlot06;
    sActParamTbl19[30] = (ActParamTbl19Fn)actAnimSlot07;
    sActParamTbl19[31] = (ActParamTbl19Fn)actAnimSlot08;
    sActParamTbl19[32] = (ActParamTbl19Fn)actAnimSlot09;
    sActParamTbl19[33] = (ActParamTbl19Fn)actAnimSlot10;
    sActParamTbl19[34] = (ActParamTbl19Fn)actAnimSlot11;
    sActParamTbl19[35] = (ActParamTbl19Fn)actAnimSlot12;
    sActParamTbl19[36] = (ActParamTbl19Fn)actAnimSlot13;
    sActParamTbl19[37] = (ActParamTbl19Fn)actAnimSlot14;
    sActParamTbl19[38] = (ActParamTbl19Fn)actAnimSlot15;
    sActParamTbl19[39] = (ActParamTbl19Fn)actAnimSlot16;
    sActParamTbl19[40] = (ActParamTbl19Fn)actAnimSlot17;
    sActParamTbl19[41] = (ActParamTbl19Fn)actAnimSlot18;
    sActParamTbl19[42] = (ActParamTbl19Fn)actAnimSlot19;
    sActParamTbl19[43] = (ActParamTbl19Fn)actAnimSlot20;
    sActParamTbl19[44] = (ActParamTbl19Fn)actAnimSlot21;
    sActParamTbl19[45] = (ActParamTbl19Fn)actAnimSlot22;
    sActParamTbl19[46] = (ActParamTbl19Fn)actAnimSlot23;
    sActParamTbl19[47] = (ActParamTbl19Fn)actAnimSlot24;
    sActParamTbl19[48] = (ActParamTbl19Fn)actAnimSlot25;
    sActParamTbl19[49] = (ActParamTbl19Fn)actAnimSlot26;
    sActParamTbl19[50] = (ActParamTbl19Fn)actAnimSlot27;
    sActParamTbl19[51] = (ActParamTbl19Fn)actAnimSlot28;
    sActParamTbl19[52] = (ActParamTbl19Fn)actAnimSlot29;
    sActParamTbl19[53] = (ActParamTbl19Fn)actAnimSlot30;
    sActParamTbl19[54] = (ActParamTbl19Fn)actAnimSlot31;
    sActParamTbl19[55] = (ActParamTbl19Fn)actAnimSlot32;
    sActParamTbl19[56] = (ActParamTbl19Fn)actAnimSlot33;
    sActParamTbl19[57] = (ActParamTbl19Fn)actAnimSlot34;
    sActParamTbl19[58] = (ActParamTbl19Fn)actAnimSlot35;
    sActParamTbl19[59] = (ActParamTbl19Fn)actAnimSlot36;
    sActParamTbl19[60] = (ActParamTbl19Fn)actAnimSlot37;
    sActParamTbl19[61] = (ActParamTbl19Fn)actAnimSlot38;
    sActParamTbl19[62] = (ActParamTbl19Fn)actAnimSlot39;
    sActParamTbl19[63] = (ActParamTbl19Fn)actAnimSlot40;
    sActParamTbl19[64] = (ActParamTbl19Fn)actAnimSlot41;
    sActParamTbl19[65] = (ActParamTbl19Fn)actAnimSlot42;
    sActParamTbl19[66] = (ActParamTbl19Fn)actAnimSlot43;
    sActParamTbl19[67] = (ActParamTbl19Fn)actAnimSlot44;
    sActParamTbl19[68] = (ActParamTbl19Fn)actAnimSlot45;
    sActParamTbl19[69] = (ActParamTbl19Fn)actAnimSlot46;
    sActParamTbl19[70] = (ActParamTbl19Fn)actAnimSlot47;
    sActParamTbl19[71] = (ActParamTbl19Fn)callAnimBlendW;
    sActParamTbl19[72] = (ActParamTbl19Fn)actAnimVt98;
    sActParamTbl19[73] = (ActParamTbl19Fn)actAnimVt9C;
    sActParamTbl19[74] = (ActParamTbl19Fn)callAnimMode0;
    sActParamTbl19[75] = (ActParamTbl19Fn)callAnimMode1;
    sActParamTbl19[76] = (ActParamTbl19Fn)callAnimMode2;
    sActParamTbl19[77] = (ActParamTbl19Fn)callAnimFrame;
    sActParamTbl19[78] = (ActParamTbl19Fn)callAnimTrans;
    sActParamTbl19[79] = (ActParamTbl19Fn)actAnimVt64;
    sActParamTbl19[80] = (ActParamTbl19Fn)actAnimVt68;
    sActParamTbl19[81] = (ActParamTbl19Fn)actAnimVt6C;
    sActParamTbl19[82] = (ActParamTbl19Fn)actAnimVt60;
    sActParamTbl19[83] = (ActParamTbl19Fn)callAnimUpdate0;
    sActParamTbl19[84] = (ActParamTbl19Fn)callAnimUpdate1;
    sActParamTbl19[85] = (ActParamTbl19Fn)callAnimScale0;
    sActParamTbl19[86] = (ActParamTbl19Fn)callAnimScale1;
    sActParamTbl19[87] = (ActParamTbl19Fn)callAnimScale2;
    sActParamTbl19[88] = (ActParamTbl19Fn)callAnimScale3;
    sActParamTbl19[89] = (ActParamTbl19Fn)callAnimRot0;
    sActParamTbl19[90] = (ActParamTbl19Fn)callAnimRot1;
    sActParamTbl19[91] = (ActParamTbl19Fn)callAnimEffect;
    sActParamTbl19[92] = (ActParamTbl19Fn)findParamEntry;
    sActParamTbl19[93] = (ActParamTbl19Fn)findParamWide;
    sActParamTbl19[94] = (ActParamTbl19Fn)actAnimVt78;
    sActParamTbl19[95] = (ActParamTbl19Fn)actAnimVtC8;
    sActParamTbl19[96] = (ActParamTbl19Fn)actAnimVtCC;
    sActParamTbl19[97] = (ActParamTbl19Fn)callAnimChain;
    sActParamTbl19[98] = (ActParamTbl19Fn)callAnimLoop;
    sActParamTbl19[99] = (ActParamTbl19Fn)callAnimMotion;
    sActParamTbl19[100] = (ActParamTbl19Fn)callAnimBlend;
}


// When bit 2 of the flag is set, convert the source ref's s16 to a float via
// the signed 2^52 double-magic and store it in the destination's +0x40 slot.
u32 copyS16ToFlt(u32 flag, CActParamData* host, CActParamDataSub* dst, const CActParamDataRef* src) {
    if ((flag & 4) == 0) {
        return 0;
    }
    dst->mFloat40 = (f32)src->mShort08 * ml::deg2rad;
    return 0;
}

// ============================================================
// us-80058208: dispatchParamTable
// Frame-window test: t (b+0x54) must lie in [c+0x28, c+0x2A), where a zero
// bound is open. In range, dispatch through sActParamTbl19[(u16)lo - 0x2A]
// with (a->mField10, c->mField24, hi).
// ============================================================
int dispatchParamTable(u32 flags, CActParamData* host, CActParamDataSub* b, ActParamT19ArgC* c) {
    if ((flags & 2) == 0) {
        return 0;
    }
    if ((c->mShort28 == 0 && c->mShort2A == 0) ||
        (c->mShort28 == 0 && c->mShort2A != 0 && b->mFloat54 < c->mShort2A) ||
        (c->mShort2A == 0 && c->mShort28 != 0 && b->mFloat54 >= c->mShort28) ||
        (c->mShort28 != 0 && c->mShort2A != 0 && b->mFloat54 >= c->mShort28 &&
         b->mFloat54 < c->mShort2A)) {
        u32 packed = c->mField08;
        if (sActParamTbl19[(u16)packed - 0x2A](host->mObj10, c->mField24, packed >> 16)) {
            return 1;
        }
    }
    return 0;
}

// ============================================================
// us-80057d24: evalParamTableOp
// Window variant of dispatchParamTable: bounds are the halfword pair at c+0x10 /
// c+0x12, flag bit 0 gates, and the dispatch passes (vals->mField10,
// c->mField0C, hi) into sActParamTbl19[(u16)lo - 0x2A].
// ============================================================
int evalParamTableOp(u32 flags, CActParamData* host, CActParamDataSub* b,
                  ActParamT19ArgD* c) {
    if ((flags & 1) == 0) {
        return 0;
    }
    if ((c->mShort10 == 0 && c->mShort12 == 0) ||
        (c->mShort10 == 0 && c->mShort12 != 0 && b->mFloat54 < c->mShort12) ||
        (c->mShort12 == 0 && c->mShort10 != 0 && b->mFloat54 >= c->mShort10) ||
        (c->mShort10 != 0 && c->mShort12 != 0 && b->mFloat54 >= c->mShort10 &&
         b->mFloat54 < c->mShort12)) {
        u32 packed = c->mWord08;
        if (sActParamTbl19[(u16)packed - 0x2A](host->mObj10, c->mField0C, packed >> 16)) {
            return 1;
        }
    }
    return 0;
}
// ============================================================
// us-80054440: getParamFloatByName
// Pick sub-object A (sel==0) or B; default to its +0x10 float, fall back
// to the +0x18 float unless a name lookup at the linked ref matches.
// ============================================================
float CActParamData::getParamFloatByName(int sel) {
    CActParamData* paramData = this;
    // Per-field selection: retail evaluates the ternary at every access.
    float res = sel != 0 ? paramData->mSubB.mFloat24 : paramData->mSubA.mFloat24;
    bool hasAlt = sel != 0 ? paramData->mSubB.mByte31 != 0 : paramData->mSubA.mByte31 != 0;
    if (hasAlt) {
        res = sel != 0 ? paramData->mSubB.mFloat2C : paramData->mSubA.mFloat2C;
    } else if ((sel != 0 ? paramData->mSubB.mStr3C : paramData->mSubA.mStr3C) != 0 &&
               (sel != 0 ? paramData->mSubB.mRec14 : paramData->mSubA.mRec14) != 0) {
        // Name lookup against the linked reference's title at +0x14.
        CActParamRec* ref = sel != 0 ? paramData->mSubB.mRec14 : paramData->mSubA.mRec14;
        char* name = sel != 0 ? paramData->mSubB.mStr3C : paramData->mSubA.mStr3C;
        if (strcmp(name, ref->mName14) == 0 &&
            (sel != 0 ? paramData->mSubB.mFloat2C : paramData->mSubA.mFloat2C) >= 0.0f) {
            res = sel != 0 ? paramData->mSubB.mFloat2C : paramData->mSubA.mFloat2C;
        }
    }
    return res;
}

// ============================================================
// us-80055fc8: linkParamNameRec / us-80055e50: copyParamNameRec
// Walk a record chain; for type-0x29 and type-6 records search `list`
// (when the owner's gate word is set) for its end-of-chain sentinel and
// stamp the index into the record; type-1 stops and reports the misses.
// ============================================================
static inline ActParamStrRec* nextStrRec(ActParamStrRec* rec) {
    return static_cast<ActParamStrRec*>(nextT1Rec(rec));
}

inline ActParamStrRec* CActParamData::findNameRec(ActParamStrRec* rec, const char* name) {
    if (mRecs08 == NULL) {
        return NULL;
    }
    ActParamStrRec* found = NULL;
    for (;;) {
        u16 type = rec->mType2;
        if (type == 0) {
            found = rec;
        } else if (type == 2) {
            if (strcmp(rec->mName08, name) == 0) {
                return found;
            }
        } else if (type == 1) {
            break;
        }
        rec = nextStrRec(rec);
    }
    return NULL;
}

// Clear the links of `rec`'s chain that point into `list`.
int CActParamData::linkParamNameRec(ActParamStrRec* list, ActParamStrRec* rec) {
    int misses = 0;
    for (;;) {
        u16 type = rec->mType2;
        if (type == 0x29) {
            if (findNameRec(list, rec->mName0C) != NULL) {
                rec->mLink24 = NULL;
            } else {
                misses++;
            }
        } else if (type == 6) {
            if (findNameRec(list, rec->mName08) != NULL) {
                rec->mLink20 = NULL;
            } else {
                misses++;
            }
        } else if (type == 1) {
            break;
        }
        rec = nextStrRec(rec);
    }
    return misses;
}

// Resolve the unset links of `src`'s chain against the names in `dst`.
int CActParamData::copyParamNameRec(ActParamStrRec* dst, ActParamStrRec* src) {
    int misses = 0;
    for (;; src = nextStrRec(src)) {
        if (src->mType2 == 0x29) {
            ActParamStrRec* found = findNameRec(dst, src->mName0C);
            if (found != NULL) {
                if (src->mLink24 == NULL) {
                    src->mLink24 = found;
                }
            } else {
                misses++;
            }
        } else if (src->mType2 == 6) {
            ActParamStrRec* found = findNameRec(dst, src->mName08);
            if (found != NULL) {
                if (src->mLink20 == NULL) {
                    src->mLink20 = found;
                }
            } else {
                misses++;
            }
        } else if (src->mType2 == 1) {
            break;
        }
    }
    return misses;
}

// ============================================================
// us-80057100: evalParamBase
// Bit-3-gated threshold check: notify the data object once, then decide
// via range/edge tests whether to fire the host's callback.
// ============================================================
int evalParamBase(u32 flags, CActParamData* host, CActParamDataSub* vals, ActParamSrc5* src) {
    if ((flags & 8) == 0) {
        return 0;
    }
    float t = src->mShort08;
    if (0.0f == t) {
        t = host->mOwner->getAttachedAnimRate();
    }
    if (actParamShouldFire(host, vals, t)) {
        if (host->mEvent != 0) {
            host->mEvent->onBattleEntry(host->mOwner);
        }
    }
    return 0;
}

// ============================================================
// evalParamCb0C / evalParamCb14 / evalParamByte / evalParamFloat
// Same body as evalParamBase; only the final callback differs:
// vt+0x14 (with src), vt+0x1C (with src), vt+0x0C (two bytes from src),
// and vt+0x20 (with src, gated on vals+0x14 being set).
// ============================================================
int evalParamCb0C(u32 flags, CActParamData* host, CActParamDataSub* vals, ActParamSrc5* src) {
    if ((flags & 8) == 0) {
        return 0;
    }
    float t = src->mShort08;
    if (0.0f == t) {
        t = host->mOwner->getAttachedAnimRate();
    }
    if (actParamShouldFire(host, vals, t)) {
        if (host->mEvent != 0) {
            host->mEvent->driveRequest(host->mOwner, reinterpret_cast<const CfMoveParam*>(src));
        }
    }
    return 0;
}

int evalParamCb14(u32 flags, CActParamData* host, CActParamDataSub* vals, ActParamSrc5* src) {
    if ((flags & 8) == 0) {
        return 0;
    }
    float t = src->mShort08;
    if (0.0f == t) {
        t = host->mOwner->getAttachedAnimRate();
    }
    if (actParamShouldFire(host, vals, t)) {
        if (host->mEvent != 0) {
            host->mEvent->driveMoveSounds(host->mOwner, reinterpret_cast<const CfMoveSndParam*>(src));
        }
    }
    return 0;
}

int evalParamByte(u32 flags, CActParamData* host, CActParamDataSub* vals, ActParamSrc5* src) {
    if ((flags & 8) == 0) {
        return 0;
    }
    float t = src->mShort08;
    if (0.0f == t) {
        t = host->mOwner->getAttachedAnimRate();
    }
    if (actParamShouldFire(host, vals, t)) {
        if (host->mEvent != 0) {
            host->mEvent->actParamNop0(host->mOwner,
                                      src->mByte0A, src->mByte0B);
        }
    }
    return 0;
}

int evalParamFloat(u32 flags, CActParamData* host, CActParamDataSub* vals, ActParamSrc5* src) {
    if ((flags & 8) == 0) {
        return 0;
    }
    if (vals->mRec14 != 0) {
        float t = src->mShort08;
        if (0.0f == t) {
            t = host->mOwner->getAttachedAnimRate();
        }
        if (actParamShouldFire(host, vals, t)) {
            if (host->mEvent != 0) {
                host->mEvent->triggerCamShake(host->mOwner, reinterpret_cast<CfMoveCd460Arg*>(src));
            }
        }
    }
    return 0;
}

