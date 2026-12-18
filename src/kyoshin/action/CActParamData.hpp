#pragma once

#include <types.h>

class CScnItemAnim;
class IActParamEvent; // kyoshin/cf/IActParamEvent.hpp: receiver held at CActParamData+0x24
class CActParamAnim;  // kyoshin/action/CActParamAnim.hpp: owner of the embedded block

extern const float lbl_eu_80665F80;  // default float (sdata2)
extern const float lbl_eu_80665F88;  // default float (sdata2)
extern const double lbl_eu_80665F90; // sdata2: 2^52 (int->float magic)

// External data referenced by sub-object pointers at +0x74.
// Both getShortValue_A and getShortValue_B read from this.
struct CActParamDataRef {
    u8 _pad_00[0x08];  // 0x00-0x07
    s16 mShort08;       // 0x08: read in getShortValue_A
    s16 mShort0A;       // 0x0A: read in getShortValue_B
    s16 mShort0C;       // 0x0C: returned by getParamSelS16
};

// Hit-effect record held at sub-object +0x78 (selected by getLiveParamPtr):
// the battle manager attaches effect unk0A in mode unk08, on the target when
// (unk0C & 0x7F) is set, else on the attacker.
struct CActParamHitEffect {
    u8 unk00[8];
    u8 unk08;
    u8 unk09;
    u16 unk0A;
    u8 unk0C;
};

// Parameter sub-object (0x80 bytes); CActParamData embeds two at +0x260 / +0x2E0.
struct CActParamDataSub {
    u32    mField00;           // 0x00
    u32    mField04;           // 0x04
    u32    mField08;           // 0x08
    u32    mField0C;           // 0x0C
    u32    mField10;           // 0x10
    void*  mPtr14;           // 0x14
    u32    mField18;           // 0x18
    u32    mField1C;           // 0x1C
    u32    mField20;           // 0x20
    float  mFloat24;         // 0x24
    float  mFloat28;         // 0x28
    float  mFloat2C;         // 0x2C
    u8     mByte30;             // 0x30
    s8     mByte31;             // 0x31
    u8     _pad32[2];              // 0x32
    CScnItemAnim* mAnim34;     // 0x34 anim whose record was last evaluated
    u32    mField38;           // 0x38
    char*  mStr3C;           // 0x3C
    float  mFloat40;         // 0x40
    float  mFloat44;         // 0x44
    u32    mField48;           // 0x48
    u32    mField4C;           // 0x4C
    float  mFloat50;         // 0x50
    float  mFloat54;         // 0x54
    u32    mField58;           // 0x58
    u32    mField5C;           // 0x5C
    u32    mField60;           // 0x60
    u8     mByte64;             // 0x64
    u8     _pad65[3];              // 0x65
    float  mFloat68;         // 0x68
    u32    mField6C;           // 0x6C
    float  mFloat70;         // 0x70
    u32    mField74;           // 0x74
    CActParamHitEffect* mPtr78; // 0x78
    s16    mShort7C;           // 0x7C
};

struct ActParamD3CMember;
struct ActParamD3CTimeRec;
class CActParamData {
public:
    static void buildVTable();
    static void initParamStatics();
    CActParamData();
    virtual ~CActParamData();

    // +0x00: vtable
    void* mEntry04;                 // 0x04: float-source entry (threshold at +0x388)
    void* mNode08;                  // 0x08
    void* mNode0C;                  // 0x0C: linked node chain head
    void* mObj10;                   // 0x10: callback interface object (vt+0x1C/0x80/0xC4)
    float mFloat14;                 // 0x14
    void* mPtr18;                   // 0x18: optional entry pointer (float getters)
    s32 mField1C;                   // 0x1C: anim slot (-1 = none; CActParamAnim switchSubAnim)
    s32 mField20;                   // 0x20: anim slot (-1 = none; CActParamAnim dispatchAnimSlot)
    u32 mField24;                   // 0x24
    u32 mField28;                   // 0x28
    u32 mField2C;                   // 0x2C
    u32 mWords30[(0x1D0 - 0x30) / 4];  // 0x30-0x1CF: inline record area
    CScnItemAnim* mKeys1D0[8];      // 0x1D0: anim per pushed stream (pushParamNode)
    void* mNodes1F0[8];             // 0x1F0: node per key
    u32 mCount210;                  // 0x210: number of pushed entries
    u8 mByte214;                    // 0x214
    u8 _pad215;                     // 0x215
    u8 mByte216;                    // 0x216
    u8 _pad217;
    u16 mShorts218[32];             // 0x218-0x257: reset to 0xFFFF by resetParamShorts
    u32 mField258;                  // 0x258
    u8* mField25C;                  // 0x25C: eff request record (NULL = none)
    CActParamDataSub mSubA;         // 0x260: sub-object A
    CActParamDataSub mSubB;         // 0x2E0: sub-object B (reset block walked by resetParamSubB)

