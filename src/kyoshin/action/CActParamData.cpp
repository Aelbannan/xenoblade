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

extern "C" {
extern char lbl_eu_80526338[];
}

// name-guess: runtime-populated dispatch tables written by
// CActParamData::initParamStatics.  Declaration order is the retail order:
// sActParamTbl19 (0x805705F0, 0x198) then sActParamTbl1 (0x80570788, 0xA8);
// their 101/21 entries are the function relocations in the retail initializer.
ActParamTbl19Fn sActParamTbl19[0x66];
ActParamTbl1Fn sActParamTbl1[0x2A];

// Stream-reset entry: one canonical C-linkage declaration in
// kyoshin/action/CActParamData.hpp (no TU-local duplicate).

// ============================================================
// Constructor
// ============================================================
CActParamData::CActParamData() {
    *(void**)this = &lbl_eu_80526338;
    this->mSubA.mField00 = 0;
    this->mSubA.mField04 = 0;
    this->mSubB.mField00 = 0;
    this->mSubB.mField04 = 0;
    this->_pad215 = 0;
    initActParamData(this, 0, 0, 0, 0);
}

// ============================================================
// Destructor
// ============================================================
CActParamData::~CActParamData() {}

// Real owner is CActParamAnim (compiler-emitted __vt__13CActParamAnim). These
// wrappers dispatch through its real virtuals.

void actAnimVt40(void* anim, u32 a);
void actAnimVt38(void* anim, u32 a);
void actAnimVt3C(void* anim, u32 a);
void actAnimVt44(void* anim, u32 a);
void actAnimVt48(void* anim, u32 a);
void actAnimVt4C(void* anim, u32 a);
void actAnimVt50(void* anim, u32 a);
void actAnimVt58(void* anim, u32 a);
void actAnimVt20(void* anim, u32 a);
void actAnimVt24(void* anim, u32 a);
void actAnimVt28(void* anim, u32 a);
void actAnimVt2C(void* anim, u32 a);
void actAnimVt5C(void* anim, u32 a, s32 b);
void actAnimVt60(void* anim, u32 a, s32 b);
void actAnimVt64(void* anim, u32 a);
void actAnimVt68(void* anim, u32 a);
void actAnimVt6C(void* anim, u32 a);
void actAnimVt70(void* anim, u32 a);
void actAnimVt74(void* anim, u32 a);
void actAnimVt78(void* anim);
void actAnimVt9C(void* anim, u32 a, s32 b);
void callAnimFrame(void* anim);
void callAnimTrans(void* anim);
void callAnimEffect(void* anim);
void actAnimVtC8(void* anim, u32 a);
void actAnimVtCC(void* anim, u32 a);
void callAnimChain(void* anim);
void callAnimLoop(void* anim);
void callAnimMotion(void* anim);
void callAnimBlend(void* anim);
void callAnimBlendW(void* anim, u32 a, u32 b);
void actAnimSlot01(void* anim, u32 a);
void actAnimSlot02(void* anim, u32 a);
void actAnimSlot32(void* anim, u32 a);
void actAnimSlot33(void* anim, u32 a);
void actAnimSlot34(void* anim, u32 a);
void actAnimSlot35(void* anim, u32 a);
void actAnimSlot36(void* anim, u32 a);
void actAnimSlot37(void* anim, u32 a);
void actAnimSlot38(void* anim, u32 a);
void actAnimSlot39(void* anim, u32 a);
void actAnimSlot40(void* anim, u32 a);
void actAnimSlot41(void* anim, u32 a);
void actAnimSlot42(void* anim, u32 a);
void actAnimSlot43(void* anim, u32 a);
void actAnimSlot44(void* anim, u32 a);
void actAnimSlot45(void* anim, u32 a);
void actAnimSlot46(void* anim, u32 a);
void actAnimSlot47(void* anim, u32 a);
void callAnimMode0(void* anim, u32 a);
void callAnimMode1(void* anim, u32 a);
void callAnimMode2(void* anim, u32 a);
void callAnimScale0(void* anim, u32 a);
void callAnimScale1(void* anim, u32 a);
void callAnimScale2(void* anim, u32 a);
void callAnimScale3(void* anim, u32 a);
void callAnimRot0(void* anim, u32 a);
void callAnimRot1(void* anim, u32 a);
void callAnimUpdate0(void* anim, u32 a);
void callAnimUpdate1(void* anim, u32 a);


void actAnimVt40(void* anim, u32 a) { ((CActParamAnim*)anim)->fireSpeedOkGt(a); }
void actAnimVt38(void* anim, u32 a) { ((CActParamAnim*)anim)->startUnfinishedAnim(a); }
void actAnimVt3C(void* anim, u32 a) { ((CActParamAnim*)anim)->startFinishedAnim(a); }
void actAnimVt44(void* anim, u32 a) { ((CActParamAnim*)anim)->fireAnimParam(a); }
void actAnimVt48(void* anim, u32 a) { ((CActParamAnim*)anim)->isActionReady(a); }
void actAnimVt4C(void* anim, u32 a) { ((CActParamAnim*)anim)->startOwnerFlag8Anim(a); }
void actAnimVt50(void* anim, u32 a) { ((CActParamAnim*)anim)->startOwnerFlag2Anim(a); }
void actAnimVt58(void* anim, u32 a) { ((CActParamAnim*)anim)->stepAnimState(a); }
void actAnimVt20(void* anim, u32 a) { ((CActParamAnim*)anim)->startFlag2000Anim(a); }
void actAnimVt24(void* anim, u32 a) { ((CActParamAnim*)anim)->startFlag0800Anim(a); }
void actAnimVt28(void* anim, u32 a) { ((CActParamAnim*)anim)->startFlag0400Anim(a); }
void actAnimVt2C(void* anim, u32 a) { ((CActParamAnim*)anim)->startFlag1000Anim(a); }
void actAnimVt5C(void* anim, u32 a, s32 b) { ((CActParamAnim*)anim)->fireCountGate(a, b); }
void actAnimVt60(void* anim, u32 a, s32 b) { ((CActParamAnim*)anim)->fireWord378Gt(a, b); }
void actAnimVt64(void* anim, u32 a) { ((CActParamAnim*)anim)->fireBlendFwd(a); }
void actAnimVt68(void* anim, u32 a) { ((CActParamAnim*)anim)->fireBlendDflt(a); }
void actAnimVt6C(void* anim, u32 a) { ((CActParamAnim*)anim)->fireParamGate(a); }
void actAnimVt70(void* anim, u32 a) { ((CActParamAnim*)anim)->fireBlendCust(a); }
void actAnimVt74(void* anim, u32 a) { ((CActParamAnim*)anim)->startIfActive(a); }
void actAnimVt78(void* anim) { ((CActParamAnim*)anim)->clearFlag80000(); }
void actAnimVt9C(void* anim, u32 a, s32 b) { ((CActParamAnim*)anim)->fireTwinCount(a, b); }
void callAnimFrame(void* anim) { (void)((CActParamAnim*)anim)->isAnimFrameActive(); }
void callAnimTrans(void* anim) { (void)((CActParamAnim*)anim)->isAnimTransActive(); }
void callAnimEffect(void* anim) { (void)((CActParamAnim*)anim)->isAnimEffectActive(); }
void actAnimVtC8(void* anim, u32 a) { ((CActParamAnim*)anim)->fireFlag4D4Gt(a); }
void actAnimVtCC(void* anim, u32 a) { ((CActParamAnim*)anim)->fire4D4ZeroGt(a); }
void callAnimChain(void* anim) { (void)((CActParamAnim*)anim)->isAnimChainActive(); }
void callAnimLoop(void* anim) { (void)((CActParamAnim*)anim)->isAnimLoopActive(); }
void callAnimMotion(void* anim) { (void)((CActParamAnim*)anim)->isAnimMotionActive(); }
void callAnimBlend(void* anim) { (void)((CActParamAnim*)anim)->isAnimBlendActive(); }

void callAnimBlendW(void* anim, u32 a, u32 b) { ((CActParamAnim*)anim)->startRandAnim(a, (u32)(u16)b); }
void actAnimSlot01(void* anim, u32 a) { ((CActParamAnim*)anim)->fireTimerGate(a, 1); }
void actAnimSlot02(void* anim, u32 a) { ((CActParamAnim*)anim)->fireTimerGate(a, 2); }
void actAnimSlot32(void* anim, u32 a) { ((CActParamAnim*)anim)->fireTimerGate(a, 0x20); }
void actAnimSlot33(void* anim, u32 a) { ((CActParamAnim*)anim)->fireTimerGate(a, 0x21); }
void actAnimSlot34(void* anim, u32 a) { ((CActParamAnim*)anim)->fireTimerGate(a, 0x22); }
void actAnimSlot35(void* anim, u32 a) { ((CActParamAnim*)anim)->fireTimerGate(a, 0x23); }
void actAnimSlot36(void* anim, u32 a) { ((CActParamAnim*)anim)->fireTimerGate(a, 0x24); }
void actAnimSlot37(void* anim, u32 a) { ((CActParamAnim*)anim)->fireTimerGate(a, 0x25); }
void actAnimSlot38(void* anim, u32 a) { ((CActParamAnim*)anim)->fireTimerGate(a, 0x26); }
void actAnimSlot39(void* anim, u32 a) { ((CActParamAnim*)anim)->fireTimerGate(a, 0x27); }
void actAnimSlot40(void* anim, u32 a) { ((CActParamAnim*)anim)->fireTimerGate(a, 0x28); }
void actAnimSlot41(void* anim, u32 a) { ((CActParamAnim*)anim)->fireTimerGate(a, 0x29); }
void actAnimSlot42(void* anim, u32 a) { ((CActParamAnim*)anim)->fireTimerGate(a, 0x2a); }
void actAnimSlot43(void* anim, u32 a) { ((CActParamAnim*)anim)->fireTimerGate(a, 0x2b); }
void actAnimSlot44(void* anim, u32 a) { ((CActParamAnim*)anim)->fireTimerGate(a, 0x2c); }
void actAnimSlot45(void* anim, u32 a) { ((CActParamAnim*)anim)->fireTimerGate(a, 0x2d); }
void actAnimSlot46(void* anim, u32 a) { ((CActParamAnim*)anim)->fireTimerGate(a, 0x2e); }
void actAnimSlot47(void* anim, u32 a) { ((CActParamAnim*)anim)->fireTimerGate(a, 0x2f); }
void callAnimMode0(void* anim, u32 a) { ((CActParamAnim*)anim)->fireOwnerIdGt(a, 0); }
void callAnimMode1(void* anim, u32 a) { ((CActParamAnim*)anim)->fireOwnerIdGt(a, 1); }
void callAnimMode2(void* anim, u32 a) { ((CActParamAnim*)anim)->fireOwnerIdGt(a, 2); }
// Boolean getters; retail still materializes a selector in r5 before the
// virtual call (vt+0xB0 scale / 0xB4 rotate / 0xAC update).
void callAnimScale0(void* anim, u32 a) { ((CActParamAnim*)anim)->isAnimScaleActive(a, 0); }
void callAnimScale1(void* anim, u32 a) { ((CActParamAnim*)anim)->isAnimScaleActive(a, 1); }
void callAnimScale2(void* anim, u32 a) { ((CActParamAnim*)anim)->isAnimScaleActive(a, 2); }
void callAnimScale3(void* anim, u32 a) { ((CActParamAnim*)anim)->isAnimScaleActive(a, 3); }
void callAnimRot0(void* anim, u32 a) { ((CActParamAnim*)anim)->isAnimRotateActive(a, 0); }
void callAnimRot1(void* anim, u32 a) { ((CActParamAnim*)anim)->isAnimRotateActive(a, 1); }
void callAnimUpdate0(void* anim, u32 a) { ((CActParamAnim*)anim)->isAnimUpdateActive(a, 0); }
void callAnimUpdate1(void* anim, u32 a) { ((CActParamAnim*)anim)->isAnimUpdateActive(a, 1); }

void actAnimVt90(void* anim, u32 a) { ((CActParamAnim*)anim)->fireAngleBand(a); }
void actAnimVt94(void* anim, u32 a) { ((CActParamAnim*)anim)->fireAngleHiGt(a); }
void actAnimVt30(void* anim, u32 a) { ((CActParamAnim*)anim)->fireSpeedGate(a); }
int actAnimSlot03(void* anim, u32 a) { return ((CActParamAnim*)anim)->fireTimerGate(a, 3); }
int actAnimSlot04(void* anim, u32 a) { return ((CActParamAnim*)anim)->fireTimerGate(a, 4); }
int actAnimSlot05(void* anim, u32 a) { return ((CActParamAnim*)anim)->fireTimerGate(a, 5); }
int actAnimSlot06(void* anim, int a) { return ((CActParamAnim*)anim)->fireTimerGate((u32)a, 6); }
int actAnimSlot07(void* anim, u32 a) { return ((CActParamAnim*)anim)->fireTimerGate(a, 7); }
int actAnimSlot08(void* anim, u32 a) { return ((CActParamAnim*)anim)->fireTimerGate(a, 8); }
int actAnimSlot09(void* anim, u32 a) { return ((CActParamAnim*)anim)->fireTimerGate(a, 9); }
int actAnimSlot10(void* anim, u32 a) { return ((CActParamAnim*)anim)->fireTimerGate(a, 10); }
int actAnimSlot11(void* anim, u32 a) { return ((CActParamAnim*)anim)->fireTimerGate(a, 11); }
int actAnimSlot12(void* anim, u32 a) { return ((CActParamAnim*)anim)->fireTimerGate(a, 12); }
int actAnimSlot13(void* anim, u32 a) { return ((CActParamAnim*)anim)->fireTimerGate(a, 13); }
int actAnimSlot14(void* anim, u32 a) { return ((CActParamAnim*)anim)->fireTimerGate(a, 14); }
int actAnimSlot15(void* anim, u32 a) { return ((CActParamAnim*)anim)->fireTimerGate(a, 15); }
int actAnimSlot16(void* anim, u32 a) { return ((CActParamAnim*)anim)->fireTimerGate(a, 16); }
int actAnimSlot17(void* anim, u32 a) { return ((CActParamAnim*)anim)->fireTimerGate(a, 17); }
int actAnimSlot19(void* anim, u32 a) { return ((CActParamAnim*)anim)->fireTimerGate(a, 19); }
int actAnimSlot20(void* anim, u32 a) { return ((CActParamAnim*)anim)->fireTimerGate(a, 20); }
int actAnimSlot21(void* anim, u32 a) { return ((CActParamAnim*)anim)->fireTimerGate(a, 21); }
int actAnimSlot22(void* anim, u32 a) { return ((CActParamAnim*)anim)->fireTimerGate(a, 22); }
int actAnimSlot23(void* anim, u32 a) { return ((CActParamAnim*)anim)->fireTimerGate(a, 23); }
int actAnimSlot24(void* anim, u32 a) { return ((CActParamAnim*)anim)->fireTimerGate(a, 24); }
int actAnimSlot25(void* anim, u32 a) { return ((CActParamAnim*)anim)->fireTimerGate(a, 25); }
int actAnimSlot26(void* anim, u32 a) { return ((CActParamAnim*)anim)->fireTimerGate(a, 26); }
int actAnimSlot27(void* anim, u32 a) { return ((CActParamAnim*)anim)->fireTimerGate(a, 27); }
int actAnimSlot28(void* anim, u32 a) { return ((CActParamAnim*)anim)->fireTimerGate(a, 28); }
int actAnimSlot29(void* anim, u32 a) { return ((CActParamAnim*)anim)->fireTimerGate(a, 29); }
int actAnimSlot30(void* anim, int a) { return ((CActParamAnim*)anim)->fireTimerGate((u32)a, 30); }
int actAnimSlot31(void* anim, u32 a) { return ((CActParamAnim*)anim)->fireTimerGate(a, 31); }

void actAnimVt34(void* anim, u32 a) { ((CActParamAnim*)anim)->fireBlendGate(a); }
void actAnimVt98(void* anim, u32 a) { ((CActParamAnim*)anim)->fireOpenGate1(a); }
void actAnimVt88(void* anim, u32 a) { ((CActParamAnim*)anim)->fireAngleGate(a); }
void actAnimVt8C(void* anim, u32 a) { ((CActParamAnim*)anim)->fireAngleLoGt(a); }


// View over sub-object A/B for the ref-entry reads in getParamRefS16A/B:
// the entry void* sits at +0x74 (mSubA.mField74 / mSubB.mField00+0x74 = mSubB.mField74)
// and points at a CActParamDataRef (s16 at +0x08/+0x0A).
struct ParamRefEntryBlk {
    u8 _pad00[0x74];
    void* mEntry74;              // 0x74
};
int getParamRefS16A(CActParamData* data) {
    ParamRefEntryBlk* block = reinterpret_cast<ParamRefEntryBlk*>(&data->mSubA.mField00);
    if (data->mSubA.mField74 == 0)
        block = reinterpret_cast<ParamRefEntryBlk*>(&data->mSubB.mField00);
    CActParamDataRef* entry = reinterpret_cast<CActParamDataRef*>(block->mEntry74);
    if (entry == NULL)
        return -1;
    return entry->mShort08;
}

