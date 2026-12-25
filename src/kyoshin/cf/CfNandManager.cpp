#include "kyoshin/cf/CfBdat.hpp"
#include "kyoshin/cf/CfCamUtil.hpp"
#include <types.h>
#include "kyoshin/cf/CtrlRemoteApi.hpp"
#include "kyoshin/cf/CtrlObjectParam.hpp"
#include <cstring>
#include "kyoshin/cf/CfNandManager.hpp"
#include "kyoshin/cf/CItem.hpp"
#include "kyoshin/code_800B06A4Api.hpp"
#include "kyoshin/cf/CfMapItemManager.hpp"
#include "kyoshin/cf/CfTFile.hpp"

#include "monolib/util/MemManager.hpp"
#include "monolib/nand/CNand.hpp"
#include "monolib/work/CProcess.hpp"
#include "monolib/work/CEventFile.hpp"
#include "monolib/work/CWorkThreadSystem.hpp"
#include "monolib/util/FixStr.hpp"
#include "kyoshin/cf/CBattleManager.hpp"
#include "kyoshin/cf/CtrlObjectParamSymbols.hpp"
#include "kyoshin/cf/object/CfObjectMove.hpp"
#include "kyoshin/cf/CActParamAnimGame.hpp"
#include "kyoshin/CNandData.hpp"
#include "monolib/scn/IScnRender.hpp"
#include "monolib/scn/CScn.hpp"
#include "kyoshin/cf/CfGameManager.hpp"

u8 sNandDirEntryBuffer[0x200] __attribute__((aligned(32))); // directory listing and the per-slot save headers
CfNandPartySnapshot gCfNandPartySnapshot;
cf::CfNandManager* gpCfNandManager;
unsigned char gCfNandFileEventPending;
unsigned char gNandTeardownByte;
unsigned short gNandEventStatus; // name-guess: u16 NAND file-event status bitset; no retail name at 0x8066476E
enum CfNandCaptureState {
    NAND_CAPTURE_IDLE = 0,
    NAND_CAPTURE_ARMED = 1,
    NAND_CAPTURE_COPIED = 2,
    NAND_CAPTURE_READY = 3
};
unsigned short gCfNandCaptureState;
unsigned short gNandTeardownFlag;
// name-guess: loaded from save image slot[0x66] in NandRestore, mirrored into gmPauseFlags 0x8000 and cleared by CfGameManager after load; no retail name found (map/KB searched).
unsigned short gCfNandRestoredEventFlag;
unsigned int gNandDirEntryCount; // name-guess: nand.readdir entry count; no retail name at 0x80664778
u8* gpCfNandCaptureBuf;
u8* gpCfNandCaptureBufTail;

// Local copies of the save-image / work-entry views (the unit header cannot
// be included here: it redeclares this TU's .sbss/.bss labels with different
// types). Offsets match src/kyoshin/cf/CfNandManager.hpp.


// Version-0x60002 tail: larger ITEM region, tail shifted to 0x27740+.
// Version-1 save layout of the item block: the six equipment tables held
// 0xD5 records each (0xA3 in the current CItemBlock) and there were no
// socketed-gem tables; the tail counters are packed right after the tables.
struct CItemBlockV1 {
    /* 0x00000 */ CItemData mKind4[0xD5];
    /* 0x02B44 */ CItemData mKind5[0xD5];
    /* 0x05688 */ CItemData mKind6[0xD5];
    /* 0x081CC */ CItemData mKind7[0xD5];
    /* 0x0AD10 */ CItemData mKind8[0xD5];
    /* 0x0D854 */ CItemData mKind2[0xD5];
    /* 0x10398 */ u8 mKind9[300 * 0x1C];
    /* 0x12468 */ u8 mKind3[300 * 0x10];
    /* 0x13728 */ u8 mKind13[240 * 8];
    /* 0x13EA8 */ u8 mKind10[300 * 8];
    /* 0x14808 */ u8 mKind11[300 * 8];
    /* 0x15168 */ u8 mKind12[200 * 8];
    /* 0x157A8 */ u32 mMoney;
    /* 0x157AC */ u16 mFlags120EC[0x0E];
    /* 0x157C8 */ u32 mCount08;
    /* 0x157CC */ u32 mCount0C;
};

struct CfNandSaveImageV1 {
    u32 magic;
    u32 totalSize;
    u32 unk08;
    u32 version;
    CfNandSaveTagBlock slotTag;
    u8 slot[0xB8];
    u8 slotPad[0x9BE8];
    u8 pad9CC0[0x360];
    CfNandSaveTagBlock flagTag;
    u8 flagData[0x1220];
    CfNandSaveTagBlock gameTag;
    CfNandWorkBuf work;
    u8 pad11E88[0x18];
    CfNandSaveTagBlock timeTag;
    CfNandProgressArea progress;
    u8 pad11EBC[0x14];
    CfNandSaveTagBlock partyTag;
    CfNandPartySnapshot snapshot;
    u8 pad11F14[0xC];
    CfNandSaveTagBlock camTag;
    CfNandCamBlock camBlock;
    u8 pad11F40[0x10];
    CfNandSaveTagBlock itemTag;
    CItemBlockV1 itemBlob;
    u8 itemPad[0x10];
    CfNandSaveTagBlock wthrTag;
    cf::CfNandWeatherBlock wthrBlock;
    u8 pad27760[0x10];
    CfNandSaveTagBlock sndTag;
    CfNandSndArea sndArea;
    u8 pad27790[0x10];
    CfNandSaveTagBlock mineTag;
    MineSaveRecord mineRegion[150];
    u8 pad27B34[0x1C];
    CfNandSaveTagBlock tboxTag;
    CfNandSaveNameTable names;
    u8 pad27D94[0x1CC];
    CfNandSaveTagBlock optdTag;
    u8 optdBlob[0x40];
};

int NandCheckSave(void* block);
// The pending-event handler consumes one dispatched NAND request: it applies
// the per-type result, resolves the callback arguments and finally invokes
// the queued completion callback. The flush pump prepends the request to the
// ring before calling it.
void NandVerifyBlk(cf::CfNandManager* manager, u16 type, u8* ok, s32* result);
void NandResolveOp(cf::CfNandManager* mgr, u32 type, u8* ok, s32* result);
void NandDownsample(cf::CfNandManager* manager);
int NandImageMake(void* buf, bool flag);

class CScn;

CScn* CfRes_getScene();

reslist<cf::TboxInfo>* getTboxInfoList();
#include "kyoshin/code_80296898.hpp"
#include "kyoshin/cf/CtrlRemoteApi.hpp"
#include "kyoshin/cf/CfSoundMan.hpp"

// Save-file name stem of the save-slot file names (first .sdata object;
// its literal is the first .sdata2 constant of this TU).
char* sNandSaveFileStem = "monado";
extern u8 gmVoiceFlag5D;

// The retail constructor is emitted at the head of the unit; its flat name is
// the MWCC spelling of CfNandManager().  Keep the member-initialization order
// of the original: queue storage, ring metadata, pending event, status words,
// the move hook, then the manager/capture globals.
cf::CfNandManager::CfNandManager(void* arg)
    : CTTask<cf::CfNandManager>(), IWorkEvent(), IScnRender(),
      mImageBuf(0) {

    mCheckResult = 0;
    mUsedSlotCount = 0;
    field_186 = 0;
    typedef void (CfNandManager::*MoveHook)();
    mMoveHook = *reinterpret_cast<MoveHook*>(__ptmf_null);
    gpCfNandManager = this;
    gCfNandFileEventPending = 0;
    gNandTeardownByte = 0;
    gCfNandCaptureState = NAND_CAPTURE_IDLE;
    gNandTeardownFlag = 0;
    gpCfNandCaptureBuf = 0;
    gpCfNandCaptureBufTail = 0;
    gNandEventStatus = 0;
    mMoveHook = &CfNandManager::NandFileEvent;
    gCfNandRestoredEventFlag = 0;
    clearPending();
}



// GX framebuffer geometry comes from the canonical CDeviceVI declaration.
// GX / cache entry points come from the SDK headers pulled in by CScn.hpp.