    u8* getResetBlock2E0() { return (u8*)&mSubB.mField00; }
    // Active model id: sub-object B's id (+0x2EC) overrides sub-object A's
    // (+0x26C).
    u32 getModelId() {
        if (mSubB.mField0C != 0) return mSubB.mField0C;
        return mSubA.mField0C;
    }
    float getParamFloat08();      // mPtr18 entry +0x08 float getter
    float getParamFloat0C();      // mPtr18 entry +0x0C float getter
    void resetParamSubB();        // wipe/restore the SubObjB block
    int getParamRefS16A();
    int getParamRefS16B();
    int getParamByteSel(u32 sel);
    void* getSubObjPlus14();
    void flushParamPair(u32 sel);
    void resetParamShorts();
    u32 evalParamBySlot(u32* out, u32 paramIdx, u8 initFlag, u32 gate);
    int checkParamBlks();
    void walkParamRecords(ActParamD3CMember* member);
    void walkParamBlkB();
    int evalParamTiming(ActParamD3CMember* member, ActParamD3CTimeRec* rec, int gate);
    void clearParamShadow();
    void saveParamShadow();
    int hasParamSubObjB();
    void clearParamTags();
    int getParamSelS16(int sel);
    float getParamFloatByName(int sel);
};

// Destination blocks for the flag-gated setters.
struct CActParamSet25C { u8 _pad00[0x25C]; u32 field_0x25C; };
struct CActParamSet18  { u8 _pad00[0x18]; u32 field_0x18; };
struct CActParamSet74  { u8 _pad00[0x74]; u32 field_0x74; };
struct CActParamSet78  { u8 _pad00[0x78]; u32 field_0x78; };
// Float copy pair for copyParamFlt14: read src+0x08, write dst+0x14.
struct CActParamFloatSrc08 { u8 _pad00[0x08]; float mFloat08; };
struct CActParamFloatDst14 { u8 _pad00[0x14]; float mFloat14; };

// Flag-gated copy helpers (copyWord20Src..copyWord08To20).
// Word/byte/float source blocks read by each setter.
struct CActParamWordSrc20 { u8 _pad00[0x20]; u32 mWord20; };
struct CActParamWordSrc08 { u8 _pad00[0x08]; u32 mWord08; };
struct CActParamByteSrc08 { u8 _pad00[0x08]; u8 mByte08; };
struct CActParamFloatDst24 { u8 _pad00[0x24]; float mFloat24; };
struct CActParamSet20  { u8 _pad00[0x20]; u32 field_0x20; };
struct CActParamSet1C  { u8 _pad00[0x1C]; u32 field_0x1C; };
struct CActParamSet4C  { u8 _pad00[0x4C]; u32 field_0x4C; };

int setParamWord25C(u32 flags, CActParamSet25C* dst, void* unused, u32 val);
int setParamWord18(u32 flags, CActParamSet18* dst, void* unused, u32 val);
int setParamWord74(u32 flags, void* unused, CActParamSet74* dst, u32 val);
int setParamWord78(u32 flags, void* unused, CActParamSet78* dst, u32 val);
int copyParamFlt14(u32 flags, CActParamFloatDst14* dst, void* unused, const CActParamFloatSrc08* src);

// Destination block for copyS16To7C: s16 stored at +0x7C.
struct CActParamSet7C { u8 _pad00[0x7C]; s16 field_0x7C; };

// Float/byte copy pair for copyFltByte28: read src+0x08 float and src+0x0C byte,
// write dst+0x28 float and dst+0x30 byte.
struct CActParamCopyDst2830 {
    u8 _pad00[0x28];
    float mFloat28;       // 0x28
    u8 _pad2C[0x30 - 0x2C];
    u8 mByte30;           // 0x30
};
struct CActParamCopySrc080C {
    u8 _pad00[0x08];
    float mFloat08;       // 0x08
    u8 mByte0C;           // 0x0C
};

