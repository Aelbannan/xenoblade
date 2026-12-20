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
int CfRes_isGridLoadIdle();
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
class UnkEvtListEntry;  // full layout below (UnkState_80664268::field_0x10C)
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
struct CREvtMovie;
struct CREvtMovieScript;
void REvtCam_SetupEvent(CREvtCamera* obj, void* eventData,
                              void* elemAddr);
extern "C" void CREvtLight_SetResource(cf::CREvtLight* obj, const char* resourceName, u32 fieldValue);
extern "C" void EvtMovie_TogglePlayback_4BA4(CREvtMovie* obj);
// Imports for EvtSeqSetupObjLists (event-sequence setup): realtime-event arena
// allocator + object ctors (kyoshin/realtimeevt/*.cpp), the name-matching
// helper (CREvtModel.cpp), CfGameManager gates and the vision-arm pair
// (CMenuVision.cpp).
extern "C" CREvtMovie* __ct__Q22cf10CREvtMovieFP16CREvtMovieScript(
    CREvtMovie* obj, CREvtMovieScript* scriptData);
// updatePresentationTick is now cf::CfGameManager::updatePresentationTick().
u32 isVisionMenuActive();
void activateVisionMenu();
extern "C" void EvtMovie_StartPlayback_4980(CREvtMovie* obj);

// Imports for EvtSeqOnFileEvent (async file-event handler): scene dim helper
// (CfObjectImplWalker.cpp) and the menu tag-processor (re)init pair
// (code_8025FB10.cpp).
// Imports for EvtSeqPumpCxStream (fade/arm sequence state): CfGameManager helpers
// (caller shape - retail symbols are Fv) and the voice/UI-system arm helper
// (code_801A929C.cpp).
// Imports for the ctor: menu/event-system singleton gate + arm
// (CMenuEnemyState.cpp).
void* EneSt_GetSingleton();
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
};

// Entry of the 0x14-byte-stride table pointed to by UnkState_80664268::field_0xE4
struct UnkStateEntry_E4 {
    u8 gap00[0x0C];   // 0x00
    u32 field_0x0C;   // 0x0C
    u8 gap10[0x04];   // 0x10
};  // size 0x14

// Element of the table pointed to by UnkState_80664268::field_0xD0.
// EvtSeqGetEntryLimit walks it: entry index = field_0xF8, byte stride = field_0x4,
// then reads the word at +0xC of the selected entry.
struct UnkStateTable_D0 {
    u8 gap00[0x04];   // 0x00
    u32 field_0x4;    // 0x04: byte stride between entries
    u8 gap08[0x04];   // 0x08
    u32 field_0xC;    // 0x0C: count word read by EvtSeqGetEntryLimit
    u32 field_0x10;   // 0x10: size word read by EvtSeqAdvanceSequence
    u32 field_0x14;   // 0x14: size word read by EvtSeqAdvanceSequence
    u8 gap18[0x20];   // 0x18-0x37
    u32 field_0x38;   // 0x38: flag word (bits 0/1/3 read by EvtSeqDispatchObjs)
    f32 field_0x3C;   // 0x3C: fade volume compared by EvtSeqDispatchObjs
};  // size 0x40

// Object whose address is stored in UnkState_80664268::field_0xC4;
// EvtSeqGetC4FlagBit1 reads its +0x4C word.
struct UnkStateC4 {
    u8 gap00[0x4C];   // 0x00
    u32 field_0x4C;   // 0x4C
};  // size 0x50

// Scene view exposing the +0x7C pointer whose target word is OR'd/AND'd by
// EvtSeqDispatchObjs (driven by bits 0/1 of the entry flag word).
struct EvtSeqScn7C {
    u8 gap00[0x7C];
    u32* field_0x7C;
};