int getParamRefS16B(CActParamData* data) {
    ParamRefEntryBlk* block = reinterpret_cast<ParamRefEntryBlk*>(&data->mSubA.mField00);
    if (data->mSubA.mField74 == 0)
        block = reinterpret_cast<ParamRefEntryBlk*>(&data->mSubB.mField00);
    CActParamDataRef* entry = reinterpret_cast<CActParamDataRef*>(block->mEntry74);
    if (entry == NULL)
        return -1;
    return entry->mShort0A;
}

u32 actParamZero0() {
    return 0;
}



void initParamDefaults(){}
void setupParamData(){}
void calcFloatField(){}
void findByteInArray(){}
void updateFloatInterp(){}
void setupWithFlag(){}
void processDataBlock(){}
void setupWithFlagAlt(){}
void copyParamBlock(){}
void iterLinkedList(){}

void IActParamEvent::actParamNop0(CModelDispParent*, int, int) {}

int getParamByteSel(CActParamData* data, u32 sel) {
    if (sel != 0) {
        return data->mSubB.mByte64;
    }
    return data->mSubA.mByte64;
}

unsigned char getActParamByteBySel(unsigned char* p, int sel) {
    if (sel != 0) {
        return p[0x344];
    }
    return p[0x2c4];
}

void checkBothBlocks(){}
void validateBlockData(){}
void processBlockCore(void* data);
void callBlockAt2E0(void* data) { processBlockCore((u8*)static_cast<CActParamData*>(data)->getResetBlock2E0()); }

void IActParamEvent::onBattleEntry(void*) {}
void IActParamEvent::driveRequest(void*, CfMoveParam*) {}
void IActParamEvent::dispatchRequest(void*, const CfMoveReqParam*) {}
void IActParamEvent::driveMoveSounds(void*, CfMoveSndParam*) {}

void processWithFlag24(){}

void IActParamEvent::matchIdSetRegion(void*, u32) {}
void IActParamEvent::driveTransition(void*, u32, u32, u32, u32) {}
void IActParamEvent::triggerCamShake(void*, CfMoveCd460Arg*) {}

void checkBlockBitFlag(){}
void checkType3Data(){}
void initDataEntries(){}
void findEntryByIndex(){}
void processCode29(){}
void processCode29Ext(){}
void storeResult(){}
void processDataArray(){}
void getFloatFieldA(){}
void getFloatFieldB(){}
void resetBlockFields(){}

void* getSubObjPlus14(void* param) {
    CActParamDataSub* val = static_cast<CActParamDataSub*>(static_cast<CActParamData*>(param)->mSubB.mPtr14);
    return val ? &val->mPtr14 : 0;
}

void hasAnyFieldSet(){}
void saveStateFields(){}
void clearStateFields(){}

int getShortValue_A(void* data) {
    u32* p = (u32*)data;
    void* ptr = p[0x2D4/4] ? (void*)p[0x2D4/4] : (void*)p[0x354/4];
    return ptr ? *(s16*)((u32)ptr + 0x08) : -1;
}

s16 getShortValue_B(void* data) {
    u32* p = (u32*)data;
    void* ptr = p[0x2D4/4] ? (void*)p[0x2D4/4] : (void*)p[0x354/4];
    return ptr ? *(s16*)((u32)ptr + 0x0A) : -1;
}

void clearTwoFields(void* data) {
    u32* p = (u32*)data;
    p[0x2D4/4] = 0;
    p[0x354/4] = 0;
}

void getDataFromOffset48(){}

void* getNonNullPtr(void* param) {
    u32* p = (u32*)param;
    if (p[0x274/4]) {
        void* ptr = (void*)p[0x2D8/4];
        if (ptr) return ptr;
    }
    if (p[0x2F4/4]) {
        void* ptr = (void*)p[0x358/4];
        if (ptr) return ptr;
    }
    return 0;
}

bool alwaysFalse_1() { return false; }

// Former actCallVt pads removed - callers now use typed CActParamAnim methods directly.
void actParamThunk_1(){}
void actParamThunk_2(){}

// Former former pad pad removed - wrappers now forward to CActParamAnim.
void actAnimVt90(void* anim, u32 a);
void actAnimVt94(void* anim, u32 a);
void actAnimVt30(void* anim, u32 a);
int actAnimSlot03(void* anim, u32 a);
int actAnimSlot04(void* anim, u32 a);
int actAnimSlot05(void* anim, u32 a);
int actAnimSlot06(void* anim, int a);
int actAnimSlot07(void* anim, u32 a);
int actAnimSlot08(void* anim, u32 a);
int actAnimSlot09(void* anim, u32 a);
int actAnimSlot10(void* anim, u32 a);
int actAnimSlot11(void* anim, u32 a);
int actAnimSlot12(void* anim, u32 a);
int actAnimSlot13(void* anim, u32 a);
int actAnimSlot14(void* anim, u32 a);
int actAnimSlot15(void* anim, u32 a);
int actAnimSlot16(void* anim, u32 a);
int actAnimSlot17(void* anim, u32 a);
int actAnimSlot19(void* anim, u32 a);
int actAnimSlot20(void* anim, u32 a);
int actAnimSlot21(void* anim, u32 a);
int actAnimSlot22(void* anim, u32 a);
int actAnimSlot23(void* anim, u32 a);
int actAnimSlot24(void* anim, u32 a);
int actAnimSlot25(void* anim, u32 a);
int actAnimSlot26(void* anim, u32 a);
int actAnimSlot27(void* anim, u32 a);
int actAnimSlot28(void* anim, u32 a);
int actAnimSlot29(void* anim, u32 a);
int actAnimSlot30(void* anim, int a);
int actAnimSlot31(void* anim, u32 a);

// getLiveParamPtr: sub-object selector: prefers the A-side pointer when the A
// gate byte and pointer are both live, otherwise falls back to the B side.
extern "C" void* getLiveParamPtr(CActParamData* data) {
    if (data->mSubA.mPtr14 != 0) {
        void* p = data->mSubA.mPtr78;
        if (p != 0) {
            return p;
        }
    }
    if (data->mSubB.mPtr14 != 0) {
        void* p = data->mSubB.mPtr78;
        if (p != 0) {
            return p;
        }
    }
    return 0;
}

// flushParamPair: flush the pending tag/value pair of sub-object A (sel == 0)
// or B (sel != 0), then notify the callback object at 0x24 via its vt+0x28
// slot with the data object, the two vals words, and the getAnimTick tick.
void flushParamPair(void* data, u32 sel) {
    CActParamData* paramData = static_cast<CActParamData*>(data);
    // Word view of the selected 0x80-byte reset block (A at 0x260, B at 0x2E0).
    u32* blk = sel != 0 ? (u32*)&paramData->mSubB.mField00 : (u32*)&paramData->mSubA.mField00;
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
    if (paramData->mField24 == 0) {
        return;
    }
    u32 tick = getAnimTick(static_cast<ActParamData388*>(paramData->mEntry04));
    reinterpret_cast<IActParamEvent*>(paramData->mField24)
        ->driveTransition(static_cast<ActParamData388*>(paramData->mEntry04), blk[3], blk[5], blk[2],
                          tick);
}

void actParamThunk_32(){}
void actParamThunk_33(){}
void actParamThunk_34(){}
void actParamThunk_35(){}
void actParamThunk_36(){}
void actParamThunk_37(){}
void actParamThunk_38(){}
void actParamThunk_39(){}
void actParamThunk_40(){}
void actParamThunk_41(){}
void actParamThunk_42(){}
void actParamThunk_43(){}
void actParamThunk_44(){}
void actParamThunk_45(){}
void actParamThunk_46(){}
void actParamThunk_47(){}

// Former actCallVt* stubs removed.

bool alwaysFalse_2() { return false; }
bool alwaysFalse_3() { return false; }
bool alwaysFalse_4() { return false; }

void setterBit29_A(){}
void setterBit29_B(){}
void setterBit29_C(){}
void setterBit29_D(){}
void setterBit29_E(){}
void setterBit28_A(){}
void setterBit28_B(){}
void setterBit29_F(){}
void setterBit29_G(){}
void setterBit29_H(){}
void setterBit29_I(){}
void setterBit29_J(){}
void setterBit28_C(){}
void setterBit29_K(){}
void setterBit28_D(){}
void setterBit28_E(){}
void setterBit29_L(){}
void setterBit29_M(){}
void setterBit28_F(){}
void setterBit28_G(){}
void setterBit29_N(){}
void setterBit28_H(){}
void setterBit29_O(){}
void setterBit28_I(){}
void setterBit29_Find(){}
void setterBit28_J(){}
void setterBit0_ShortPair(){}
void setterBit1_ShortPair(){}

// Flag-gated setters: when bit 2 of `flags` is set, store `val` into the
// destination field; always return 0.
int setParamWord25C(u32 flags, CActParamSet25C* dst, void* unused, u32 val) {
    if ((flags & 4) == 0) return 0;
    dst->field_0x25C = val;
    return 0;
}

u32 actParamZero1() {
    return 0;
}

u32 actParamZero2() {
    return 0;
}

u32 actParamZero3() {
    return 0;
}

int setParamWord18(u32 flags, CActParamSet18* dst, void* unused, u32 val) {
    if ((flags & 4) == 0) return 0;
    dst->field_0x18 = val;
    return 0;
}

int setParamWord74(u32 flags, void* unused, CActParamSet74* dst, u32 val) {
    if ((flags & 4) == 0) return 0;
    dst->field_0x74 = val;
    return 0;
}

int setParamWord78(u32 flags, void* unused, CActParamSet78* dst, u32 val) {
    if ((flags & 4) == 0) return 0;
    dst->field_0x78 = val;
    return 0;
}

// Flag-gated float copy: when bit 2 of `flags` is set, copy the float from
// src+0x08 to dst+0x14; always return 0.
int copyParamFlt14(u32 flags, CActParamFloatDst14* dst, void* unused, const CActParamFloatSrc08* src) {
    if ((flags & 4) == 0) return 0;
    dst->mFloat14 = src->mFloat08;
    return 0;
}

void buildVTable() {}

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
void resetParamShorts(CActParamData* data) {
    data->mField258 = 0;
    for (int i = 0; i < 32; i++) {
        data->mShorts218[i] = 0xFFFF;
    }
}
// True when any inline byte entry equals `value`.
extern "C" bool hasParamByteVal(CActParamByteList* list, u8 value) {
    int count = list->mCount2C;
    for (int i = 0; i < count; i++) {
        if (value == list->mEntries[i]) {
            return true;
        }
    }
    return false;
}
// Stamp the halfword of the node whose extent covers `target` into the next
// slot of the 0x218 short table; the index-or-zero trick yields 0x8000 for
// any nonzero search index (retail neg/or/srawi sequence).
// Duplicated inline at both call sites to match retail codegen.
#define ACTPARAM_STAMP_SHORT(selfP, targetP)                                   \
    do {                                                                       \
        u32 cnt = (selfP)->mCount210;                                          \
        u32 idx = 0;                                                           \
        ActParamT1Node* hit = reinterpret_cast<ActParamT1Node*>(targetP);      \
        while (cnt > 0) {                                                      \
            ActParamT1Node* nd =                                               \
                static_cast<ActParamT1Node*>((selfP)->mNodes1F0[idx]);         \
            hit = nd;                                                          \
            if (!((u32)nd > (u32)(targetP)) &&                                 \
                (u32)nd + nd->mSize04 > (u32)(targetP)) {                      \
                break;                                                         \
            }                                                                  \
            idx++;                                                             \
            cnt--;                                                             \
        }                                                                      \
        u16 val = *reinterpret_cast<u16*>(&hit->mSize04);                      \
        if (idx != 0)                                                          \
            val |= 0x8000;                                                     \
        (selfP)->mShorts218[(selfP)->mField258] = val;                         \
        u32 next = (selfP)->mField258 + 1;                                     \
        (selfP)->mField258 = next;                                             \
        if (next >= 0x20)                                                      \
            (selfP)->mField258 = 0;                                            \
    } while (0)

void updateParamFloats(CActParamData* paramData, float arg1, float arg2);
u32 evalParamBySlot(CActParamData* data, u32* out, u32 paramIdx, u8 initFlag,
                  u32 gate) {
    if (data->mByte216 == 0) {
        data->mByte216 = initFlag;
    }
    // Sticky enable byte OR bit15 of sub-object A's mode word.
    u32 modeWord = data->mSubA.mField00;
    data->mByte216 = (data->mByte216 | ((modeWord >> 15) & 1)) != 0;

    // First three guards share one fail block in retail.
    if (data->mNode08 == NULL || paramIdx == 0 || paramIdx >= 0x68) {
        *out = 0xFFFFFFFF;
        return 0;
    }
    u32* entry = &data->mWords30[paramIdx];
    if (*entry == 0) {
        *out = 0xFFFFFFFF;
        return 0;
    }
    if ((modeWord & 0x400) != 0) {
        data->mByte216 = 1;
    }
    ActParamT1Src* rec = reinterpret_cast<ActParamT1Src*>(*entry);

    if ((rec->mField0C & 0x400) != 0 && gate == 0 && data->mByte216 == 0) {
        // Sub-object B pass.
        if (rec->mPtr08 != NULL) {
            data->mSubB.mField08 = data->mSubB.mField0C;
            data->mSubB.mField0C = (u32)rec->mPtr08;
        }
        // Retail re-reads the entry for the walk call (the byte store
        // above blocks CSE of the load, but the slot address stays live).
        if (evalParamRecord(data, reinterpret_cast<ActParamT1Src*>(*entry),
                          1, 0) != 0) {
            data->mSubB.mFloat50 = lbl_eu_80665F80;
            data->mSubB.mFloat54 = lbl_eu_80665F80;
            data->mSubB.mField58 = 0;
            *out = 0xFFFFFFFF;
            return 0;
        }
        // Locate the owning slot key whose node extent covers rec.
        // Retail walks a 4-byte cursor based at the object start, keeping
        // the 0x1F0 slot offset as a constant displacement.
        u32 res;
        ActParamT1Node* nd;
        s32 idx = 0;
        s32 cnt = data->mCount210;
        ActParamT1Node** cur = reinterpret_cast<ActParamT1Node**>(data);
        for (; idx < cnt; ++cur, ++idx) {
            nd = cur[0x7C];
            u32 sz = nd->mSize04;
            if ((u32)nd < (u32)rec && (u32)nd + sz > (u32)rec) {
                res = (u32)data->mKeys1D0[idx];
                goto foundB;
            }
        }
        res = 0;
    foundB:
        data->mSubB.mField34 = res;
        evalParamChain(data, out, reinterpret_cast<u32>(rec), data->mByte216, gate);
        data->mSubB.mFloat50 = lbl_eu_80665F80;
        data->mSubB.mFloat54 = lbl_eu_80665F80;
        data->mSubB.mField58 = 0;
        return 1;
    }
    // Sub-object A pass.
    if (rec->mPtr08 != NULL) {
        data->mSubA.mField08 = data->mSubA.mField0C;
        data->mSubA.mField0C = (u32)rec->mPtr08;
    }
    if (evalParamRecord(data, reinterpret_cast<ActParamT1Src*>(*entry), 0,
                      0) != 0) {
        data->mSubA.mFloat50 = lbl_eu_80665F80;
        data->mSubA.mFloat54 = lbl_eu_80665F80;
        data->mSubA.mField58 = 0;
        *out = 0xFFFFFFFF;
        return 0;
    }
    u32 res;
    ActParamT1Node* nd;
    s32 idx = 0;
    s32 cnt = data->mCount210;
    ActParamT1Node** cur = reinterpret_cast<ActParamT1Node**>(data);
    for (; idx < cnt; ++cur, ++idx) {
        nd = cur[0x7C];
        u32 sz = nd->mSize04;
        if ((u32)nd < (u32)rec && (u32)nd + sz > (u32)rec) {
            res = (u32)data->mKeys1D0[idx];
            goto foundA;
        }
    }
    res = 0;
foundA:
    data->mSubA.mField34 = res;
    evalParamChain(data, out, reinterpret_cast<u32>(rec), data->mByte216, gate);
    data->mSubA.mFloat50 = lbl_eu_80665F80;
    data->mSubA.mFloat54 = lbl_eu_80665F80;
    data->mSubA.mField58 = 0;
    return 0;
}