// Global entry table: pointer-sized entries followed by the two count
// words read by findParamEntry / findParamWide. // name-guess: the entries
// are the table's real slots; their individual roles are not yet recovered.
struct ActParamGlobalTable {
    void* mEntries[0x17];         // name-guess: entry role/stride from the +0x5C/0x60 guards
    u32 mCount5C;                 // 0x5C
    u32 mCount60;
};
// Node in the linked chain at CActParamData+0x0C.
struct ActParamNode94 {
    u8 _pad00[0x08];
    ActParamNode94* mPrev08;       // 0x08
    ActParamNode94* mNext0C;       // 0x0C: next link
    u32 mType10;                   // 0x10: only type 3 is processed
    u32 mCount14;                  // 0x14: repeat counter
    u8 _pad18[0x20 - 0x18];
    u8 mBytes20;                   // 0x20: payload passed to linkParamNameRec
};

// The callback object stored at CActParamData+0x10 is the real
// CActParamAnim. Its retail virtual slots are declared on that class:
//   vt+0x1C  dispatchAnimSlot(u32 sel, u32 val) - gate callback,
//            sel distinguishes the A/B parameter block,
//   vt+0x80  calcAnimBlendWeight(u32 sel) - counted gate result,
//   vt+0xC4  checkDelayedAnim() - final gate result.
// The former ActParamObjView duplicated those three slots over a fake
// vtable with dummy entries; callers now name the real class members.
// Cf. src/kyoshin/action/CActParamAnim.hpp for the declared slot order.
// No extra data members live in the callback interface itself: the
// CActParamData object owns the pointer and the CActParamAnim object owns
// the state those virtuals inspect. This comment keeps the header's
// declaration line positions stable for -ipa-file includers.
// The three slots are all non-const and return int in the retail ABI.
// Their names in the hand-built CActParamAnim vtable use the Fv linker
// spelling, which is why the definitions are forced-name functions.
// Only the declaration site changed here; no code was reordered.
// Any future slot additions belong on CActParamAnim, not on this view.
// The former ActParamObjView declaration occupied these same line positions.

// Retail EU-side helper (unmangled symbol).
extern "C" void setAnimGate();
extern "C" int evalParamRecord(CActParamData* obj, void* data, int sel, u32 gate);
extern "C" void updateParamFloats(CActParamData* obj, float arg1, float arg2);
extern "C" int walkParamContext(CActParamData* obj, void* ctx);
extern "C" int lookupParamByKey(CActParamData* obj, void* key);
extern "C" void initActParamData(CActParamData* data, void* entry, void* obj, void* nodeA, void* nodeB);

// Slot table addressed by the record guard words at +0x5C/+0x60.
extern ActParamGlobalTable* spActParamGlobalTable;

void* getNonNullPtr(CActParamData* param);
// hasParamSubObjB / saveParamShadow are now CActParamData members above.
// (line-neutral placeholder)
// sActParamTbl19 thunks onto CActParamAnim vt+0xBC / vt+0xC0, guarded by the
// global table's entry counts.
int findParamEntry(CActParamAnim* obj, u32 param, u32 index);
int copyFltByte28(u32 flags, void* unused, CActParamCopyDst2830* dst, const CActParamCopySrc080C* src);
int copyS16To7C(u32 flags, void* unused, CActParamSet7C* dst, const CActParamDataRef* src);


// Flag-gated copies: when bit 2 of `flags` is set, copy src field into dst;
// always return 0.
int copyWord20Src(u32 flags, void* unused, CActParamSet20* dst, const CActParamWordSrc20* src);
int copyParamFlt24(u32 flags, void* unused, CActParamFloatDst24* dst, const CActParamFloatSrc08* src);
int copyByteTo4C(u32 flags, void* unused, CActParamSet4C* dst, const CActParamByteSrc08* src);
int copyWord08To20(u32 flags, CActParamSet20* dst, void* unused, const CActParamWordSrc08* src);

// Entry referenced by mPtr18: floats read by getParamFloat08 / getParamFloat0C.
struct CActParamDataEntry {
    u8 _pad_00[0x08];   // 0x00-0x07
    float mFloat08;     // 0x08
    float mFloat0C;     // 0x0C
};

