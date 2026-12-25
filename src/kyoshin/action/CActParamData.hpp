#pragma once

#include <types.h>
#include "monolib/util/CFlag.hpp"

class CScnItemAnim;
class IActParamEvent; // kyoshin/cf/IActParamEvent.hpp: receiver held at CActParamData+0x24
class CActParamAnim;  // kyoshin/action/CActParamAnim.hpp: owner of the embedded block

// External data referenced by sub-object pointers at +0x74.
// Both getShortValue_A and getShortValue_B read from this.
struct CActParamDataRef {
    u8 _pad_00[0x08];  // 0x00-0x07
    s16 mShort08;       // 0x08: read in getShortValue_A
    s16 mShort0A;       // 0x0A: read in getShortValue_B
    s16 mShort0C;       // 0x0C: returned by getParamSelS16
};

// Entry referenced by CActParamData::mEntry18: floats read by getParamFloat08 / getParamFloat0C.
struct CActParamDataEntry {
    u8 _pad_00[0x08];   // 0x00-0x07
    float mFloat08;     // 0x08
    float mFloat0C;     // 0x0C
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

// Record-chain walker driven through the handler table sActParamTbl1.
struct ActParamT1Rec {
    u16 mOffset0;                  // stride to the next record
    u16 mType2;                    // handler-table index while > 1
    u16 mIndex04;                  // value logged by CActParamData::logRecord
    u16 mField06;
};

// Parameter record (type 0): head of a sub-object's record walk (mRec14)
// and the entry held by the CActParamData::mSlots30 slot table. Records of a
// stream follow each other at their own mOffset0 stride; type 1 ends it.
// A plain struct with the head as its first member, not derived from it: only then does the
// compiler treat reads through a `const CActParamRec*` parameter as independent of stores, as
// retail does in evalParamRecord and initParamBlock.
struct CActParamRec {
    ActParamT1Rec mHead;           // 0x00
    u32 mId08;                     // 0x08: param id: slot index; nonzero also overrides the sub-object's model id
    u32 mFlags0C;                  // 0x0C: flag word (bit10 selects sub-object B, bit11 keeps it)
    u32 mAnimIdx10;                // 0x10: anim index resolved from mName14 (-1 = unlinked)
    char mName14[4];               // 0x14: record title (NUL-terminated, may run past 4)
};

// Parameter sub-object (0x80 bytes); CActParamData embeds two at +0x260 / +0x2E0.
struct CActParamDataSub {
    CFlag32 mField00;          // 0x00: action flags
    CFlag32 mField04;          // 0x04: flags of the previous record
    u32    mField08;           // 0x08
    u32    mField0C;           // 0x0C
    u32    mField10;           // 0x10
    const CActParamRec* mRec14;     // 0x14: current parameter record
    const CActParamRec* mPrevRec18; // 0x18: previous record (initParamBlock)
    u32    mField1C;           // 0x1C
    u32    mField20;           // 0x20
    float  mFloat24;         // 0x24
    float  mFloat28;         // 0x28
    float  mFloat2C;         // 0x2C
    u8     mByte30;             // 0x30
    s8     mByte31;             // 0x31
    u8     _pad32[2];              // 0x32
    CScnItemAnim* mAnim34;     // 0x34 anim whose record was last evaluated
    char*  mStr38;           // 0x38: record name (shifted into mStr3C)
    char*  mStr3C;           // 0x3C
    float  mFloat40;         // 0x40
    float  mFloat44;         // 0x44
    const CActParamDataRef* mRef48; // 0x48: ref record (getParamSelS16)
    u32    mField4C;           // 0x4C
    float  mFloat50;         // 0x50
    float  mFloat54;         // 0x54
    s32    mField58;           // 0x58: streak counter (signed: retail compares with cmpwi)
    u32    mField5C;           // 0x5C
    u32    mField60;           // 0x60
    u8     mByte64;             // 0x64
    u8     _pad65[3];              // 0x65
    float  mFloat68;         // 0x68
    const CActParamRec* mSavedRec6C; // 0x6C: mRec14 shadow (saveParamShadow)
    float  mFloat70;         // 0x70
    CActParamDataRef* mRef74;  // 0x74: ref entry (getParamRefS16A/B)
    CActParamHitEffect* mPtr78; // 0x78
    s16    mShort7C;           // 0x7C
};

struct ActParamSrc5;
struct ActParamT1Rec;
struct ActParamStackNode;
struct ActParamStrRec;
class CActParamData {
public:
    static void buildVTable();
    static void initParamStatics();
    CActParamData();
    virtual ~CActParamData();
    CActParamHitEffect* getLiveParamPtr();