// Retail-shaped stamp variant used by evalParamRecord: loads the target's
// halfword before the scan, walks the node array through a running cursor,
// and derives the 0x8000 flag from a neg/or/srawi boolean of the scan index.
// Open-item packet (evalParamRecord @ best 63 mismatches = 50 structural + 13
// reg_swap, size-exact 476B, 5 reloc-drift sites in the lis/stw/addi window):
// - Tried & ruled out this session: off-load hoisted above the global store
//   (scheduler still swaps stw/addi-r29); goto check/body/advance shared-tail
//   form (+8B, duplicated li r3,0 exits); while(true) early-return form (+8B);
//   handlers-local materialization before the store (reg swap r28/r29, worse);
//   indexed nodes[idx] do-while countdown (MWCC strength-reduces to pointer
//   walk, -16B); p-nodes idx derivation after loop (+8B); explicit
//   (-idx|idx)>>31 booleanize (-8B, MWCC folds it differently); down-counter
//   `left`/up-counter idx while-loop over mNodes1F0[idx] (reaches mtctr+guard
//   shape but MWCC still materializes base via addi r5,r30,0x1f0 then walks,
//   -16B); folded cur=data+*(u16*)data (identical output); if/else sub instead
//   of ternary (identical output); peeled do-while with trailing --cnt
//   condition (bdnz candidate, -16B/84).
// - Best ordering found: sub ternary -> off load -> cur -> global store LAST.
//   Store-last fixes the lhz placement (63 vs 64/66); remaining top-window diff
//   is only the stw/addi-r29 pair swap around the sActParamTbl1 LO reloc.
//   tbl-local hoisting between them swaps sub/table coloring (68) - ruled out.
// - Residual walls: (a) retail stamp scan uses mtctr/bdnz with separate idx
//   counter; unit-locked -O4 gives addic./bdnz pointer-walk only (wall #6);
//   (b) top-of-function scheduling of lhz/lis/stw/addi interleaving around the
//   spActParamGlobalTable sda21 store and sActParamTbl1 HA/LO split - reloc drift
//   sites 0x30-0x3e all live in this 4-instruction window; (c) mr-vs-or r5
//   forms and lwz r0 vs r3 count-load reg choice track the same coloring.
#define ACTPARAM_STAMP_SHORT_B(selfP, targetP)                                 \
    do {                                                                       \
        u32 cnt = (selfP)->mCount210;                                          \
        u32 idx = 0;                                                           \
        u16 oldVal = *reinterpret_cast<u16*>(                                  \
            reinterpret_cast<u8*>(targetP) + 4);                               \
        ActParamT1Node** nodes =                                               \
            reinterpret_cast<ActParamT1Node**>((selfP)->mNodes1F0);            \
        if (cnt > 0) {                                                         \
            ActParamT1Node* nd = nodes[0];                                     \
            while (!((u32)nd > (u32)(targetP)) &&                              \
                   !((u32)nd + nd->mSize04 > (u32)(targetP))) {                \
                ++nodes;                                                       \
                ++idx;                                                         \
                if (--cnt == 0) {                                              \
                    break;                                                     \
                }                                                              \
                nd = *nodes;                                                   \
            }                                                                  \
        }                                                                      \
        u32 msk = -(u32)(idx != 0);                                            \
        u32 bit = msk & 0x8000;                                                \
        u32 slot = (selfP)->mField258;                                         \
        (selfP)->mShorts218[slot] =                                            \
            (u16)(oldVal | (bit & 0xFFFF));                                    \
        u32 next = slot + 1;                                                   \
        (selfP)->mField258 = next;                                             \
        if (next >= 0x20)                                                      \
            (selfP)->mField258 = 0;                                            \
    } while (0)

int evalParamRecord(CActParamData* paramData, void* data, int sel, u32 gate) {
    // sel picks which sub-object receives the record walk.
    u8* sub;
    if (sel != 0) {
        sub = reinterpret_cast<u8*>(paramData->getResetBlock2E0());
    } else {
        sub = reinterpret_cast<u8*>(&paramData->mSubA.mField00);
    }
    u16 off = *reinterpret_cast<u16*>(data);
    u8* cur = reinterpret_cast<u8*>(data) + off;
    // Register the sub-object in the global registration slot.
    *reinterpret_cast<u32*>(&spActParamGlobalTable) = reinterpret_cast<u32>(sub);
    while (*reinterpret_cast<u16*>(cur + 2) > 1) {
        u16 type = *reinterpret_cast<u16*>(cur + 2);
        // gate==0 or a type-2/0x29 record avoids the early exit; only 0x29
        // records actually dispatch through the handler table.
        if (gate == 0 || type == 0x29 || type == 2) {
            if (type == 0x29 && sActParamTbl1[type](2, paramData, sub, cur) != 0) {
                ACTPARAM_STAMP_SHORT_B(paramData, cur);
                ACTPARAM_STAMP_SHORT_B(paramData, data);
                return 1;
            }
        }
        cur += *reinterpret_cast<u16*>(cur);
    }
    return 0;
}
void walkParamRecords(CActParamData* paramData, ActParamD3CMember* member);
// Open-item packet (evalParamChain @ ~92%, size-exact 0x1c0, no reloc drift):
// - Fixed this session: proper types (CActParamData* / ActParamT1Src* params,
//   struct field access instead of raw u8* offsets) cut structural 112 -> 2.
// - Residual (35 = 33 reg_swap + 2 structural):
//   (a) Callee-saved color cycle rotated by one start position: retail ranks
//       sub=r28, data=r29, out=r30, rec=r31; ours rec=r28, sub=r29, data=r30,
//       out=r31 - SAME cycle (sub,data,out,rec), different assignment start.
//       Matches MWCC_CASES "Param-save birth order" OPEN wall (repo_proven,
//       no source lever). Tried & ruled out this session: decl order of sub
//       (top uninit / top init / mid), unified ret var, early short-lived
//       modeWord temp (no change), guard operand swap (regresses to 46),
//       single-shared-fail && chain (MWCC does NOT tail-dup here: 432B, 82
//       structural), single-exit if/else-if chain with unified result var
//       (compiles BYTE-IDENTICAL to the early-return form - branch shapes
//       are already canonical; do not retry either form).
//   (b) 2 branch-condition inversions (bc 4,2 vs bc 12,2) likely coupled to
//       the same coloring/layout pass.
// - Confirmed semantics: active==0 (NOT !=0) gates the bit10 sub-select;
//   retail fail blocks are DUPLICATED per guard (two separate early-return
//   guards, not one shared tail); sub uses li0/tests/li1 form, not ternary.
u32 evalParamChain(void* dataRaw, u32* out, u32 recRaw, u32 initFlag, u32 gate) {
    CActParamData* data = static_cast<CActParamData*>(dataRaw);
    ActParamT1Src* rec = reinterpret_cast<ActParamT1Src*>(recRaw);
    if (data->mByte216 == 0) {
        data->mByte216 = initFlag;
    }
    // Effective enable state: sticky byte OR bit15 of the mode word at 0x260.
    int active = data->mByte216;
    active |= (data->mSubA.mField00 & 0x8000) >> 15;
    active = (active != 0);
    data->mByte216 = (u8)active;

    if (rec == NULL || data->mNode08 == NULL) {
        *out = 0xFFFFFFFF;
        return 0;
    }
    if (rec->mType2 != 0) {
        *out = 0xFFFFFFFF;
        return 0;
    }
    // bit10 of the flags word selects the sub-object-B state block, but only
    // while the action is gated off and currently disabled.
    int sub = 0;
    if ((rec->mField0C & 0x400) != 0 && gate == 0 && active == 0) {
        sub = 1;
    }
    int result;
    if (evalParamRecord(data, rec, sub, 1) != 0) {
        if (sub != 0) {
            data->mSubB.mFloat50 = lbl_eu_80665F80;
            data->mSubB.mFloat54 = lbl_eu_80665F80;
            data->mSubB.mField58 = 0;
        } else {
            data->mSubA.mFloat50 = lbl_eu_80665F80;
            data->mSubA.mFloat54 = lbl_eu_80665F80;
            data->mSubA.mField58 = 0;
        }
        *out = 0xFFFFFFFF;
        result = 0;
    } else if (sub != 0) {
        // Sub-object B pass: a successful walk arms the byte214 flag.
        walkParamRecords(data, reinterpret_cast<ActParamD3CMember*>(
                                data->getResetBlock2E0()));
        int ret = (int)(intptr_t)initParamBlock(
            reinterpret_cast<ActParamT1Host*>(data),
            reinterpret_cast<ActParamT1Dst*>(data->getResetBlock2E0()), rec);
        *out = (u32)ret;
        if (ret >= 0) {
            data->mByte214 = 1;
        }
        result = 1;
    } else {
        // Sub-object A pass; on miss also reset B unless flag bit11 suppresses it.
        walkParamRecords(data, reinterpret_cast<ActParamD3CMember*>(&data->mSubA.mField00));
        if ((rec->mField0C & 0x800) == 0) {
            walkParamRecords(data, reinterpret_cast<ActParamD3CMember*>(
                                    data->getResetBlock2E0()));
        }
        int ret2 = (int)(intptr_t)initParamBlock(
            reinterpret_cast<ActParamT1Host*>(data),
            reinterpret_cast<ActParamT1Dst*>(&data->mSubA.mField00), rec);
        *out = (u32)ret2;
        data->mByte214 = 0;
        result = 0;
    }
    return result;
}


// Full initializer for the parameter data object: resets every sub-object
// field to its default constant, clears the short table to -1, zeroes the
// inline record area, then optionally registers the first key/node pair.
void initActParamData(CActParamData* paramData, void* entry, void* obj, void* nodeA,
                   void* nodeB) {
    paramData->mEntry04 = entry;
    unlinkParamRecs(reinterpret_cast<CActParamLinkTable*>(paramData), (int)nodeA,
                    reinterpret_cast<CActParamRecStream*>(nodeB));

    // Sub-object A defaults
    paramData->mSubA.mField00 = 0;
    paramData->mSubA.mField04 = 0;
    paramData->mSubA.mField08 = 0;
    paramData->mSubA.mField0C = 0;
    paramData->mSubA.mField10 = 0;
    paramData->mSubA.mPtr14 = 0;
    paramData->mSubA.mField18 = 0;
    paramData->mSubA.mField1C = 0;
    paramData->mSubA.mField20 = 0;
    paramData->mSubA.mFloat24 = 8.0f;
    paramData->mSubA.mFloat28 = -1.0f;
    paramData->mSubA.mFloat2C = -1.0f;
    paramData->mSubA.mByte30 = 0;
    paramData->mSubA.mByte31 = 0;
    paramData->mSubA.mFloat40 = 0.0f;
    paramData->mSubA.mFloat44 = 0.0f;
    paramData->mSubA.mField48 = 0;
    paramData->mSubA.mField34 = 0;
    paramData->mSubA.mField38 = 0;
    paramData->mSubA.mStr3C = 0;
    paramData->mSubA.mField4C = 0;
    paramData->mSubA.mFloat50 = 0.0f;
    paramData->mSubA.mFloat54 = 0.0f;
    paramData->mSubA.mField58 = 0;
    paramData->mSubA.mField5C = 0;
    paramData->mSubA.mField60 = 0;
    paramData->mSubA.mByte64 = 0;
    paramData->mSubA.mFloat68 = 0.0f;
    paramData->mSubA.mField6C = 0;
    paramData->mSubA.mFloat70 = -1.0f;
    paramData->mSubA.mField74 = 0;
    paramData->mSubA.mPtr78 = 0;
    paramData->mSubA.mShort7C = -1;
    // Sub-object B defaults
    paramData->mSubB.mField00 = 0;
    paramData->mSubB.mField04 = 0;
    paramData->mSubB.mField08 = 0;
    paramData->mSubB.mField0C = 0;
    paramData->mSubB.mField10 = 0;
    paramData->mSubB.mPtr14 = 0;
    paramData->mSubB.mField18 = 0;
    paramData->mSubB.mField1C = 0;
    paramData->mSubB.mField20 = 0;
    paramData->mSubB.mFloat24 = 8.0f;
    paramData->mSubB.mFloat28 = -1.0f;
    paramData->mSubB.mFloat2C = -1.0f;
    paramData->mSubB.mByte30 = 0;
    paramData->mSubB.mByte31 = 0;
    paramData->mSubB.mFloat40 = 0.0f;
    paramData->mSubB.mFloat44 = 0.0f;
    paramData->mSubB.mField48 = 0;
    paramData->mSubB.mField34 = 0;
    paramData->mSubB.mField38 = 0;
    paramData->mSubB.mStr3C = 0;
    paramData->mSubB.mField4C = 0;
    paramData->mSubB.mFloat50 = 0.0f;
    paramData->mSubB.mFloat54 = 0.0f;
    paramData->mSubB.mField58 = 0;
    paramData->mSubB.mField5C = 0;
    paramData->mSubB.mField60 = 0;
    paramData->mSubB.mByte64 = 0;
    paramData->mSubB.mFloat68 = 0.0f;
    paramData->mSubB.mField6C = 0;
    paramData->mSubB.mFloat70 = -1.0f;
    paramData->mSubB.mField74 = 0;
    paramData->mSubB.mPtr78 = 0;
    paramData->mSubB.mShort7C = -1;
    // Top-level fields
    paramData->mFloat14 = 22.0f;
    paramData->mField1C = -1;
    paramData->mField20 = -1;
    paramData->mField24 = 0;
    paramData->mCount210 = 0;
    paramData->mNode0C = 0;
    paramData->mNode08 = 0;
    paramData->mPtr18 = 0;
    paramData->mByte214 = 0;
    paramData->mByte216 = 0;
    paramData->mField2C = 0;
    paramData->mField25C = 0;
    paramData->mField258 = 0;
    for (int i = 0; i < 32; i++) {
        paramData->mShorts218[i] = 0xFFFF;
    }
    // Zero the inline record area in 0x20-byte chunks. The cursor stays at
    // the object base with fixed offsets (retail shape).
    u32* cur = reinterpret_cast<u32*>(paramData);
    int n = 13;
    do {
        cur[0x0C] = 0;
        cur[0x0D] = 0;
        cur[0x0E] = 0;
        cur[0x0F] = 0;
        cur[0x10] = 0;
        cur[0x11] = 0;
        cur[0x12] = 0;
        cur[0x13] = 0;
        cur += 8;
    } while (--n);
    // Optional first node registration.
    paramData->mObj10 = obj;
    if (nodeA != 0 && nodeB != 0) {
        paramData->mNode0C = nodeB;
        paramData->mNode08 = reinterpret_cast<u8*>(nodeB) + 0x20;
        registerParamSlots(reinterpret_cast<CActParamLinkTable*>(paramData),
                      reinterpret_cast<CScnItemAnim*>(nodeA),
                      static_cast<ActParamStackNode*>(nodeB));
        u32 cnt = paramData->mCount210;
        paramData->mKeys1D0[cnt] = nodeA;
        cnt = paramData->mCount210;
        paramData->mNodes1F0[cnt] = nodeB;
        paramData->mCount210 = cnt + 1;
    }
}

// Per-frame update of both sub-object float blocks: shift current into the
// shadow slot, accumulate the entry's threshold float, then recompute the
// crossed-threshold flag and streak counters.
void updateParamFloats(CActParamData* paramData, float arg1, float arg2) {
    // Sub-object A
    // References keep the store program-order (retail scheduling).
    float& prevA = paramData->mSubA.mFloat50;
    float& curA = paramData->mSubA.mFloat54;
    prevA = curA;
    paramData->mSubA.mFloat54 = arg1;
    u32 countA = paramData->mSubA.mField5C + 1;
    ActParamData388* entryA = static_cast<ActParamData388*>(paramData->mEntry04);
    paramData->mSubA.mField5C = countA;
    float incA = entryA->mFloat388;
    paramData->mSubA.mFloat68 = paramData->mSubA.mFloat68 + incA;
    if (static_cast<CActParamAnim*>(paramData->mObj10)->calcAnimBlendWeight(0)) {
        paramData->mSubA.mField60 = paramData->mSubA.mField60 + 1;
    }
    u8 fireA;
    if (paramData->mSubA.mField00 & 0x4000) {
        fireA = (paramData->mSubA.mFloat54 < paramData->mSubA.mFloat50 && paramData->mSubA.mFloat68 > 1.0f)
                    ? 1
                    : 0;
    } else {
        fireA = 0;
    }
    paramData->mSubA.mByte64 = fireA;
    if (paramData->mSubA.mFloat54 < paramData->mSubA.mFloat50) {
        paramData->mSubA.mFloat50 = paramData->mSubA.mFloat54 - 1.0f;
    }
    if (paramData->mSubA.mFloat54 == paramData->mSubA.mFloat50) {
        paramData->mSubA.mField58 = paramData->mSubA.mField58 + 1;
    } else {
        paramData->mSubA.mField58 = 0;
    }
    // Sub-object B (mirror of A)
    float& prevB = paramData->mSubB.mFloat50;
    float& curB = paramData->mSubB.mFloat54;
    prevB = curB;
    paramData->mSubB.mFloat54 = arg2;
    u32 countB = paramData->mSubB.mField5C + 1;
    ActParamData388* entryB = static_cast<ActParamData388*>(paramData->mEntry04);
    paramData->mSubB.mField5C = countB;
    float incB = entryB->mFloat388;
    paramData->mSubB.mFloat68 = paramData->mSubB.mFloat68 + incB;

    if (static_cast<CActParamAnim*>(paramData->mObj10)->calcAnimBlendWeight(1)) {
        paramData->mSubB.mField60 = paramData->mSubB.mField60 + 1;
    }
    u8 fireB;
    if (paramData->mSubB.mField00 & 0x4000) {
        fireB = (paramData->mSubB.mFloat54 < paramData->mSubB.mFloat50 &&
                 paramData->mSubB.mFloat68 > 1.0f)
                    ? 1
                    : 0;
    } else {
        fireB = 0;
    }
    paramData->mSubB.mByte64 = fireB;
    if (paramData->mSubB.mFloat54 < paramData->mSubB.mFloat50) {
        paramData->mSubB.mFloat50 = paramData->mSubB.mFloat54 - 1.0f;
    }
    if (paramData->mSubB.mFloat54 == paramData->mSubB.mFloat50) {
        paramData->mSubB.mField58 = paramData->mSubB.mField58 + 1;
    } else {
        paramData->mSubB.mField58 = 0;
    }
    if (paramData->mSubA.mField00 & 0x1000000) {
        setAnimGate();
    }
}
// Step to the next record in the chain.
static inline CActParamWalkRec* advanceWalkRec(CActParamWalkRec* rec) {
    return (CActParamWalkRec*)((u8*)rec + rec->mOffset0);
}