// Object whose address is cached in the .sbss pointer spEvtSeqState;
// EvtSeqGetCounter100 / EvtSeqGetCounter104 / EvtSeqGetWalkIndex read its words.
struct UnkState_80664268 {
    u8 gap00[0x5C];                  // 0x00
    u32 field_0x5C;                  // 0x5C: flag word (bits 9/10/19 read below)
    u8 gap60[0x44];                  // 0x60
    u32* field_0xA4;                 // 0xA4: realtime-event list base (array of entries)
    u32 field_0xA8;                  // 0xA8: walk limit (end clamped to this by EvtSeqFindSameNameType3)
    u8 gapAC[0x18];                  // 0xAC
    u32 field_0xC4;                  // 0xC4: base address added to entry offset
    u8 gapC8[0x08];                  // 0xC8
    UnkStateTable_D0* field_0xD0;    // 0xD0: table walked by EvtSeqGetEntryLimit
    u8 gapD4[0x10];                  // 0xD4
    UnkStateEntry_E4* field_0xE4;    // 0xE4: 0x14-stride table (0 when absent)
    u8 gapE8[0x10];                  // 0xE8
    u32 field_0xF8;                  // 0xF8
    u32 field_0xFC;                  // 0xFC
    u32 field_0x100;                 // 0x100
    u32 field_0x104;                 // 0x104
    u8 gap108[0x04];                 // 0x108-0x10B
    UnkEvtListEntry** field_0x10C;   // 0x10C: realtime-event entry pointer list
    s32 field_0x110;                 // 0x110: entry count (signed walk bound)
    u8 field_0x114;                  // 0x114 (byte gate read/stored by EvtSeqCheckEventRunGuard)
    u8 gap115[0x01];                 // 0x115
    u16 field_0x116;                 // 0x116 (halfword read by EvtSeqPublishIdHalfwords)
    u16 field_0x118;                 // 0x118
    u8 gap11C[0x20];                 // 0x11C-0x13B
    u8 field_0x13C[8];               // 0x13C: per-state-index byte counters
                                     // (indexed by field_0xF8-range indices,
                                     // bumped by EvtSeqProbeEvtSlot)
};
extern UnkState_80664268* spEvtSeqState;



// View of the buffer at UnkState_80664268::field_0xC4 exposing the slot
// table base word at +0x80 (EvtSeqProbeEvtSlot compares slot ids against it).
struct EvtSeqC4View80 {
    u8 gap00[0x80];   // 0x00
    u32 field_0x80;   // 0x80
};

// Object at CREvtModel::mPtr1C (EvtSeqProbeEvtSlot): id word at +0x30, eight
// halfword event slots at +0x38, flag word at +0x58.
struct EvtBdabPtr1C {
    u8 gap00[0x30];      // 0x00
    u32 field_0x30;      // 0x30: claimed id word
    u16 field_0x38[8];   // 0x38: halfword slots (low byte = packed id)
    u16 gap48[0x08];     // 0x48-0x57
    u32 field_0x58;      // 0x58: flag word (bit 9 read by EvtSeqProbeEvtSlot)
};


// Object behind UnkState_80664268::field_0xC4: realtime-event walk bounds at
// +0x20 (count base) and +0x28 (start index / run length).
struct UnkStateC4Obj {
    u8 gap00[0x20];   // 0x00
    u32 field_0x20;   // 0x20 (id-list A count, EvtSeqDispatchObjs loop 2)
    u32 field_0x24;   // 0x24 (id-list B count, EvtSeqDispatchObjs loop 3)
    u32 field_0x28;   // 0x28 (start index / id-list C count, EvtSeqDispatchObjs loop 1)
    u8 gap2C[0x08];   // 0x2C-0x33
    u32 field_0x34;   // 0x34 (id-list D count, EvtSeqDispatchObjs loop 4)
    u8 gap38[0x04];   // 0x38-0x3B
    u32 field_0x3C;   // 0x3C (inner-loop bound read by EvtSeqRefreshEventLod)
    u8 gap40[0x08];   // 0x40-0x47
    u32 field_0x48;   // 0x48 (final list count, EvtSeqDispatchObjs loop 5)
};  // size 0x4C

// Name-data block at UnkEvtListEntry::field_0x1C: id word at +0x0C (compared
// against CBdatEntry mNameData by EvtSeqFindEventByNameData), name string at +0x10
// (evtModelDataPtr returns field_0x1C + 0x10).
struct UnkEvtNameData {
    u8 gap00[0x0C];      // 0x00
    u32 field_0x0C;      // 0x0C
    char mName[0x20];    // 0x10
    u32 field_0x30;      // 0x30 (priority word compared by EvtSeqInsertRtEvent)
    u8 gap34[0x1C];      // 0x34
};  // size 0x50

