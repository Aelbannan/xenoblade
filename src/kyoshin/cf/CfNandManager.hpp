#pragma once


#include "kyoshin/menu/MenuSndApi.hpp"

#include <types.h>
#include "monolib/math/CVec3.hpp"
#include "monolib/work/CTTask.hpp"
#include "monolib/work/IWorkEvent.hpp"
#include "monolib/scn/IScnRender.hpp"
#include "kyoshin/cf/CfGameManagerData.hpp"  // H3 label-owner decl (lbl_eu_80663E14; lbl_eu_80663E24)
#include "kyoshin/cf/object/CfObject.hpp"
#include "kyoshin/cf/object/CActorParam.hpp"

class CEventFile;

// Retail exports the save-image presence test as a plain C function; this is
// its single owner declaration (defined in CfNandManager.cpp).
u32 NandImageLive();

// name-guess: pending NAND request result/callback pump. No retail name
// survived; the old numeric symbol was an address-derived placeholder, not a
// destructor (its 0x480-byte body is a direct call from NandFileEvent).
void NandDispatchPendingEvent(void* manager);

// C-linkage runtime imports
extern "C" long __ptmf_test(void* ptmf);


// Single event slot of the CfNandManager event ring (0x10 bytes).
struct CfNandEvent {
    u32 mWord;    // 0x0: payload word
    u32 mTag;     // 0x4: event tag
    void* mPayload; // 0x8: data buffer (copied to CfNandPendingEvent::mPayload by NandFlushEvts)
    u16 mType;    // 0xC (copied to CfNandPendingEvent::mType)
    u8  mSubtype; // 0xE (copied to CfNandPendingEvent::mSubtype; save-slot index in the file name)
    u8  mFlag;    // 0xF (copied to CfNandPendingEvent::mFlag)

    // Retail ring initialization leaves mTag untouched (offset 4 is never
    // stored by the ctor or the array-construction loop).
    CfNandEvent() : mWord(0), mPayload(0), mType(0), mSubtype(0), mFlag(0) {}

    // Full-field ctor: lets a call argument materialize directly into the
    // by-value parameter's invisible-reference slot.
    CfNandEvent(u32 w, u32 tag, void* payload, u16 type, u8 subtype, u8 flag)
        : mWord(w), mTag(tag), mPayload(payload), mType(type), mSubtype(subtype),
          mFlag(flag) {}
};

// Event queue embedded in CfNandManager at +0x60. Its destructor zeroes the head/tail counters (0x104/0x108 relative to
// this struct) before freeing the block. Entries are pushed through mRingBase
// at slot (mHead + mTail) % mSize (see NandQueueLoadCk / NandResetMode in
// CfNandManager.cpp). Counters are signed in retail (divw modulo).
struct CfNandEventQueue {
    CfNandEvent mFirst;     // 0x00 (+0x60): slot 0, constructed inline by the
                            // manager ctor
    CfNandEvent mRest[15];  // 0x10 (+0x70): slots 1..15, built by the
                            // array-construction loop
    CfNandEvent* mRingBase; // 0x100: ring base pointer
    s32 mHead;              // 0x104: head counter
    s32 mTail;              // 0x108: tail counter
    s32 mSize;              // 0x10C: ring size

    // Zero the ring counters. Inline: CfNandManager::~CfNandManager gets the
    // inlined null-checked shape (addic./beq) and the weak out-of-line copy is
    // retail's __dt__16CfNandEventQueueFv.
    ~CfNandEventQueue() {
        mTail = 0;
        mHead = 0;
    }
};

// Pending-event scratch copied out of the ring by NandFlushEvts and consumed
// by the pending-event result handler. Note that mPayload (offset 0x178)
// aliases the save-block pointer read by NandCheckSave / NandVerifyBlk.
struct CfNandPendingEvent {
    u32 mCb;      // 0x170: raw callback dispatched when nonzero
    u32 mTag;     // 0x174
    void* mPayload; // 0x178: data buffer of the pending event (save block / dir list)
    u16 mType;    // 0x17C (aliases CfNandManager::field_17C)
    u8  mSubtype; // 0x17E (aliases field_17E)
    u8  mFlag;    // 0x17F (aliases field_17F)
};


