#pragma once

#include "kyoshin/menu/MenuSnd.hpp"

#include <types.h>
#include "monolib/math/CVec3.hpp"
#include "monolib/util/fixed_ring.hpp"
#include "kyoshin/cf/object/TBoxInfo.hpp"
#include "kyoshin/cf/CfWeather.hpp"
#include "kyoshin/cf/CfMapMineManager.hpp"
#include "monolib/work/CTTask.hpp"
#include "monolib/work/IWorkEvent.hpp"
#include "monolib/scn/IScnRender.hpp"
#include "kyoshin/cf/CfGameManagerData.hpp"
#include "kyoshin/cf/object/CfObject.hpp"
#include "kyoshin/cf/object/CActorParam.hpp"
#include "kyoshin/cf/CtrlObjectParam.hpp"
#include "kyoshin/CPcKizunagram.hpp"

class CEventFile;


// name-guess: works the requests off and calls their functions (called by NandFileEvent).
namespace cf { class CfNandManager; }
struct CfNandSaveImage;

// Called when a request is done. Most callbacks use two or three of the arguments.
typedef void (*CfNandCallback)(u32 type, u32 slot, u32 ok, s32 result, void* payload);

// Single event slot of the CfNandManager event ring (0x10 bytes).
struct CfNandEvent {
    CfNandCallback mCb; // 0x0: 0 when none
    s32 mTag;       // 0x4: byte size, or the retry count of a type-32 delay
    void* mPayload; // 0x8: data buffer (save block / dir list)
    u16 mType;    // 0xC
    u8  mSubtype; // 0xE: save-slot index in the file name
    u8  mFlag;    // 0xF

    // mTag is not initialised.
    CfNandEvent() : mCb(0), mPayload(0), mType(0), mSubtype(0), mFlag(0) {}
};

// Descriptor block preceding each CRC'd region of the save image.
struct CfNandSaveTagBlock {
    u32 tag;     // four-character region tag
    u32 length;  // region length
    u32 headerSize; // always 0x10 (the tag-block size; the region data follows the block)
    u32 crc;     // CRC16 of the following region
};

struct CfNandTexSub {
    u16 height;      // +0x00: 0x74
    u16 width;       // +0x02: 0xa4
    u32 format;      // +0x04: 4
    u32 offset;      // +0x08: 32-aligned payload offset
    u32 wrapS;
    u32 wrapT;
    u32 minFilter;
    u32 magFilter;
    f32 LODBias;
    u8 lodBytes[4];  // edgeLODEnable, minLOD, maxLOD, unpacked
};

// Descriptor block filled by NandTileDescr (0x38-byte header + payload).
struct CfNandTexBlock {
    u32 tag;         // 0x20AF30 resource tag
    u32 numDescriptors;     // 1
    u32 descriptorOffset;     // 0xC
    u32 headerOffset;   // offset of the sub-descriptor (runtime-computed)
    u32 clutOffset;     // 0
    CfNandTexSub sub; // +0x14
};

// Save slot laid out by CfNandSaveImage::build (0x9C80 bytes, CRC16 over all of it).
struct CfNandSaveBuf {
    s16 mScenarioCounter; // 0x00: scenario counter
    u8 mMinute;           // 0x02
    u8 mSecond;           // 0x03
    u16 mYear;            // 0x04
    u16 mMonth;           // 0x06: 1..12
    u8 mHour;             // 0x08
    u8 mDayOfMonth;       // 0x09
    u16 mPlayHours;       // 0x0A: play-clock bits 12 and up
    u16 mPlayMinutes;     // 0x0C: play-clock bits 6..11
    u16 mMapId;     // 0x0E
    u8 field10 : 8;
    u8 mAreaId : 8; // 0x11
    u16 field12;
    cf::CtrlObjectParamPartyIds mParty; // 0x14
    char mName[0x20];        // 0x44: bdat string column
    u16 mLevel;              // 0x64: level of the first party member
    u8 mIsEventSave;         // 0x66: name-guess, saved while an event runs; shown with a text of its own instead of the map
    u8 mGameClear;           // 0x67: FLAG_GAME_CLEAR
    u8 _pad68[0x18];
    CfNandTexBlock tex;      // 0x80
    u8 mTexData[0x9BC8];     // 0xB8: thumbnail texels, starting at the next 0x20 boundary
};

// Front part of a save file, read alone for the list of the slots: the first fields of CfNandSaveImage.
struct CfNandSaveBlock {
    u32 magic;                  // 0x00: 'DMMY' = empty slot
    u32 totalSize;              // 0x04
    u32 headerSize;             // 0x08
    u32 version;                // 0x0C: 0x70001 or 0x70002
    CfNandSaveTagBlock slotTag; // 0x10
    CfNandSaveBuf slot;         // 0x20: covered by the CRC
};

namespace cf{
    class CfNandManager : public CTTask<CfNandManager>, public IWorkEvent, public IScnRender{
    public:
        CfNandManager(CScn* scene);
        virtual ~CfNandManager();

        static CfNandManager* create(CProcess* parent, CScn* scene);