    // +0x00: vtable
    CActParamAnim* mOwner;          // 0x04: owning anim (frame step at CActParamAnim::mPlaySpeed)
    ActParamStrRec* mRecs08;        // 0x08: first record of the head node
    ActParamStackNode* mNode0C;     // 0x0C: linked node chain head
    CActParamAnim* mObj10;          // 0x10: callback anim (vt+0x1C/0x80/0xC4)
    float mFloat14;                 // 0x14
    CActParamDataEntry* mEntry18;   // 0x18: optional entry record (float getters)
    s32 mField1C;                   // 0x1C: anim slot (-1 = none; CActParamAnim switchSubAnim)
    s32 mField20;                   // 0x20: anim slot (-1 = none; CActParamAnim dispatchAnimSlot)
    IActParamEvent* mEvent;         // 0x24: event receiver (owner's CfObjectImpl)
    u8 mBytes28[1];                 // 0x28: inline byte list, capacity 1 (appendParamByte)
    s32 mCount2C;                   // 0x2C: entries used in mBytes28
    CActParamRec* mSlots30[0x68];   // 0x30-0x1CF: param slot table (slot id -> record)
    CScnItemAnim* mKeys1D0[8];      // 0x1D0: anim per pushed stream (pushParamNode)
    ActParamStackNode* mNodes1F0[8]; // 0x1F0: node per key
    s32 mCount210;                  // 0x210: number of pushed entries
    u8 mByte214;                    // 0x214
    u8 _pad215;                     // 0x215
    u8 mByte216;                    // 0x216 (0x217 is alignment padding)
    u16 mShorts218[32];             // 0x218-0x257: reset to 0xFFFF by resetParamShorts
    s32 mField258;                  // 0x258: next mShorts218 entry (wraps at 32)
    u8* mField25C;                  // 0x25C: eff request record (NULL = none)
    CActParamDataSub mSubA;         // 0x260: sub-object A
    CActParamDataSub mSubB;         // 0x2E0: sub-object B (reset block walked by resetParamSubB)