// Unregisters the render callback, frees the capture buffer and clears the manager's global state.
cf::CfNandManager::~CfNandManager() {
    ::CScn* scn = CfRes_getScene();
    if (scn != 0) {
        scn->removeRenderCB(gpCfNandManager);
    }
    if (gpCfNandCaptureBuf != 0) {
        mtl::MemManager::deallocate(gpCfNandCaptureBuf);
        gpCfNandCaptureBuf = 0;
    }
    gpCfNandManager = 0;
    gCfNandFileEventPending = 0;
    gNandTeardownByte = 0;
    gCfNandCaptureState = NAND_CAPTURE_IDLE;
    gNandTeardownFlag = 0;
    gCfNandRestoredEventFlag = 0;
}

void cf::CfNandManager::Init() {
    nand.reset();
}

void cf::CfNandManager::Term() {
    if (mImageBuf != 0) {
        operator delete(mImageBuf);
        mImageBuf = 0;
    }
    gpCfNandManager = 0;
}

void cf::CfNandManager::Move() {
    if ((gmPauseFlags & 0x200000) != 0) return;
    nand.update();
    if (mMoveHook != nullptr) (this->*mMoveHook)();
}

// --- hard-symbol stubs (scaffold_hard_symbols) ---
// Address of the shared party-snapshot block (read by CfGameManager and the
// status/save windows).
CfNandPartySnapshot* NandPartySnap() {
    return &gCfNandPartySnapshot;
}

// Nonzero while the NAND request queue still has work: the global CNand's
// head/tail counters differ, or the file-event suppression flag is set.
int NandQueueBusy() {
    s32 busy = 0;
    if (nand.mHead != nand.mTail || gCfNandFileEventPending != 0) {
        busy = 1;
    }
    return busy;
}

// Build the 3-entry party snapshot saved into each slot. Missing players use
// the static fallback record; the trailing word is the CRC16 of the snapshot.
u16 NandCopyParty(CfNandPartySnapshot* snapshot) {
    snapshot->mCrcSeed = 0;
    if (cf::CBattleManager::getInstance() != 0) {
        snapshot->mCrcSeed = cf::CBattleManager::getInstance()->mPartyGauge.gaugeValue;
    }
    CfNandPartyEntry* entry = snapshot->mEntry;
    for (int i = 0; i < 3; i++) {
        cf::CfObjectMove* player = cf::CfGameManager::getPlayer(i);
        if (player != 0) {
            ml::CVec3* pos = player->getPosVector();
            entry->mPos = *pos;
            entry->mAngle = player->getRotYDeg();
        } else {
            entry->mPos = gmLeaderPos;
            entry->mAngle = gmLeaderYaw;
        }
        entry++;
    }
    return OSCalcCRC16((const u8*)snapshot, 0x34);
}

// Compact the live 0x3DD4-byte work entries into the 0x304-byte save records.
// The destination starts with the 0x41F0-byte bulk header copied from the
// file-event id table; each entry ends with its compacted kizuna block.
static inline f32 min(const f32& a, const f32& b) { return a <= b ? a : b; }

u16 NandPackEntry(CfNandWorkBuf* dst) {
    cf::CtrlObjectParamWork* live = CtrlRemote_GetFileEventIds();
    std::memcpy(dst->head, live, sizeof(dst->head));

    cf::CfObjectMove* player = cf::CfGameManager::getPlayer(0);
    bool hasModel = player != 0 && player->mTarget[0] != 0;
    u8 placeFlag;
    if (hasModel) {
        placeFlag = (player->mTarget[0]->mMoveFlags >> 1) & 1;
    } else {
        placeFlag = 0;
    }

    for (u32 i = 0; i < 14; i++) {
        cf::CtrlObjectParamEntry* src = &live->entries[i];
        CfNandWorkEntry* out = &dst->entry[i];
        cf::CActorStats* params = src->mParam.getCurrentStats();

        const CfNandEntryHead* head = reinterpret_cast<const CfNandEntryHead*>(src);
        out->head.mCharaId = head->mCharaId;
        out->head.mItemIds = head->mItemIds;
        out->head.mItemRows = head->mItemRows;
        out->head.items = head->items;
        out->head.stats = head->stats;
        out->head.arts = head->arts;
        out->battleParams = src->mParam.mTableStats;
        // The live values, capped by the saved maxima.
        out->battleParams.hp = min(params->hp, out->battleParams.maxHp);
        out->battleParams.tp = min(params->tp, out->battleParams.maxTp);
        out->battleParams.field_08 = min(params->field_08, out->battleParams.field_14);

        CTensionGauge tension;
        u32 f1600 = src->mParam.mUsedExp;
        u32 f1604 = src->mParam.mExp;
        u32 f1608 = src->mParam.mAp;
        tension = src->mParam.mTension;
        out->f2A0 = f1600;
        out->f2A4 = f1604;
        out->f2A8 = f1608;
        out->mTension = tension;
        out->f2C0 = placeFlag;
        std::memset(out->tail, 0, sizeof(out->tail));
        KizunagramPackChart(&out->kizuna, &src->mStatusTable);
    }

    // The pending event ids ride in entry 0's tail, halfword aligned.
    u8* ev = dst->entry[0].tail;
    if (((u32)ev & 1) != 0) ev = dst->entry[0].tail + 1;
    cf::CfGameManager::copyAwardQueue((u16*)ev);
    return OSCalcCRC16((const u8*)dst, sizeof(CfNandWorkBuf));
}

// Size of the save banner texture (RGB565).
static inline u32 NandTexSize(int w, int h) {
    return GXGetTexBufferSize(w, h, GX_TF_RGB565, GX_FALSE, GX_FALSE);
}

// Build the texture descriptor followed by a 32-byte-aligned copy of the
// captured EFB tile. The caller's flag selects a zero fill over the capture.
void NandTileDescr(CfNandTexBlock* block, bool useCapture) {
    u32 size = NandTexSize(164, 116);
    block->tag = 0x20AF30;
    block->field04 = 1;
    block->field08 = 0xC;
    block->subOffset = (u32)((u8*)&block->sub - (u8*)block);
    block->field10 = 0;
    CfNandTexSub* sub = &block->sub;
    u32 payloadOffset = (u8*)(sub + 1) - (u8*)block;
    sub->width = 0xA4;
    sub->height = 0x74;
    sub->format = 4;
    if ((payloadOffset & 0x1F) != 0) {
        payloadOffset = payloadOffset + 0x20 - (payloadOffset & 0x1F);
    }
    sub->offset = payloadOffset;
    u8* payload = (u8*)block + payloadOffset;
    sub->field20 = 0;
    sub->field24 = 0;
    sub->field28 = 1;
    sub->field2C = 1;
    sub->field30 = 0.0f;
    for (u16 i = 0; i < ARRAY_SIZE(sub->field34); i++) {
        sub->field34[i] = 0;
    }
    if (useCapture || gpCfNandCaptureBuf == 0) {
        std::memset(payload, 0, size);
    } else {
        std::memcpy(payload, gpCfNandCaptureBuf, size);
    }
    DCStoreRangeNoSync(payload, size);
}

// Name of a slot's file; slot 0 is the banner. Every caller has it inlined and the linker
// stripped the function itself: its two strings still stand in front of NandSaveBuild's "name".
void NandMakeFileName(ml::FixStr<32>& name, u8 slot) {
    if (slot != 0) {
        name.format("%s%02d", sNandSaveFileStem, slot);
    } else {
        name = "banner.bin";
    }
}