// Realtime-event list entry (UnkState_80664268::field_0xA4): vtable at +0x0
// with the resolve slot at absolute offset 0x14 (MWCC vtables carry a 2-word
// offset-to-top/RTTI header, so that is user-virtual index 3), type word at
// +0x14, name-data pointer at +0x1C (same first 0x20 bytes as CREvtModel).
class UnkEvtListEntry {
public:
    virtual void* vf_0x08(int flag);   // user 0 -> vtable+0x08: release/stop
    virtual void vf_0x0C();   // user 1 -> vtable+0x0C
    virtual void vf_0x10();   // user 2 -> vtable+0x10
    virtual void* vf_0x14();   // user 3 -> vtable+0x14: resolve the name object
    virtual void* vf_0x18();   // user 4 -> vtable+0x18 (EvtSeqUpdateRealtimeEvents busy probe)
    virtual void vf_0x1C();   // user 5
    virtual int vf_0x20();     // user 6
    virtual void* vf_0x24();   // user 7 -> vtable+0x24 (EvtSeqUpdateRealtimeEvents walk call)
    virtual void vf_0x28();   // user 8
    virtual void* vf_0x2C();   // user 9 -> vtable+0x2C (EvtSeqAdvanceSequence match call)
    virtual void vf_0x30();            // user 10 -> vtable+0x30
    virtual void* vf_0x34(void* arg, void* elem);  // user 11 -> vtable+0x34 (EvtSeqDispatchObjs loop 2 call)
    virtual void vf_0x38();   // user 12 -> vtable+0x38
    virtual void* vf_0x3C();   // user 13 -> vtable+0x3C (EvtSeqStopSequence stop call)
    u8 gap04[0x10];            // 0x04-0x13
    s32 field_0x14;            // 0x14: type word (3 = realtime event)
    u32 field_0x18;            // 0x18: flag word (bit 7 read by EvtSeqStopSequence)
    UnkEvtNameData* field_0x1C; // 0x1C: name-data pointer
    u8 gap20[0x1C];            // 0x20-0x3B
    u8 field_0x3C;             // 0x3C: byte gate (EvtSeqRefreshEventLod returns when 0)
    u8 gap3D[0x03];            // 0x3D-0x3F
    u32 field_0x40;            // 0x40: busy flag (tested by EvtSeqIsSameNameType3Busy)
    u8 gap44[0x04];            // 0x44-0x47
    u32 field_0x48;            // 0x48: busy flag (tested by EvtSeqIsSameNameType3Busy)
    u8 gap4C[0x3F0];           // 0x4C-0x43B
    u32 field_0x43C;           // 0x43C: name-data id word read by EvtSeqDispatchObjs
    int SeqIsSameNameType3Busy();
    int SeqCheckRunGate();
};  // size 0x440