// Save block pointed to by CfNandManager+0x178 and validated by NandVerifyBlk:
// magic 'DMMY' placeholder word, version tag at +0xC (0x70001/0x70002), stored
// CRC16 at +0x1C, 0x9C80-byte payload at +0x20.
struct CfNandSaveBlock {
    u32 magic;        // 0x00: 0x444D4D59 ('DMMY') = empty slot
    u8 _pad04[8];
    u32 version;      // 0x0C: version tag (0x70001/0x70002, read by NandVerifyBlk)
    u8 _pad10[0xC];
    u32 crc;          // 0x1C: stored CRC16 compared against the payload CRC in NandVerifyBlk
    u8 data[0x9C80];  // 0x20: payload covered by the CRC
};

// Head of the full on-media save image validated by NandCheckSave (offsets
// shared by all three version tags): 12 independently CRC16'd regions, each
// checksum word sitting immediately before its region.
struct CfNandSaveHead {
    u32 magic;        // 0x00
    u8 _04[8];
    u32 version;     // 0x0C version tag
    u8 _10[0xC];
    u32 crc0;         // 0x1C
    u8 r1[0x9C80];    // 0x20
    u32 crc1;         // 0xA02C
    u8 r2[0x22C];     // 0xA030
    u32 crc2;         // 0xB25C
    u8 r3[0x6C28];    // 0xB260
    u32 crc3;         // 0x11EAC
    u8 r4[0xC];       // 0x11EB0
    u32 crc4;         // 0x11EDC
    u8 r5[0x34];      // 0x11EE0
    u32 crc5;         // 0x11F2C
    u8 r6[0x10];      // 0x11F30
    u32 crc6;         // 0x11F5C
};

// Version-0x70002 tail (base 0x11F60).
struct CfNandSaveTailOSC {
    u8 r7[0x12120];   // 0x11F60
    u32 crc7;         // 0x2408C
    u8 r8[0x10];      // 0x24090
    u32 crc8;         // 0x240BC
    u8 r9[0x10];      // 0x240C0
    u32 crc9;         // 0x240EC
    u8 r10[0x384];    // 0x240F0
    u32 crc10;        // 0x2449C
    u8 r11[0x234];    // 0x244A0
    u32 crc11;        // 0x248AC
    u8 r12[0x40];     // 0x248B0
};

// Version-0x70001 tail (base 0x11F60); same shape, larger region 7.
struct CfNandSaveTailCalc {
    u8 r7[0x157D0];   // 0x11F60
    u32 crc7;         // 0x2774C
    u8 r8[0x10];      // 0x27750
    u32 crc8;         // 0x2777C
    u8 r9[0x10];      // 0x27780
    u32 crc9;         // 0x277AC
    u8 r10[0x384];    // 0x277B0
    u32 crc10;        // 0x27B5C
    u8 r11[0x234];    // 0x27B60
    u32 crc11;        // 0x27F6C
    u8 r12[0x40];     // 0x27F70
};

namespace cf{
    // The vtable and RTTI are emitted by MWCC from the real base classes and
    // overrides below (retail's three subobject vtables live in one table).
    class CfNandManager : public CTTask<CfNandManager>, public IWorkEvent, public IScnRender{
    public:
        CfNandManager(void* arg);
        virtual ~CfNandManager();

        static CfNandManager* create(CProcess* parent, CScn* scene);

