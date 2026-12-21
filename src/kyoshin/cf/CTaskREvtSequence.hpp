#pragma once
#include "kyoshin/code_8025FB10.hpp"

#include <types.h>
#include "kyoshin/cf/CfGameManagerData.hpp"  // H3 label-owner decl (gmScene; gmGameFlags)
#include "kyoshin/cf/EvtSeqApi.hpp"
#include "kyoshin/cf/CTaskEnvironment.hpp"  // Env_SetClock (real owner)
#include "kyoshin/menu/MenuSndApi.hpp"
#include "kyoshin/CUIBattleManager.hpp"
#include "monolib/work/CTTask.hpp"
#include "monolib/work/IWorkEvent.hpp"
#include "monolib/util/FixStr.hpp"
#include "monolib/util/resvector.hpp"

void TextState_DrawStaged();
float MaruShadowLoadGlobalFloat();
u8* getGlobalSda(void);
void MaruShadowStoreGlobalFloat(float v);
// UI-state flag toggle used by EvtSeqBeginFileRead (defined in CInfoCf.cpp).
// EvtSeqSetBgmGateFlag (this unit) toggles a flag and fades BGM (menu sound system).
void EvtSeqSetBgmGateFlag(int a);

// Imports for EvtSeqBootSequence (event-sequence boot): sequence-system / UI gates
// (C-linkage, retail unmangled names), CfGameManager helpers, the id getter
// and the sound-system flag arm.
int UIBattleHasPendingLoads();
u32 getReloadParam2();
void gmWalkByMask(void* arg);
// Event-manager readiness check (defined at global scope in CTaskREvent.cpp,
// so C++ linkage mangles it back to the retail isEventPending__Fv).
u32 isEventPending();

// CProcess base destructor (retail __dt__8CProcessFv).
class CProcess;
extern "C" void __dt__8CProcessFv(CProcess* obj, int flag);
// Realtime-event arena allocator (initEvtMemArena / allocEvtMemAligned).
#include "kyoshin/realtimeevt/CREvtMem.hpp"
#include "kyoshin/realtimeevt/CREvtLight.hpp"
#include "kyoshin/realtimeevt/CREvtCamera.hpp"
#include "kyoshin/realtimeevt/CREvtEffect.hpp"
#include "kyoshin/realtimeevt/CREvtMovie.hpp"
#include "kyoshin/realtimeevt/CREvtRecord.hpp"
#include "kyoshin/realtimeevt/CREvtModel.hpp"

// .sbss presentation/mode flag (co-op secondary mode bitfield)
extern u32 gmPauseFlags;

// .sbss event-sequence flag word (bit 25 cleared by Term)
extern u32 gEventSequenceFlags;

#include "monolib/scn/CScn.hpp"
#include "monolib/scn/IScnRender.hpp"
#include "nw4r/g3d/res/g3d_resanmchr.h"
#include "libs/monolib/src/scn/CScnItemAnim.hpp"





// String pool used by EvtSeqCheckRegionStatus: name string at +0x5D passed to
// EvtSeqResolveAnmChr (retail .data:0x80503098).
extern char lbl_eu_80503098[];

// Imports for the event-sequence batch targets (flat retail names, declared
// per this header's existing C-linkage pattern).
// Forward decls so the extern "C" imports below can name the return/arg
// types before their full definitions.
// seedReloadTmr: reload-count selector (CfResReloadImpl.cpp).
extern "C" void seedReloadTmr(u32 type);

// (CREvtCamera.cpp / CTaskREvent.cpp).
u32 evtGetManagerAddr();
extern "C" void evtTeardownActive();
// CCharVoiceMan_FlushAll: voice-event manager reset (CCharVoiceMan.cpp).
void CCharVoiceMan_FlushAll();
// Tok_ParseFile: path -> packed id (code_800AA008.cpp; flat retail name).
extern "C" u32 Tok_ParseFile(const char* path);