// Object returned by UnkEvtListEntry::vf_0x14() on success; its vtable slot
// at absolute offset 0xA8 (user-virtual index 40) yields the final name
// object (only that slot is dispatched here).
class UnkEvtResolved {
public:
    virtual void vf_0x08();
    virtual void vf_0x0C();
    virtual void vf_0x10();
    virtual void vf_0x14();
    virtual void vf_0x18();
    virtual void vf_0x1C();
    virtual void vf_0x20();
    virtual void vf_0x24();
    virtual void vf_0x28();
    virtual void vf_0x2C();
    virtual void vf_0x30();
    virtual void vf_0x34();
    virtual void vf_0x38();
    virtual void vf_0x3C();
    virtual void vf_0x40();
    virtual void vf_0x44();
    virtual void vf_0x48();
    virtual void vf_0x4C();
    virtual void vf_0x50();
    virtual void vf_0x54();
    virtual void vf_0x58();
    virtual void vf_0x5C();
    virtual void vf_0x60();
    virtual void vf_0x64();
    virtual void vf_0x68();
    virtual void vf_0x6C();
    virtual void vf_0x70();
    virtual void vf_0x74();
    virtual void vf_0x78();
    virtual void vf_0x7C();
    virtual void vf_0x80();
    virtual void vf_0x84();
    virtual void vf_0x88();
    virtual void vf_0x8C();
    virtual void vf_0x90();
    virtual void vf_0x94();
    virtual void vf_0x98();
    virtual void vf_0x9C();
    virtual void vf_0xA0();
    virtual void vf_0xA4();
    virtual void* vf_0xA8();   // user 40 -> vtable+0xA8: final name object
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
struct UnkBB38Table {
    u8 gap00[0x04];    // 0x00
    u32 field_0x4;     // 0x04: byte stride between entries
    u8 gap08[0x01];    // 0x08
    u8 field_0x9;      // 0x09
    s16 field_0xA;     // 0x0A
    char mName[0x40];  // 0x0C
};  // size 0x4C

// Type-2 event entry name object (UnkEvtListEntry::field_0x1C): packed
// token word at +0x20 passed to Tok_Unpack by EvtSeqCheckRunGate.
struct UnkEvtName2 {
    u8 gap00[0x20];    // 0x00
    u32 field_0x20;    // 0x20
};  // size 0x24

// Object behind CREvtModel::mPtr1C as read by checkRunGuard: id word at +0x34 (tested against
// 0xFFFFFFFF) and packed halfword at +0x38 (bits 8-15 compared against
// UnkState_80664268::field_0xF8).
struct UnkObj1C80168514 {
    u8 gap00[0x34];    // 0x00
    u32 field_0x34;    // 0x34
    u16 field_0x38;    // 0x38
};  // size 0x3A


// File-event view consumed by EvtSeqOnFileEvent (async OnFileEvent handler): the
// shared monolib CEventFile only declares the head/tail, so expose the mid
// words (type, handle, two argument words, size/flag word).
struct EvtSeqFileEvent {
    s32 field_00;           // +0x00 event type (1 = data loaded)
    u32 field_04;           // +0x04 owning file handle (compared to 0xB8/0xBC/0xFC)
    u8 field_08[0xC - 0x08];
    u32 field_0C;           // +0x0C (arg0 passed to EvtSeqXorSeqBuffer)
    u32 field_10;           // +0x10 (arg1 passed to EvtSeqXorSeqBuffer)
    u32 field_14;           // +0x14 (size/flag compared against the language entry)
};


// View of the field_0xC4 buffer (loaded sequence data): walk limit at +0x38,
// flags halfword at +0x44, per-language 8-byte entries at +0x50.
struct EvtSeqLangEntry {
    u32 field_0x0;   // 0x00
    u32 field_0x4;   // 0x04
};
// Entry of the type-tagged walk tables inside the sequence buffer
// (CTaskREvtSequence::field_0xC4): type word at +0, byte stride at +4; a -1
// type terminates the walk. The type-2/0xb/0xe tables are also viewed as
// UnkStateTable_D0 / UnkE8Table / UnkBB38Table respectively.
struct EvtSeqWalkEntry {
    s32 field_0x0;   // 0x00: entry type (-1 = terminator)
    u32 field_0x4;   // 0x04: byte stride to the next entry
};

// Sequence-buffer view for EvtSeqSetupObjLists: +0x8 locates the first walk
// entry; +0x20..+0x48 hold the per-kind entry counts; +0x4C the flags word.
struct EvtSeqWalkBuf {
    u8 gap00[0x8];    // 0x00
    u32 field_0x8;    // 0x08: offset to the first walk entry
    u8 gap0C[0x14];   // 0x0C-0x1F
    u32 field_0x20;   // 0x20: type-3 (model/effect) count
    u32 field_0x24;   // 0x24
    u32 field_0x28;   // 0x28: camera count
    u8 gap2C[0x08];   // 0x2C-0x33
    u32 field_0x34;   // 0x34: light count
    u8 gap38[0x10];   // 0x38-0x47
    u32 field_0x48;   // 0x48: movie count
    u32 field_0x4C;   // 0x4C: flags word
};  // size 0x50

// Object behind CTaskREvtSequence::field_0xCC (type-1 walk entry): the
// float at +0x10 is compared against the fade volume by EvtSeqSetupObjLists.
struct EvtSeqCC {
    u8 gap00[0x10];   // 0x00
    f32 field_0x10;   // 0x10
};

// Type-3 walk entry (CTaskREvtSequence::field_0xD4): name string at +0x10
// (matched/replaced by EvtSeqSetupObjLists), packed id at +0x20 and type word at
// +0x28.
struct EvtSeqType3Entry {
    u8 gap00[0x10];   // 0x00
    char mName[0x10]; // 0x10: name string
    u32 field_0x20;   // 0x20: packed id written on rename
    u32 field_0x28;   // 0x28: type word (3)
};  // size 0x2C

struct EvtSeqC4Buf {
    u8 gap00[0x38];                 // 0x00
    u32 field_0x38;                 // 0x38: inner-loop bound / walk limit
    u8 gap3C[0x08];                 // 0x3C-0x43
    s16 field_0x44;                 // 0x44: color/type halfword
    u8 gap46[0x0A];                 // 0x46-0x4F
    EvtSeqLangEntry field_0x50[8];  // 0x50: per-language entries
};

// Table at CTaskREvtSequence::field_0xE8 (walked by EvtSeqPumpCxStream and
// EvtSeqUpdateEvtTable): byte stride at +0x4; entries have an id halfword at +0x8, a
// type byte at +0xA, a signed duration halfword at +0xC, a gate halfword at
// +0xE and a signed value byte at +0x10 (data area starts at +0x10).
struct UnkE8Table {
    u8 gap00[0x04];   // 0x00
    u32 field_0x4;    // 0x04: byte stride between entries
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
    resvector<UnkEvtListEntry*> mEvtList; // 0xA4-0xB3 (realtime-event objects)
    u32 field_0xB4;   // 0xB4
    u32 field_0xB8;   // 0xB8 (CFileHandle* stored by EvtSeqBeginFileRead)
    u32 field_0xBC;   // 0xBC (CFileHandle* from readCommonArchiveFile)
    u32 field_0xC0;   // 0xC0 (file-header object; freed by EvtSeqLoadSeqFile)
    u32 field_0xC4;   // 0xC4 (newly allocated buffer, read into by EvtSeqLoadSeqFile)
    u32 field_0xC8;   // 0xC8
    u32 field_0xCC;   // 0xCC
    UnkStateTable_D0* field_0xD0; // 0xD0 (event table walked by EvtSeqAdvanceSequence)
    u32 field_0xD4;   // 0xD4
    u32 field_0xD8;   // 0xD8
    u32 field_0xDC;   // 0xDC
    u32 field_0xE0;   // 0xE0
    u32 field_0xE4;   // 0xE4
    UnkE8Table* field_0xE8;  // 0xE8 (event table walked by EvtSeqPumpCxStream)
    u32 field_0xEC;   // 0xEC
    UnkBB38Table* field_0xF0;  // 0xF0 (event table walked by EvtSeqRefreshEventLod)
    u32 field_0xF4;   // 0xF4
    u32 field_0xF8;            // 0xF8 (event index passed to EvtSeqAdvanceSequence)
    u32 field_0xFC;            // 0xFC (readCommonArchiveFile handle / busy gate)
    u32 field_0x100;           // 0x100
    u32 field_0x104;           // 0x104
    u8 field_0x108;            // 0x108
    u8 field_0x109;            // 0x109 (ctor arms this to 1)
    u32 field_0x10C;           // 0x10C
    u32 field_0x110;           // 0x110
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
    u8 mBuf13C[0x100]; // 0x13C-0x23B (zeroed by the ctor)
    u32 field_0x23C;   // 0x23C (id-list A base; EvtSeqDispatchObjs scratch word)
    u32 field_0x240;   // 0x240 (id-list B base)
    u32 field_0x244;   // 0x244 (id-list C base)
    u32 field_0x248;   // 0x248 (id-list D base)
    u32 field_0x24C;   // 0x24C (entry-table base)
    u8 mCxBuffer[0x8A8]; // 0x250-0xAF7 (CX streaming-uncompression context)
};
} // namespace cf