        //0x000-0x054 CTTask
        //0x054-0x058 IWorkEvent
        //0x058-0x05C IScnRender
        /* 0x5C */ u8* mImageBuf;          // heap save-image buffer (freed by Term)
        /* 0x60 */ CfNandEventQueue mEventQueue; // event queue + ring metadata
        /* 0x170 */ CfNandPendingEvent mPending;
        // NOTE: there is no separate save-block member: mPending.mPayload
        // (0x178) doubles as the CfNandSaveBlock pointer checked by
        // NandVerifyBlk / NandCheckSave.
        /* 0x17C-0x17F: no separate members - mPending.mType/mSubtype/mFlag
           live here (retail aliases). */
        /* 0x180 */ u32 mCheckResult;         // NANDCheckAsync answer word (CNand::check out-param; bit31 gates saves in NandFlushEvts)
        /* 0x184 */ u16 field_184;
        /* 0x186 */ u16 field_186;
        /* 0x188 */ void (CfNandManager::*mMoveHook)(); // 12-byte ptmf hook (dispatched by Move)

        // Move hook: while the queue is idle, retire the pending event and
        // flush the ring (installed into mMoveHook by the ctor).
        void NandFileEvent();

        // Push one 0x10-byte request onto the manager's event ring.
        // Returns false when the manager has not been created yet.
        int queueEvent(u32 word, u32 tag, void* payload, u16 type, u8 subtype, u8 flag) {
            if (this == 0) return 0;
            CfNandEvent* slot = &mEventQueue.mRingBase[
                (mEventQueue.mHead + mEventQueue.mTail) % mEventQueue.mSize];
            slot->mWord = word;
            slot->mTag = tag;
            slot->mPayload = payload;
            slot->mType = type;
            slot->mSubtype = subtype;
            slot->mFlag = flag;
            mEventQueue.mTail++;
            return 1;
        }


        virtual void Term();
        virtual void Move();
        virtual void Init();
        virtual bool OnFileEvent(CEventFile* event);
        virtual void cbRenderBefore(CScn* scene);
    }; //size = 0x194
} //namespace cf

// cf::CfNandManager singleton (set by the ctor; .sbss).
extern cf::CfNandManager* gpCfNandManager;

extern u8 gCfNandFileEventPending;
// u16 event-status word (.sbss) cleared by NandQueueReset, set by the ctor
// and by NandFileEvent's file-event handling.
extern u16 gNandEventStatus;
// NAND resource teardown globals (.sbss) cleared by NandTeardown.
extern u8* gpCfNandCaptureBuf;  // heap buffer freed via MemManager::deallocate

extern u8* gpCfNandCaptureBufTail;

extern u16 gCfNandCaptureState;   // u16 counter cleared on teardown

// D80 scene flag (.sbss; holds a CScn*). Retail-unmangled C helper defined in
// CfRes.cpp; declared here for the CfNandManager TU's teardown path.
class CScn;
CScn* CfRes_getScene();
// Global mode flag (.sbss); bit 0x200000 gates CfNandManager::Move's NAND pump.

// NAND teardown in-progress flag (.sbss u16) set around NandApplySave in the
// __dt__8023E448 teardown path (also polled by CSysWinScenarioLog).
extern u16 gNandTeardownFlag;
// Extra sbss words cleared by CfNandManager::~CfNandManager.
extern u8  gNandTeardownByte;
extern u16 gCfNandRestoredEventFlag;

extern u32 __ptmf_null[3];

// Party-snapshot fallback data (.bss, 3 words) for missing player slots
// (NandCopyParty) and the fallback float (.sbss).
extern f32 gmNandFloat54;

// 0x10-byte party snapshot entry {position + angle} filled by NandCopyParty.
struct CfNandPartyEntry {
    ml::CVec3 mPos; // 0x00
    f32 mAngle;     // 0x0C: scaled facing angle (CfObject_getScaledAngle)
};

// 12-byte info struct returned by the player vtable slot +0xAC.
struct CfNandPartyInfo {
    ml::CVec3 mPos; // 0x00
};

// 0x34-byte party snapshot (3 entries + CRC seed word) fed to OSCalcCRC16.
struct CfNandPartySnapshot {
    CfNandPartyEntry mEntry[3]; // 0x00..0x2F
    u32 mCrcSeed;               // 0x30: CRC seed word fed to OSCalcCRC16 by NandCopyParty
};