// Walk the type-9 record chain at +0x278; each type-9 record with a zero
// selector triggers the vt+0x0C callback on the host's interface pointer.
void walkParamType9(ActParamWalkHost* host) {
    if (host->mRec278 == 0) {
        return;
    }
    CActParamWalkRec* rec = advanceWalkRec(host->mRec278);
    // Retail shares one type-dispatch block between the loop back-edge and
    // the initial entry; express that shape directly.
    goto check;
body:
    if (rec->mSel08 == 0 && host->mIf24 != 0) {
        host->mIf24->actParamNop0(reinterpret_cast<CModelDispParent*>(host->mField04),
                                  rec->mByte0A, rec->mByte0B);
    }
next:
    rec = advanceWalkRec(rec);
check:
    if (rec->mType2 > 1) {
        if (rec->mType2 == 9) {
            goto body;
        }
        goto next;
    }
}
// Stamp variant for walkParamContext: preloads the target's own halfword,
// scans the node array with a countdown counter plus a separate index
// (mtctr/bdnz + addi shape), and sets the 0x8000 flag iff the scan index
// is nonzero (-idx|idx)>>31 booleanize).
#define ACTPARAM_STAMP_SHORT_94(selfP, targetP)                                \
    do {                                                                       \
        u32 cnt = (selfP)->mCount210;                                          \
        s32 idx;                                                           \
        u16 oldVal =                                                           \
            *reinterpret_cast<u16*>(reinterpret_cast<u8*>(targetP) + 4);       \
        for (idx = 0; idx < cnt; idx++) {                                      \
            ActParamT1Node* nd =                                               \
                static_cast<ActParamT1Node*>((selfP)->mNodes1F0[idx]);       \
            if (!((u32)nd > (u32)(targetP)) &&                                 \
                (u32)nd + nd->mSize04 > (u32)(targetP)) {                      \
                break;                                                         \
            }                                                                  \
        }                                                                      \
        s32 sw = (s32)(-(s32)idx | (s32)idx) >> 31;                            \
        u32 slot = (selfP)->mField258;                                         \
        u32 next = slot + 1;                                                   \
        (selfP)->mShorts218[slot] =                                            \
            (u16)(oldVal | (sw & 0x8000));                                     \
        (selfP)->mField258 = next;                                             \
        if (next >= 0x20)                                                      \
            (selfP)->mField258 = 0;                                            \
    } while (0)

// sel flag: nonzero iff ctx IS this object's own sub-object-B reset block
// (retail tests with subf/cntlzw/srwi).
#define ACTPARAM_CTX_SEL(selfP, ctxP)                                          \
    (reinterpret_cast<u8*>(ctxP) == (selfP)->getResetBlock2E0())

// Walk the record chain with handler id 9, then run the ctx gate callbacks.
// Retail shares one type-check block between loop entry and back-edge (goto
// form) and keeps the type halfword live across the check into the dispatch.
int walkParamContext(CActParamData* paramData, void* ctx) {
    // ctx is one of the two real 0x80-byte reset blocks; use its actual
    // CActParamData members instead of an offset view.
    bool isB = ACTPARAM_CTX_SEL(paramData, ctx);
    void* rec14 = isB ? paramData->mSubB.mPtr14 : paramData->mSubA.mPtr14;
    if (rec14 == 0 || paramData->mObj10 == 0) {
        return 0;
    }
    // sel arg recomputed inline at each use (retail emits subf/cntlzw/srwi
    // at every site).
    if (evalParamRecord(paramData, rec14, ACTPARAM_CTX_SEL(paramData, ctx), 0) != 0) {
        return 1;
    }

    // Re-read mRec14 after the walk call (the opaque call blocks CSE, so
    // retail reloads the field here).
    void* rec14Reload = isB ? paramData->mSubB.mPtr14 : paramData->mSubA.mPtr14;
    u8* cur = reinterpret_cast<u8*>(rec14Reload) +
              *reinterpret_cast<u16*>(rec14Reload);
    u16 type;
    goto check;
body:
    // Every record type dispatches through the handler table; a nonzero
    // result registers the record and stops the walk.
    if (sActParamTbl1[type](9, paramData, ctx, cur) != 0) {
        ACTPARAM_STAMP_SHORT_94(paramData, cur);
        ACTPARAM_STAMP_SHORT_94(paramData, rec14);
        return 1;
    }
    cur += *reinterpret_cast<u16*>(cur);
check:
    type = *reinterpret_cast<u16*>(cur + 2);
    if (type > 1) {
        goto body;
    }

    // Gate callbacks: vt+0x1C with either context word (each site recomputes
    // the ctx-is-own-block flag), then vt+0xC4.
    u32 field1C = isB ? paramData->mSubB.mField1C : paramData->mSubA.mField1C;
    u32 field20 = isB ? paramData->mSubB.mField20 : paramData->mSubA.mField20;
    u32 field74 = isB ? paramData->mSubB.mField74 : paramData->mSubA.mField74;
    if (field1C != 0) {
        if (static_cast<CActParamAnim*>(paramData->mObj10)->dispatchAnimSlot(isB, field1C)) {
            return 1;
        }
    } else if (field20 != 0) {
        if (static_cast<CActParamAnim*>(paramData->mObj10)->dispatchAnimSlot(isB, field20)) {
            return 1;
        }
    }
    if (field74 != 0) {
        if (static_cast<CActParamAnim*>(paramData->mObj10)->checkDelayedAnim()) {
            return 1;
        }
    }
    return 0;
}
int checkParamBlks(void* data) {
    CActParamData* paramData = static_cast<CActParamData*>(data);
    // Walk the B reset block first, then the A block (retail order).
    int a = walkParamContext(paramData, reinterpret_cast<u8*>(&paramData->mSubB.mField00));
    int b = walkParamContext(paramData, reinterpret_cast<u8*>(&paramData->mSubA.mField00));
    return (b | a) != 0;
}
// Walk the record chain hanging off member+0x6C. Dispatch by record type:
// 9 = threshold-crossing event (gated on bit 9 of the stream mode word) that
// fires vt+0x0C on the +0x24 callback object, 0xF = range-gated event firing
// vt+0x18, 0x14 = forwarded to evalParamTiming. Retail shares one type-check
// block between loop entry and back-edge (goto form).
//
// Open-item packet (walkParamRecords @ best 200 mismatch / 155 structural /
// 45 reg_swap, 864B vs 924B):
// - Semantics fully reconstructed and verified against ASM (see handlers).
// - Fixed this session: union-based 0x4330 u16->double idiom with named
//   2^52 magic subtraction (plain (double)(u32) casts pool a TU-local
//   cookie and add f27/f28 saves); getAttachedAnimRate RETURNS the replacement time
//   (kept in f1 across the call) - fixing that dropped one callee-save fpr
//   and aligned the frame at 96B; evalParamTiming stub is extern "C"
//   (the unit is -inline noauto, so the bl reloc stays).
// - Residual walls:
//   (a) Callee-save color rotation, BOTH banks by exactly one position:
//       gprs retail self=r28,member=r29,cursor=r31,const=r27 vs ours
//       self=r27,member=r28,cursor=r29,const=r31; floats retail
//       F80=f29,F78=f30,magic=f31 vs ours F80=f31,F78=f29,magic=f30.
//       Same evalParamBase-family allocator wall as evalParamCb28/
//       evalParamChain ("Param-save birth order"). Ruled out: explicit
//       long-lived convHi variable (identical output - MWCC rematerializes
//       lis), hoisting base out of the loop (needed, but does not fix
//       rotation), disjunction forms (a<b||a==b) for cror sites (+40B
//       regression), shared function-scope cvt union (frame regressed to
//       112B), exact retail temp topology (shared flag var across both
//       blocks + per-block hit temps + ok/count-flag var - matches li
//       pattern closely but does not shift the color start; 864B),
//       convHi declared as the FIRST statement of the function
//       (byte-identical output - constant color is invariant to birth
//       position; both sides keep it in a persistent reg, retail r27 vs
//       ours r31, so the ranking key is not source order).
//   (b) Conversion scratch lands at sp+16 vs retail sp+8 - an extra 8-byte
//       spill slot sits below it in ours; source lever unknown.
//   (c) ~92B size gap: retail is LARGER; likely per-site code retail
//      duplicates that MWCC CSEs in ours. Call to evalParamTiming lands at
//      +0x2dc vs retail +0x338 for the same reason (layout shift).
// - Next experiments: none known at this opt level; revisit with the
//   family-level allocator insight or finer-grained diff tooling.
void walkParamRecords(CActParamData* paramData,
                                        ActParamD3CMember* member) {
    // Magic high word for every u16->double conversion below; declared first
    // so its live range ranks ahead of the parameter spills.
    u32 convHi = 0x43300000;
    ActParamD3CStream* stream = member->mStream6C;
    if (stream == NULL || paramData->mObj10 == NULL) {
        return;
    }
    u32 mode = stream->mField0C;
    u16 off = stream->mHeadOff00;
    // 2^52 magic shared by every u16->double conversion below.
    double base = 4503599627370496.0;
    u32 bitSel = (mode >> 9) & 1;
    // Single zero-compare operand: retail loads one pooled 0.0f and reuses it
    // at every zero test below (a folded literal 0.0f would pool a second,
    // separate zero and cost a callee-saved FPR).
    f32 zero = 0.0f;
    ActParamD3CRec* rec = reinterpret_cast<ActParamD3CRec*>(
        reinterpret_cast<u8*>(stream) + off);
    goto check;
body9:
    if (bitSel != 0) {
        // Convert the record's u16 to double via the 0x4330/2^52 idiom.
        union {
            u32 w[2];
            double d;
        } cvt;
        cvt.w[1] = rec->mShort08;
        cvt.w[0] = convHi;
        double val = cvt.d - base;
        if (zero == val) {
            // The callback returns the replacement time value.
            val = static_cast<CActParamAnim*>(paramData->mEntry04)->getAttachedAnimRate();
        }
        int en = 1;
        int arm = 1;
        int t = 0;
        if (val <= member->mFloat54) {
            int h = 0;
            if (val > member->mFloat50) {
                if (static_cast<ActParamData388*>(paramData->mEntry04)->mFloat388 >
                    zero) {
                    h = 1;
                }
            }
            if (h)
                t = 1;
        }
        if (t == 0) {
            int t2 = 0;
            if (val == member->mFloat54) {
                int h = 0;
                if (val == member->mFloat50) {
                    if (static_cast<ActParamData388*>(paramData->mEntry04)
                            ->mFloat388 > zero) {
                        h = 1;
                    }
                }
                if (h)
                    t2 = 1;
            }
            int keepArm = 0;
            if (t2 != 0) {
                if (member->mField58 < 1)
                    keepArm = 1;
            }
            if (keepArm == 0)
                arm = 0;
        }
        if (arm == 0) {
            if (!(val >= member->mFloat54))
                en = 0;
        }
        if (en == 0)
            goto advance;
        if (paramData->mField24 == 0)
            goto advance;
        reinterpret_cast<IActParamEvent*>(paramData->mField24)
            ->actParamNop0(static_cast<CModelDispParent*>(paramData->mEntry04), rec->mByte0A,
                           rec->mByte0B);
    }
    goto advance;
bodyF:
    {
        union {
            u32 w[2];
            double d;
        } cvt;
        cvt.w[1] = rec->mShort08;
        cvt.w[0] = convHi;
        double val = cvt.d - base;
        if (zero == val) {
            // The callback returns the replacement time value.
            val = static_cast<CActParamAnim*>(paramData->mEntry04)->getAttachedAnimRate();
        }
        int en;
        if (member->mFloat50 <= zero &&
            member->mFloat54 >= 8.0f) {
            en = 0;
        } else {
            en = 1;
            int flag = 0;
            int hit = 0;
            if (val <= member->mFloat54) {
                hit = 0;
                if (val > member->mFloat50) {
                    if (static_cast<ActParamData388*>(paramData->mEntry04)
                            ->mFloat388 > zero) {
                        hit = 1;
                    }
                }
                if (hit)
                    flag = 1;
            }
            if (flag == 0) {
                flag = 0;
                int arm = 0;
                if (val == member->mFloat54) {
                    int h = 0;
                    if (val == member->mFloat50) {
                        if (static_cast<ActParamData388*>(paramData->mEntry04)
                                ->mFloat388 > zero) {
                            h = 1;
                        }
                    }
                    if (h)
                        flag = 1;
                }
                if (flag != 0) {
                    if (member->mField58 < 1)
                        arm = 1;
                }
                if (arm == 0)
                    en = 0;
            }
        }
        if (en == 0) {
            // Retail reloads the short here for the secondary gate.
            u16 v = rec->mShort08;
            if (v != 0) {
                cvt.w[1] = v;
                cvt.w[0] = convHi;
                if (member->mFloat70 >= cvt.d - base)
                    goto advance;
            }
        }
        if (paramData->mField24 == 0)
            goto advance;
        reinterpret_cast<IActParamEvent*>(paramData->mField24)
            ->dispatchRequest(paramData->mEntry04, reinterpret_cast<CfMoveReqParam*>(rec));
    }
    goto advance;
body14:
    evalParamTiming(paramData, member, reinterpret_cast<ActParamD3CTimeRec*>(rec), 1);
    goto advance;
advance:
    rec = reinterpret_cast<ActParamD3CRec*>(reinterpret_cast<u8*>(rec) +
                                            rec->mOffset0);
check:
    u16 type = rec->mType2;
    if (type <= 1)
        return;
    if (type == 9)
        goto body9;
    if (type == 0xF)
        goto bodyF;
    if (type == 0x14)
        goto body14;
    goto advance;
}
// walkParamBlkB: r4 = this+0x2E0, tail-branch to walkParamRecords (retail addi r4,r3,0x2e0; b)
void walkParamBlkB(void* data) {
    CActParamData* paramData = static_cast<CActParamData*>(data);
    // Tail-branch to walkParamRecords with the B reset block (retail addi).
    walkParamRecords(paramData,
        reinterpret_cast<ActParamD3CMember*>(&paramData->mSubB.mField00));
}
// vtable-dispatch wrappers (retail: lwz r12,0(r3); lwz r12,N(r12); mtctr; bctr).
// A real C++ virtual call forces MWCC's r12 dispatch (fn-pointer form uses r4).
// Former former pad pads removed - actAnimVt34/B4/C4/D4 now forward to CActParamAnim virtuals (see below).
// Retail calls this out-of-line under an unmangled symbol; keep the stub
// opaque so callers emit the bl.
// evalParamTiming: threshold-crossing dispatcher for the type-0x14 records.
// Phase A (gate == 0) converts the record's first time word and runs the
// range/edge tests; phase B always runs with the second time word and can
// additionally fire while the time is still past the +0x54 bound.
// Firing invokes the callback object at paramData+0x24 (vt+0x24) with the entry
// object and a phase selector; the function returns whether it fired.
//
// Open-item packet (evalParamTiming @ best 175 mismatch = 133 structural + 42
// reg_swap, frame-aligned 32B, no extra callee saves):
// - Fixed this session: proper typed signature (CActParamData* /
//   ActParamD3CMember* / ActParamD3CTimeRec*), getAttachedAnimRate result ASSIGNED
//   to the converted time value (t = getAttachedAnimRate()) - keeps t in f1 across
//   the bctrl like retail and kills the f31 spill; single shared cvt union
//   for both phases (frame 48 -> 32); goto noFire shared zero-return tail
//   for the both-zero fail path + phase-B fail (210 -> 175).
// - Ruled out: single-exit ret/goto form (adds _savegpr_27/_restgpr_27,
//   239/219); inverted (!(range)) phase-A shape (same regression);
//   hoisted `const double base = 2^52 magic` local (248 - shifts the
//   magic load above the both-zero block); split load/subtract
//   (`t = cvt.d; t = t - ...`) - byte-identical output, no effect.
// - Residual walls:
//   (a) Phase-A conversion register assignment: retail loads the 2^52 magic
//       into f2 and the stack value into f1 (fsubs f1,f1,f2); ours swaps the
//       two lfd assignments. MWCC-internal scheduling of the lis/stw/lfd
//       window around the union stores - wall #11 family.
//   (b) Retail rematerializes lfs lbl_eu_80665F80/F78 at every compare site;
//       ours CSEs the constant into a register across opaque calls.
//   (c) ~100B size gap, retail larger; shared-tail shapes partially closed
//       by goto noFire but branch-target offsets still shift downstream.
int evalParamTiming(CActParamData* paramData,
                                       ActParamD3CMember* member,
                                       ActParamD3CTimeRec* rec, int gate) {
    if (paramData->mField24 == 0) {
        return 0;
    }
    if (rec->mTime08 == 0 && rec->mTime0A == 0) {
        // No time data: choose between the two anim-side state queries.
        if (checkAnimDist((CActParamAnim*)paramData->mEntry04, 0)) {
            reinterpret_cast<IActParamEvent*>(paramData->mField24)->matchIdSetRegion(
                paramData->mEntry04, 0);
            return 1;
        }
        if (callAttachFn(paramData->mEntry04, 0) == 0 && gate == 0) {
            // Shared no-fire exit with phase B below (retail .L_80055B14).
            goto noFire;
        }
        reinterpret_cast<IActParamEvent*>(paramData->mField24)->matchIdSetRegion(
            paramData->mEntry04, 1);
        return 1;
    }

    // Shared 0x4330/2^52 conversion scratch reused by both phases.
    union {
        u32 w[2];
        double d;
    } cvt;
    int fire = 0;
    if (gate == 0) {
        // Phase A: convert time word 1.
        cvt.w[1] = rec->mTime08;
        cvt.w[0] = 0x43300000;
        double t = cvt.d - 4503599627370496.0;
        if (t == lbl_eu_80665F80) {
            // The callback returns the replacement time value.
            t = static_cast<CActParamAnim*>(paramData->mEntry04)->getAttachedAnimRate();
        }
        if (member->mFloat50 <= 0.0f &&
            member->mFloat54 >= 8.0f) {
            // Already inside the passive range: never fire phase A.
            fire = 0;
        } else {
            fire = 1;
            int hit = 0;
            if (t <= member->mFloat54) {
                if (t > member->mFloat50) {
                    if (static_cast<ActParamData388*>(paramData->mEntry04)
                            ->mFloat388 > 0.0f) {
                        hit = 1;
                    }
                }
            }
            if (hit == 0) {
                int g3 = 0;
                if (t == member->mFloat54) {
                    if (t == member->mFloat50) {
                        if (static_cast<ActParamData388*>(paramData->mEntry04)
                                ->mFloat388 > 0.0f) {
                            g3 = 1;
                        }
                    }
                }
                if (g3 != 0 && member->mField58 < 1) {
                    hit = 1;
                }
            }
            if (hit == 0) {
                fire = 0;
            }
        }
        if (fire != 0) {
            reinterpret_cast<IActParamEvent*>(paramData->mField24)->matchIdSetRegion(
                paramData->mEntry04, 0);
            return 1;
        }
    }

    // Phase B: convert time word 2.
    cvt.w[1] = rec->mTime0A;
    cvt.w[0] = 0x43300000;
    double t2 = cvt.d - 4503599627370496.0;
    if (t2 == lbl_eu_80665F80) {
        // The callback returns the replacement time value.
        t2 = static_cast<CActParamAnim*>(paramData->mEntry04)->getAttachedAnimRate();
    }
    fire = 1;
    int hit = 1;
    if (gate == 0 && member->mFloat50 <= 0.0f &&
        member->mFloat54 >= 8.0f) {
        fire = 0;
    } else {
        int g2 = 0;
        if (t2 <= member->mFloat54) {
            if (t2 > member->mFloat50) {
                if (static_cast<ActParamData388*>(paramData->mEntry04)->mFloat388 >
                    0.0f) {
                    g2 = 1;
                }
            }
        }
        if (g2 == 0) {
            int g3 = 0;
            if (t2 == member->mFloat54) {
                if (t2 == member->mFloat50) {
                    if (static_cast<ActParamData388*>(paramData->mEntry04)
                            ->mFloat388 > 0.0f) {
                        if (member->mField58 < 1) {
                            g3 = 1;
                        }
                    }
                }
            }
            if (g3 == 0) {
                hit = 0;
            }
        }
    }
    if (hit == 0) {
        // Extra gate: only an ungated pass still inside the upper bound fires.
        if (!(gate != 0 && t2 >= member->mFloat54)) {
            fire = 0;
        }
    }
    if (fire != 0) {
        reinterpret_cast<IActParamEvent*>(paramData->mField24)->matchIdSetRegion(paramData->mEntry04,
                                                                    1);
        return 1;
    }
noFire:
    return 0;
}
// us-80057a94: if (flags & 8) call evalParamTiming(a, b, c, 0); always return 0.
// Early return keeps the call block out-of-line with li r3, 0 on both paths.
int fireParamPhaseA(u32 flags, void* a, void* b, void* c) {
    if ((flags & 8) == 0) {
        return 0;
    }
    evalParamTiming(static_cast<CActParamData*>(a),
                  reinterpret_cast<ActParamD3CMember*>(b),
                  reinterpret_cast<ActParamD3CTimeRec*>(c), 0);
    return 0;
}
// Clear the stream's record chain: unlink each linkable record from its table
// slot and stop after the terminator record.
extern "C" void
unlinkParamRecs(CActParamLinkTable* table, int flag, CActParamRecStream* stream) {
    if (flag == 0) return;
    if (stream->mFlag14 == 0) return;
    u8* recBase = (u8*)&stream->mFirst;
    CActParamRec* rec = (CActParamRec*)recBase;
    for (;;) {
        u16 type = rec->mType2;
        if (type == 0) {
            rec->mField10 = -1;
            u32 sel = rec->mSel8;
            if (sel != 0) {
                u32 slotVal = table->mSlots[sel];
                if (slotVal == (u32)rec) {
                    table->mSlots[sel] = 0;
                }
            }
        } else if (type == 1) {
            break;
        }
        rec = (CActParamRec*)((u8*)rec + rec->mOffset0);
    }
    // Tail call with both args pointing at the inline first record.
    linkParamNameRec(table, reinterpret_cast<ActParamStrRec*>(recBase),
                  reinterpret_cast<ActParamStrRec*>(recBase));
}
// Register a stream node's record chain into the table slots. Each type-0
// record resolves its name tag against the anim resource, then claims its
// slot unless a type-2 record follows it. After the type-1 terminator, a
// first-time registration re-runs the payload swap over the fresh chain.
extern "C" int
registerParamSlots(CActParamLinkTable* table, CScnItemAnim* anim, ActParamStackNode* node) {
    if (node->mMode10 != 3) {
        return 0;
    }
    ActParamRegRec* recBase = reinterpret_cast<ActParamRegRec*>(&node->mBytes20);
    ActParamRegRec* rec = recBase;
    node->mWord14++;
    for (;;) {
        u16 type = rec->mType2;
        if (type == 0) {
            if ((s8)rec->mByte14 != 0) {
                rec->mField10 = ItemAnim_FindIndex_E648(anim, reinterpret_cast<const char*>(&rec->mByte14));
            }
            u32 sel = rec->mSel8;
            if (sel != 0) {
                u32* slot = &table->mSlots[sel];
                ActParamRegRec* next =
                    reinterpret_cast<ActParamRegRec*>(reinterpret_cast<u8*>(rec) + rec->mOffset0);
                if (*slot == 0) {
                    *slot = reinterpret_cast<u32>(rec);
                } else if (next->mType2 != 2) {
                    *slot = reinterpret_cast<u32>(rec);
                }
            }
        } else if (type == 1) {
            break;
        }
        rec = reinterpret_cast<ActParamRegRec*>(reinterpret_cast<u8*>(rec) + rec->mOffset0);
    }
    if (node->mWord14 == 1) {
        node->mPtr08 = 0;
        node->mPtr0C = 0;
        copyParamNameRec(reinterpret_cast<ActParamStack*>(table),
                      reinterpret_cast<ActParamStrRec*>(recBase),
                      reinterpret_cast<ActParamStrRec*>(recBase));
    }
    if (node->mSelf18 == 0) {
        node->mSelf18 = node;
    }
    return 0;
}