// Assemble the 0x9C80-byte save slot from the live calendar, party records,
// character table and the captured texture tile.
u16 NandSaveBuild(CfNandSaveImage* image, CfNandSaveBuf* buf, bool slot) {
    std::memset(buf, 0, sizeof(CfNandSaveBuf));
    OSCalendarTime time;
    buf->mScenarioCounter = (s16)cf::CfGameManager::getStoryProgress();
    OSTicksToCalendarTime(OSGetTime(), &time);
    buf->mYear = time.year;
    buf->mMonth = time.month + 1;
    buf->mDayOfMonth = time.mday;
    buf->mSecond = time.sec;
    buf->mMinute = time.min;
    buf->mHour = time.hour;
    buf->mMessageCount = (u8)getGameFlag(FLAG_GAME_CLEAR);
    buf->field10 = 0;
    u32 timer = CfT_FrameTimerGet();
    buf->mPlayHours = timer >> 12;
    buf->mPlayMinutes = (timer >> 6) & 0x3F;
    const cf::CtrlObjectParamWork* work = (const cf::CtrlObjectParamWork*)image->work.head;
    buf->mMapId = work->mMap.mId.mMapId;
    buf->mAreaId = work->mMap.mId.mAreaId;
    const cf::CtrlObjectParamPartyIds& ids = work->party.ids;
    int id = 0;
    int count = ARRAY_SIZE(ids.all);
    while (count--) {
        buf->mParty.all[id] = ids.all[id];
        id++;
    }
    cf::CtrlObjectParamEntry* charEntry = CtrlObjectParam_GetCharEntry((u16)buf->mParty.arr1[0]);
    buf->mCharId = (u16)charEntry->getTableLevel();
    buf->mSlotId = slot;
    const u8* name = (const u8*)getBdatStringColumnValue(::cf::CfBdat::spBtlPcListFileData, "name", buf->mParty.arr1[0]).str;
    std::memcpy(buf->mName, name, 0x20);
    NandTileDescr(&buf->tex, slot);
    return OSCalcCRC16((const u8*)buf, sizeof(CfNandSaveBuf));
}

// Fill one region's tag block: four-character tag, the fixed 0x10 block size,
// region length (tag block plus the padded data, up to the next tag) and the
// data CRC.
static inline void NandSetTag(void* dst, u32 tag, u32 dataSize, u16 crc) {
    CfNandSaveTagBlock* block = (CfNandSaveTagBlock*)dst;
    block->tag = tag;
    block->headerSize = sizeof(CfNandSaveTagBlock);
    block->length = block->headerSize + dataSize;
    block->crc = crc;
}

// name-guess: copy the shared flag buffer into its region; returns the CRC like NandPackEntry.
static inline u16 NandPackFlags(u8* dst) {
    u32 length = CtrlRemote_GetFixedSize1214();
    memcpy(dst, CtrlRemote_GetSharedBufPtr(), length);
    return OSCalcCRC16(dst, length);
}

// name-guess: the weather region, likewise.
static inline u16 NandPackWeather(CfNandSaveImage* image) {
    cf::CfNandWeatherBlock* dst = &image->wthrBlock;
    CfWeather_save(dst);
    dst->landmarkId = getGameFlag(FLAG_LAST_LANDMARK);
    if (dst->landmarkId == 0) {
        dst->landmarkId = cf::CfGameManager::getLastLandmarkId();
    }
    return OSCalcCRC16((const u8*)&image->wthrBlock, sizeof(cf::CfNandWeatherBlock));
}

// Assemble the on-media save image in the manager's staging buffer: the
// 'USRD' header (version 0x70002), then each tagged region filled in place
// and CRC16'd. Returns 0 when there is no buffer.
int NandImageMake(void* buf, bool flag) {
    if (buf == NULL) {
        return 0;
    }
    CfNandSaveImage* image = (CfNandSaveImage*)buf;
    image->magic = 'USRD';
    image->headerSize = 0x10;
    image->totalSize = sizeof(CfNandSaveImage);
    image->version = 0x70002;
    u32 crc;
    crc = NandPackFlags(image->flagData);
    NandSetTag(&image->flagTag, 'FLAG', 0x1220, crc);

    crc = NandPackEntry(&image->work);
    NandSetTag(&image->gameTag, 'GAME', 0x6C40, crc);

    CfNandProgressArea* progress = &image->progress;
    progress->frameTimer = CfT_FrameTimerGet();
    progress->f04 = gCfTPlayClockSeconds;
    progress->f08 = gCfTCalendarDay;
    progress->f0A = gCfTCalendarYear;
    crc = OSCalcCRC16((const u8*)&image->progress, sizeof(CfNandProgressArea));
    NandSetTag(&image->timeTag, 'TIME', 0x20, crc);

    crc = NandCopyParty(&image->snapshot);
    NandSetTag(&image->partyTag, 'PCPM', 0x40, crc);

    CfNandCamBlock* cam = &image->camBlock;
    cfCam_pullFollowD(&cam->mRelativePos, &cam->f0C);
    crc = OSCalcCRC16((const u8*)&image->camBlock, sizeof(CfNandCamBlock));
    NandSetTag(&image->camTag, 'CAMD', 0x20, crc);

    memcpy(image->itemBlob, spItemBlock, sizeof(image->itemBlob));
    NandSetTag(&image->itemTag, 'ITEM', 0x12120, OSCalcCRC16(image->itemBlob, sizeof(image->itemBlob)));

    crc = NandPackWeather(image);
    NandSetTag(&image->wthrTag, 'WTHR', 0x20, crc);

    CfNandSndArea* snd = &image->sndArea;
    snd->f00 = getMasterVolume();
    snd->f04 = MenuSnd_GetSeOptionVolume();
    snd->f08 = MenuSnd_GetBgmOptionVolume();
    snd->f0C = 0;
    crc = OSCalcCRC16((const u8*)&image->sndArea, sizeof(CfNandSndArea));
    NandSetTag(&image->sndTag, 'SNDS', 0x20, crc);

    mineSnapshotActivePoints(image->mineRegion);
    crc = OSCalcCRC16((const u8*)image->mineRegion, sizeof(image->mineRegion));
    NandSetTag(&image->mineTag, 'MINE', 0x3A0, crc);

    crc = NandSaveBuild(image, &image->slot, flag);
    NandSetTag(&image->slotTag, 'THUM', 0xA000, crc);

    // Treasure-box names: copy every live node of the directory chain.
    CfNandSaveNameTable* names = &image->names;
    reslist<cf::TboxInfo>* list = getTboxInfoList();
    memset(names, 0, sizeof(CfNandSaveNameTable));
    names->count = 0;
    for (reslist<cf::TboxInfo>::iterator it = list->begin(); it != list->end(); it++) {
        names->entries[names->count] = *it;
        names->entries[names->count].mObjectId = 0;
        names->count++;
    }
    crc = OSCalcCRC16((const u8*)&image->names, sizeof(CfNandSaveNameTable));
    NandSetTag(&image->tboxTag, 'TBOX', 0x400, crc);

    memcpy(image->optdBlob, CGameOption::getInstance(), sizeof(image->optdBlob));
    NandSetTag(&image->optdTag, 'OPTD', 0x40, OSCalcCRC16(image->optdBlob, sizeof(image->optdBlob)));
    return 1;
}