// Imports for EvtSeqDispatchObjs (event-sequence dispatch): the four realtime-event
// object setup helpers (kyoshin/realtimeevt/*.cpp). The third argument is the
// address of the id-list element (the callees store it into +0x43C/+0x1C
// etc.).
// Imports for EvtSeqSetupObjLists (event-sequence setup): realtime-event arena
// allocator + object ctors (kyoshin/realtimeevt/*.cpp), the name-matching
// helper (CREvtModel.cpp), CfGameManager gates and the vision-arm pair
// (CMenuVision.cpp).
// updatePresentationTick is now cf::CfGameManager::updatePresentationTick().
u32 isVisionMenuActive();
void activateVisionMenu();

// Imports for EvtSeqOnFileEvent (async file-event handler): scene dim helper
// (CfObjectImplWalker.cpp) and the menu tag-processor (re)init pair
// (code_8025FB10.cpp).
// Imports for EvtSeqPumpCxStream (fade/arm sequence state): CfGameManager helpers
// (caller shape - retail symbols are Fv) and the voice/UI-system arm helper
// (code_801A929C.cpp).
// Imports for the ctor: menu/event-system singleton gate + arm
// (CMenuEnemyState.cpp).
// ResFile entry-count getter called on the raw file base + 0xC (retail emits
// addi+bl with no ResFile object spill; CREvtModel precedent).





// .sdata string extension marker used by EvtSeqXorSeqBuffer's filename strip
// (retail .sdata:0x806623C0, size 2).
extern char sDotExtStr[2];
extern char sEvtSeqFileExtMarker[4];

// .sbss event-window halfword toggled by EvtSeqPumpCxStream (bit 0).
extern u16 gEventWindowFlags;

// .sdata2 BGM volume used by EvtSeqPumpCxStream's fade calls.

// Object behind CScn+0x5C: float written at +0xD4 by EvtSeqFinishSequence.
struct UnkScn5C {
    u8 gap00[0xD4];   // 0x00
    f32 field_0xD4;   // 0xD4
};

// Layout view of CScn exposing the +0x5C pointer (EvtSeqFinishSequence writes
// through it). Mirrors the monolib CScn head (CTTask + IWorkEvent).
struct EvtSeqScnView {
    u8 gap00[0x5C];       // 0x00
    UnkScn5C* field_0x5C; // 0x5C
};

// Pointer at CTaskREvtSequence::field_0x120: walk header of the loaded
// sequence buffer. The word offsets at +0x14..+0x28 locate the entry table
// and the four id lists inside the buffer (EvtSeqDispatchObjs); EvtSeqAdvanceSequence
// advances the cursor by the +0x28 offset.
struct UnkSeq120 {
    u8 gap00[0x14];   // 0x00
    u32 field_0x14;   // 0x14: offset to the 0x14-byte entry table
    u32 field_0x18;   // 0x18: offset to id-list A (+0xC data start)
    u32 field_0x1C;   // 0x1C: offset to id-list B (+0xC data start)
    u32 field_0x20;   // 0x20: offset to id-list C (+0xC data start)
    u32 field_0x24;   // 0x24: offset to id-list D (+0xC data start)
    u32 field_0x28;   // 0x28: walk cursor advance (EvtSeqAdvanceSequence)

    // Data block at `offset` from the start of the step.
    template <typename T> T* GetData(u32 offset) { return EvtSeqOffsetPtr<T>(this, offset); }
    // Bind list at `offset`: elements follow its 0xC-byte header.
    template <typename T> T* GetBindList(u32 offset) { return EvtSeqOffsetPtr<T>(GetData<u8>(offset), 0xC); }
};


// Entry of the 0x14-byte-stride table pointed to by CTaskREvtSequence::field_0xE4
struct UnkStateEntry_E4 : CREvtRecord {
    u8 gap08[0x04];   // 0x08
    u32 field_0x0C;   // 0x0C
    u8 gap10[0x04];   // 0x10
};  // size 0x14