// --- imports used by the CfNandManager TU (declared here so the .cpp stays
// free of local extern "C" scaffolding) ---
#include "kyoshin/cf/CtrlRemoteApi.hpp"   // message-count lookup - (u32) form must match CUICfManager.hpp (10197)


extern f32 lbl_eu_806686E0;
// Scale-offset doubles used by the capture downsampler (NandDownsample).
extern double lbl_eu_806686E8;                  // offset added past threshold
extern double lbl_eu_806686F0;                 // offset added below threshold
extern double lbl_eu_806686F8;                 // scale numerator offset
extern double lbl_eu_80668700;                 // scale denominator / coord offset

// Inner descriptor written at +0x14 of the texture block built by
// NandTileDescr (height/width/format of the 0xa4x0x74 capture tile).
struct CfNandTexSub {
    u16 height;      // +0x00: 0x74
    u16 width;       // +0x02: 0xa4
    u32 format;      // +0x04: 4
    u32 offset;      // +0x08: 32-aligned payload offset
    u32 field20;
    u32 field24;
    u32 field28;
    u32 field2C;
    f32 field30;
    u8 field34[4];
};

// Descriptor block filled by NandTileDescr (0x38-byte header + payload).
struct CfNandTexBlock {
    u32 tag;         // 0x20AF30 resource tag
    u32 field04;     // 1
    u32 field08;     // 0xC
    u32 subOffset;   // offset of the sub-descriptor (runtime-computed)
    u32 field10;     // 0
    CfNandTexSub sub; // +0x14
};

// One 0x18-byte party record copied into save buffers.
struct CfNandRecord {
    u32 w[6];
};

// Source view over the large manager object NandSaveBuild reads party data
// from (progress words near +0xB260 and two records at +0xD1FC).
struct CfNandSaveSource {
    u8 _pad0[0xB260];
    u16 mProgressLo; // 0xB260: low halfword of the source progress word; its low byte is OR-merged into CfNandSaveBuf::mProgressByte by NandSaveBuild
    u16 mProgressHi; // 0xB262: high halfword of the source progress word; copied to CfNandSaveBuf::mProgressHi by NandSaveBuild
    u8 _pad4[0xD1FC - 0xB264];
    CfNandRecord mRecord[2];
};

// Save buffer laid out by NandSaveBuild (CRC16 covers the first 0x9C80 bytes).
struct CfNandSaveBuf {
    s16 mScenarioCounter; // 0x00: scenario counter
    u8 mDayOfMonth;       // 0x02: day of month
    u8 mHour;             // 0x03: hour
    u16 mDayOfYear;       // 0x04: day of year
    u16 mWeekday;         // 0x06: weekday + 1
    u8 mMonth;            // 0x08: month
    u8 mYear;             // 0x09: year
    u16 mFrameTimerLow;  // 0x0A: frame-timer bits 4..19 ((CfT_FrameTimerGet() >> 4) & 0xFFFF in NandSaveBuild)
    u16 mFrameTimerHigh; // 0x0C: frame-timer bits 20..25 ((CfT_FrameTimerGet() >> 20) & 0x3F)
    u16 mProgressHi;     // 0x0E: high halfword of the source progress word (CfNandSaveSource::mProgressHi in NandSaveBuild)
    u8 field10;
    u8 mProgressByte;    // 0x11: OR-merged low byte of CfNandSaveSource::mProgressLo (NandSaveBuild)
    u16 field12;
    CfNandRecord mRecord[2]; // 0x14
    char mName[0x20];        // 0x44: bdat string column
    u16 mCharId;             // 0x64: character id
    u8 mSlotId;              // 0x66: slot id
    u8 mMessageCount;        // 0x67: message count
    u8 _pad68[0x18];
    CfNandTexBlock tex;      // 0x80
};