        //0x000-0x054 CTTask
        //0x054-0x058 IWorkEvent
        //0x058-0x05C IScnRender
        /* 0x5C */ CfNandSaveImage* mImageBuf;          // heap save-image buffer (freed by Term)
        /* 0x60 */ mtl::fixed_ring<CfNandEvent, 16> mEventQueue;
        /* 0x170 */ CfNandEvent mPending; // request in flight
        // NOTE: there is no separate save-block member: mPending.mPayload
        // (0x178) doubles as the CfNandSaveBlock pointer checked by
        // CfNandManager::verifyBlock / NandCheckSave.
        /* 0x17C-0x17F: no separate members - mPending.mType/mSubtype/mFlag
           live here (retail aliases). */
        // NANDCheckAsync answer word (CNand::check out-param; bit31 gates saves in CfNandManager::flushEvents)
        /* 0x180 */ u32 mCheckResult;
        /* 0x184 */ u16 mUsedSlotCount;       // name-guess: save slots that are not empty
        /* 0x186 */ u16 field_186;
        /* 0x188 */ void (CfNandManager::*mMoveHook)(); // 12-byte ptmf hook (dispatched by Move)

        // Move hook: while the queue is idle, retire the pending event and
        // flush the ring (installed into mMoveHook by the ctor).
        void NandFileEvent();

        void clearPending() {
            mPending.mType = 0;
            mPending.mPayload = 0;
            mPending.mFlag = 0;
        }

        CfNandSaveImage* getImageBuf() const {
            CfNandSaveImage* buf = mImageBuf;
            if (buf != 0) {
                return buf;
            }
            return 0;
        }

        CfNandSaveImage* allocImageBuf() {
            if (mImageBuf == 0) {
                mImageBuf = static_cast<CfNandSaveImage*>(
                    ::operator new(0x40000, mtl::MemManager::getHandleMEM2(), 0x40));
            }
            return getImageBuf();
        }

        int makeDummyImage();
        int makeEmptyImage();

        // NANDCheck answer: no limit exceeded (also when there is no manager).
        static bool isCheckOk();

        // Push one 0x10-byte request onto the manager's event ring.
        // Returns false when the manager has not been created yet.
        int queueEvent(CfNandCallback cb, u32 tag, void* payload, u16 type, u8 subtype, u8 flag) {
            if (this == 0) return 0;
            CfNandEvent event;
            event.mCb = cb;
            event.mType = type;
            event.mSubtype = subtype;
            event.mTag = tag;
            event.mPayload = payload;
            event.mFlag = flag;
            mEventQueue.push_back(event);
            return 1;
        }

        virtual void Term();
        virtual void Move();
        virtual void Init();
        virtual bool OnFileEvent(CEventFile* event);
        virtual void cbRenderBefore(CScn* scene);

        static int isQueueBusy();
        static int applyPendingImage();
        // The pending-event handler consumes one dispatched NAND request: it applies
        // the per-type result, resolves the callback arguments and finally invokes
        // the queued completion callback. The flush pump prepends the request to the
        // ring before calling it.
        void verifyBlock(u16 type, u8* ok, s32* result);
        void dispatchPendingEvent();
        void resolveOp(u32 type, u8* ok, s32* result);
        void flushEvents();
        // name-guess: the queue functions, after the request they put in the queue.
        static int queueSlotRemove(u32 slot, CfNandCallback cb);
        static int queueSaveCheck(int slot, CfNandCallback cb, u8 flag);
        static int queueBannerSave(CfNandCallback cb);
        static int queueSlotsCreate(CfNandCallback cb);
        static int queueSlotClear(u32 slot, CfNandCallback cb);
        static int queueSlotRead(CfNandSaveBlock* buf, int slot, CfNandCallback cb);
        static int queueLoadCheck(int slot, CfNandCallback cb);
        static int queueSpaceCheck(CfNandCallback cb);
        static int queueSlotsCheck(CfNandCallback cb);
        static int queueBannerLoad(CfNandCallback cb);
        static int queueStaleRemove(CfNandCallback cb);
        static int queueSlotHeaders(CfNandCallback cb);
        static u32 hasImage();
        void downsample();
        static void allocCaptureBufs();
        static void destroy();
    }; //size = 0x194
} //namespace cf

extern cf::CfNandManager* gpCfNandManager;

extern u8 gCfNandFileEventPending;
extern u16 gNandEventStatus;
extern u8* gpCfNandCaptureBuf;  // heap buffer freed via MemManager::deallocate

extern u8* gpCfNandCaptureBufTail;

extern u16 gCfNandCaptureState;   // u16 counter cleared on teardown

class CScn;

extern u16 gNandTeardownFlag;
extern u8  gNandInWater;
extern u16 gCfNandRestoredEventFlag;

extern f32 gmLeaderYaw;

// 0x10-byte party snapshot entry {position + angle} filled by CfNandPartySnapshot::copyParty.
struct CfNandPartyEntry {
    ml::CVec3 mPos; // 0x00
    f32 mAngle;     // 0x0C: scaled facing angle (getRotYDeg)
};