// Target block whose +0x48 word is written by setParamWord48.
struct CActParamBlock {
    u8 _pad_00[0x48];   // 0x00-0x47
    u32 mField48;       // 0x48
};

int setParamWord48(u32 flags, void* unused, CActParamBlock* dst, u32 val);

// Inline byte-entry table: entries start at +0x28; the count word at +0x2C
// overlaps the tail of the inline area (retail layout, hence reloads).
struct CActParamByteList {
    u8 _pad00[0x28];
    union {
        u8 mEntries[0x10];
        struct {
            u8 _pad28[4];
            s32 mCount2C;
        };
    };
};

// Linked node chain walked by bindParamNode.
struct CActParamNodePayload { u8 _pad00[4]; };
struct CActParamNode {
    u16 mOffset0;                  // 0x00: stride to the next node
    u16 mType2;                    // 0x02: 0=payload, 1=terminator, other=skip
    u8 _pad04[0x14 - 0x04];
    CActParamNodePayload mPayload; // 0x14
};
struct CActParamNodeTable {
    u8 _pad00[0x30];
    CActParamNode* mNodes[0x10];   // indexed by the selector from src+0x08
};
struct CActParamSet1C38 {
    u8 _pad00[0x1C];
    u32 mField1C;                  // 0x1C: receives the selector
    u8 _pad20[0x38 - 0x20];
    u8* mPayload38;                // 0x38: receives &type-0 node payload
};

// Slot table + record stream walked by linkParamSlots.
struct CActParamLinkTable {
    u8 _pad00[8];
    u32 mGate08;                   // 0x08: enables the name-list search
    u8 _pad0C[0x30 - 0x0C];
    u32 mSlots[0x10];              // owned-record words, indexed by selector
};
struct CActParamRec {
    u16 mOffset0;                  // 0x00: stride to the next record
    u16 mType2;                    // 0x02: 0=linkable, 1=stop, 2=yields slot
    u8 _pad04[4];
    u32 mSel8;                     // 0x08: slot selector
    u8 _pad0C[0x10 - 0x0C];
    u32 mField10;                  // 0x10: set to -1 by unlinkParamRecs
};
struct CActParamRecStream {
    u8 _pad00[0x14];
    u32 mFlag14;                   // 0x14: gate checked by unlinkParamRecs
    u8 _pad18[0x20 - 0x18];
    CActParamRec mFirst;
};

// Name-tagged record chain walked by linkParamNameRec / copyParamNameRec.
struct ActParamStrRec {
    u16 mOffset0;                  // 0x00: stride to the next record
    u16 mType2;                    // 0x02: 0=end, 1=stop, 2=named, 6/0x29=indexed
    u8 _pad04[4];
    char mName08[4];               // 0x08: NUL-terminated name (may run past 4)
    char mName0C[4];               // 0x0C: secondary name
    u8 _pad10[0x20 - 0x10];
    u32 mField20;                  // 0x20: receives the index for type-6 records
    u32 mField24;                  // 0x24: receives the index for type-0x29 records
};
extern "C" int linkParamNameRec(CActParamLinkTable* table, ActParamStrRec* list, ActParamStrRec* rec);
int findParamWide(CActParamAnim* obj, u32 param, u32 index);
extern "C" bool hasParamByteVal(CActParamByteList* list, u8 value);
int bindParamNode(u32 flags, CActParamNodeTable* table, CActParamSet1C38* dst, const CActParamWordSrc08* src);
void linkParamSlots(CActParamLinkTable* table, CActParamRecStream* stream);
int appendParamByte(u32 flags, CActParamByteList* list, u8* unused, const CActParamByteSrc08* src);