// 0x80-stride per-player table whose entry address is written into pushed
// events by NandTitleFile (.data).
extern u8 sNandDirEntryBuffer[];

// --- imports used only by NandPackEntry ---
extern "C" void KizunagramPackChart(u8* dst, const u8* src);   // kizuna compaction


// Player-side view for NandPackEntry's placement bit: getPlayer(0)+0xC4 points
// at an object whose +0x4EC word bit30 becomes the per-entry flag byte.
struct CfNandSub4EC {
    u8 _pad[0x4EC];
    u32 mFlags; // +0x4EC flags word (CActParamAnimGame::field4EC); bit30 is read as the placement flag by NandPackEntry
};
struct CfNandPlayerC4 {
    u8 _pad[0xC4];
    CfNandSub4EC* mTarget0; // player+0xC4: CfObjectMove::mTarget[0] (see CfObjectMove.hpp); null-checked before the flag read in NandPackEntry
};

// Records copied whole between a live work entry and its save image. The
// 12-byte records sit at halfword offsets (+0x02/+0x0E) and at +0x1C.
struct CfNandEntryRec12 { u16 h[6]; };
struct CfNandEntryBlk028 { u32 w[48]; }; // +0x28..+0xE8
struct CfNandEntryBlk0E8 { u16 h[73]; }; // +0xE8..+0x17A

struct CfNandEntryHead {
    u16 f000;
    CfNandEntryRec12 f002;
    CfNandEntryRec12 f00E;
    u16 gap01A;
    CfNandEntryRec12 f01C;
}; // 0x28

// One 0x304-byte destination entry built by NandPackEntry.
struct CfNandWorkEntryDst {
    CfNandEntryHead head;
    CfNandEntryBlk028 blk028; // 0x28
    CfNandEntryBlk0E8 blk0E8; // 0xE8
    u16 gap17A;
    u32 f17C;
    f32 f180;
    f32 f184;
    f32 f188;
    f32 f18C;
    f32 f190;
    f32 f194;
    s16 f198;
    s16 f19A;
    s16 f19C;
    u16 gap19E;
    f32 f1A0;
    f32 f1A4;
    s16 f1A8;
    s16 f1AA;
    s16 f1AC;
    s16 f1AE;
    s16 f1B0;
    s16 f1B2;
    s16 f1B4;
    s16 f1B6;
    u8 f1B8;
    u8 gap1B9[3];
    f32 f1BC;
    f32 f1C0;
    f32 f1C4;
    f32 f1C8;
    f32 f1CC;
    u8 f1D0;
    u8 f1D1;
    u8 f1D2;
    u8 f1D3;
    u8 f1D4;
    u8 gap1D5[3];
    f32 f1D8;
    u32 f1DC;
    u32 f1E0;
    u32 f1E4;
    u32 f1E8;
    u32 f1EC;
    u32 f1F0;
    u8 kizuna[0xAC]; // 0x1F4: compact kizuna block (KizunagramPackChart)
    u32 f2A0;
    u32 f2A4;
    u32 f2A8;
    s16 f2AC;
    s16 f2AE;
    u32 f2B0;
    u8 f2B4;
    u8 gap2B5[3];
    f32 f2B8;
    f32 f2BC;
    u8 f2C0;
    u8 tail[0x40]; // zero-filled scratch region
    u8 gapEnd[3];
}; // 0x304