// Validate the CRC chain of an on-media save image. Returns 1 when every
// region checksum matches.
int NandCheckSave(UNKTYPE* block) {
    if (block == nullptr) {
        return 0;
    }
    int result = 1;
    CfNandSaveImage* image = (CfNandSaveImage*)block;
    u32 version = image->version;
    if (!(version == 0x70002 || version == 0x70001 || version == 0x60002)) {
        return 0;
    }
    u32 magic = image->magic;
    if (magic != 0x444D4D59 && magic != 0x55535244) {
        return 0;
    }
    u16 crc;
    if (version == 0x70002) {
        crc = OSCalcCRC16((const u8*)&image->slot, sizeof(CfNandSaveBuf));
        if (crc != image->slotTag.crc) {
            result = 0;
        }
        crc = OSCalcCRC16(image->flagData, CtrlRemote_GetFixedSize1214());
        if (crc != image->flagTag.crc) {
            result = 0;
        }
        crc = OSCalcCRC16(image->work.head, 0x6C28);
        if (crc != image->gameTag.crc) {
            result = 0;
        }
        crc = OSCalcCRC16((const u8*)&image->progress, 0xC);
        if (crc != image->timeTag.crc) {
            result = 0;
        }
        crc = OSCalcCRC16((const u8*)&image->snapshot, 0x34);
        if (crc != image->partyTag.crc) {
            result = 0;
        }
        crc = OSCalcCRC16((const u8*)&image->camBlock, 0x10);
        if (crc != image->camTag.crc) {
            result = 0;
        }
        crc = OSCalcCRC16(image->itemBlob, 0x12120);
        if (crc != image->itemTag.crc) {
            result = 0;
        }
        crc = OSCalcCRC16((const u8*)&image->wthrBlock, 0x10);
        if (crc != image->wthrTag.crc) {
            result = 0;
        }
        crc = OSCalcCRC16((const u8*)&image->sndArea, 0x10);
        if (crc != image->sndTag.crc) {
            result = 0;
        }
        crc = OSCalcCRC16((const u8*)image->mineRegion, sizeof(image->mineRegion));
        if (crc != image->mineTag.crc) {
            result = 0;
        }
        crc = OSCalcCRC16((const u8*)&image->names, 0x234);
        if (crc != image->tboxTag.crc) {
            result = 0;
        }
        crc = OSCalcCRC16(image->optdBlob, 0x40);
        if (crc != image->optdTag.crc) {
            result = 0;
        }
    } else if (version == 0x70001) {
        crc = mtl::MemManager::calculateCrc((const u8*)&image->slot, sizeof(CfNandSaveBuf));
        if (crc != image->slotTag.crc) {
            result = 0;
        }
        crc = mtl::MemManager::calculateCrc(image->flagData, CtrlRemote_GetFixedSize1214());
        if (crc != image->flagTag.crc) {
            result = 0;
        }
        crc = mtl::MemManager::calculateCrc(image->work.head, 0x6C28);
        if (crc != image->gameTag.crc) {
            result = 0;
        }
        crc = mtl::MemManager::calculateCrc((const u8*)&image->progress, 0xC);
        if (crc != image->timeTag.crc) {
            result = 0;
        }
        crc = mtl::MemManager::calculateCrc((const u8*)&image->snapshot, 0x34);
        if (crc != image->partyTag.crc) {
            result = 0;
        }
        crc = mtl::MemManager::calculateCrc((const u8*)&image->camBlock, 0x10);
        if (crc != image->camTag.crc) {
            result = 0;
        }
        crc = mtl::MemManager::calculateCrc(image->itemBlob, 0x12120);
        if (crc != image->itemTag.crc) {
            result = 0;
        }
        crc = mtl::MemManager::calculateCrc((const u8*)&image->wthrBlock, 0x10);
        if (crc != image->wthrTag.crc) {
            result = 0;
        }
        crc = mtl::MemManager::calculateCrc((const u8*)&image->sndArea, 0x10);
        if (crc != image->sndTag.crc) {
            result = 0;
        }
        crc = mtl::MemManager::calculateCrc(image->mineRegion, sizeof(image->mineRegion));
        if (crc != image->mineTag.crc) {
            result = 0;
        }
        crc = mtl::MemManager::calculateCrc((const u8*)&image->names, 0x234);
        if (crc != image->tboxTag.crc) {
            result = 0;
        }
        crc = mtl::MemManager::calculateCrc(image->optdBlob, 0x40);
        if (crc != image->optdTag.crc) {
            result = 0;
        }
    } else {
        CfNandSaveImageV1* v1 = (CfNandSaveImageV1*)image;
        crc = mtl::MemManager::calculateCrc(v1->flagData, CtrlRemote_GetFixedSize1214());
        if (crc != v1->flagTag.crc) {
            result = 0;
        }
        crc = mtl::MemManager::calculateCrc(v1->work.head, 0x6C28);
        if (crc != v1->gameTag.crc) {
            result = 0;
        }
        crc = mtl::MemManager::calculateCrc((const u8*)&v1->progress, 0xC);
        if (crc != v1->timeTag.crc) {
            result = 0;
        }
        crc = mtl::MemManager::calculateCrc((const u8*)&v1->snapshot, 0x34);
        if (crc != v1->partyTag.crc) {
            result = 0;
        }
        crc = mtl::MemManager::calculateCrc((const u8*)&v1->camBlock, 0x10);
        if (crc != v1->camTag.crc) {
            result = 0;
        }
        crc = mtl::MemManager::calculateCrc((const u8*)&v1->itemBlob, 0x157D0);
        if (crc != v1->itemTag.crc) {
            result = 0;
        }
        crc = mtl::MemManager::calculateCrc((const u8*)&v1->wthrBlock, 0x10);
        if (crc != v1->wthrTag.crc) {
            result = 0;
        }
        crc = mtl::MemManager::calculateCrc((const u8*)&v1->sndArea, 0x10);
        if (crc != v1->sndTag.crc) {
            result = 0;
        }
        crc = mtl::MemManager::calculateCrc(v1->mineRegion, sizeof(v1->mineRegion));
        if (crc != v1->mineTag.crc) {
            result = 0;
        }
        crc = mtl::MemManager::calculateCrc((const u8*)&v1->names, 0x234);
        if (crc != v1->tboxTag.crc) {
            result = 0;
        }
        crc = mtl::MemManager::calculateCrc(v1->optdBlob, 0x40);
        if (crc != v1->optdTag.crc) {
            result = 0;
        }
    }
    return result;
}

