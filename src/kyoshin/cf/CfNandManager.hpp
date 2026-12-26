#pragma once

#include "kyoshin/menu/MenuSnd.hpp"

#include <types.h>
#include "monolib/math/CVec3.hpp"
#include "monolib/util/fixed_ring.hpp"
#include "kyoshin/cf/object/TBoxInfo.hpp"
#include "kyoshin/cf/CfWeather.hpp"
#include "kyoshin/cf/CfTime.hpp"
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


// name-guess: works the requests off and calls their functions (called by runQueue).
namespace cf { class CfNandManager; }
struct CfNandSaveImage;

// name-guess: what a request does. A task is a row of them, see the queue functions.
enum CfNandRequest {
    NAND_REQ_LOAD = 1,            // reads and checks a save file, for loading the game
    NAND_REQ_LOAD_OR_STOP = 2,    // the same, but a failure empties the queue; nothing asks for it
    NAND_REQ_READ_SLOT = 3,       // reads the front part of a save file, for the list of the slots
    NAND_REQ_SAVE = 4,
    NAND_REQ_SAVE_5 = 5,          // like NAND_REQ_SAVE; nothing asks for it
    NAND_REQ_REMOVE = 6,
    NAND_REQ_REMOVE_STALE = 7,
    NAND_REQ_CHECK_SLOT = 8,      // reads and checks a save file
    NAND_REQ_LOAD_BANNER = 9,
    NAND_REQ_FIND_BANNER = 10,    // when it is there the next three requests are dropped
    NAND_REQ_CREATE_SLOT = 11,
    NAND_REQ_CLEAR_SLOT = 12,
    NAND_REQ_SAVE_BANNER = 13,
    NAND_REQ_14 = 14,             // does nothing
    NAND_REQ_CHECK_ALL_SPACE = 16, // for all files
    NAND_REQ_FIND_FILE = 17,      // when it is there the next request, NAND_REQ_CHECK_SPACE, is dropped
    NAND_REQ_READ_MAGIC = 18,     // whether the slot is used
    NAND_REQ_DELAY = 32,          // mTag frames
    NAND_REQ_CHECK_SPACE = 33,    // for one file
    NAND_REQ_MAKE_SAVE = 34,      // the image of the running game
    NAND_REQ_MAKE_UNUSED = 35,    // the image of an unused slot
    NAND_REQ_MAKE_BLANK = 37,     // a blank image that passes for a used one; nothing asks for it
    NAND_REQ_SAVE_38 = 38         // like NAND_REQ_SAVE; nothing asks for it
};

// name-guess: why a request failed, the argument `result` of the callback.
enum CfNandResult {
    NAND_RESULT_NONE = 0,         // no error, or an unused slot
    NAND_RESULT_NO_BLOCKS = 1,    // not enough free blocks
    NAND_RESULT_NO_FILES = 2,     // too many files, or the writing failed
    NAND_RESULT_BROKEN = 3,
    NAND_RESULT_REMOVE_FAILED = 4,
    NAND_RESULT_READ_FAILED = 5
};

// name-guess: sizes in bytes.
enum {
    NAND_SAVE_FILE_SIZE = 0x28000,
    NAND_BANNER_FILE_SIZE = 0x10000,
    NAND_SLOT_READ_SIZE = 0xA000, // CfNandSaveBlock, rounded up
    NAND_MAGIC_READ_SIZE = 0x80
};

// Called when a request is done. Most callbacks use two or three of the arguments. type: CfNandRequest, result:
// CfNandResult.
typedef void (*CfNandCallback)(u32 type, u32 slot, u32 ok, s32 result, void* payload);

// One request of the queue.
struct CfNandEvent {
    CfNandCallback mCb; // 0x0: 0 when none
    s32 mTag;       // 0x4: size of the file, frames of a NAND_REQ_DELAY
    void* mPayload; // 0x8: buffer of the file
    u16 mType;    // 0xC: CfNandRequest, 0 when none
    u8  mSubtype; // 0xE: save slot, 1 to 3, 0 for the banner
    u8  mFlag;    // 0xF: with NAND_REQ_MAKE_SAVE, saved during an event

    // mTag is not initialised.
    CfNandEvent() : mCb(nullptr), mPayload(nullptr), mType(0), mSubtype(0), mFlag(0) {}
};

// Descriptor block preceding each CRC'd region of the save image.
struct CfNandSaveTagBlock {
    u32 tag;     // four-character region tag
    u32 length;  // region length
    u32 headerSize; // always 0x10 (the tag-block size; the region data follows the block)
    u32 crc;     // CRC16 of the following region
};

// Its picture header.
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