// ---- dispatchParamTable ----
struct ActParamT19ArgA { u8 _pad00[0x10]; u32 mField10; };
struct ActParamT19ArgB { u8 _pad00[0x54]; float mFloat54; };
struct ActParamT19ArgC {
    u8 _pad00[8];
    u32 mField08;                  // packed lo/hi halfwords
    u8 _pad0C[0x24 - 0x0C];
    u32 mField24;
    u16 mShort28;
    u16 mShort2A;
};
typedef int (*ActParamTbl19Fn)(u32, u32, u32);
// name-guess: retail .bss 0x198 table written by CActParamData::initParamStatics
extern ActParamTbl19Fn sActParamTbl19[0x66];
// Handlers referenced by the dispatch tables but not yet decompiled.
int actParamZero0(u32, u32, u32);
int actParamZero1(u32, void*, void*, void*);
int actParamZero2(u32, void*, void*, void*);
int actParamZero3(u32, void*, void*, void*);
// vtable-thunk handlers referenced by sActParamTbl19 but not yet decompiled.
int actAnimSlot03(CActParamAnim*, u32);
int actAnimSlot04(CActParamAnim*, u32);
int actAnimSlot05(CActParamAnim*, u32);
int actAnimSlot07(CActParamAnim*, u32);
int actAnimSlot08(CActParamAnim*, u32);
int actAnimSlot09(CActParamAnim*, u32);
int actAnimSlot10(CActParamAnim*, u32);
int actAnimSlot11(CActParamAnim*, u32);
int actAnimSlot12(CActParamAnim*, u32);
int actAnimSlot13(CActParamAnim*, u32);
int actAnimSlot14(CActParamAnim*, u32);
int actAnimSlot15(CActParamAnim*, u32);
int actAnimSlot16(CActParamAnim*, u32);
int actAnimSlot17(CActParamAnim*, u32);
int actAnimSlot19(CActParamAnim*, u32);
int actAnimSlot20(CActParamAnim*, u32);
int actAnimSlot21(CActParamAnim*, u32);
int actAnimSlot22(CActParamAnim*, u32);
int actAnimSlot23(CActParamAnim*, u32);
int actAnimSlot24(CActParamAnim*, u32);
int actAnimSlot25(CActParamAnim*, u32);
int actAnimSlot26(CActParamAnim*, u32);
int actAnimSlot27(CActParamAnim*, u32);
int actAnimSlot28(CActParamAnim*, u32);
int actAnimSlot29(CActParamAnim*, u32);
int actAnimSlot31(CActParamAnim*, u32);
int dispatchParamTable(u32 flags, ActParamT19ArgA* a, ActParamT19ArgB* b, ActParamT19ArgC* c);

// ---- getParamFloatByName ----
// (now CActParamData::getParamFloatByName member above)

// ---- evalParamBase ----
// The object at host+0x04 is the owning CActParamAnim: its vt+0x14 slot is
// CActParamAnim::getAttachedAnimRate and its threshold float sits at 0x388.
struct ActParamData388 {
    u8 _pad00[0x388];
    volatile float mFloat388;      // 0x388 threshold compared against F80
                                   // volatile: retail reloads it per test site
};
struct ActParamHost5 {
    u8 _pad00[4];
    void* mObj04;                  // 0x04: owning CActParamAnim (ActParamData388 view)
    u8 _pad08[0x24 - 0x08];
    IActParamEvent* mCb24;         // 0x24: event receiver (CActParamData::mField24)
};
struct ActParamVals5 {
    u32 mField00;                  // 0x00: flag mask updated on fire (applyParamMask)
    u8 _pad04[8];
    u32 mField0C;                  // 0x0C: forwarded by evalParamCb28
    u32 _pad10;
    u32 mField14;                  // 0x14: gate checked by evalParamFloat
    u8 _pad18[0x50 - 0x18];
    float mFloat50;                // 0x50
    float mFloat54;                // 0x54
    s32 mField58;                  // 0x58: signed - retail compares with cmpi
};
struct ActParamSrc5 {
    u8 _pad00[8];
    union {
        u16 mShort08;                  // zero-extended and converted to float
        struct {                       // byte view used by evalParamByte
            u8 _pad08[2];
            u8 mByte0A;
            u8 mByte0B;
        };
    };
    union {
        u32 mWord0C;               // 0x0C: mask applied to vals+0x00 on fire
        char mName0C[4];           // 0x0C: node name (evalParamTimed; may run past 4)
    };
};
int evalParamBase(u32 flags, ActParamHost5* host, ActParamVals5* vals, ActParamSrc5* src);

// ---- walkParamType9 walker ----
// Record with a halfword selector at 0x08 and bytes at 0x0A/0x0B (type 9).
struct CActParamWalkRec {
    u16 mOffset0;                  // 0x00: stride to next record
    u16 mType2;                    // 0x02
    u8 _pad04[4];
    u16 mSel08;                    // 0x08 (halfword)
    u8 mByte0A;                    // 0x0A
    u8 mByte0B;                    // 0x0B
};
struct ActParamWalkHost {
    u8 _pad00[0x04];
    u32 mField04;                  // 0x04: first callback arg
    u8 _pad08[0x1C];
    IActParamEvent* mIf24;         // 0x24: event receiver (vt+0x0C actParamNop0)
    u8 _pad28[0x250];
    CActParamWalkRec* volatile mRec278; // 0x278: record chain head (volatile: retail re-reads per access)
};