// Apply a NAND save image back into live game state (load/teardown path).
int NandApplySave(CfNandSaveImage* image) {
    int ok = 1;
    cf::CtrlObjectParamWork* live;
    if (image->version == 0x70001 || image->version == 0x70002) {
        int valid = NandCheckSave(image);
        if (valid == 0) {
            return 0;
        }
        u32 flagLen = CtrlRemote_GetFixedSize1214();
        memcpy(CtrlRemote_GetSharedBufPtr(), image->flagData, flagLen);
        gCfNandRestoredEventFlag = image->slot.mSlotId;
        live = CtrlRemote_GetFileEventIds();
        CfNandWorkBuf* work = &image->work;
        memcpy(live, work->head, sizeof(work->head));
        for (u32 i = 1; i < 14; i++) {
            cf::CtrlObjectParamEntry* entry = &live->entries[i];
            CfNandWorkEntry* saved = &work->entry[i];
            CfNandEntryHead* dst = reinterpret_cast<CfNandEntryHead*>(entry);
            dst->mCharaId = saved->head.mCharaId;
            dst->mItemIds = saved->head.mItemIds;
            dst->mItemRows = saved->head.mItemRows;
            dst->items = saved->head.items;
            dst->stats = saved->head.stats;
            dst->arts = saved->head.arts;
            entry->mParam.mTableStats = saved->battleParams;
            *entry->mParam.getCurrentStats() = entry->mParam.mTableStats;
            entry->mParam.setExpAndAp(saved->f2A0, saved->f2A4, saved->f2A8);
            entry->mParam.mTension = saved->mTension;
            gNandTeardownByte = gmVoiceFlag5D = saved->f2C0 != 0;
            KizunagramUnpackChart(&saved->kizuna, &entry->mStatusTable);
            entry->refreshCharEntry(0);
        }
        CfNandWorkEntry* first = &work->entry[0];
        const u16* events = (const u16*)(((u32)first->tail & 1) != 0 ? first->tail + 1 : first->tail);
        int n = 0;
        while (n < *events && n < 16) {
            cf::CfGameManager::queueAward(*events);
            events++;
            n++;
        }
        CfNandProgressArea* progress = &image->progress;
        CfT_FrameTimerSet(&progress->frameTimer);
        CfT_PlayClockReset(progress->f04);
        gCfTCalendarDay = progress->f08;
        gCfTCalendarYear = progress->f0A;
        gCfNandPartySnapshot = image->snapshot;
        memcpy(spItemBlock, image->itemBlob, 0x12120);
        cfCam_storeFollowD(&image->camBlock.mRelativePos, image->camBlock.f0C);
        cf::CfNandWeatherBlock* wthr = &image->wthrBlock;
        CfWeather_load(wthr);
        cf::CfGameManager::fadeOutGameEffects();
        mineLoadFromSave(image->mineRegion);
        CfNandSaveNameTable* names = &image->names;
        clearTboxInfoList();
        reslist<cf::TboxInfo>* list = getTboxInfoList();
        for (u32 i = 0; i < names->count; i++) {
            list->push_back(names->entries[i]);
        }
        if (valid != 0) {
            updateConfig(image->optdBlob, true);
        }
        u16 count = getGameFlag(FLAG_LAST_LANDMARK);
        if (count == 0) {
            count = wthr->landmarkId;
        }
        if (count != 0) {
            cf::CfGameManager::setLastLandmarkId(count);
        }
    } else {
        CfNandSaveImageV1* v1 = (CfNandSaveImageV1*)image;
        u16 crc = mtl::MemManager::calculateCrc(v1->flagData, CtrlRemote_GetFixedSize1214());
        if (crc != v1->flagTag.crc) {
            ok = 0;
        }
        crc = mtl::MemManager::calculateCrc(v1->work.head, 0x6C28);
        if (crc != v1->gameTag.crc) {
            ok = 0;
        } else if (v1->gameTag.length != 0x6C50) {
            ok = 0;
        }
        crc = mtl::MemManager::calculateCrc((const u8*)&v1->progress, 0xC);
        if (crc != v1->timeTag.crc) {
            ok = 0;
        } else if (v1->timeTag.length != 0x30) {
            ok = 0;
        }
        crc = mtl::MemManager::calculateCrc((const u8*)&v1->snapshot, 0x34);
        if (crc != v1->partyTag.crc) {
            ok = 0;
        } else if (v1->partyTag.length != 0x50) {
            ok = 0;
        }
        crc = mtl::MemManager::calculateCrc((const u8*)&v1->camBlock, 0x10);
        if (crc != v1->camTag.crc) {
            ok = 0;
        } else if (v1->camTag.length != 0x30) {
            ok = 0;
        }
        crc = mtl::MemManager::calculateCrc((const u8*)&v1->itemBlob, 0x157D0);
        if (crc != v1->itemTag.crc) {
            ok = 0;
        } else if (v1->itemTag.length != 0x157F0) {
            ok = 0;
        }
        crc = mtl::MemManager::calculateCrc((const u8*)&v1->wthrBlock, 0x10);
        if (crc != v1->wthrTag.crc) {
            ok = 0;
        } else if (v1->wthrTag.length != 0x30) {
            ok = 0;
        }
        crc = mtl::MemManager::calculateCrc((const u8*)&v1->sndArea, 0x10);
        if (crc != v1->sndTag.crc) {
            ok = 0;
        } else if (v1->sndTag.length != 0x30) {
            ok = 0;
        }
        crc = mtl::MemManager::calculateCrc(v1->mineRegion, sizeof(v1->mineRegion));
        if (crc != v1->mineTag.crc) {
            ok = 0;
        } else if (v1->mineTag.length != 0x3B0) {
            ok = 0;
        }
        crc = mtl::MemManager::calculateCrc((const u8*)&v1->names, 0x234);
        if (crc != v1->tboxTag.crc) {
            ok = 0;
        } else if (v1->tboxTag.length != 0x410) {
            ok = 0;
        }
        crc = mtl::MemManager::calculateCrc(v1->optdBlob, 0x40);
        if (crc != v1->optdTag.crc) {
            ok = 0;
        } else if (v1->optdTag.length != 0x50) {
            ok = 0;
        }

        u32 flagLen = CtrlRemote_GetFixedSize1214();
        memcpy(CtrlRemote_GetSharedBufPtr(), v1->flagData, flagLen);
        live = CtrlRemote_GetFileEventIds();
        CfNandWorkBuf* work = &v1->work;
        memcpy(live, work->head, sizeof(work->head));
        for (u32 i = 1; i < 14; i++) {
            cf::CtrlObjectParamEntry* entry = &live->entries[i];
            CfNandWorkEntry* saved = &work->entry[i];
            CfNandEntryHead* dst = reinterpret_cast<CfNandEntryHead*>(entry);
            dst->mCharaId = saved->head.mCharaId;
            dst->mItemIds = saved->head.mItemIds;
            dst->mItemRows = saved->head.mItemRows;
            dst->items = saved->head.items;
            dst->stats = saved->head.stats;
            dst->arts = saved->head.arts;
            entry->mParam.mTableStats = saved->battleParams;
            *entry->mParam.getCurrentStats() = entry->mParam.mTableStats;
            entry->mParam.setExpAndAp(saved->f2A0, saved->f2A4, saved->f2A8);
            entry->mParam.mTension = saved->mTension;
            gNandTeardownByte = gmVoiceFlag5D = saved->f2C0 != 0;
            KizunagramUnpackChart(&saved->kizuna, &entry->mStatusTable);
        }
        CfNandProgressArea* progress = &v1->progress;
        CfT_FrameTimerSet(&progress->frameTimer);
        CfT_PlayClockReset(progress->f04);
        gCfTCalendarDay = progress->f08;
        gCfTCalendarYear = progress->f0A;
        gCfNandPartySnapshot = v1->snapshot;

        CItemBlock* item = spItemBlock;
        CItemBlockV1* blob = &v1->itemBlob;
        memset(item, 0, sizeof(CItemBlock));
        memcpy(item->mKind4, blob->mKind4, sizeof(item->mKind4));
        memcpy(item->mKind5, blob->mKind5, sizeof(item->mKind5));
        memcpy(item->mKind6, blob->mKind6, sizeof(item->mKind6));
        memcpy(item->mKind7, blob->mKind7, sizeof(item->mKind7));
        memcpy(item->mKind8, blob->mKind8, sizeof(item->mKind8));
        memcpy(item->mKind2, blob->mKind2, sizeof(item->mKind2));
        memcpy(item->mKind9, blob->mKind9, sizeof(item->mKind9));
        memcpy(item->mKind3, blob->mKind3, sizeof(item->mKind3));
        memcpy(item->mKind13, blob->mKind13, sizeof(item->mKind13));
        memcpy(item->mKind10, blob->mKind10, sizeof(item->mKind10));
        memcpy(item->mKind11, blob->mKind11, sizeof(item->mKind11));
        memcpy(item->mKind12, blob->mKind12, sizeof(item->mKind12));
        memcpy(item->mFlags120EC, blob->mFlags120EC, sizeof(item->mFlags120EC));
        item->mMoney = blob->mMoney;
        item->mCount08 = blob->mCount08;
        item->mKind2Members = blob->mCount0C;
        item->mCount10 = 0;
        item->mKind4Members = blob->mCount0C;
        item->mKind5Members = blob->mCount0C;
        item->mKind6Members = blob->mCount0C;
        item->mKind7Members = blob->mCount0C;
        item->mKind8Members = blob->mCount0C;

        CfNandCamBlock* cam = &v1->camBlock;
        cfCam_storeFollowD(&cam->mRelativePos, cam->f0C);
        CfWeather_load(&v1->wthrBlock);
        CfNandSndArea* snd = &v1->sndArea;
        setMasterVolume(snd->f00, 0.0f);
        MenuSnd_SetSeOptionVolume(snd->f04);
        MenuSnd_SetBgmOptionVolume(snd->f08);
        mineLoadFromSave(v1->mineRegion);
        CfNandSaveNameTable* names = &v1->names;
        clearTboxInfoList();
        reslist<cf::TboxInfo>* list = getTboxInfoList();
        for (u32 i = 0; i < names->count; i++) {
            list->push_back(names->entries[i]);
        }
        if (ok != 0) {
            updateConfig(v1->optdBlob, true);
        }
    }
    return ok;
}

// Retail US 0x8024058C: apply the +0x5C save image (NandApplySave), then
// operator-delete it. The in-progress flag at gNandTeardownFlag is armed
// around the apply so CSysWinScenarioLog can poll the teardown.
// Free function: the retail caller (CfGameManager::resetBattlePresentation)
// passes nothing in r3. Formerly the dtk placeholder name __dt__8023E448.
int NandApplyPendingImage() {
    u8* none = 0;
    u8* img = gpCfNandManager->mImageBuf ? gpCfNandManager->mImageBuf : none;
    if (img == none) {
        return 0;
    }
    gNandTeardownFlag = 1;
    int result = NandApplySave((CfNandSaveImage*)img);
    gNandTeardownFlag = 0;
    u8* still = gpCfNandManager->mImageBuf;
    if (still != 0) {
        operator delete(still);
        gpCfNandManager->mImageBuf = 0;
    }
    return result;
}

// Handle the IWorkEvent file event delivered through the +0x54 vtable thunk.
bool cf::CfNandManager::OnFileEvent(CEventFile* event) {
    gCfNandFileEventPending = 0;
    if (event->mResult == CBM_DONE && event->mLength != 0) {
        cf::CfGameManager::resetBattlePresentation();
    } else if (event->mResult == 4) {
        if (gpCfNandManager->mImageBuf != 0) {
            operator delete(gpCfNandManager->mImageBuf);
            gpCfNandManager->mImageBuf = 0;
        }
    }
    return true;
}