// Texture of the thumbnail in a save slot (a TPL file with one picture); the texels follow.
struct CfNandTexBlock {
    u32 tag;         // 0x20AF30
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
    u16 pad_12;
    cf::CtrlObjectParamPartyIds mParty; // 0x14
    char mName[0x20];        // 0x44: bdat string column
    u16 mLevel;              // 0x64: level of the first party member
    u8 mIsEventSave;         // 0x66: name-guess, saved while an event runs; shown with a text of its own instead of the map
    u8 mGameClear;           // 0x67: FLAG_GAME_CLEAR
    u8 _pad68[0x18];
    CfNandTexBlock tex;      // 0x80
    u8 mTexels[0x9BC8];     // 0xB8: thumbnail texels, starting at the next 0x20 boundary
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
        /* 0x180 */ u32 mCheckResult; // answer of the last check for free space, 0 = enough
        /* 0x184 */ u16 mUsedSlotCount;       // name-guess: save slots that are not empty
        /* 0x186 */ u16 field_186;
        /* 0x188 */ void (CfNandManager::*mMoveHook)(); // 12-byte ptmf hook (dispatched by Move)

        // The mMoveHook: when no access is running, finishes the last request and starts the next one.
        void runQueue();

        void clearPending() {
            mPending.mType = 0;
            mPending.mPayload = nullptr;
            mPending.mFlag = 0;
        }

        CfNandSaveImage* getImageBuf() const {
            CfNandSaveImage* buf = mImageBuf;
            if (buf != nullptr) {
                return buf;
            }
            return nullptr;
        }

        CfNandSaveImage* allocImageBuf() {
            if (mImageBuf == nullptr) {
                mImageBuf = static_cast<CfNandSaveImage*>(
                    ::operator new(0x40000, mtl::MemManager::getHandleMEM2(), 0x40));
            }
            return getImageBuf();
        }

        int makeDummyImage();
        int makeEmptyImage();

        // NANDCheck answer: no limit exceeded (also when there is no manager).
        static bool isCheckOk();

        // Puts a request at the end of the queue. Returns 0 when there is no manager.
        int queueEvent(CfNandCallback cb, u32 tag, void* payload, u16 type, u8 subtype, u8 flag) {
            if (this == nullptr) return 0;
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

        static bool isQueueBusy();
        static int applyPendingImage();
        // finishRequest looks at the result of the request in mPending, drops the requests behind it that have become
        // needless and calls the callback. name-guess for these four.
        void verifyBlock(u16 type, u8* ok, s32* result);
        void finishRequest();
        void getErrorResult(u32 type, u8* ok, s32* result);
        void startNextRequest();
        // name-guess: the queue functions, after the request they put in the queue.
        static int queueSlotRemove(u32 slot, CfNandCallback cb);
        static int queueSave(int slot, CfNandCallback cb, u8 isEventSave);
        static int queueBannerSave(CfNandCallback cb);
        static int queueSlotsCreate(CfNandCallback cb);
        static int queueSlotClear(u32 slot, CfNandCallback cb);
        static int queueSlotRead(CfNandSaveBlock* buf, int slot, CfNandCallback cb);
        static int queueLoad(int slot, CfNandCallback cb);
        static int queueSpaceCheck(CfNandCallback cb);
        static int queueSlotsCheck(CfNandCallback cb);
        static int queueBannerLoad(CfNandCallback cb);
        static int queueStaleRemove(CfNandCallback cb);
        static int queueSlotHeaders(CfNandCallback cb);
        static bool hasImage();
        void makeThumbnail();
        static void startCapture();
        static void endCapture();
    }; //size = 0x194
} //namespace cf

extern cf::CfNandManager* gpCfNandManager;

extern u8 gCfNandFileEventPending;
extern u16 gNandSlotsFound;
extern u8* gpCfNandCaptureBuf;  // heap buffer freed via MemManager::deallocate

extern u8* gpCfNandCaptureScreen;

extern u16 gCfNandCaptureState;   // u16 counter cleared on teardown

class CScn;

extern u16 gNandIsApplying;
extern u16 gCfNandRestoredEventFlag;

extern f32 gmLeaderYaw;

// Place of one party member.
struct CfNandPartyEntry {
    ml::CVec3 mPos; // 0x00
    f32 mAngle;     // 0x0C: facing in degrees
};

// Where the party stands.
struct CfNandPartySnapshot {
    u16 copyParty(); // from the running game; returns the CRC
    CfNandPartyEntry mEntry[3]; // 0x00..0x2F
    u32 mPartyGauge;               // 0x30: value of the party gauge
};


extern char sNandDirEntryBuffer[];



// First part of an entry, for copying it without the two unused halfwords. cf::CtrlObjectParamEntryHead has the same
// members as plain arrays, which can not be assigned.
struct CfNandSlotIds { u16 ids[6]; };
struct CfNandEntryItems { s16 items[6]; };
struct CfNandEntryStats { cf::CtrlObjectParamItemStats stats[6]; };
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
    u8 tail[0x40];                          // 0x2C1: entry 0 holds the queued awards
}; // 0x304

// The characters and what CtrlObjectParamWork has in front of them.
struct CfNandWorkBuf {
    u16 pack(); // from the running game; returns the CRC
    u8 head[0x41F0]; // cf::CtrlObjectParamWork up to its entries, copied whole
    CfNandWorkEntry entry[14];
};

// Time.
struct CfNandProgressArea {
    u32 playTime; // CfPlayTime
    f32 playClock;
    u16 calendarDay;
    u16 calendarYear;
};

// Settings of the sound.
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

    u16 build(CfNandSaveBuf* buf, bool isEventSave);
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

CfNandPartySnapshot* getNandPartySnapshot();