// Element of the table pointed to by CTaskREvtSequence::field_0xD0.
// EvtSeqGetEntryLimit walks it: entry index = field_0xF8, byte stride = field_0x4,
// then reads the word at +0xC of the selected entry.
struct UnkStateTable_D0 : CREvtRecord {
    u8 gap08[0x04];   // 0x08
    u32 field_0xC;    // 0x0C: count word read by EvtSeqGetEntryLimit
    u32 field_0x10;   // 0x10: size word read by EvtSeqAdvanceSequence
    u32 field_0x14;   // 0x14: size word read by EvtSeqAdvanceSequence
    u8 gap18[0x20];   // 0x18-0x37
    u32 field_0x38;   // 0x38: flag word (bits 0/1/3 read by EvtSeqDispatchObjs)
    f32 field_0x3C;   // 0x3C: fade volume compared by EvtSeqDispatchObjs
};  // size 0x40

// Per-language 8-byte entry of the sequence data (text block offset at +0).
struct EvtSeqLangEntry {
    u32 field_0x0;   // 0x00
    u32 field_0x4;   // 0x04
};

// The loaded sequence data (CTaskREvtSequence::field_0xC4, read in by
// EvtSeqLoadSeqFile): +0x8 locates the first type-tagged walk entry, +0x20..
// +0x48 hold the per-kind entry counts / walk bounds, +0x40/+0x42 the id
// halfword pair, +0x4C the flags word, +0x50 one entry per language (0-5)
// and +0x80 the slot-table base id.
struct EvtSeqData {
    u8 gap00[0x8];                  // 0x00
    u32 field_0x8;                  // 0x08: offset to the first record

    CREvtRecord* GetFirstRecord() { return EvtSeqOffsetPtr<CREvtRecord>(this, field_0x8); }

    u8 gap0C[0x14];                 // 0x0C-0x1F
    u32 field_0x20;                 // 0x20: type-3 (model/effect) count / id-list A count
    u32 field_0x24;                 // 0x24: id-list B count
    u32 field_0x28;                 // 0x28: camera count / start index / id-list C count
    u8 gap2C[0x08];                 // 0x2C-0x33
    u32 field_0x34;                 // 0x34: light count / id-list D count
    u32 field_0x38;                 // 0x38: inner-loop bound / walk limit
    u32 field_0x3C;                 // 0x3C: inner-loop bound (EvtSeqRefreshEventLod)
    s16 field_0x40;                 // 0x40: id halfword A
    s16 field_0x42;                 // 0x42: id halfword B
    s16 field_0x44;                 // 0x44: color/type halfword
    u8 gap46[0x02];                 // 0x46-0x47
    u32 field_0x48;                 // 0x48: movie count / final list count
    u32 field_0x4C;                 // 0x4C: flags word
    EvtSeqLangEntry field_0x50[6];  // 0x50: per-language entries
    u32 field_0x80;                 // 0x80: slot-table base id
};

// Scene view exposing the +0x7C pointer whose target word is OR'd/AND'd by
// EvtSeqDispatchObjs (driven by bits 0/1 of the entry flag word).
struct EvtSeqScn7C {
    u8 gap00[0x7C];
    u32* field_0x7C;
};





// File-header object at CTaskREvtSequence::field_0xC0: size word at +0x18,
// flags halfword at +0x46 (both read by EvtSeqLoadSeqFile).
struct UnkFileHeader {
    u8 gap00[0x18];   // 0x00
    u32 field_0x18;   // 0x18
    u8 gap1C[0x2A];   // 0x1C-0x45
    u16 field_0x46;   // 0x46
};  // size 0x48

// Table at cf::CTaskREvtSequence::field_0xF0 (walked by EvtSeqRefreshEventLod):
// byte stride at +0x4; each entry has a byte at +0x9, a signed halfword at
// +0xA and a name string at +0xC.
struct UnkBB38Table : CREvtRecord {
    u8 gap08[0x01];    // 0x08
    u8 field_0x9;      // 0x09
    s16 field_0xA;     // 0x0A
    char mName[0x40];  // 0x0C
};  // size 0x4C