// Push a node pair onto the stack slots, then splice b into the list after
// the last node whose payload differs from b's.
void pushParamNode(ActParamStack* stack, ActParamStackNode* a, ActParamStackNode* b) {
    registerParamSlots(reinterpret_cast<CActParamLinkTable*>(stack), reinterpret_cast<CScnItemAnim*>(a), b);
    stack->mSlots1D0[stack->mCount210] = a;
    // Post-increment inside the subscript: one load feeds both the address
    // and the deferred count store-back.
    stack->mSlots1F0[stack->mCount210++] = b;
    if (b->mWord14 <= 1) {
        // Walk toward b: only the payload swaps are skipped once we reach it;
        // the append-at-tail step runs regardless.
        ActParamStackNode* node = stack->mNode0C;
        for (;;) {
            if (node != b) {
                copyParamNameRec(stack, reinterpret_cast<ActParamStrRec*>(&node->mBytes20),
                              reinterpret_cast<ActParamStrRec*>(&b->mBytes20));
                copyParamNameRec(stack, reinterpret_cast<ActParamStrRec*>(&b->mBytes20),
                              reinterpret_cast<ActParamStrRec*>(&node->mBytes20));
            }
            if (node->mPtr0C == 0) {
                node->mPtr0C = b;
                b->mPtr08 = node;
                break;
            }
            node = node->mPtr0C;
        }
    }
}
// Unlink the node for `key` from the chain, splice the list back together,
// then re-register every remaining stream. Returns 1 when the tag matches.
// Open-item packet (lookupParamByKey @ 122 mismatches = 96 structural + 26
// reg_swap, size 568 vs 560, +8B):
// - Fixed this session: retail only consumes the `key` arg (3rd param dead);
//   s32-countdown for-loops reproduce the retail mtctr/bdnz+guard shape for
//   BOTH counted loops (do-while `--count` gives bne-guard instead);
//   goto-based unlink walk removes the found-path null retest; explicit
//   headNext local is required (MWCC cannot hoist mNode0C->mNext0C across
//   the later calls); key used for both the mSubA.mField34 compare and the
//   unlinkParamRecs tag arg. Banked draft's 140 structural -> 96.
// - Residual: uniform volatile-color rotation. Retail colors {i:r7,
//   cursor:r6, count:r5(ctr), headNext:r0}; ours {i:r7, cursor:r5,
//   count:r0(ctr), headNext:r6}. Every scratch use shifts r5<->r0
//   accordingly. Decl-order variants tried (node,i,head,count,headNext /
//   head,count,headNext,node,i / split decl-assign / dropping the count
//   local / int-vs-u32 index / dropping the head local) only permute
//   i/headNext between r6/r7; cursor stays r5.
// - Also ruled out: while(cur && cur!=node)+post-loop unlink restructure
//   (92 structural but +16B, calls at +0x20); single-exit `result` merge of
//   the two zero-returns (over-merges, -24B, calls land BEFORE retail's);
//   the two separate early `return 0` blocks are required (retail shares one
//   li r3,0 tail block via bne from both the count-decrement miss and the
//   final tag-miss - MWCC will not reproduce that sharing from either form).
// - Ruled out: implicit-hoist form without headNext local (+20B, MWCC won't
//   hoist across calls); do-while countdown forms (bne guard, no mtctr);
//   post-loop unlink with `if (!cur)` test (extra found-path compare).
// - Next: find a source lever that delays headNext coloring until after
//   count (r0 assignment correlates with never-dereferenced values); or
//   locate the +8B pair (all front-section instruction counts verified
//   equal; bloat sits between the walk loop and the splice call block).
int lookupParamByKey(CActParamData* paramData, void* key) {
    // The key is the second argument; retail overwrites r5 before reading it.
    ActParamNode94* head = static_cast<ActParamNode94*>(paramData->mNode0C);
    u32 count = paramData->mCount210;
    // Hoisted successor of the head, used to fix up the head slot after the
    // unlink (retail loads it before the search loop).
    ActParamNode94* headNext = head->mNext0C;
    ActParamNode94* node = 0;
    u32 i = 0;
    // Find the registered node whose key matches.
    for (s32 n = (s32)paramData->mCount210; n > 0; n--) {
        if (paramData->mKeys1D0[i] == key) {
            node = static_cast<ActParamNode94*>(paramData->mNodes1F0[i]);
            break;
        }
        i++;
    }
    if (node->mType10 != 3) {
        return 1;
    }
    if (--node->mCount14 != 0) {
        return 0;
    }

    // Unlink: walk from the head until the node is found.
    ActParamNode94* cur = head;
    do {
        if (cur == node) {
            if (cur->mPrev08 != 0) {
                cur->mPrev08->mNext0C = cur->mNext0C;
            }
            if (cur->mNext0C != 0) {
                cur->mNext0C->mPrev08 = cur->mPrev08;
            }
            cur->mPrev08 = 0;
            cur->mNext0C = 0;
            // Compact the key/node arrays over the removed slot.
            u32 j = 0;
            for (s32 n = (s32)paramData->mCount210; n > 0; n--) {
                if (paramData->mKeys1D0[j] == key) {
                    // Condition re-reads the live count each iteration.
                    while (j < paramData->mCount210 - 1) {
                        paramData->mKeys1D0[j] = paramData->mKeys1D0[j + 1];
                        paramData->mNodes1F0[j] = paramData->mNodes1F0[j + 1];
                        j++;
                    }
                    paramData->mCount210 = paramData->mCount210 - 1;
                    break;
                }
                j++;
            }
            goto splice;
        }
        cur = cur->mNext0C;
    } while (cur != 0);
    return 0;

splice:


    // Splice: swap payloads with every other node along the chain.
    if (paramData->mNode0C == node) {
        paramData->mNode0C = headNext;
    }
    ActParamNode94* it = static_cast<ActParamNode94*>(paramData->mNode0C);
    while (it != 0) {
        if (it != node) {
            linkParamNameRec(reinterpret_cast<CActParamLinkTable*>(paramData),
                          reinterpret_cast<ActParamStrRec*>(&it->mBytes20),
                          reinterpret_cast<ActParamStrRec*>(&node->mBytes20));
            linkParamNameRec(reinterpret_cast<CActParamLinkTable*>(paramData),
                          reinterpret_cast<ActParamStrRec*>(&node->mBytes20),
                          reinterpret_cast<ActParamStrRec*>(&it->mBytes20));
        }
        ActParamNode94* nx = it->mNext0C;
        if (it == nx) {
            break;
        }
        it = nx;
    }

    unlinkParamRecs(reinterpret_cast<CActParamLinkTable*>(paramData),
                  (int)(uintptr_t)key,
                  reinterpret_cast<CActParamRecStream*>(node));
    // Re-register each remaining stream.
    it = static_cast<ActParamNode94*>(paramData->mNode0C);
    while (it != 0) {
        linkParamSlots(reinterpret_cast<CActParamLinkTable*>(paramData),
                      reinterpret_cast<CActParamRecStream*>(it));
        ActParamNode94* nx = it->mNext0C;
        if (it == nx) {
            break;
        }
        it = nx;
    }

    if (paramData->mSubA.mField34 == (u32)(uintptr_t)key) {
        paramData->mField1C = 0;
        paramData->mSubA.mField34 = 0;
        paramData->mSubA.mField0C = 0;
        return 1;
    }
    return 0;
}
// Float getter: read the float at +0x08 of the optional mPtr18 entry,
// falling back to the default sdata2 constant when no entry is set.
float CActParamData::getParamFloat08() {
    CActParamDataEntry* entry = static_cast<CActParamDataEntry*>(mPtr18);
    if (entry == NULL) {
        return -1.0f;
    }
    return entry->mFloat08;
}
// Same shape as getParamFloat08 but reads the +0x0C float.
float CActParamData::getParamFloat0C() {
    CActParamDataEntry* entry = static_cast<CActParamDataEntry*>(mPtr18);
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
    mSubB.mField00 = 0;
    mSubB.mField04 = 0;
    mSubB.mField08 = 0;
    mSubB.mField0C = 0;
    mSubB.mPtr14 = 0;
    mSubB.mField18 = 0;
    mSubB.mField1C = 0;
    mSubB.mField20 = 0;
    mSubB.mFloat24 = 8.0f;
    mSubB.mFloat28 = -1.0f;
    mSubB.mFloat2C = -1.0f;
    mSubB.mByte30 = 0;
    mSubB.mByte31 = 0;
    mSubB.mFloat40 = 0.0f;
    mSubB.mFloat44 = 0.0f;
    mSubB.mField48 = 0;
    mSubB.mField34 = 0;
    mSubB.mField38 = 0;
    mSubB.mStr3C = 0;
    mSubB.mField4C = 0;
    mSubB.mFloat50 = 0.0f;
    mSubB.mFloat54 = 0.0f;
    mSubB.mField58 = 0;
    mSubB.mField5C = 0;
    mSubB.mField60 = 0;
    mSubB.mByte64 = 0;
    mSubB.mFloat68 = 0.0f;
    mSubB.mField6C = 0;
    mSubB.mFloat70 = -1.0f;
    mSubB.mField74 = 0;
    mSubB.mPtr78 = 0;
    mSubB.mShort7C = -1;
    mSubB.mField10 = tag;
}