    CActParamDataSub* getResetBlock2E0() { return &mSubB; }
    s32 getByteCount() const { return mCount2C; }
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
    const char* getSubObjPlus14();     // current B record title (+0x14) or NULL
    void flushParamPair(u32 sel);
    void resetParamShorts();
    u32 evalParamBySlot(int* out, u32 paramIdx, u8 initFlag, u32 gate);
    int checkParamBlks();
    void walkParamRecords(CActParamDataSub* member);
    void walkParamBlkB();
    void walkParamType9();
    // Opens a parameter record into one of the two sub-objects: resets its
    // per-record state, runs the record handlers and tags the anim owning the
    // record. Returns the record's anim index.
    int initParamBlock(CActParamDataSub* dst, const CActParamRec* src);
    // Evaluates a parameter record given by address.
    int evalParamChain(int* out, const CActParamRec* rec, u8 initFlag, u32 gate);
    // Anim whose stream node contains the record (NULL = none).
    inline CScnItemAnim* findRecAnim(const CActParamRec* rec) const;
    // Appends a record to the ring of recently fired records.
    inline void logRecord(const ActParamT1Rec* rec);
    // Last type-0 record of the chain at `list` before the name record `name`.
    inline ActParamStrRec* findNameRec(ActParamStrRec* rec, const char* name);
    int evalParamTiming(CActParamDataSub* member, const ActParamSrc5* rec, int gate);
    void clearParamShadow();
    void saveParamShadow();
    int hasParamSubObjB();
    void clearParamTags();
    int getParamSelS16(int sel);
    float getParamFloatByName(int sel);
    // Flag-word bit tests on sub-object A (+0x260), called by CActParamAnim's
    // steerAnimHead / stepAnimFrame.
    bool testAnimBit3() { bool on = mSubA.mField00.test(0x8); return on; }
    bool testAnimBit4() { bool on = mSubA.mField00.test(0x10); return on; }
    bool testAnimBit5() { return mSubA.mField00.test(0x20); }
    // Takes a key and its stream out of the parallel arrays.
    void removeKey(CScnItemAnim* key) {
        for (int i = 0; i < mCount210; i++) {
            if (mKeys1D0[i] == key) {
                for (; i < mCount210 - 1; i++) {
                    mKeys1D0[i] = mKeys1D0[i + 1];
                    mNodes1F0[i] = mNodes1F0[i + 1];
                }
                mCount210--;
                break;
            }
        }
    }
    // The animation the current record plays on.
    CScnItemAnim* getAnim() const { return mSubA.mAnim34; }
    bool testAnimBit13() { return mSubA.mField00.test(0x2000); }
    int takeAnimBit18() {
        int result = mSubA.mField00.bit(18);
        mSubA.mField00.reset(0x40000);
        return result;
    }
    bool testAnimBit16() { return mSubA.mField00.test(0x10000); }
    // Full reset; optionally registers the first anim/stream pair.
    void initActParamData(CActParamAnim* entry, CActParamAnim* obj, CScnItemAnim* anim, ActParamStackNode* node);
    int evalParamRecord(const CActParamRec* data, int sel, u32 gate);
    void updateParamFloats(float arg1, float arg2);
    int walkParamContext(CActParamDataSub* ctx);
    int lookupParamByKey(CScnItemAnim* key);
    void pushParamNode(CScnItemAnim* anim, ActParamStackNode* node);
    // Register a stream's record chain into the slot table; returns 0.
    int registerParamSlots(CScnItemAnim* anim, ActParamStackNode* node);
    void unlinkParamRecs(CScnItemAnim* anim, ActParamStackNode* node);
    void linkParamSlots(ActParamStackNode* node);
    int linkParamNameRec(ActParamStrRec* list, ActParamStrRec* rec);
    int copyParamNameRec(ActParamStrRec* dst, ActParamStrRec* src);
};

// Handler-table record payloads (sActParamTbl1): every handler is called as
// (flags, host, sub-object, record); these name the record field it reads.
struct CActParamFloatSrc08 { u8 _pad00[0x08]; float mFloat08; };
struct CActParamWordSrc20 { u8 _pad00[0x20]; u32 mWord20; };
struct CActParamWordSrc08 { u8 _pad00[0x08]; u32 mWord08; };
struct CActParamByteSrc08 { u8 _pad00[0x08]; u8 mByte08; };
struct CActParamCopySrc080C {
    u8 _pad00[0x08];
    float mFloat08;       // 0x08
    u8 mByte0C;           // 0x0C
};

// Flag-gated record handlers: when bit 2 of `flags` is set, store the record
// (or one of its fields) into the host / sub-object; always return 0.
int setParamWord25C(u32 flags, CActParamData* host, CActParamDataSub* sub, u8* rec);
int setParamWord18(u32 flags, CActParamData* host, CActParamDataSub* sub, CActParamDataEntry* rec);
int setParamWord74(u32 flags, CActParamData* host, CActParamDataSub* sub, CActParamDataRef* rec);
int setParamWord78(u32 flags, CActParamData* host, CActParamDataSub* sub, CActParamHitEffect* rec);
int setParamWord48(u32 flags, CActParamData* host, CActParamDataSub* sub, const CActParamDataRef* rec);
int copyParamFlt14(u32 flags, CActParamData* host, CActParamDataSub* sub, const CActParamFloatSrc08* src);
int copyParamFlt24(u32 flags, CActParamData* host, CActParamDataSub* sub, const CActParamFloatSrc08* src);
int copyWord20Src(u32 flags, CActParamData* host, CActParamDataSub* sub, const CActParamWordSrc20* src);
int copyWord08To20(u32 flags, CActParamData* host, CActParamDataSub* sub, const CActParamWordSrc08* src);
int copyByteTo4C(u32 flags, CActParamData* host, CActParamDataSub* sub, const CActParamByteSrc08* src);
int copyFltByte28(u32 flags, CActParamData* host, CActParamDataSub* sub, const CActParamCopySrc080C* src);
int copyS16To7C(u32 flags, CActParamData* host, CActParamDataSub* sub, const CActParamDataRef* src);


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


// setAnimGate is CActParamAnim::setAnimGate (CActParamAnim.hpp).

// hasParamSubObjB / saveParamShadow are now CActParamData members above.
// (line-neutral placeholder)
// sActParamTbl19 thunks onto CActParamAnim vt+0xBC / vt+0xC0, guarded by the
// global table's entry counts.
int findParamEntry(CActParamAnim* obj, u32 param, u32 index);

// Name-tagged record chain walked by linkParamNameRec / copyParamNameRec.
struct ActParamStrRec : ActParamT1Rec {    // mType2 0x02: 0=end, 1=stop, 2=named, 6/0x29=indexed
    char mName08[4];               // 0x08: NUL-terminated name (may run past 4)
    char mName0C[4];               // 0x0C: secondary name
    u8 _pad10[0x20 - 0x10];
    union {                        // 0x20: type-6 records: index, or the
        u32 mField20;              //       linked record once copied
        ActParamStrRec* mLink20;
    };
    union {                        // 0x24: type-0x29 records: index, or the
        u32 mField24;              //       linked record once copied
        ActParamStrRec* mLink24;
    };
};
int findParamWide(CActParamAnim* obj, u32 param, u32 index);
bool hasParamByteVal(CActParamData* host, u8 value);
int bindParamNode(u32 flags, CActParamData* host, CActParamDataSub* sub, const CActParamWordSrc08* src);
int appendParamByte(u32 flags, CActParamData* host, CActParamDataSub* sub, const CActParamByteSrc08* src);

// ---- dispatchParamTable ----
// Range-gated table records: when sub->mFloat54 lies in the halfword window
// (0 = open bound), dispatch sActParamTbl19[(u16)packed - 0x2A].
struct ActParamT19ArgC : ActParamT1Rec {
    u32 mField08;                  // packed lo/hi halfwords
    u8 _pad0C[0x24 - 0x0C];
    u32 mField24;
    u16 mShort28;
    u16 mShort2A;
};
struct ActParamT19ArgD : ActParamT1Rec {
    u32 mWord08;                   // packed lo/hi halfwords
    u32 mField0C;
    u16 mShort10;
    u16 mShort12;
};
typedef int (*ActParamTbl19Fn)(CActParamAnim*, u32, u32);
// name-guess: retail .bss 0x198 table written by CActParamData::initParamStatics
extern ActParamTbl19Fn sActParamTbl19[0x66];
// Handlers referenced by the dispatch tables but not yet decompiled.
int actParamZero0(CActParamAnim*, u32, u32);
int actParamZero1(u32, CActParamData*, CActParamDataSub*, const ActParamT1Rec*);
int actParamZero2(u32, CActParamData*, CActParamDataSub*, const ActParamT1Rec*);
int actParamZero3(u32, CActParamData*, CActParamDataSub*, const ActParamT1Rec*);
// vtable-thunk handlers referenced by sActParamTbl19 but not yet decompiled.
int actStartIfAction03(CActParamAnim*, u32);
int actStartIfAction04(CActParamAnim*, u32);
int actStartIfAction05(CActParamAnim*, u32);
int actStartIfAction07(CActParamAnim*, u32);
int actStartIfAction08(CActParamAnim*, u32);
int actStartIfAction09(CActParamAnim*, u32);
int actStartIfAction10(CActParamAnim*, u32);
int actStartIfAction11(CActParamAnim*, u32);
int actStartIfAction12(CActParamAnim*, u32);
int actStartIfAction13(CActParamAnim*, u32);
int actStartIfAction14(CActParamAnim*, u32);
int actStartIfAction15(CActParamAnim*, u32);
int actStartIfAction16(CActParamAnim*, u32);
int actStartIfAction17(CActParamAnim*, u32);
int actStartIfAction19(CActParamAnim*, u32);
int actStartIfAction20(CActParamAnim*, u32);
int actStartIfAction21(CActParamAnim*, u32);
int actStartIfAction22(CActParamAnim*, u32);
int actStartIfAction23(CActParamAnim*, u32);
int actStartIfAction24(CActParamAnim*, u32);
int actStartIfAction25(CActParamAnim*, u32);
int actStartIfAction26(CActParamAnim*, u32);
int actStartIfAction27(CActParamAnim*, u32);
int actStartIfAction28(CActParamAnim*, u32);
int actStartIfAction29(CActParamAnim*, u32);
int actStartIfAction31(CActParamAnim*, u32);
int dispatchParamTable(u32 flags, CActParamData* host, CActParamDataSub* sub, ActParamT19ArgC* c);

// ---- getParamFloatByName ----
// (now CActParamData::getParamFloatByName member above)

// ---- evalParamBase ----
// Timed event record: fires when the frame window passes mShort08 (0 = the
// owner's attached-anim rate instead).
struct ActParamSrc5 : ActParamT1Rec {
    u16 mShort08;                  // 0x08: event frame
    union {
        u16 mShort0A;              // 0x0A: second event frame (evalParamTiming)
        struct {
            u8 mByte0A;            // 0x0A: callback arguments
            u8 mByte0B;            // 0x0B
        };
    };
    union {
        u32 mWord0C;               // 0x0C: mask applied to vals+0x00 on fire
        char mName0C[4];           // 0x0C: node name (evalParamTimed; may run past 4)
    };
};
int evalParamBase(u32 flags, CActParamData* host, CActParamDataSub* vals, ActParamSrc5* src);

// mca stream node: one per pushed anim (CActParamData::mNodes1F0), linked
// through mPrev08/mNext0C from CActParamData::mNode0C. Its record stream
// starts inline at +0x20; [this, this + mSize04) is the node's extent, used
// to find the node owning a record.
struct ActParamStackNode {
    u8 _pad00[0x04];
    u32 mSize04;                   // 0x04: byte extent of the node
    ActParamStackNode* mPrev08;    // 0x08
    ActParamStackNode* mNext0C;    // 0x0C: next link
    u32 mMode10;                   // 0x10: registration mode (3 enables registerParamSlots)
    u32 mCount14;                  // 0x14: registration count (<=1 enables splicing)
    ActParamStackNode* mSelf18;    // 0x18: back self-pointer when registered
    u8 _pad1C[4];
    union {                        // 0x20: first record of the inline stream
        CActParamRec mRec20;
        ActParamStrRec mStrRec20;
    };
};
// getParamFloat08 / getParamFloat0C / resetParamSubB are CActParamData members
// (declared in the class above); the flat C-linkage views were retired when the
// retail placeholder symbols were renamed to the member manglings.
// resetParamShorts is now CActParamData::resetParamShorts member above.

// ---- evalParamCb0C / evalParamCb14 / evalParamByte / evalParamFloat ----
// Variants of evalParamBase differing only in the IActParamEvent slot fired
// at the end (vt+0x0C/0x10/0x14/0x18/0x1C/0x20/0x28 on host->mCb24).
// Import from kyoshin/action/CActParamAnim (asm-side): per-entry tick getter.

// evalParamTimed: like evalParamCb18 but gated on vals+0x14 and firing invokes
// the cb object held at obj04+0x3a0 (vt+0x28) with the time word pointer.
int evalParamTimed(u32 flags, CActParamData* host, CActParamDataSub* vals,
                  ActParamSrc5* src);
// evalParamCb18: like evalParamBase but the range test clears the fire flag
// instead of setting it, and firing invokes the cb object's vt+0x18.
int evalParamCb18(u32 flags, CActParamData* host, CActParamDataSub* vals, ActParamSrc5* src);

// applyParamMask: like evalParamCb18 but firing applies src+0x0C as a set/clear
// mask on vals+0x00 (selected by the byte at src+0x0A) instead of a callback.
int applyParamMask(u32 flags, CActParamData* host, CActParamDataSub* vals, ActParamSrc5* src);

// evalParamCb0C: like evalParamBase but
int evalParamCb14(u32 flags, CActParamData* host, CActParamDataSub* vals, ActParamSrc5* src);
int evalParamByte(u32 flags, CActParamData* host, CActParamDataSub* vals, ActParamSrc5* src);
int evalParamFloat(u32 flags, CActParamData* host, CActParamDataSub* vals, ActParamSrc5* src);

// ---- walkParamRecords walker ----
// Anim-side state queries used by evalParamTiming are CActParamAnim members
// (checkAnimDist / callAttachFn).

// walkParamRecords / walkParamBlkB / evalParamTiming are now CActParamData members above.
// (line-neutral)
// (line-neutral)
// (line-neutral)
// (line-neutral)
// ---- initParamBlock ----
typedef int (*ActParamTbl1Fn)(u32, CActParamData*, CActParamDataSub*, const ActParamT1Rec*);
// name-guess: retail .bss 0xA8 table written by CActParamData::initParamStatics
extern ActParamTbl1Fn sActParamTbl1[0x2A];