// Object behind CTaskREvtSequence::field_0xCC (type-1 walk entry): the
// float at +0x10 is compared against the fade volume by EvtSeqSetupObjLists.
struct EvtSeqCC : CREvtRecord {
    u32 field_0x8;    // 0x08: sequence step count (UpdateSeqAlt while F8+1 < this)
    u8 gap0C[0x4];    // 0x0C
    f32 field_0x10;   // 0x10
};


// Table at CTaskREvtSequence::field_0xE8 (walked by EvtSeqPumpCxStream and
// EvtSeqUpdateEvtTable): byte stride at +0x4; entries have an id halfword at +0x8, a
// type byte at +0xA, a signed duration halfword at +0xC, a gate halfword at
// +0xE and a signed value byte at +0x10 (data area starts at +0x10).
struct UnkE8Table : CREvtRecord {
    u16 field_0x8;    // 0x08: entry id (matched against field_0x104)
    u8 field_0xA;     // 0x0A: entry type (1/2/3/5/7 handled by EvtSeqUpdateEvtTable)
    u8 gap0B;         // 0x0B
    s16 field_0xC;    // 0x0C: signed duration (frames when negative)
    u16 field_0xE;    // 0x0E: gate halfword (type-2 entries)
    s8 field_0x10;    // 0x10: signed value (type-5 entries)

    enum EntryType {
        EVT_SEQ_ENTRY_TYPE_BGM_SET = 1,
        EVT_SEQ_ENTRY_TYPE_BGM_RESTART = 2,
        EVT_SEQ_ENTRY_TYPE_BGM_STOP = 3,
        EVT_SEQ_ENTRY_TYPE_WINDOW_FLAG_SET = 4,
        EVT_SEQ_ENTRY_TYPE_SLOT_VOLUME = 5,
        EVT_SEQ_ENTRY_TYPE_WINDOW_FLAG_6 = 6,
        EVT_SEQ_ENTRY_TYPE_RESTRICT = 7
    };
};

// CFileHandle word at +0x8 read by EvtSeqOnFileEvent (CX stream size/state).
struct EvtSeqHandle8 {
    u8 gap00[0x08];
    u32 field_0x8;
};

// Buffer encrypted in place by EvtSeqXorSeqBuffer (retail arg1): the cipher writes
// bytes at [buf, buf->field_0x10 + 0x800).
struct EvtC450Buf {
    u8 gap00[0x10];
    u8* field_0x10;  // +0x10: end-of-buffer marker (end = field_0x10 + 0x800)
};

// Type-0xa record (CTaskREvtSequence::field_0xE0): subtitle stream name at
// +0xC, appended to the base event path by EvtSeqStartSequence.
struct EvtSeqSubtitleRecord : CREvtRecord {
    u8 gap08[0x04];   // 0x08
    char mName[1];    // 0x0C
};

namespace cf {

class CTaskREvtSequence : public CTTask<CTaskREvtSequence>, IWorkEvent, IScnRender {
public:
    CTaskREvtSequence(const char* name);
    virtual ~CTaskREvtSequence();
    virtual void Init();
    virtual void Term();
    virtual void Draw();
    virtual bool OnFileEvent(CEventFile* ev);
    virtual void cbRenderBefore(CScn* scene);

    // Move-callback states (installed into CTTask::mMoveFunc).
    void BootSequence();
    void BeginFileRead();
    void LoadSeqFile();
    void SetupObjLists();
    void UpdateRealtimeEvents();
    void PumpCxStream();
    void StartSequence();
    void UpdateSeqAlt();
    void UpdateSequence();
    void FinishSequence();
    void AdvanceSequence(u32 idx);
    void DispatchObjs();
    void StopSequence();
    void UpdateEvtTable();
    void RefreshEventLod();