// Validate the save block in the pending payload. The dummy magic marks an
// empty (but valid) slot; the two real versions use different CRC16 routines
// over the same 0x9C80-byte payload.
void NandVerifyBlk(cf::CfNandManager* manager, u16 type, u8* ok, s32* result) {
    if (*ok != 0) {
        CfNandSaveBlock* block = static_cast<CfNandSaveBlock*>(manager->mPending.mPayload);
        u32 magic = block->magic;
        if (magic == 0x444D4D59) {
            *ok = 0;
            *result = 0;
        } else {
            u32 version = block->version;
            if (version == 0x70002) {
                u16 crc = OSCalcCRC16(block->data, 0x9C80);
                if (crc != block->crc) {
                    *ok = 0;
                    *result = 3;
                }
            } else if (version == 0x70001) {
                u16 crc = mtl::MemManager::calculateCrc(block->data, 0x9C80);
                if (crc != block->crc) {
                    *ok = 0;
                    *result = 3;
                }
            } else {
                *ok = 0;
                *result = 0;
            }
        }
    }
}

// Consume the pending request stored at manager+0x170. `ok` and `result`
// are the two out-parameters handed to NandResolveOp and the completion
// callback. The request type selects which bits of the manager state are
// updated before the callback runs.
inline bool cf::CfNandManager::isCheckOk() {
    u32 result;
    if (gpCfNandManager != 0) {
        result = gpCfNandManager->mCheckResult;
    } else {
        result = 0;
    }
    return result == 0;
}

typedef void (*CfNandEventCallback)(u16 type, u8 slot, u8 ok, s32 result, void* payload);

// Is the slot's file in the NAND directory list (names one after the other, each with
// its terminator)? Slot 0 is the banner.
static inline bool NandListHasFile(u8 slot, const char* list) {
    const char* entry = list;
    s32 count = gNandDirEntryCount;
    ml::FixStr<32> name;
    NandMakeFileName(name, slot);
    for (s32 i = 0; i < count; i++) {
        if (std::strcmp(name.c_str(), entry) == 0) {
            return true;
        }
        u32 len = std::strlen(entry) + 1;
        entry += len;
    }
    return false;
}

void NandDispatchPendingEvent(cf::CfNandManager* manager) {
    u32 type = manager->mPending.mType;
    if (type != 0) {
        bool success = false;
        if (nand.mSuccess && cf::CfNandManager::isCheckOk()) {
            success = true;
        }
        u8 ok = success;
        s32 result = 0;
        if (manager->mPending.mType == 3) {
            NandVerifyBlk(manager, type, &ok, &result);
        } else if (manager->mPending.mType == 18) {
            if (success) {
                if (static_cast<CfNandSaveBlock*>(manager->mPending.mPayload)->magic != 'DMMY') {
                    manager->mUsedSlotCount++;
                }
            } else {
                result = 5;
            }
        } else if (type == 2) {
            if (success) {
                manager->mPending.mCb = 0;
            } else {
                manager->mEventQueue.clear();
            }
        } else if (type == 17) {
            gNandEventStatus = 0;
            if (success) {
                ok = NandListHasFile(manager->mPending.mSubtype, static_cast<const char*>(manager->mPending.mPayload));
                if (ok) {
                    gNandEventStatus |= (u16)(1 << manager->mPending.mSubtype);
                } else {
                    result = 0;
                }
            } else {
                result = 5;
            }
        }

        if (type == 11) {
            if (ok) {
                if (manager->mPending.mSubtype != 3) {
                    manager->mPending.mCb = 0;
                }
            } else {
                manager->mEventQueue.clear();
            }
        } else if (type == 17) {
            if (ok) {
                manager->mEventQueue.pop_front();
                manager->mCheckResult = 0;
            }
        } else if (type == 18) {
            if (manager->mPending.mSubtype == 3) {
                ok = manager->mUsedSlotCount != 0;
            } else {
                manager->mPending.mCb = 0;
                manager->mCheckResult = 0;
            }
        }
        if (type == 10 && ok) {
            manager->mEventQueue.pop_front();
            manager->mEventQueue.pop_front();
            manager->mEventQueue.pop_front();
        }

        if (manager->mPending.mCb != 0) {
            if (ok) {
                if (type == 1 || type == 2) {
                    if (NandCheckSave(manager->mPending.mPayload) == 0) {
                        ok = 0;
                        result = 3;
                    }
                } else if (type == 8) {
                    if (NandCheckSave(manager->mPending.mPayload) == 0) {
                        result = 3;
                        ok = 0;
                        manager->mEventQueue.clear();
                    } else {
                        gNandEventStatus |= (u16)(1 << manager->mPending.mSubtype);
                        if (manager->mPending.mSubtype != 3) {
                            manager->mPending.mCb = 0;
                        }
                    }
                }
            } else {
                NandResolveOp(manager, type, &ok, &result);
                if (type == 8 && manager->mPending.mSubtype != 3) {
                    manager->mPending.mCb = 0;
                }
            }
            if (manager->mPending.mCb != 0) {
                ((CfNandEventCallback)manager->mPending.mCb)(
                    manager->mPending.mType, manager->mPending.mSubtype, ok, result, manager->mPending.mPayload);
            }
        }

        if (type == 8 || type == 9 || type == 4 || type == 5 ||
            type == 11 || type == 12 || type == 38) {
            if (gpCfNandManager->mImageBuf != 0) {
                if (gpCfNandManager->mImageBuf != 0) {
                    delete gpCfNandManager->mImageBuf;
                    gpCfNandManager->mImageBuf = 0;
                }
            }
        }
        manager->clearPending();
    }
}

// Result code for the request types NandDispatchPendingEvent has no branch
// of its own for: types 16/33 and the second access group report the NAND
// check answer (1 when bit 0 or bit 2 is set, 2 otherwise), types 1/2 report
// 3 and types 6/7 report 4; the rest leave the result untouched. `ok` is not
// used.
void NandResolveOp(cf::CfNandManager* mgr, u32 type, u8* ok, s32* result) {
    if (type == 16 || type == 33) {
        if ((mgr->mCheckResult & 1) || (mgr->mCheckResult & 4)) {
            *result = 1;
        } else {
            *result = 2;
        }
    } else if (type == 1 || type == 2) {
        *result = 3;
    } else {
        switch (type) {
        case 4:
        case 5:
        case 11:
        case 12:
        case 13:
        case 38:
            if ((mgr->mCheckResult & 1) || (mgr->mCheckResult & 4)) {
                *result = 1;
            } else {
                *result = 2;
            }
            break;
        case 3:
        case 8:
        case 9:
        case 17:
        case 18:
            break;
        default:
            if (type == 6 || type == 7) {
                *result = 4;
            }
            break;
        }
    }
}

// Build the image of an empty ('DMMY') slot. Returns 0 when there is no buffer.
static inline int NandMakeDummyImage(u8* buf) {
    if (buf == 0) {
        return 0;
    }
    CfNandSaveImage* image = (CfNandSaveImage*)buf;
    memset(image, 0, 0x248F0);
    image->magic = 'DMMY';
    image->headerSize = 0x10;
    image->totalSize = sizeof(CfNandSaveImage);
    image->version = 0x70002;
    u32 crc = OSCalcCRC16((const u8*)&image->slot, sizeof(CfNandSaveBuf));
    NandSetTag(&image->slotTag, 'DMMY', 0xA000, crc);
    return 1;
}

// Build an image whose slot is a valid but blank ('USRD') one. Returns 0 when
// there is no buffer.
static inline int NandMakeEmptyImage(u8* buf) {
    if (buf == 0) {
        return 0;
    }
    CfNandSaveImage* image = (CfNandSaveImage*)buf;
    memset(image, 0, 0x248F0);
    image->magic = 'USRD';
    image->headerSize = 0x10;
    image->totalSize = sizeof(CfNandSaveImage);
    image->version = 0x70002;
    u32 crc = OSCalcCRC16((const u8*)&image->slot, sizeof(CfNandSaveBuf));
    for (int i = 0x83; i < 0x100; i++) {
        ((u8*)image)[i] = 0xFF;
    }
    NandSetTag(&image->slotTag, 'USRD', 0xA000, crc);
    return 1;
}