// ---- pushParamNode stack push ----
struct ActParamStackNode {
    u8 _pad00[0x08];
    ActParamStackNode* mPtr08;     // 0x08
    ActParamStackNode* mPtr0C;     // 0x0C: next link
    u32 mMode10;                   // 0x10: registration mode (3 enables registerParamSlots)
    u32 mWord14;                   // 0x14: mode word (<=1 enables splicing)
    ActParamStackNode* mSelf18;    // 0x18: back self-pointer when registered
    u8 _pad1C[4];
    u8 mBytes20;                   // 0x20: payload passed to copyParamNameRec
};
// Record walked by registerParamSlots: linkable entries claim table slots.
struct ActParamRegRec {
    u16 mOffset0;                  // 0x00: stride to the next record
    u16 mType2;                    // 0x02: 0=linkable, 1=stop
    u8 _pad04[4];
    u32 mSel8;                     // 0x08: slot selector (word, compared signed)
    u8 _pad0C[0x10 - 0x0C];
    u32 mField10;                  // 0x10: receives the anim lookup index
    s8 mByte14;                    // 0x14: name tag; nonzero triggers lookup
};
class CScnItemAnim;
// Name-lookup import (defined in libs/monolib/src/scn/CScnItemAnim.cpp);
// retail references it under an unmangled symbol.
// Defined in monolib/src/scn/CScnItemAnim.cpp with C++ linkage.
int ItemAnim_FindIndex_E648(CScnItemAnim* obj, const char* name);
// Register a stream's record chain into the table's slots; returns 0.
extern "C" int registerParamSlots(CActParamLinkTable* table, CScnItemAnim* anim, ActParamStackNode* node);
extern "C" int copyParamNameRec(CActParamData* data, ActParamStrRec* dst, ActParamStrRec* src);
// getParamFloat08 / getParamFloat0C / resetParamSubB are CActParamData members
// (declared in the class above); the flat C-linkage views were retired when the
// retail placeholder symbols were renamed to the member manglings.
// resetParamShorts is now CActParamData::resetParamShorts member above.
void walkParamType9(ActParamWalkHost* host);

// ---- evalParamCb0C / evalParamCb14 / evalParamByte / evalParamFloat ----
// Variants of evalParamBase differing only in the IActParamEvent slot fired
// at the end (vt+0x0C/0x10/0x14/0x18/0x1C/0x20/0x28 on host->mCb24).
// Import from kyoshin/action/CActParamAnim (asm-side): per-entry tick getter.
extern "C" u32 getAnimTick(ActParamData388* obj);

// evalParamTimed: like evalParamCb18 but gated on vals+0x14 and firing invokes
// the cb object held at obj04+0x3a0 (vt+0x28) with the time word pointer.
int evalParamTimed(u32 flags, ActParamHost5* host, ActParamVals5* vals,
                  ActParamSrc5* src);
// evalParamCb18: like evalParamBase but the range test clears the fire flag
// instead of setting it, and firing invokes the cb object's vt+0x18.
int evalParamCb18(u32 flags, ActParamHost5* host, ActParamVals5* vals, ActParamSrc5* src);

// applyParamMask: like evalParamCb18 but firing applies src+0x0C as a set/clear
// mask on vals+0x00 (selected by the byte at src+0x0A) instead of a callback.
int applyParamMask(u32 flags, ActParamHost5* host, ActParamVals5* vals, ActParamSrc5* src);

// evalParamCb0C: like evalParamBase but
int evalParamCb14(u32 flags, ActParamHost5* host, ActParamVals5* vals, ActParamSrc5* src);
int evalParamByte(u32 flags, ActParamHost5* host, ActParamVals5* vals, ActParamSrc5* src);
int evalParamFloat(u32 flags, ActParamHost5* host, ActParamVals5* vals, ActParamSrc5* src);