// Reset both sub-objects' saved flag/float shadow slots to defaults.
void clearParamShadow(void* data) {
    CActParamData* paramData = (CActParamData*)data;
    float defaultValue = -1.0f;
    paramData->mSubA.mField6C = 0;
    paramData->mSubA.mFloat70 = defaultValue;
    paramData->mSubB.mField6C = 0;
    paramData->mSubB.mFloat70 = defaultValue;
}
void actAnimSlot18(void* anim, u32 a) { ((CActParamAnim*)anim)->fireTimerGate(a, 0x12); }
// Save the SubObjA flag/float and SubObjB tag/float into their shadow slots.
void saveParamShadow(CActParamData* paramData) {
    paramData->mSubA.mField6C = (u32)paramData->mSubA.mPtr14;
    paramData->mSubA.mFloat70 = paramData->mSubA.mFloat54;
    paramData->mSubB.mField6C = (u32)paramData->mSubB.mPtr14;
    paramData->mSubB.mFloat70 = paramData->mSubB.mFloat54;
}

// True when SubObjB has a tag pointer, or its fallback word at +0x2F8 is set.
int hasParamSubObjB(CActParamData* paramData) {
    int result = 0;
    if (paramData->mSubB.mPtr14 != 0 || paramData->mSubB.mField18 != 0)
        result = 1;
    return result;
}

void clearParamTags(CActParamData* data) {
    data->mSubA.mField74 = 0;
    data->mSubB.mField74 = 0;
}

int getParamSelS16(CActParamData* paramData, int sel);
int getParamSelS16(CActParamData* paramData, int sel) {
    CActParamDataSub* blk;
    if (sel != 0) {
        blk = &paramData->mSubB;
    } else {
        blk = &paramData->mSubA;
    }
    const CActParamDataRef* ref = reinterpret_cast<const CActParamDataRef*>(blk->mField48);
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
    if (spActParamGlobalTable->mCount60 < index) {
        return 0;
    }
    return anim->fireOpenGate2(param, index);
}

// Flag-gated copies: when bit 2 of `flags` is set, copy src field into dst;
// always return 0.
int copyWord20Src(u32 flags, void* unused, CActParamSet20* dst, const CActParamWordSrc20* src) {
    if ((flags & 4) == 0) return 0;
    dst->field_0x20 = src->mWord20;
    return 0;
}

int copyParamFlt24(u32 flags, void* unused, CActParamFloatDst24* dst, const CActParamFloatSrc08* src) {
    if ((flags & 4) == 0) return 0;
    dst->mFloat24 = src->mFloat08;
    return 0;
}

int copyWord1CSrc(u32 flags, CActParamSet1C* dst, void* unused, const CActParamWordSrc08* src) {
    if ((flags & 4) == 0) return 0;
    dst->field_0x1C = src->mWord08;
    return 0;
}
// Byte source zero-extended to a full word on store.
int copyByteTo4C(u32 flags, void* unused, CActParamSet4C* dst, const CActParamByteSrc08* src) {
    if ((flags & 4) == 0) return 0;
    dst->field_0x4C = src->mByte08;
    return 0;
}
// Bit-2-gated word store into dst+0x48; always returns 0.
int setParamWord48(u32 flags, void* unused, CActParamBlock* dst, u32 val) {
    if ((flags & 4) == 0) return 0;
    dst->mField48 = val;
    return 0;
}
// Tail-call virtual slot 0xBC with a 16-bit-truncated index, guarded by the
// global table's entry count.
int findParamEntry(CActParamAnim* anim, u32 param, u32 index) {
    if (spActParamGlobalTable->mCount5C < index) {
        return 0;
    }
    return anim->fireOpenGate3(param, index);
}
// Flag-gated s16 copy: sign-extended load from src+0x08 stored as a halfword
// at dst+0x7C; always return 0.
int copyS16To7C(u32 flags, void* unused, CActParamSet7C* dst, const CActParamDataRef* src) {
    if ((flags & 4) == 0) return 0;
    dst->field_0x7C = src->mShort08;
    return 0;
}
// ============================================================
// us-80057530: evalParamCb18
// Bit-3-gated threshold check (evalParamBase variant): the range test here
// CLEARS the fire flag; a fired callback invokes the cb object's vt+0x18
// with the data object and the source record.
// ============================================================
int evalParamCb18(u32 flags, ActParamHost5* host, ActParamVals5* vals, ActParamSrc5* src) {
    if ((flags & 8) == 0) {
        return 0;
    }
    int fire;
    float t = static_cast<float>(src->mShort08);
    if (lbl_eu_80665F80 == t) {
        // Retail keeps t live in f1 across this call: the callback RETURNS
        // the replacement time value.
        t = static_cast<CActParamAnim*>(host->mObj04)->getAttachedAnimRate();
    }
    if (vals->mFloat50 <= 0.0f) {
        if (vals->mFloat54 >= 8.0f) {
            // Range already satisfied: never fire.
            fire = 0;
            goto invoke;
        }
    }
    fire = 1;
    {
        int pass = 0;
        int ok = 0;
        if (t <= vals->mFloat54) {
            ok = (t > vals->mFloat50) &&
                 (static_cast<ActParamData388*>(host->mObj04)->mFloat388 > 0.0f);
            if (ok != 0) {
                pass = 1;
            }
        }
        if (pass != 0) {
            goto invoke;
        }
        // Edge case: t exactly on both bounds while the entry threshold
        // is crossed and the fire count is still zero.
        pass = 0;
        int edge = 0;
        if (t == vals->mFloat54) {
            int hit = (t == vals->mFloat50) &&
                      (static_cast<ActParamData388*>(host->mObj04)->mFloat388 > 0.0f);
            if (hit != 0) {
                pass = 1;
            }
        }
        if (pass != 0) {
            if (vals->mField58 < 1) {
                edge = 1;
            }
        }
        if (edge == 0) {
            fire = 0;
        }
    }
invoke:
    if (fire == 0) {
        // Retail re-reads src+0x08 through the volatile view here; the
        // load+compare survives even though both paths return 0.
        if (src->mShort08v == 0) {
            return 0;
        }
        return 0;
    } else {
        if (host->mCb24 != 0) {
            host->mCb24->dispatchRequest(host->mObj04, reinterpret_cast<CfMoveReqParam*>(src));
        }
    }
    return 0;
}

// ============================================================
// us-800576ec: applyParamMask
// Bit-3-gated threshold check (evalParamBase variant): on fire it does not
// invoke a callback object; instead the mask word at src+0x0C is OR-ed into
// (byte src+0x0A nonzero) or ANDC-ed out of the flag word at vals+0x00.
// ============================================================
int applyParamMask(u32 flags, ActParamHost5* host, ActParamVals5* vals, ActParamSrc5* src) {
    if ((flags & 8) == 0) {
        return 0;
    }
    if (vals->mField14 != 0) {
    float t = static_cast<float>(src->mShort08);
    if (lbl_eu_80665F80 == t) {
        // Retail keeps t live in f1 across this call: the callback RETURNS
        // the replacement time value.
        t = static_cast<CActParamAnim*>(host->mObj04)->getAttachedAnimRate();
    }
    int fire;
    if (vals->mFloat50 <= 0.0f && vals->mFloat54 >= 8.0f) {
        // Range already satisfied: never fire.
        fire = 0;
        goto apply;
    }
    fire = 1;
    int pass = 0;
    if (t <= vals->mFloat54) {
        int ok = (t > vals->mFloat50) &&
                 (static_cast<ActParamData388*>(host->mObj04)->mFloat388 > 0.0f);
        if (ok != 0) {
            pass = 1;
        }
    }
    if (pass != 0) {
        goto apply;
    }
    // Edge case: t exactly on both bounds while the entry threshold
    // is crossed and the fire count is still zero.
    pass = 0;
    int edge = 0;
    if (t == vals->mFloat54) {
        int hit = (t == vals->mFloat50) &&
                  (static_cast<ActParamData388*>(host->mObj04)->mFloat388 > 0.0f);
        if (hit != 0) {
            pass = 1;
        }
    }
    if (pass != 0) {
        if (vals->mField58 < 1) {
            edge = 1;
        }
    }
    if (edge == 0) {
        fire = 0;
    }
apply:
    if (fire == 0) {
        return 0;
    }
    // Fired: apply src+0x0C as a set/clear mask on vals+0x00.
    u8 flagByte = src->mByte0A;
    u32 mask = src->mWord0C;
    if (flagByte != 0) {
        vals->mField00 |= mask;
    } else {
        vals->mField00 &= ~mask;
    }
    }
    return 0;
}

// Bit-2-gated: store the selector from src+0x08 into dst+0x1C, then walk the
// node chain table->mNodes[sel] until a type-1 terminator; a type-0 node's
// payload address lands in dst+0x38. Always returns 0.
int bindParamNode(u32 flags, CActParamNodeTable* table, CActParamSet1C38* dst, const CActParamWordSrc08* src) {
    if ((flags & 4) == 0) return 0;
    u32 sel = src->mWord08;
    dst->mField1C = sel;
    CActParamNode* node = table->mNodes[sel];
    if (node != 0) {
        while (node->mType2 != 1) {
            if (node->mType2 == 0) {
                dst->mPayload38 = (u8*)&node->mPayload;
                break;
            }
            node = (CActParamNode*)((u8*)node + node->mOffset0);
        }
    }
    return 0;
}

// Walk the record stream at stream+0x20; each type-0 record with a nonzero
// selector claims its table slot unless the slot is already held and the next
// record is type 2. Stops after a type-1 record.
void linkParamSlots(CActParamLinkTable* table, CActParamRecStream* stream) {
    CActParamRec* rec = &stream->mFirst;
    for (;;) {
        u16 type = rec->mType2;
        if (type == 0) {
            u32 sel = rec->mSel8;
            if (sel != 0) {
                u32* slot = &table->mSlots[sel];
                CActParamRec* next = (CActParamRec*)((u8*)rec + rec->mOffset0);
                if (*slot == 0) {
                    *slot = (u32)rec;
                } else if (next->mType2 != 2) {
                    *slot = (u32)rec;
                }
            }
        } else if (type == 1) {
            return;
        }
        rec = (CActParamRec*)((u8*)rec + rec->mOffset0);
    }
}

// Bit-2-gated: append src's byte to the list if the list is empty and the
// value is not already present. Always returns 0.
int appendParamByte(u32 flags, CActParamByteList* list, u8* unused, const CActParamByteSrc08* src) {
    // Declared first so it claims src's dead argument register (r6) at the
    // tail, matching retail's allocation.
    int cnt;
    if ((flags & 4) == 0) return 0;
    if (list->mCount2C >= 1) {
        return 0;
    }
    u32 value = src->mByte08;
    for (int i = 0; i < list->mCount2C; i++) {
        if (value == list->mEntries[i]) {
            return 0;
        }
    }
    cnt = static_cast<CActParamByteList*>(list)->mCount2C;
    list->mEntries[cnt] = value;
    list->mCount2C = cnt + 1;
    return 0;
}
int copyWord08To20(u32 flags, CActParamSet20* dst, void* unused, const CActParamWordSrc08* src) {
    if ((flags & 4) == 0) return 0;
    dst->field_0x20 = src->mWord08;
    return 0;
}
// Flag-gated float+byte copy from src+0x08/+0x0C to dst+0x28/+0x30.
int copyFltByte28(u32 flags, void* unused, CActParamCopyDst2830* dst, const CActParamCopySrc080C* src) {
    if ((flags & 4) == 0) return 0;
    dst->mFloat28 = src->mFloat08;
    dst->mByte30 = src->mByte0C;
    return 0;
}
// us-80057af8: evalParamCb28
// Bit-3-gated threshold check (evalParamBase variant): the vt+0x14 time
// callback fires when t==0 and RETURNS the replacement time value (kept in
// f1 across the call); on fire the cb object's vt+0x28 receives obj04, the
// src mask word, two vals words, and getAnimTick(obj04) evaluated as the
// last argument. Goto form mirrors retail's shared li r3,0 fail tail.
//
// Plateau packet (best 22 mismatch / 6 structural / 16 reg-swap, size PASS
// 452B=452B, relocs clean 7=7): semantics fully reconstructed; the residual
// is the evalParamBase-family conversion-block wall shared with
// evalParamByte (21 mism there) - MWCC assigns the 0x4330-magic f1/f2 pair
// and the fire/pass/edge int temps (r4/r5/r6/r0) one position rotated vs
// retail. Tried & ruled out this session: && bools (bool-normalize or-copies),
// nested ifs, per-block inner bool copied into pass, float t (adds frsp),
// interleaved named-const load (fixed lfd order; fsub-vs-fsubs remains),
// discarded-result getAttachedAnimRate (forces f31 spill). Next experiments: none known
// at this opt level; revisit only with a family-level allocator insight.
int evalParamCb28(u32 flags, ActParamHost5* host, ActParamVals5* vals, ActParamSrc5* src) {
    int fire;
    if ((flags & 8) == 0) {
        return 0;
    }
    if (vals->mField14 == 0) {
        goto ret;
    }
    // The halfword time is widened once to double via the 0x4330
    // magic-high-word idiom; subtracting the NAMED 2^52 constant makes MWCC
    // reference the compiler-emitted 2^52 sdata2 pool entry.
    union {
        u32 w[2];
        double d;
    } cvt;
    // Halfword first, magic word second: retail's store order on the frame.
    // The named-const load is interleaved between the stores to mirror
    // retail's scheduling.
    cvt.w[1] = src->mShort08;
    double base = 4503599627370496.0;
    cvt.w[0] = 0x43300000;
    double t = cvt.d - base;
    if (lbl_eu_80665F80 == t) {
        // Retail keeps t live in f1 across this call: the callback RETURNS
        // the replacement time value.
        t = static_cast<CActParamAnim*>(host->mObj04)->getAttachedAnimRate();
    }
    if (vals->mFloat50 <= 0.0f && vals->mFloat54 >= 8.0f) {
        // Range already satisfied: never fire.
        fire = 0;
        goto invoke;
    }
    fire = 1;
    {
        // Retail keeps a per-block inner bool and copies it into `pass`.
        int pass = 0;
        int inner = 0;
        if (t <= vals->mFloat54) {
            if (t > vals->mFloat50) {
                if (static_cast<ActParamData388*>(host->mObj04)->mFloat388 >
                    0.0f) {
                    inner = 1;
                }
            }
        }
        if (inner != 0) {
            pass = 1;
        }
        if (pass != 0) {
            goto invoke;
        }
        // Edge case: t exactly on both bounds while the entry threshold
        // is crossed and the fire count is still zero.
        pass = 0;
        int edge = 0;
        if (t == vals->mFloat54) {
            inner = 0;
            if (t == vals->mFloat50) {
                if (static_cast<ActParamData388*>(host->mObj04)->mFloat388 >
                    0.0f) {
                    inner = 1;
                }
            }
            if (inner != 0) {
                pass = 1;
            }
        }
        if (pass != 0) {
            if (vals->mField58 < 1) {
                edge = 1;
            }
        }
        if (edge == 0) {
            fire = 0;
        }
    }
invoke:
    if (fire == 0) {
        goto ret;
    }
    host->mCb24->driveTransition(
        static_cast<ActParamData388*>(host->mObj04), src->mWord0C,
        vals->mField14, vals->mField0C,
        getAnimTick(static_cast<ActParamData388*>(host->mObj04)));
ret:
    return 0;
}
// us-80057f04: evalParamTimed
// Bit-3-gated threshold check (evalParamCb18 variant) additionally gated on
// vals+0x14: on fire it calls the callback object held at obj04+0x3a0 with a
// pointer to the src mask word (src+0x0C) and the normalized src byte flag.
//
// Open-item packet (best 68 mismatch / 57 structural / 440B vs 456B,
// reloc drift 5): semantics fully reconstructed. Residual shares the
// evalParamBase-family conversion-block wall (see evalParamCb28 packet):
// MWCC assigns the 0x4330-magic f1/f2 pair and the fire/pass/edge int temps
// one position rotated vs retail.
// Session findings: two separate early-return ifs made MWCC DROP the
// mField14 check entirely (-8B); merging via || recovers it (72->68 with
// retzero split). Retail shape = flags-fail inline li+b, mField14 beq to a
// shared tail also serving fire==0/cb==null (goto retzero form matches).
// Plain (float) cast pools 2^52 to a TU-local cookie (@118xx name drift);
// the named-const subtraction forces the 2^52 pool entry but adds frsp+fsub.
// Ruled out: && bool forms (+16B), union composite shared with callback arg
// (arg is &src+0x0C), cvt.w[1]-sourced cast (duplicate buffer).
int evalParamTimed(u32 flags, ActParamHost5* host, ActParamVals5* vals, ActParamSrc5* src) {
    if ((flags & 8) == 0) {
        // Flags-gate failure keeps its own inline zero-return.
        return 0;
    }
    if (vals->mField14 == 0) {
        goto retzero;
    }
    int fire;
    // The halfword is widened to a single-precision float via the standard
    // 0x4330-magic uint->float idiom.
    float t = static_cast<float>(src->mShort08);
    if (lbl_eu_80665F80 == t) {
        // Retail keeps t live in f1 across this call: the callback RETURNS
        // the replacement time value.
        t = static_cast<CActParamAnim*>(host->mObj04)->getAttachedAnimRate();
    }
    if (vals->mFloat50 <= 0.0f && vals->mFloat54 >= 8.0f) {
        // Range already satisfied: never fire.
        fire = 0;
        goto invoke;
    }
    fire = 1;
    {
        int pass = 0;
        if (t <= vals->mFloat54) {
            if (t > vals->mFloat50) {
                if (static_cast<ActParamData388*>(host->mObj04)->mFloat388 >
                    0.0f) {
                    pass = 1;
                }
            }
        }
        if (pass != 0) {
            goto invoke;
        }
        // Edge case: t exactly on both bounds while the entry threshold
        // is crossed and the fire count is still zero.
        pass = 0;
        int edge = 0;
        if (t == vals->mFloat54) {
            int hit = 0;
            if (t == vals->mFloat50) {
                if (static_cast<ActParamData388*>(host->mObj04)->mFloat388 >
                    0.0f) {
                    hit = 1;
                }
            }
            if (hit != 0) {
                pass = 1;
            }
        }
        if (pass != 0) {
            if (vals->mField58 < 1) {
                edge = 1;
            }
        }
        if (edge == 0) {
            fire = 0;
        }
    }
invoke:
    if (fire != 0) {
        CScnItemModel* model = reinterpret_cast<CScnItemModel*>(
            static_cast<CActParamAnim*>(host->mObj04)->object3A0);
        if (model != NULL) {
            model->vfunc28(src->mName0C, src->mByte0A != 0);
        }
    }
retzero:
    return 0;
}