    //0x000-0x054 CTTask
    //0x054-0x058 IWorkEvent
    //0x058-0x05C IScnRender
    u32 field_0x5C;   // 0x5C (flag word; bits 2/4 handled by AdvanceSequence)
    ml::FixStr<64> mPath; // 0x60-0xA3 (sequence file name)
    resvector<cf::CREvtObj*> mEvtList; // 0xA4-0xB3 (realtime-event objects)
    u32 field_0xB4;   // 0xB4
    CFileHandle* field_0xB8;  // 0xB8 (header read issued by BeginFileRead)
    CFileHandle* field_0xBC;  // 0xBC (sequence-data read from readCommonArchiveFile)
    UnkFileHeader* field_0xC0; // 0xC0 (file-header buffer; freed by LoadSeqFile)
    EvtSeqData* field_0xC4; // 0xC4 (newly allocated buffer, read into by EvtSeqLoadSeqFile)
    u32 field_0xC8;   // 0xC8
    EvtSeqCC* field_0xCC;     // 0xCC (type-1 walk entry)
    UnkStateTable_D0* field_0xD0; // 0xD0 (event table walked by EvtSeqAdvanceSequence)
    CREvtModelParam* field_0xD4; // 0xD4 (type-3 records: models)
    CREvtParam* field_0xD8;       // 0xD8 (type-5 records: effects)
    CREvtRecord* field_0xDC;      // 0xDC (type-4 records: cameras)
    EvtSeqSubtitleRecord* field_0xE0; // 0xE0 (type-0xa record: subtitle stream)
    UnkStateEntry_E4* field_0xE4; // 0xE4 (type-6 walk entry: 0x14-stride table, 0 when absent)
    UnkE8Table* field_0xE8;  // 0xE8 (event table walked by EvtSeqPumpCxStream)
    CREvtRecord* field_0xEC;      // 0xEC (type-0xc records: lights)
    UnkBB38Table* field_0xF0;  // 0xF0 (event table walked by EvtSeqRefreshEventLod)
    CREvtMovieScript* field_0xF4; // 0xF4 (type-0xf records: movies)
    u32 field_0xF8;            // 0xF8 (event index passed to EvtSeqAdvanceSequence)
    CFileHandle* field_0xFC;   // 0xFC (sequence-chunk read handle / busy gate)
    u32 field_0x100;           // 0x100
    u32 field_0x104;           // 0x104
    u8 field_0x108;            // 0x108
    u8 field_0x109;            // 0x109 (ctor arms this to 1)
    cf::CREvtModel** field_0x10C; // 0x10C (realtime-event entry pointer list, 0x400 bytes)
    s32 field_0x110;           // 0x110 (entry count of field_0x10C)
    u8 field_0x114;            // 0x114 (byte cleared by EvtSeqUpdateRealtimeEvents)
    u8 field_0x115;            // 0x115 (Term tests this byte)
    u16 field_0x116;  // 0x116 (id halfword pair published by EvtSeqBootSequence)
    u16 field_0x118;  // 0x118
    u8 gap11A[0x02];  // 0x11A-0x11B
    u32 field_0x11C;  // 0x11C (getEvtMemSlot arena pointer)
    UnkSeq120* field_0x120;    // 0x120 (walk cursor advanced by EvtSeqAdvanceSequence)
    u32 field_0x124;  // 0x124 (CX stream position written by EvtSeqOnFileEvent)
    u32 field_0x128;  // 0x128 (arena chunk size from initEvtMemArena)
    f32 field_0x12C;  // 0x12C (Init stores MaruShadowLoadGlobalFloat() here)
    u32 field_0x130;  // 0x130 (zero-check by EvtSeqAdvanceSequence)
    u16 field_0x134;  // 0x134 (sequence id halfword from getReloadParam2)
    u8 gap136[0x02];  // 0x136-0x137
    u32 field_0x138;  // 0x138 (frame counter incremented by EvtSeqUpdateRealtimeEvents)
    u8 mBuf13C[0x100]; // 0x13C-0x23B (zeroed by the ctor; per-state-index byte
                       // counters bumped by EvtSeqProbeEvtSlot)
    EvtSeqModelBind* field_0x23C;  // 0x23C (model bind list, cached by DispatchObjs)
    EvtSeqEffectBind* field_0x240; // 0x240 (effect bind list)
    EvtSeqCamBind* field_0x244;    // 0x244 (camera bind list)
    EvtSeqLightBind* field_0x248;  // 0x248 (light bind list)
    UnkStateEntry_E4* field_0x24C; // 0x24C (bind data table)
    u8 mCxBuffer[0x8A8]; // 0x250-0xAF7 (CX streaming-uncompression context)
};
} // namespace cf