// ---- walkParamRecords walker ----
// Record walked by walkParamRecords.
struct ActParamD3CRec {
    u16 mOffset0;                  // stride to the next record
    u16 mType2;                    // dispatch: 9, 0xF, 0x14
    u8 _pad04[4];
    u16 mShort08;                  // converted to double for the threshold tests
    u8 mByte0A;
    u8 mByte0B;
};
// Stream head referenced by member+0x6C.
struct ActParamD3CStream {
    u16 mHeadOff00;                // offset of the first record
    u8 _pad02[0x0C - 0x02];
    u32 mField0C;                  // bit 9 enables type-9 handling
};
// Time-word view of an ActParamD3CRec used by evalParamTiming: the two
// threshold halfwords at +0x08/+0x0A are read independently.
struct ActParamD3CTimeRec {
    u8 _pad00[8];
    u16 mTime08;                   // +0x08: phase-A time word
    u16 mTime0A;                   // +0x0A: phase-B time word
};

// Anim-side state queries used by evalParamTiming (defined in the
// kyoshin/action/CActParamAnim split).
extern "C" int checkAnimDist(const class CActParamAnim* obj, int param);
extern "C" int callAttachFn(void* obj, u32 sel);

// Owner block walked by walkParamRecords (a CActParamData sub-object).
struct ActParamD3CMember {
    u8 _pad00[0x50];
    volatile float mFloat50;
    volatile float mFloat54;
    volatile s32 mField58;
    u8 _pad5C[0x6C - 0x5C];
    ActParamD3CStream* mStream6C;  // record-stream head
    volatile float mFloat70;
};
// walkParamRecords / walkParamBlkB / evalParamTiming are now CActParamData members above.
// (line-neutral)
// (line-neutral)
// (line-neutral)
// (line-neutral)
// ---- initParamBlock ----
// Record-chain walker driven through the handler table sActParamTbl1.
struct ActParamT1Rec {
    u16 mOffset0;                  // stride to the next record
    u16 mType2;                    // handler-table index while > 1
};
// Node whose extent [+0,+size04) is tested against the current src pointer.
struct ActParamT1Node {
    u8 _pad00[4];
    u32 mSize04;
};
typedef int (*ActParamTbl1Fn)(u32, void*, void*, void*);
// name-guess: retail .bss 0xA8 table written by CActParamData::initParamStatics
extern ActParamTbl1Fn sActParamTbl1[0x2A];

// Chain-entry/source view: linked list of parameter entries.
struct ActParamT1Src {
    u16 mOffset0;
    u16 mType2;
    u8 _pad04[4];
    void* mPtr08;
    u32 mField0C;
};

// Destination block initialized wholesale by initParamBlock.
struct ActParamT1Dst {
    u32 mField00;
    u32 mField04;
    u8 _pad08[4];
    u32 mField0C;
    u8 _pad10[4];
    ActParamT1Src* mPtr14;
    ActParamT1Src* mPtr18;
    u32 mField1C;
    u32 mField20;
    float mFloat24;
    float mFloat28;
    float mFloat2C;
    u8 mByte30;
    u8 mByte31;
    u8 _pad32[2];
    u32 mField34;
    u32 mField38;
    u32 mField3C;
    float mFloat40;
    float mFloat44;
    u32 mField48;
    u32 mField4C;
    u8 _pad50[0x5C - 0x50];
    u32 mField5C;
    u32 mField60;
    u8 _pad64[4];
    float mFloat68;
    u8 _pad6C[0x74 - 0x6C];
    u32 mField74;
    u32 mField78;
    s16 mShort7C;
};

// Host carrying the slot arrays searched for the entry containing src.
struct ActParamT1Host {
    u8 _pad00[0x10];
    void* mObj10;                  // 0x10: interface object (returned)
    float mFloat14;
    u32 mField18;
    u32 mField1C;
    u32 mField20;
    u8 _pad24[0x1D0 - 0x24];
    ActParamT1Node* mSlots1D0[8];
    ActParamT1Node* mSlots1F0[8];
    u32 mCount210;
    u8 _pad214[2];
    u8 mByte216;
    u8 _pad217[0x25C - 0x217];
    u32 mField25C;
};
void* initParamBlock(ActParamT1Host* host, ActParamT1Dst* dst, ActParamT1Src* src);
extern "C" void unlinkParamRecs(CActParamLinkTable* table, int flag, CActParamRecStream* stream);
void pushParamNode(CActParamData* data, CScnItemAnim* anim, ActParamStackNode* node);
extern "C" CActParamHitEffect* getLiveParamPtr(CActParamData* data);