// us-80058344: initParamStatics
// One-time initialization of the two global handler dispatch tables used by
// the record-chain walkers. Unimplemented slot ranges default to the generic
// handlers actParamZero3 (table1) / actParamZero0 (table2).
// Defined further down in this TU.
int evalParamBase(u32 flags, ActParamHost5* host, ActParamVals5* vals, ActParamSrc5* src);
int evalParamCb0C(u32 flags, ActParamHost5* host, ActParamVals5* vals, ActParamSrc5* src);
int evalParamCb14(u32 flags, ActParamHost5* host, ActParamVals5* vals, ActParamSrc5* src);
int evalParamByte(u32 flags, ActParamHost5* host, ActParamVals5* vals, ActParamSrc5* src);

void CActParamData::initParamStatics() {
    ActParamTbl1Fn* t1 = (ActParamTbl1Fn*)sActParamTbl1;
    t1[0] = actParamZero1;
    t1[1] = actParamZero2;
    t1[2] = actParamZero3;
    t1[3] = (ActParamTbl1Fn)copyParamFlt14;
    t1[4] = actParamZero3;
    t1[5] = (ActParamTbl1Fn)bindParamNode;
    t1[6] = (ActParamTbl1Fn)copyWord20Src;
    t1[7] = (ActParamTbl1Fn)copyParamFlt24;
    t1[8] = (ActParamTbl1Fn)copyWord1CSrc;
    t1[9] = (ActParamTbl1Fn)evalParamByte;
    t1[10] = (ActParamTbl1Fn)evalParamBase;
    t1[11] = (ActParamTbl1Fn)copyByteTo4C;
    t1[12] = (ActParamTbl1Fn)copyFltByte28;
    t1[13] = (ActParamTbl1Fn)evalParamCb0C;
    t1[14] = (ActParamTbl1Fn)setParamWord18;
    t1[15] = (ActParamTbl1Fn)evalParamCb18;
    t1[16] = (ActParamTbl1Fn)applyParamMask;
    t1[17] = (ActParamTbl1Fn)copyWord08To20;
    t1[18] = (ActParamTbl1Fn)setParamWord74;
    t1[19] = (ActParamTbl1Fn)evalParamCb14;
    t1[20] = (ActParamTbl1Fn)fireParamPhaseA;

    ActParamTbl19Fn* t2 = (ActParamTbl19Fn*)sActParamTbl19;
    t2[0] = actParamZero0;
    t2[1] = (ActParamTbl19Fn)actAnimVt38;
    t2[2] = (ActParamTbl19Fn)actAnimVt40;
    t2[3] = (ActParamTbl19Fn)actAnimVt44;
    t2[4] = (ActParamTbl19Fn)actAnimVt50;
    t2[5] = (ActParamTbl19Fn)actAnimVt48;
    t2[6] = (ActParamTbl19Fn)actAnimVt4C;
    t2[7] = (ActParamTbl19Fn)actAnimVt30;
    t2[8] = (ActParamTbl19Fn)actAnimVt3C;
    t2[9] = actParamZero0;
    t2[10] = actParamZero0;
    t2[11] = (ActParamTbl19Fn)actAnimVt58;
    t2[12] = (ActParamTbl19Fn)actAnimVt34;
    t2[13] = (ActParamTbl19Fn)actAnimVt88;
    t2[14] = (ActParamTbl19Fn)actAnimVt8C;
    t2[15] = (ActParamTbl19Fn)actAnimVt90;
    t2[16] = (ActParamTbl19Fn)actAnimVt94;
    t2[17] = (ActParamTbl19Fn)actAnimVt20;
    t2[18] = (ActParamTbl19Fn)actAnimVt2C;
    t2[19] = (ActParamTbl19Fn)actAnimVt28;
    t2[20] = (ActParamTbl19Fn)actAnimVt24;
    t2[21] = (ActParamTbl19Fn)actAnimVt5C;
    t2[22] = (ActParamTbl19Fn)actAnimVt70;
    t2[23] = (ActParamTbl19Fn)actAnimVt74;
    t2[24] = (ActParamTbl19Fn)actAnimSlot01;
    t2[25] = (ActParamTbl19Fn)actAnimSlot02;
    t2[26] = (ActParamTbl19Fn)actAnimSlot03;
    t2[27] = (ActParamTbl19Fn)actAnimSlot04;
    t2[28] = (ActParamTbl19Fn)actAnimSlot05;
    t2[29] = (ActParamTbl19Fn)actAnimSlot06;
    t2[30] = (ActParamTbl19Fn)actAnimSlot07;
    t2[31] = (ActParamTbl19Fn)actAnimSlot08;
    t2[32] = (ActParamTbl19Fn)actAnimSlot09;
    t2[33] = (ActParamTbl19Fn)actAnimSlot10;
    t2[34] = (ActParamTbl19Fn)actAnimSlot11;
    t2[35] = (ActParamTbl19Fn)actAnimSlot12;
    t2[36] = (ActParamTbl19Fn)actAnimSlot13;
    t2[37] = (ActParamTbl19Fn)actAnimSlot14;
    t2[38] = (ActParamTbl19Fn)actAnimSlot15;
    t2[39] = (ActParamTbl19Fn)actAnimSlot16;
    t2[40] = (ActParamTbl19Fn)actAnimSlot17;
    t2[41] = (ActParamTbl19Fn)actAnimSlot18;
    t2[42] = (ActParamTbl19Fn)actAnimSlot19;
    t2[43] = (ActParamTbl19Fn)actAnimSlot20;
    t2[44] = (ActParamTbl19Fn)actAnimSlot21;
    t2[45] = (ActParamTbl19Fn)actAnimSlot22;
    t2[46] = (ActParamTbl19Fn)actAnimSlot23;
    t2[47] = (ActParamTbl19Fn)actAnimSlot24;
    t2[48] = (ActParamTbl19Fn)actAnimSlot25;
    t2[49] = (ActParamTbl19Fn)actAnimSlot26;
    t2[50] = (ActParamTbl19Fn)actAnimSlot27;
    t2[51] = (ActParamTbl19Fn)actAnimSlot28;
    t2[52] = (ActParamTbl19Fn)actAnimSlot29;
    t2[53] = (ActParamTbl19Fn)actAnimSlot30;
    t2[54] = (ActParamTbl19Fn)actAnimSlot31;
    t2[55] = (ActParamTbl19Fn)actAnimSlot32;
    t2[56] = (ActParamTbl19Fn)actAnimSlot33;
    t2[57] = (ActParamTbl19Fn)actAnimSlot34;
    t2[58] = (ActParamTbl19Fn)actAnimSlot35;
    t2[59] = (ActParamTbl19Fn)actAnimSlot36;
    t2[60] = (ActParamTbl19Fn)actAnimSlot37;
    t2[61] = (ActParamTbl19Fn)actAnimSlot38;
    t2[62] = (ActParamTbl19Fn)actAnimSlot39;
    t2[63] = (ActParamTbl19Fn)actAnimSlot40;
    t2[64] = (ActParamTbl19Fn)actAnimSlot41;
    t2[65] = (ActParamTbl19Fn)actAnimSlot42;
    t2[66] = (ActParamTbl19Fn)actAnimSlot43;
    t2[67] = (ActParamTbl19Fn)actAnimSlot44;
    t2[68] = (ActParamTbl19Fn)actAnimSlot45;
    t2[69] = (ActParamTbl19Fn)actAnimSlot46;
    t2[70] = (ActParamTbl19Fn)actAnimSlot47;
    t2[71] = (ActParamTbl19Fn)callAnimBlendW;
    t2[72] = (ActParamTbl19Fn)actAnimVt98;
    t2[73] = (ActParamTbl19Fn)actAnimVt9C;
    t2[74] = (ActParamTbl19Fn)callAnimMode0;
    t2[75] = (ActParamTbl19Fn)callAnimMode1;
    t2[76] = (ActParamTbl19Fn)callAnimMode2;
    t2[77] = (ActParamTbl19Fn)callAnimFrame;
    t2[78] = (ActParamTbl19Fn)callAnimTrans;
    t2[79] = (ActParamTbl19Fn)actAnimVt64;
    t2[80] = (ActParamTbl19Fn)actAnimVt68;
    t2[81] = (ActParamTbl19Fn)actAnimVt6C;
    t2[82] = (ActParamTbl19Fn)actAnimVt60;
    t2[83] = (ActParamTbl19Fn)callAnimUpdate0;
    t2[84] = (ActParamTbl19Fn)callAnimUpdate1;
    t2[85] = (ActParamTbl19Fn)callAnimScale0;
    t2[86] = (ActParamTbl19Fn)callAnimScale1;
    t2[87] = (ActParamTbl19Fn)callAnimScale2;
    t2[88] = (ActParamTbl19Fn)callAnimScale3;
    t2[89] = (ActParamTbl19Fn)callAnimRot0;
    t2[90] = (ActParamTbl19Fn)callAnimRot1;
    t2[91] = (ActParamTbl19Fn)callAnimEffect;
    t2[92] = (ActParamTbl19Fn)findParamEntry;
    t2[93] = (ActParamTbl19Fn)findParamWide;
    t2[94] = (ActParamTbl19Fn)actAnimVt78;
    t2[95] = (ActParamTbl19Fn)actAnimVtC8;
    t2[96] = (ActParamTbl19Fn)actAnimVtCC;
    t2[97] = (ActParamTbl19Fn)callAnimChain;
    t2[98] = (ActParamTbl19Fn)callAnimLoop;
    t2[99] = (ActParamTbl19Fn)callAnimMotion;
    t2[100] = (ActParamTbl19Fn)callAnimBlend;
}


// When bit 2 of the flag is set, convert the source ref's s16 to a float via
// the signed 2^52 double-magic and store it in the destination's +0x40 slot.
u32 copyS16ToFlt(u32 flag, void* a2, void* dst, const void* src) {
    if ((flag & 4) == 0) {
        return 0;
    }
    ((ActParamT1Dst*)dst)->mFloat40 =
        (f32)((const CActParamDataRef*)src)->mShort08 * ml::deg2rad;
    return 0;
}