// The live sequence task (set by the ctor, cleared by the dtor).
extern cf::CTaskREvtSequence* spEvtSeqState;

// Sequence factory (this TU): allocate + construct + register under parent.

// Region-code helper (CTaskEnvironment.cpp): 0/1/2 region code.
// The owning header clashes with this TU's local Env_* views, so keep the
// real C++ identity here.
u32 Env_RegionCode();
// Token unpacker (code_800AA008.cpp): splits a packed word into four outputs.
// C linkage (retail unmangled name).

// CTaskLOD helpers (code_80135FDC.cpp): task id -> active flag. s16 id so the
// call site passes the halfword directly (retail emits lha, no u8 conversion).


// Imports for EvtSeqUpdateEvtTable (event-sequence update): minimap/event gates
// (CMiniMap.cpp / CMenuKizunagram.cpp), tag-processor notify (code_8025FB10.cpp)
// and the menu BGM/voice helpers (code_80187F14.cpp / code_801A929C.cpp).
extern "C" s32 MiniMapHasGlobalData();
void MiniMapSetActiveFlag();
void IdTable_SeekIndex(int index);


// Imports for EvtSeqUpdateSequence (event-sequence update): scene fade helpers
// (CfObjectImplWalker.cpp).

// ptmf tables copied into field_0x3C by EvtSeqUpdateSeqAlt (retail .data:
// fixed offsets 0x78/0x84/0x90 inside the sBootSeqCallbacks pool).


// Realtime-event camera task helpers (CREvtCamera.cpp) called by
// EvtSeqUpdateSeqAlt's tail.
void REvtCam_ActivateTasks(int flag);
void REvtCam_ActivateLodTasks();

// ---- Imports for EvtSeqStartSequence (event-sequence start) ----
// Base event-name string getter (CTaskREvent.cpp).
const char* evtGetBaseNameAddr();
// Scene alloc-handle getter (CTaskGame.cpp).
// BGM stream starter (CTaskGame.cpp): volume arrives in f1.
extern "C" void CTaskGame_openStream(u32 a1, const char* path, float volume, u32 handle, u32 a4,
                              u32 a5, u32 a6);
// Fade-volume scale source (CTaskREvent.cpp): returns a float in f1.
extern "C" f32 evtCalcStreamVolume();

// ---- Imports for EvtSeqStopSequence (event-sequence teardown / Term body) ----
class CFileHandle;
extern "C" void MapModel_EnablePoints();
void CTaskGame_resetStream();
// Static shutdown for the shared menu-text state (code_8025FB10.cpp).
void __dt__80261B1C();
extern "C" void CUICfManager_createQueuedMenus();
extern "C" u32 CUICfManager_queueEventMenu();
CUIBattleChild* UIBattleCreateVisionMenu(u32 arg);
extern "C" void updateScnCounter__FUl(u32 arg);

// Event-task object behind evtGetManagerAddr(): teardown-arm word at +0x1B8.
struct EvtSeqMgrTaskView {
    u8 gap00[0x1B8];
    u32 field_0x1B8;
};