// Sequence factory (this TU): allocate + construct + register under parent.
cf::CTaskREvtSequence* EvtSeqCreateTask(CProcess* parent, const char* name);

// Sibling in this TU (retail EvtSeqResolveAnmChr, unmangled): resolve a name
// string from a data object into `out`; returns 1 on a hit. C linkage
// (retail unmangled name).
extern "C" int EvtSeqResolveAnmChr(CScnItemAnim* anim, const char* name, s32* out);
// Region-code helper (CTaskEnvironment.cpp): 0/1/2 region code.
// The owning header clashes with this TU's local Env_* views, so keep the
// real C++ identity here.
u32 Env_RegionCode();
// Token unpacker (code_800AA008.cpp): splits a packed word into four outputs.
// C linkage (retail unmangled name).

// CTaskLOD helpers (code_80135FDC.cpp): task id -> active flag. s16 id so the
// call site passes the halfword directly (retail emits lha, no u8 conversion).

// Definitions in this TU (retail unmangled names; the extern "C" decls above
// keep the emitted symbols byte-identical to retail).
// Definitions in this TU (retail unmangled names; the extern "C" decls above
// keep the emitted symbols byte-identical to retail).
extern "C" u32 EvtSeqResolvePackedResId(u32 resId);
extern "C" int EvtSeqCheckRegionStatus(u8* data);
// (memberized: EvtSeqIsSameNameType3Busy -> UnkEvtListEntry::SeqIsSameNameType3Busy; declaration moved into class UnkEvtListEntry)
// (memberized: EvtSeqCheckRunGate -> UnkEvtListEntry::SeqCheckRunGate; declaration moved into class UnkEvtListEntry)
extern "C" int EvtSeqFindResAddr(CScnItemAnim* anim, const char* name, s32* out);
extern "C" int EvtSeqResolveAnmChr2(CScnItemAnim* anim, const char* name, s32* out, s32* out2);
extern "C" int EvtSeqFindResFloat(CScnItemAnim* anim, const char* name, f32* out);
extern "C" void EvtSeqXorSeqBuffer(const char* path, EvtC450Buf* buf, s32 limit);