// ============================================================
// us-80058208: dispatchParamTable
// Range test against the packed halfword pair at c+0x28/0x2A, then
// dispatch through sActParamTbl19[(u16)lo - 0x2A] with
// (a->mField10, c->mField24, hi). Semantics verified against retail asm;
// byte-match of the conversion blocks still open (see attempts.jsonl).
// ============================================================
int dispatchParamTable(u32 flags, ActParamT19ArgA* a, ActParamT19ArgB* b, ActParamT19ArgC* c) {
    if ((flags & 2) == 0) {
        return 0;
    }
    u16 x = c->mShort28;
    if (x == 0) {
        if (c->mShort2A != 0) {
            // Upper index only: pass when t reaches it.
            if (b->mFloat54 >= c->mShort2A) {
                goto dispatch;
            }
            goto ret0;
        }
        goto dispatch;
    }
    // x != 0
    if (c->mShort2A != 0) {
        goto window;
    }
    // Lower index only: pass when t reaches it.
    if (b->mFloat54 >= x) {
        goto dispatch;
    }
    goto ret0;
window:
    // Both indices set: t must reach the lower index but stay below the
    // upper one.
    if (b->mFloat54 < x) {
        goto ret0;
    }
    if (b->mFloat54 >= c->mShort2A) {
        goto ret0;
    }
    goto dispatch;
ret0:
    return 0;
dispatch:
    u32 packed = c->mField08;
    return sActParamTbl19[(u16)packed - 0x2A](a->mField10, c->mField24,
                                               packed >> 16)
               ? 1
               : 0;
}// us-80057d24: evalParamTableOp
// Window variant of dispatchParamTable: bounds are the halfword pair at c+0x10 /
// c+0x12, flag bit 0 gates, and the dispatch passes (vals->mField10,
// c->mField0C, hi) into sActParamTbl19[(u16)lo - 0x2A].
struct ActParamT19ArgD {
    u8 _pad00[8];
    u32 mWord08;
    u32 mField0C;
    u16 mShort10;
    u16 mShort12;
};
int evalParamTableOp(u32 flags, ActParamT19ArgA* a, ActParamT19ArgB* b,
                  ActParamT19ArgD* c) {
    if ((flags & 1) == 0) {
        return 0;
    }
    u16 x = c->mShort10;
    if (x == 0) {
        // x == 0
        if (c->mShort12 != 0) {
            // y only: pass when t reaches it.
            if (b->mFloat54 >= c->mShort12) {
                goto dispatch;
            }
            goto ret0;
        }
        goto dispatch;
    }
    // x != 0
    if (c->mShort12 != 0) {
        goto window;
    }
    // x only: pass when t reaches it.
    if (b->mFloat54 >= x) {
        goto dispatch;
    }
    goto ret0;
window:
    // Both indices set: t must reach the lower index but stay below the
    // upper one.
    if (b->mFloat54 < x) {
        goto ret0;
    }
    if (b->mFloat54 >= c->mShort12) {
        goto ret0;
    }
    goto dispatch;
ret0:
    return 0;
dispatch:
    u32 packed = c->mWord08;
    return sActParamTbl19[(u16)packed - 0x2A](a->mField10, c->mField0C,
                                               packed >> 16)
               ? 1
               : 0;
}
// ============================================================
// us-80054440: getParamFloatByName
// Pick sub-object A (sel==0) or B; default to its +0x10 float, fall back
// to the +0x18 float unless a name lookup at the linked ref matches.
// ============================================================
float getParamFloatByName(CActParamData* paramData, int sel) {
    // Per-field selection: retail evaluates the ternary at every access.
    float res = sel != 0 ? paramData->mSubB.mFloat24 : paramData->mSubA.mFloat24;
    bool hasAlt = sel != 0 ? paramData->mSubB.mByte31 != 0 : paramData->mSubA.mByte31 != 0;
    if (hasAlt) {
        res = sel != 0 ? paramData->mSubB.mFloat2C : paramData->mSubA.mFloat2C;
    } else if ((sel != 0 ? paramData->mSubB.mStr3C : paramData->mSubA.mStr3C) != 0 &&
               (sel != 0 ? paramData->mSubB.mPtr14 : paramData->mSubA.mPtr14) != 0) {
        // Name lookup against the linked reference's title at +0x14.
        char* ref = (char*)(sel != 0 ? paramData->mSubB.mPtr14 : paramData->mSubA.mPtr14);
        char* name = sel != 0 ? paramData->mSubB.mStr3C : paramData->mSubA.mStr3C;
        if (strcmp(name, ref + 0x14) == 0 &&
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
    return reinterpret_cast<ActParamStrRec*>(reinterpret_cast<u8*>(rec) + rec->mOffset0);
}

int linkParamNameRec(CActParamLinkTable* table, ActParamStrRec* list, ActParamStrRec* rec) {
    int count = 0;
    u32 idx = 0;
    for (;;) {
        u16 type = rec->mType2;
        if (type == 0x29) {
            ActParamStrRec* found = 0;
            ActParamStrRec* cur = list;
            if (table->mGate08 != 0) {
                for (;;) {
                    u16 t2 = cur->mType2;
                    if (t2 == 0) {
                        // Keep the last end-marker seen; keep scanning.
                        found = cur;
                    } else if (t2 == 2) {
                        if (strcmp(cur->mName08, rec->mName0C) == 0) {
                            break;
                        }
                    } else if (t2 == 1) {
                        found = 0;
                        break;
                    }
                    cur = nextStrRec(cur);
                }
            }
            if (found != 0) {
                rec->mField24 = idx;
            } else {
                count++;
            }
        } else if (type == 6) {
            ActParamStrRec* found = 0;
            ActParamStrRec* cur = list;
            if (table->mGate08 != 0) {
                for (;;) {
                    u16 t2 = cur->mType2;
                    if (t2 == 0) {
                        found = cur;
                    } else if (t2 == 2) {
                        if (strcmp(cur->mName08, rec->mName08) == 0) {
                            break;
                        }
                    } else if (t2 == 1) {
                        found = 0;
                        break;
                    }
                    cur = nextStrRec(cur);
                }
            }
            if (found != 0) {
                rec->mField20 = idx;
            } else {
                count++;
            }
        } else if (type == 1) {
            return count;
        }
        rec = nextStrRec(rec);
    }
}

int copyParamNameRec(ActParamStack* stack, ActParamStrRec* dst, ActParamStrRec* src) {
    int count = 0;
    for (;;) {
        u16 type = src->mType2;
        if (type == 0x29) {
            ActParamStrRec* found = 0;
            ActParamStrRec* cur = dst;
            if (stack->mGate08 != 0) {
                for (;;) {
                    u16 t2 = cur->mType2;
                    if (t2 == 0) {
                        found = cur;
                    } else if (t2 == 2) {
                        if (strcmp(cur->mName08, src->mName0C) == 0) {
                            break;
                        }
                    } else if (t2 == 1) {
                        found = 0;
                        break;
                    }
                    cur = nextStrRec(cur);
                }
            }
            // Stamp only when the slot is still empty.
            if (found != 0) {
                if (src->mField24 == 0) {
                    src->mField24 = reinterpret_cast<u32>(found);
                }
            } else {
                count++;
            }
        } else if (type == 6) {
            ActParamStrRec* found = 0;
            ActParamStrRec* cur = dst;
            if (stack->mGate08 != 0) {
                for (;;) {
                    u16 t2 = cur->mType2;
                    if (t2 == 0) {
                        found = cur;
                    } else if (t2 == 2) {
                        if (strcmp(cur->mName08, src->mName08) == 0) {
                            break;
                        }
                    } else if (t2 == 1) {
                        found = 0;
                        break;
                    }
                    cur = nextStrRec(cur);
                }
            }
            if (found != 0) {
                if (src->mField20 == 0) {
                    src->mField20 = reinterpret_cast<u32>(found);
                }
            } else {
                count++;
            }
        } else if (type == 1) {
            return count;
        }
        src = nextStrRec(src);
    }
}

// ============================================================
// us-80057100: evalParamBase
// Bit-3-gated threshold check: notify the data object once, then decide
// via range/edge tests whether to fire the host's callback.
// ============================================================
int evalParamBase(u32 flags, ActParamHost5* host, ActParamVals5* vals, ActParamSrc5* src) {
    if ((flags & 8) == 0) {
        return 0;
    }
    float t = static_cast<float>(src->mShort08);
    if (t == lbl_eu_80665F80) {
        static_cast<CActParamAnim*>(host->mObj04)->getAttachedAnimRate();
    }
    int fire;
    if (vals->mFloat50 <= 0.0f) {
        if (vals->mFloat54 >= 8.0f) {
            fire = 1;
            goto invoke;
        }
    }
    fire = 0;
    if (t > vals->mFloat54) {
        if (t > vals->mFloat50) {
            if (static_cast<ActParamData388*>(host->mObj04)->mFloat388 > 0.0f) {
                fire = 1;
            }
        }
    } else if (t == vals->mFloat54 && t == vals->mFloat50 &&
               static_cast<ActParamData388*>(host->mObj04)->mFloat388 > 0.0f) {
        if (vals->mField58 < 1) {
            fire = 1;
        }
    }
invoke:
    if (fire != 0) {
        if (host->mCb24 != 0) {
            host->mCb24->onBattleEntry(host->mObj04);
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
// The conversion is spelled out at every use (no local): MWCC keeps the
// CSE'd value in a volatile FP register like retail.
#define actSrc5Time(s) ((float)(s)->mShort08)

int evalParamCb0C(u32 flags, ActParamHost5* host, ActParamVals5* vals, ActParamSrc5* src) {
    if ((flags & 8) == 0) {
        return 0;
    }
    int fire;
    // Head: convert + float-compare before the call like retail; the value
    // dies at the compare so no nonvolatile spill is needed.
    if (actSrc5Time(src) == lbl_eu_80665F80) {
        static_cast<CActParamAnim*>(host->mObj04)->getAttachedAnimRate();
    }
    // Volatile view blocks CSE with the head conversion, so this copy is
    // recomputed after the call and stays in a volatile FP register.
    float t = static_cast<float>(src->mShort08v);
    if (vals->mFloat50 <= 0.0f && vals->mFloat54 >= 8.0f) {
        // Range already satisfied: never fire.
        fire = 0;
    } else {
        fire = 1;
        int g2;
        if (t > vals->mFloat54) {
            g2 = 1;
        } else {
            int gate2Ok = 0;
            if (t > vals->mFloat50) {
                if (static_cast<ActParamData388*>(host->mObj04)->mFloat388 > 0.0f) {
                    gate2Ok = 1;
                }
            }
            g2 = gate2Ok;
        }
        if (g2 == 0) {
            int g3 = 0;
            if (t == vals->mFloat54) {
                int gate3Ok = 0;
                if (t == vals->mFloat50) {
                    if (static_cast<ActParamData388*>(host->mObj04)->mFloat388 > 0.0f) {
                        gate3Ok = 1;
                    }
                }
                if (gate3Ok != 0) {
                    g3 = 1;
                }
            }
            if (g3 != 0) {
                if (vals->mField58 >= 1) {
                    fire = 0;
                }
            } else {
                fire = 0;
            }
        }
    }
    if (fire != 0) {
        if (host->mCb24 != 0) {
            host->mCb24->driveRequest(host->mObj04, reinterpret_cast<CfMoveParam*>(src));
        }
    }
    return 0;
}

int evalParamCb14(u32 flags, ActParamHost5* host, ActParamVals5* vals, ActParamSrc5* src) {
    if ((flags & 8) == 0) {
        return 0;
    }
    // Head check converts independently; the working copy below is computed
    // after the call so its lifetime never spans the bctrl (a local that
    // spans the call makes MWCC spill it to a nonvolatile FPR, unlike retail).
    if (actSrc5Time(src) == lbl_eu_80665F80) {
        static_cast<CActParamAnim*>(host->mObj04)->getAttachedAnimRate();
    }
    float t = static_cast<float>(src->mShort08);
    // fire defaults to 1; only the range/edge tests below can clear it.
    int fire = 1;
    if (vals->mFloat50 <= 0.0f && vals->mFloat54 >= 8.0f) {
        // Already inside the passive range: never fire.
        fire = 0;
    } else {
        int hit = 0;
        if (t <= vals->mFloat54) {
            if (t > vals->mFloat50) {
                if (static_cast<ActParamData388*>(host->mObj04)->mFloat388 >
                    0.0f) {
                    hit = 1;
                }
            }
        }
        if (hit == 0) {
            hit = 0;
            if (t == vals->mFloat54) {
                if (t == vals->mFloat50) {
                    if (static_cast<ActParamData388*>(host->mObj04)->mFloat388 >
                        0.0f) {
                        hit = 1;
                    }
                }
            }
            if (hit != 0) {
                if (vals->mField58 >= 1) {
                    fire = 0;
                }
            } else {
                fire = 0;
            }
        }
    }
    if (fire != 0) {
        if (host->mCb24 != 0) {
            host->mCb24->driveMoveSounds(host->mObj04, reinterpret_cast<CfMoveSndParam*>(src));
        }
    }
    return 0;
}

int evalParamByte(u32 flags, ActParamHost5* host, ActParamVals5* vals, ActParamSrc5* src) {
    if ((flags & 8) == 0) {
        return 0;
    }
    // The halfword time is widened once to double via the 0x4330
    // magic-high-word idiom; subtracting the NAMED 2^52 constant makes MWCC
    // reference the compiler-emitted 2^52 sdata2 pool entry.
    union {
        u32 w[2];
        double d;
    } cvt;
    // Halfword first, magic word second: retail's store order on the frame.
    cvt.w[1] = src->mShort08;
    cvt.w[0] = 0x43300000;
    double t = cvt.d - 4503599627370496.0;
    if (lbl_eu_80665F80 == t) {
        // CActParamAnim::getAttachedAnimRate (vt+0x14) returns the time in
        // f1, so t stays live across the call (retail reuses the ABI return
        // register).
        t = static_cast<CActParamAnim*>(host->mObj04)->getAttachedAnimRate();
    }
    int fire;
    int flag;
    int both;
    int edge;
    if (vals->mFloat50 <= 0.0f) {
        if (vals->mFloat54 >= 8.0f) {
            // Range already satisfied: never fire.
            fire = 0;
            goto invoke;
        }
    }
    fire = 1;
    edge = 0;
    // Negated spelling: only this form lowers a mixed double/float compare
    // with retail's fcmpo + cror eq,lt,eq merge.
    if (!(t <= vals->mFloat54)) {
        flag = 0;
        if (t > vals->mFloat50) {
            if (static_cast<ActParamData388*>(host->mObj04)->mFloat388 > 0.0f) {
                flag = 1;
            }
        }
        if (flag != 0) {
            edge = 1;
        }
    }
    if (edge != 0) {
        goto invoke;
    }
    {
        edge = 0;
        flag = 0;
        if (t == vals->mFloat54) {
            both = 0;
            if (t == vals->mFloat50) {
                if (static_cast<ActParamData388*>(host->mObj04)->mFloat388 > 0.0f) {
                    both = 1;
                }
            }
            if (both != 0) {
                edge = 1;
            }
        }
        if (edge != 0) {
            if (vals->mField58 < 1) {
                flag = 1;
            }
        }
        if (flag == 0) {
            fire = 0;
        }
    }
invoke:
    if (fire != 0) {
        if (host->mCb24 != 0) {
            // The two payload bytes ride along with the object pointer.
            host->mCb24->actParamNop0(static_cast<CModelDispParent*>(host->mObj04),
                                      src->mByte0A, src->mByte0B);
        }
    }
    return 0;
}

int evalParamFloat(u32 flags, ActParamHost5* host, ActParamVals5* vals, ActParamSrc5* src) {
    if ((flags & 8) == 0) {
        return 0;
    }
    if (vals->mField14 == 0) {
        // Shared zero-return lives at the very end so MWCC branches forward
        // to it (retail beq-to-END shape) instead of duplicating a local
        // return block here.
        goto zeroret;
    }
    // Halfword widened to single-precision float via the standard
    // 0x4330-magic uint->float idiom.
    float t = static_cast<float>(src->mShort08);
    if (lbl_eu_80665F80 == t) {
        // CActParamAnim::getAttachedAnimRate (vt+0x14) returns the time in
        // f1, keeping t live across the call (retail reuses the ABI return
        // register).
        t = static_cast<CActParamAnim*>(host->mObj04)->getAttachedAnimRate();
    }
    int fire;
    if (vals->mFloat50 <= 0.0f) {
        if (vals->mFloat54 >= 8.0f) {
            // Already inside the passive range: never fire.
            fire = 0;
            goto invoke;
        }
    }
    fire = 1;
    {
        int edge = 0;
        int tmp;
        if (t <= vals->mFloat54) {
            // Inside the window: a dip below 50 with threshold crossed
            // fires immediately.
            tmp = 0;
            if (t > vals->mFloat50) {
                if (static_cast<ActParamData388*>(host->mObj04)->mFloat388 >
                    0.0f) {
                    tmp = 1;
                }
            }
        }
        if (tmp != 0) {
            edge = 1;
        }
        if (edge != 0) {
            goto invoke;
        }
    }
    {
        int keep = 0;
        int edge = 0;
        int hit = 0;
        if (t == vals->mFloat54) {
            if (t == vals->mFloat50) {
                if (static_cast<ActParamData388*>(host->mObj04)->mFloat388 >
                    0.0f) {
                    hit = 1;
                }
            }
            if (hit != 0) {
                edge = 1;
            }
        }
        if (edge != 0) {
            if (vals->mField58 < 1) {
                keep = 1;
            }
        }
        if (keep == 0) {
            fire = 0;
        }
    }
invoke:
    if (fire != 0) {
        if (host->mCb24 != 0) {
            host->mCb24->triggerCamShake(host->mObj04, reinterpret_cast<CfMoveCd460Arg*>(src));
        }
    }
zeroret:
    return 0;
}

// ============================================================
// us-80054e3c: initParamBlock
// Initialize the destination block from defaults and the previous entry,
// walk the record chain dispatching through sActParamTbl1, then locate
// which host slot's node extent contains src.
// ============================================================
static inline ActParamT1Rec* nextT1Rec(ActParamT1Rec* rec) {
    return reinterpret_cast<ActParamT1Rec*>(reinterpret_cast<u8*>(rec) + rec->mOffset0);
}


// getAnimTick is owned by CActParamAnim.cpp; this TU imports it
// through the CActParamData.hpp declaration.
void* initParamBlock(ActParamT1Host* host, ActParamT1Dst* dst, ActParamT1Src* src) {
    if (src->mPtr08 != 0) {
        dst->mField0C = reinterpret_cast<u32>(src->mPtr08);
    }
    // Inherit fields from the previous entry in the chain.
    ActParamT1Src* prev = dst->mPtr14;
    if (prev != 0) {
        dst->mField04 = prev->mField0C;
    }
    u8 byte30 = dst->mByte30;
    u32 old38 = dst->mField38;
    float f28 = dst->mFloat28;
    const ActParamTbl1Fn* tbl = sActParamTbl1;
    float f40 = dst->mFloat40;
    u32 field0C = src->mField0C;
    dst->mPtr18 = dst->mPtr14;
    dst->mPtr14 = src;
    dst->mField1C = 0;
    dst->mFloat24 = 8.0f;
    dst->mField20 = 0;
    dst->mField4C = 9999;
    dst->mField00 = field0C;
    dst->mFloat2C = f28;
    dst->mByte31 = byte30;
    dst->mByte30 = 0;
    dst->mFloat28 = -1.0f;
    dst->mFloat44 = f40;
    dst->mFloat40 = 0.0f;
    dst->mField48 = 0;
    dst->mFloat68 = 0.0f;
    dst->mField78 = 0;
    dst->mField3C = old38;
    dst->mField38 = 0;
    dst->mShort7C = -1;
    host->mField1C = -1;
    host->mField20 = -1;
    host->mField25C = 0;
    host->mField18 = 0;
    dst->mField5C = 0;
    dst->mField60 = 0;
    dst->mField74 = 0;
    host->mFloat14 = 22.0f;

    // Walk the record chain starting past the head; each live record is
    // dispatched through the handler table indexed by its type word.
    ActParamT1Rec* rec = nextT1Rec(reinterpret_cast<ActParamT1Rec*>(dst->mPtr14));
    while (rec->mType2 > 1) {
        tbl[rec->mType2](4, host, dst, rec);
        rec = nextT1Rec(rec);
    }

    // Find the slot whose node extent [p, p+size) contains src.
    int found = 0;
    u32 count = host->mCount210;
    for (u32 i = 0; i < count; i++) {
        ActParamT1Node* p = host->mSlots1F0[i];
        u32 size = p->mSize04;
        if (reinterpret_cast<u32>(p) >= reinterpret_cast<u32>(src)) {
            continue;
        }
        if (reinterpret_cast<u32>(p) + size <= reinterpret_cast<u32>(src)) {
            continue;
        }
        found = reinterpret_cast<u32>(host->mSlots1D0[i]);
        break;
    }
    dst->mField34 = found;
    host->mByte216 = 0;
    return host->mObj10;
}