// name-guess: build the two images in the manager's own buffer. Retail numbers the buffer
// of the blank image one inline level deeper than a direct call here gives.
inline int cf::CfNandManager::makeDummyImage() { return NandMakeDummyImage(allocImageBuf()); }
inline int cf::CfNandManager::makeEmptyImage() { return NandMakeEmptyImage(allocImageBuf()); }

// Pump the manager's ring: each iteration pops one request into mPending,
// builds the NAND file name and issues the operation selected by the request
// type. The completion callback and the state reset are shared by all types.
void NandFlushEvts(cf::CfNandManager* manager) {
    while (!manager->mEventQueue.empty()) {
        CfNandEvent event = manager->mEventQueue.pop_front();
        manager->mPending = event;
        u32 type = event.mType;
        u8 flag = event.mFlag;
        ml::FixStr<32> fileName;
        NandMakeFileName(fileName, event.mSubtype);
        if (type == 1 || type == 8 || type == 2) {
            manager->mPending.mPayload = gpCfNandManager->allocImageBuf();
            nand.load(fileName.c_str(), manager->mPending.mPayload, manager->mPending.mTag);
            return;
        }
        if (type == 9 || type == 10) {
            manager->mPending.mPayload = gpCfNandManager->allocImageBuf();
            nand.loadBanner(manager->mPending.mPayload, manager->mPending.mTag);
            return;
        }
        if (type == 17) {
            gNandDirEntryCount = 0;
            manager->mPending.mPayload = sNandDirEntryBuffer;
            nand.readdir((char*)sNandDirEntryBuffer, 0x200, (u32*)&gNandDirEntryCount);
            return;
        }
        if (type == 3) {
            nand.load(fileName.c_str(), manager->mPending.mPayload, manager->mPending.mTag);
            return;
        }
        if (type == 18) {
            nand.load(fileName.c_str(), manager->mPending.mPayload, manager->mPending.mTag);
            return;
        }
        if (type == 32) {
            // Delay: put the request back until its count runs out.
            if (manager->mPending.mTag > 0) {
                manager->mPending.mTag--;
                gpCfNandManager->mEventQueue.push_front(manager->mPending);
            }
            manager->clearPending();
            return;
        }
        if (type == 33) {
            manager->mCheckResult = 0;
            // Size of the file in 16 KiB NAND blocks.
            u32 mask = 0x4000 - 1;
            u32 blocks = ((manager->mPending.mTag + mask) & ~mask) / 0x4000;
            bool canCheck = true;
            if (canCheck) {
                nand.check(blocks, 1, &manager->mCheckResult);
            }
        } else if (type == 16) {
            u32 mask = 0x4000 - 1;
            u32 blocks = ((manager->mPending.mTag + mask) & ~mask) / 0x4000;
            // Three save slots and the banner.
            blocks = blocks * 3;
            blocks += ((0xF0C8 + mask) & ~mask) / 0x4000;
            u32 files = 4;
            if (nand.mShare) {
                files = 5;
            }
            manager->mCheckResult = 0;
            bool canCheck = true;
            if (canCheck) {
                nand.check(blocks, files, &manager->mCheckResult);
            }
            return;
        } else if (type == 34) {
            u8* buf = gpCfNandManager->allocImageBuf();
            if (gCfNandCaptureState == NAND_CAPTURE_COPIED) {
                NandDownsample(manager);
            }
            NandImageMake(buf, flag != 0);
            return;
        } else if (type == 35) {
            gpCfNandManager->makeDummyImage();
            return;
        } else if (type == 37) {
            gpCfNandManager->makeEmptyImage();
            return;
        } else if (type == 4 || type == 5 || type == 11 || type == 12 || type == 38 || type == 13) {
            if (cf::CfNandManager::isCheckOk()) {
                if (type == 13) {
                    nand.saveBanner(&CNandData::instance().mNandBanner);
                    return;
                }
                u8* image = gpCfNandManager->getImageBuf();
                manager->mPending.mPayload = image;
                if (type == 11) {
                    nand.save(fileName.c_str(), image, manager->mPending.mTag, 0, 0x34);
                } else if (type == 12 && gmIsPauseMode()) {
                    nand.save(fileName.c_str(), image, manager->mPending.mTag, 0, 0x34);
                } else {
                    nand.save(fileName.c_str(), image, manager->mPending.mTag,
                              &CNandData::instance().mNandBanner, 0x34);
                }
                return;
            }
            u8 ok = 0;
            s32 result = manager->mCheckResult;
            NandResolveOp(manager, type, &ok, &result);
            if (manager->mPending.mCb != 0) {
                ((CfNandEventCallback)manager->mPending.mCb)(
                    manager->mPending.mType, manager->mPending.mSubtype, ok, result, manager->mPending.mPayload);
            }
            manager->clearPending();
            manager->mEventQueue.clear();
            manager->mCheckResult = 0;
            return;
        } else if (type == 7 || type == 6) {
            nand.remove(fileName.c_str());
            return;
        } else if (type == 14) {
            // Retail compares the type with 14 and does nothing with the answer. What was set
            // here is a guess: the constant condition of request 33 leaves the same trace.
            bool canCheck = true;
            if (canCheck) {
            }
        }
    }
}

// File-event pump: while the queue is idle, retire the pending event and
// flush the ring.
void cf::CfNandManager::NandFileEvent() {
    s32 busy = 0;
    if (nand.mHead != nand.mTail || gCfNandFileEventPending != 0) {
        busy = 1;
    }
    if (busy == 0) {
        NandDispatchPendingEvent(this);
        NandFlushEvts(this);
    }
}

// Queue the file-check request and its completion callback.
int NandQueueChkFc(u32 value, void (*cb)(u32, u32, u32, u32)) {
    gpCfNandManager->queueEvent(0, 2, 0, 0x20, 0, 0);
    gpCfNandManager->queueEvent((u32)cb, 0x28000, 0, 6, (u8)value, 0);
    return 1;
}

// Queue the save-state checks unless presentation state suppresses them.
int NandQueueSaveCk(int slot, void* cb, u8 flag) {
    if ((gmGameFlags & 0xafa40000) != 0) return 0;
    gpCfNandManager->queueEvent(0, 2, 0, 0x20, 0, 0);
    gpCfNandManager->queueEvent(0, 0x28000, 0, 0x22, (u8)slot, flag);
    gpCfNandManager->queueEvent(0, 0x28000, 0, 0x11, (u8)slot, 0);
    gpCfNandManager->queueEvent((u32)cb, 0x28000, 0, 0x21, (u8)slot, 0);
    gpCfNandManager->queueEvent((u32)cb, 0x28000, 0, 4, (u8)slot, 0);
    return 1;
}

// Queue the 0x5CC check followed by the generic completion marker.
int NandQueueChk5CC(void (*cb)(u32, u32, u32, u32)) {
    gpCfNandManager->queueEvent((u32)cb, 0x10000, 0, 0x21, 0, 0);
    gpCfNandManager->queueEvent((u32)cb, 0, 0, 0xD, 0, 0);
    return 1;
}

// Queue the three-round 0x690 check with its completion callback.
int NandQueueChk690(void (*cb)(u32, u32, u32, u32)) {
    if (gpCfNandManager == 0) return 0;
    for (u8 slot = 1; slot <= 3; slot++) {
        gpCfNandManager->queueEvent(0, 2, 0, 0x20, 0, 0);
        gpCfNandManager->queueEvent(0, 0x28000, 0, 0x23, slot, 0);
        gpCfNandManager->queueEvent(0, 0x28000, 0, 0x21, slot, 0);
        gpCfNandManager->queueEvent((u32)cb, 0x28000, 0, 0xB, slot, 0);
    }
    return 1;
}

// Queue the five NAND checks for the 0x860 path.
int NandQueueChk860(u32 value, void (*cb)(u32, u32, u32, u32)) {
    if (gpCfNandManager == 0) return 0;
    gpCfNandManager->queueEvent(0, 2, 0, 0x20, 0, 0);
    gpCfNandManager->queueEvent(0, 0x28000, 0, 0x23, (u8)value, 0);
    gpCfNandManager->queueEvent(0, 0x28000, 0, 0x11, (u8)value, 0);
    gpCfNandManager->queueEvent(0, 0x28000, 0, 0x21, (u8)value, 0);
    gpCfNandManager->queueEvent((u32)cb, 0x28000, 0, 0xC, (u8)value, 0);
    return 1;
}