// One 0x3DD4-byte source entry read by NandPackEntry.
struct CfNandWorkEntrySrc {
    CfNandEntryHead head;
    CfNandEntryBlk028 blk028; // 0x28
    CfNandEntryBlk0E8 blk0E8; // 0xE8
    u16 gap17A;
    u32 subSlot; // 0x17C: vtable slot dispatched at +0x224 via CActorParam::CActorParam_getBattleParams()
    u8 gap180[0x15FC]; // 0x180..0x177B
    u32 f177C;
    u32 f1780;
    u32 f1784;
    u8 gap1788[0x44]; // 0x1788..0x17CB
    u32 f17CC;
    f32 f17D0;
    f32 f17D4;
    f32 f17D8;
    f32 f17DC;
    f32 f17E0;
    f32 f17E4;
    s16 f17E8;
    s16 f17EA;
    s16 f17EC;
    u16 gap17EE;
    f32 f17F0;
    f32 f17F4;
    s16 f17F8;
    s16 f17FA;
    s16 f17FC;
    s16 f17FE;
    s16 f1800;
    s16 f1802;
    s16 f1804;
    s16 f1806;
    u8 f1808;
    u8 gap1809[3];
    f32 f180C;
    f32 f1810;
    f32 f1814;
    f32 f1818;
    f32 f181C;
    u8 f1820;
    u8 f1821;
    u8 f1822;
    u8 f1823;
    u8 f1824;
    u8 gap1825[3];
    f32 f1828;
    u32 f182C;
    u32 f1830;
    u32 f1834;
    u32 f1838;
    u32 f183C;
    u32 f1840;
    u8 gap1844[0x1C90]; // 0x1844..0x34D3
    s16 f34D4;
    s16 f34D6;
    u32 f34D8;
    u8 f34DC;
    u8 gap34DD[3];
    f32 f34E0;
    f32 f34E4;
    u8 gap34E8[0x4C];
    u8 kizunaSrc[0x8A0]; // big kizuna block compacted into the destination
}; // 0x3DD4

// Whole destination buffer CRC16'd by NandPackEntry (0x6C28 bytes).
struct CfNandWorkBuf {
    u8 head[0x41F0]; // bulk-copied from the character blob
    CfNandWorkEntryDst entry[14];
};

// --- imports for the save-image builder (NandImageMake) ---
void initReloadInfoStruct(void* block);
void mineSnapshotActivePoints(u8* dst);             // MINE region builder
f32 getMasterVolume();                                // mangled __Fv in retail

// Retail symbol is CfGameManager's static member but returns its result in r3.
extern char* spItemBlock;                       // item blob (see CItem.hpp)
extern u16 gCfTCalendarDay;
extern u16 gCfTCalendarYear;
extern f32 gCfTPlayClockSeconds;                         // progress-area float default

// Descriptor block preceding each CRC'd region of the save image.
struct CfNandSaveTagBlock {
    u32 tag;     // four-character region tag
    u32 length;  // region length
    u32 headerSize; // always 0x10 (the tag-block size; the region data follows the block)
    u32 crc;     // CRC16 of the following region
};

// 0x0C progress area at image +0x11EB0.
struct CfNandProgressArea {
    u32 frameTimer; // frame-timer word (CfT_FrameTimerGet/Set)
    f32 f04;
    u16 f08;
    u16 f0A;
};

// 0x10 weather block at image +0x24090 (+0xE carries the message id).
struct CfNandWthrBlock {
    u8 _pad0[0xE];
    u16 f0E;
};

// 0x10 sound/mix area at image +0x240C0 (three floats from audio queries).
struct CfNandSndArea {
    f32 f00;
    f32 f04;
    f32 f08;
    u32 f0C;
};

// Camera settings block at image +0x11F30 (filler writes through +0xC).
struct CfNandCamBlock {
    ml::CVec3 mRelativePos;  // 0x00 follow-camera relative position
    f32 f0C;                 // 0x0C follow distance
};

// Container whose +0x04 roots the circular name-directory chain.
struct CfNandNameNode;
struct CfNandNameRoot {
    u8 _pad0[4];
    CfNandNameNode* mNext;
    // reslist-like registry embedded before the slot table
    u32 mStartNodeNext;      // 0x08
    u32 mStartNodePrev;      // 0x0C
    u32 mStartItem00;        // 0x10
    u32 mStartItem04;        // 0x14
    u32 mStartItem08;        // 0x18
    u32 mList;               // 0x1C
    s32 mCapacity;           // 0x20
    u32 mFlags;              // 0x24
    u32 mReserved;           // 0x28
    CfNandNameNode* slots;  // 0x2C
    s32 slotCount;          // 0x30
};