// Imports for EvtSeqUpdateEvtTable (event-sequence update): minimap/event gates
// (CMiniMap.cpp / CMenuKizunagram.cpp), tag-processor notify (code_8025FB10.cpp)
// and the menu BGM/voice helpers (code_80187F14.cpp / code_801A929C.cpp).
extern "C" s32 MiniMapHasGlobalData();
void MiniMapSetActiveFlag();
void IdTable_SeekIndex(int index);
extern "C" void MenuSnd_SetBGM_89034(const char* name, int flag, float f1, float f2);
extern "C" s32 MenuSnd_RestartBGM_88D34(const char* name, s32 flag, float f1, float f2);


// Imports for EvtSeqUpdateSequence (event-sequence update): scene fade helpers
// (CfObjectImplWalker.cpp).

// ptmf tables copied into field_0x3C by EvtSeqUpdateSeqAlt (retail .data:
// fixed offsets 0x78/0x84/0x90 inside the sBootSeqCallbacks pool).


// Realtime-event camera task helpers (CREvtCamera.cpp) called by
// EvtSeqUpdateSeqAlt's tail.
void REvtCam_ActivateTasks(int flag);
void REvtCam_ActivateLodTasks();

// ---- Imports for EvtSeqStartSequence (event-sequence start) ----
// Base event-name string getter (CTaskREvent.cpp; retail returns the pointer
// as a u32).
const char* evtGetBaseNameAddr();
// Scene alloc-handle getter (CTaskGame.cpp).
// BGM stream starter (CTaskGame.cpp): volume arrives in f1.
extern "C" void CTaskGame_openStream(u32 a1, const char* path, float volume, u32 handle, u32 a4,
                              u32 a5, u32 a6);
// Fade-volume scale source (CTaskREvent.cpp): returns a float in f1.
extern "C" f32 evtCalcStreamVolume();

// Halfword id pair at the head of the field_0xC4 buffer (published to
// CfGameManager / the global sda by EvtSeqStartSequence when both are >= 0).
struct EvtSeqC4Pair {
    u8 gap00[0x40];   // 0x00
    s16 field_0x40;   // 0x40: id halfword A
    s16 field_0x42;   // 0x42: id halfword B
};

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