// Register a heap-buffer request with the manager: clear the buffer first.
int NandRegHeapCb(void* buf, int slot, void (*cb)(int, int, u8)) {
    memset(buf, 0, 0xA000);
    return gpCfNandManager->queueEvent((u32)cb, 0xA000, buf, 3, (u8)slot, 0);
}

// Queue a load check for one save slot.
int NandQueueLoadCk(int slot, void* cb) {
    return gpCfNandManager->queueEvent((u32)cb, 0x28000, 0, 1, (u8)slot, 0);
}

// Queue the BA0 check with the completion callback.
int NandQueueChkBA0(void (*cb)(u32, u32, u32, u32)) {
    if (gpCfNandManager == 0) return 0;
    gpCfNandManager->queueEvent((u32)cb, 0x28000, 0, 0x10, 0, 0);
    return 1;
}

// Request the three-part NAND reset and clear the event-status word.
int NandQueueReset(void (*cb)(u32, u32, u32, u32)) {
    if (gpCfNandManager == 0) return 0;
    gNandEventStatus = 0;
    int result = 0;
    for (u8 slot = 1; slot <= 3; slot++) {
        result = gpCfNandManager->queueEvent((u32)cb, 0x28000, 0, 8, slot, 0);
    }
    return result;
}

// Ask the NAND manager to check the CCC state and call back when done.
int NandQueueChkCCC(void (*cb)(u32, u32, u32, u32)) {
    if (gpCfNandManager == 0) return 0;
    return gpCfNandManager->queueEvent((u32)cb, 0x10000, 0, 9, 0, 0);
}

// Reset the NAND manager mode and queue the three follow-up events.
int NandResetMode(int mode) {
    if (gpCfNandManager == 0) return 0;
    gpCfNandManager->queueEvent((u32)mode, 0x10000, 0, 0xA, 0, 0);
    for (int slot = 1; slot <= 3; slot++) {
        gpCfNandManager->queueEvent(0, 0, 0, 7, slot, 0);
    }
    return 1;
}

// Queue the three title-file requests for the per-player tables.
int NandTitleFile(void (*cb)(void*, unsigned int, unsigned char)) {
    if (gpCfNandManager == 0) return 0;
    int result = 0;
    gpCfNandManager->mUsedSlotCount = 0;
    gpCfNandManager->field_186 = 0;
    for (int slot = 1; slot <= 3; slot++) {
        result = gpCfNandManager->queueEvent(
            (u32)cb, 0x80, sNandDirEntryBuffer + (slot - 1) * 0x80,
            0x12, slot, 0);
        if (result == 0) {
            break;
        }
    }
    return result;
}

// Allocate and register the singleton manager (null when it already exists).
cf::CfNandManager* cf::CfNandManager::create(CProcess* parent, CScn* scene) {
    if (gpCfNandManager != 0) {
        return 0;
    }
    cf::CfNandManager* mgr = new (CWorkThreadSystem::getWorkMem()) cf::CfNandManager(scene);
    mgr->Regist(parent, false);
    return mgr;
}

// True while the save-image capture buffer (+0x5C) is present.
u32 NandImageLive() {
    return gpCfNandManager != 0
               ? (u32)(gpCfNandManager->mImageBuf != 0)
               : 0;
}

// Round to the nearest integer, half away from zero.
static inline int NandRound(f32 v) {
    return (int)(v + (v > 0.0f ? 0.5 : -0.5));
}

// Store an RGBA8 colour as RGB565 in the banner texture (4x4 tiles, `w` pixels wide).
static inline void NandWriteRGB565(int x, int y, u32 w, u32 c) {
    int idx = (y % 4) * 4 + ((x % 4) + ((y / 4) * (w / 4) + x / 4) * 16);
    ((u16*)gpCfNandCaptureBuf)[idx] = ((c >> 8) & 0xF800) | ((c >> 5) & 0x7E0) | ((c >> 3) & 0x1F);
}

// The captured EFB pixel at x, y (RGBA8: a tile holds 32 bytes of AR and 32 of GB).
static inline u32 NandReadRGBA8(int x, int y) {
    int idx = (y % 4) * 4 + ((x % 4) + ((y / 4) * (CDeviceVI::getRenderModeObj()->fbWidth / 4) + x / 4) * 16);
    u8* px = gpCfNandCaptureBufTail + (idx / 16) * 64 + (idx % 16) * 2;
    return (px[0] << 24) | (px[1] << 16) | (px[32] << 8) | px[33];
}

// Downsample the captured EFB copy (RGBA8, render-mode size) into the 164x116
// RGB565 banner texture: nearest source pixel per destination pixel, both
// addressed in 4x4 tile order. Marks the capture done and flushes it.
void NandDownsample(cf::CfNandManager* manager) {
    int w = 164;
    int h = 116;
    u32 size = NandTexSize(w, h);
    f32 scaleX = (f32)CDeviceVI::getRenderModeObj()->fbWidth / (f32)w;
    f32 scaleY = (f32)CDeviceVI::getRenderModeObj()->efbHeight / (f32)h;
    for (int y = 0; y < h; y++) {
        for (int x = 0; x < w; x++) {
            int srcX = NandRound(x * scaleX);
            int srcY = NandRound(y * scaleY);
            u32 c = NandReadRGBA8(srcX, srcY);
            NandWriteRGB565(x, y, w, c);
        }
    }
    gCfNandCaptureState = NAND_CAPTURE_READY;
    DCFlushRange(gpCfNandCaptureBuf, size);
}

// Allocate the capture staging buffers and register the render callback.
void NandAllocBufs() {
    if (gpCfNandCaptureBuf == 0) {
        u32 size1 = NandTexSize(164, 116);
        u16 height = CDeviceVI::getRenderModeObj()->efbHeight;
        u16 width = CDeviceVI::getRenderModeObj()->fbWidth;
        u32 size2 = GXGetTexBufferSize(width, height, (GXTexFmt)6, (GXBool)0, (GXBool)0);
        u32 handle = mtl::MemManager::getHandleMEM2();
        gpCfNandCaptureBuf = (u8*)mtl::MemManager::allocate_tail(handle, size1 + size2, 0x20);
        gpCfNandCaptureBufTail = gpCfNandCaptureBuf + size1;
    }
    gCfNandCaptureState = NAND_CAPTURE_ARMED;
    ::CScn* scn = CfRes_getScene();
    scn->addRenderCB(gpCfNandManager, 4, 0);
}

// Release the capture state: unregister the render callback from the D80
// scene, free the shared texture buffer, drop the capture counter.
void NandTeardown() {
    ::CScn* scn = CfRes_getScene();
    if (scn != 0) {
        scn->removeRenderCB(gpCfNandManager);
    }
    if (gpCfNandCaptureBuf != 0) {
        mtl::MemManager::deallocate(gpCfNandCaptureBuf);
        gpCfNandCaptureBuf = 0;
    }
    gCfNandCaptureState = NAND_CAPTURE_IDLE;
}

// While the counter is armed (1), copy the EFB into the shared texture
// buffer and flush it, then disarm. Body recovered from CfNandManager.ctx.c.
void cf::CfNandManager::cbRenderBefore(CScn*) {
    if (gCfNandCaptureState == NAND_CAPTURE_ARMED) {
        GXSetTexCopySrc(0, 0, CDeviceVI::getRenderModeObj()->fbWidth, (u16)CDeviceVI::getRenderModeObj()->efbHeight);
        GXSetTexCopyDst(CDeviceVI::getRenderModeObj()->fbWidth, (u16)CDeviceVI::getRenderModeObj()->efbHeight, (GXTexFmt)6, (GXBool)0);
        GXCopyTex(gpCfNandCaptureBufTail, 0);
        GXPixModeSync();
        GXInvalidateTexAll();
        u32 size1 = NandTexSize(164, 116);
        u32 size2 = GXGetTexBufferSize(CDeviceVI::getRenderModeObj()->fbWidth, (u16)CDeviceVI::getRenderModeObj()->efbHeight, 6, 0, 0);
        DCFlushRange(gpCfNandCaptureBuf, size1 + size2);
        gCfNandCaptureState = NAND_CAPTURE_COPIED;
    }
}