// One compacted 0x1C-byte directory entry in the save image.
struct __attribute__((packed)) CfNandSaveNameEntry {
    u32 f04; // copied first, then cleared (retail keeps both stores)
    u32 f08;
    u32 f0C;
    u32 f10;
    f32 f14;
    u32 f18;
    u16 f1C;
    u8 f1E;
    u8 f1F;
}; // 0x1C

// Node of the circular save-name directory chain rooted by getReslistC48; the
// payload after the links is saved as-is (minus its +0x00 word).
struct CfNandNameNode {
    CfNandNameNode* mNext;    // 0x00
    CfNandNameNode* mPrev;    // 0x04
    CfNandSaveNameEntry data; // 0x08
}; // 0x24

struct CfNandSaveNameTable {
    s32 count; // live entry counter (kept at table+0)
    CfNandSaveNameEntry entries[20];
}; // 0x234

// Full on-media save image assembled by NandImageMake (0x248F0 bytes,
// version tag 0x70002): header, tagged CRC regions, and tails.
struct CfNandSaveImage {
    u32 magic;                    // 0x00: 'USRD'
    u32 totalSize;                // 0x04: 0x248F0
    u32 headerSize;               // 0x08: 0x10, the file-header size preceding the first tag block
    u32 version;                  // 0x0C: 0x70002
    CfNandSaveTagBlock slotTag;   // 0x10
    CfNandSaveBuf slot;           // 0x20: save-slot payload built by NandSaveBuild
    u8 slotPad[0x9BE8];           // pad the slot out to +0x9CC0
    u8 pad9CC0[0x360];            // -> 0xA020
    CfNandSaveTagBlock flagTag;   // 0xA020
    u8 flagData[0x1220];          // 0xA030
    CfNandSaveTagBlock gameTag;   // 0xB250
    CfNandWorkBuf work;           // 0xB260
    u8 pad11E88[0x18];            // -> 0x11EA0
    CfNandSaveTagBlock timeTag;   // 0x11EA0
    CfNandProgressArea progress;  // 0x11EB0
    u8 pad11EBC[0x14];            // -> 0x11ED0
    CfNandSaveTagBlock partyTag;  // 0x11ED0
    CfNandPartySnapshot snapshot; // 0x11EE0
    u8 pad11F14[0xC];             // -> 0x11F20
    CfNandSaveTagBlock camTag;    // 0x11F20
    CfNandCamBlock camBlock;      // 0x11F30
    u8 pad11F40[0x10];            // -> 0x11F50
    CfNandSaveTagBlock itemTag;   // 0x11F50
    u8 itemBlob[0x12120];         // 0x11F60
    CfNandSaveTagBlock wthrTag;   // 0x24080
    CfNandWthrBlock wthrBlock;    // 0x24090
    u8 pad240A0[0x10];            // -> 0x240B0
    CfNandSaveTagBlock sndTag;    // 0x240B0
    CfNandSndArea sndArea;        // 0x240C0
    u8 pad240D0[0x10];            // -> 0x240E0
    CfNandSaveTagBlock mineTag;   // 0x240E0
    u8 mineRegion[0x384];         // 0x240F0
    u8 pad24474[0x1C];            // -> 0x24490
    CfNandSaveTagBlock tboxTag;   // 0x24490
    CfNandSaveNameTable names;    // 0x244A0
    u8 pad246D4[0x1CC];           // -> 0x248A0
    CfNandSaveTagBlock optdTag;   // 0x248A0
    u8 optdBlob[0x40];            // 0x248B0
}; // 0x248F0

// Party snapshot / save-queue probes (CfNandManager.cpp).
CfNandPartySnapshot* NandPartySnap();
int NandQueueBusy();
// NAND save teardown under its retail flat name (CfNandManager.cpp).
extern "C" int __dt__8023E448();