// 0x34-byte party snapshot (3 entries + CRC seed word) fed to OSCalcCRC16.
struct CfNandPartySnapshot {

    u16 copyParty();
    CfNandPartyEntry mEntry[3]; // 0x00..0x2F
    u32 mCrcSeed;               // 0x30: CRC seed word fed to OSCalcCRC16 by CfNandPartySnapshot::copyParty
};

#include "kyoshin/cf/CtrlRemoteApi.hpp"   // message-count lookup - (u32) form must match CUICfManager.hpp (10197)

extern char sNandDirEntryBuffer[];



// First part of an entry, for copying it without the two unused halfwords. cf::CtrlObjectParamEntryHead has the same
// members as plain arrays, which can not be assigned.
struct CfNandSlotIds { u16 ids[6]; };
struct CfNandEntryItems { s16 items[6]; };
struct CfNandEntryStats { cf::CtrlObjectParamArtsBlock stats[6]; };
struct CfNandEntryHead {
    u16 mCharaId;             // 0x000: character id
    CfNandSlotIds mItemIds;   // 0x002
    CfNandSlotIds mItemRows;   // 0x00E
    u16 gap1A;
    CfNandEntryItems items;   // 0x01C
    CfNandEntryStats stats;   // 0x028
    cf::CtrlObjectParamArtsTable arts;  // 0x0E8
};

// Saved form of one character entry (cf::CtrlObjectParamEntry): the entry head and the battle parameters whole, the
// affinity table packed, and the tension gauge.
struct CfNandWorkEntry {
    CfNandEntryHead head;                   // 0x000
    cf::CActorStats battleParams; // 0x17C
    CPcKizunaCompact kizuna;                // 0x1F4
    u32 mUsedExp;                               // 0x2A0: CActorParam +0x1600
    u32 mExp;                               // 0x2A4: CActorParam +0x1604
    u32 mAp;                               // 0x2A8: CActorParam +0x1608
    CTensionGauge mTension;                 // 0x2AC
    u8 mInWater;                                // 0x2C0
    u8 tail[0x40];                          // 0x2C1: entry 0 holds the pending event ids
}; // 0x304

// Whole destination buffer CRC16'd by CfNandWorkBuf::pack (0x6C28 bytes).
struct CfNandWorkBuf {

    u16 pack();
    u8 head[0x41F0]; // cf::CtrlObjectParamWork up to its entries, copied whole
    CfNandWorkEntry entry[14];
};

// --- imports for the save-image builder (NandImageMake) ---

extern u16 gCfTCalendarDay;
extern u16 gCfTCalendarYear;
extern f32 gCfTPlayClockSeconds;                         // progress-area float default

// Progress of the story.
struct CfNandProgressArea {
    u32 frameTimer; // frame-timer word (getFrameTimer/Set)
    f32 playClock;
    u16 calendarDay;
    u16 calendarYear;
};

// Weather.
struct CfNandSndArea {
    f32 masterVolume;
    f32 seVolume;
    f32 bgmVolume;
    u32 unused; // always 0
};

// Settings of the camera.
struct CfNandCamBlock {
    ml::CVec3 mRelativePos;  // 0x00 follow-camera relative position
    f32 followDistance;      // 0x0C
};

struct CfNandSaveNameTable {
    s32 count; // live entry counter (kept at table+0)
    cf::TboxInfo entries[20]; // tbox list payloads (box id cleared)
}; // 0x234

// Full on-media save image assembled by NandImageMake (0x248F0 bytes,
// version tag 0x70002): header, tagged CRC regions, and tails.
struct CfNandSaveImage {

    u16 build(CfNandSaveBuf* buf, bool slot);
    int apply();
    u32 magic;                    // 0x00: 'USRD'
    u32 totalSize;                // 0x04: 0x248F0
    u32 headerSize;               // 0x08: 0x10, the file-header size preceding the first tag block
    u32 version;                  // 0x0C: 0x70002
    CfNandSaveTagBlock slotTag;   // 0x10
    CfNandSaveBuf slot;           // 0x20: save-slot payload built by CfNandSaveImage::build
    u8 slotPad[0x20];             // pad the slot out to +0x9CC0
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
    cf::CfNandWeatherBlock wthrBlock;    // 0x24090
    u8 pad240A0[0x10];            // -> 0x240B0
    CfNandSaveTagBlock sndTag;    // 0x240B0
    CfNandSndArea sndArea;        // 0x240C0
    u8 pad240D0[0x10];            // -> 0x240E0
    CfNandSaveTagBlock mineTag;   // 0x240E0
    MineSaveRecord mineRegion[150]; // 0x240F0
    u8 pad24474[0x1C];            // -> 0x24490
    CfNandSaveTagBlock tboxTag;   // 0x24490
    CfNandSaveNameTable names;    // 0x244A0
    u8 pad246D4[0x1CC];           // -> 0x248A0
    CfNandSaveTagBlock optdTag;   // 0x248A0
    u8 optdBlob[0x40];            // 0x248B0
}; // 0x248F0

// Party snapshot / save-queue probes (CfNandManager.cpp).
CfNandPartySnapshot* NandPartySnap();
