#pragma once
#include "kyoshin/cf/CtrlRemoteApi.hpp"
#include "kyoshin/cf/EvtSeqApi.hpp"

class CScnItemCamera;

#include <types.h>

#include "monolib/work/CTTask.hpp"
#include "monolib/lib/CLibCri.hpp"
#include "monolib/core/CViewFrame.hpp" // ml::CRect
#include "monolib/device/CDeviceVI.hpp"
#include "monolib/device/CDeviceVICb.hpp"
#include "monolib/scn/CScn.hpp"
#include "monolib/scn/IScnRender.hpp"
#include "monolib/work/CProcess.hpp"
#include "monolib/math.hpp"
#include "kyoshin/CGame.hpp"
#include "kyoshin/cf/CfGameManager.hpp"
#include "kyoshin/cf/IFlagEvent.hpp"
#include "kyoshin/cf/CInfoCf.hpp"
#include "monolib/work/IWorkEvent.hpp"
#include "kyoshin/realtimeevt/CREvtMem.hpp"
#include "kyoshin/code_80296898.hpp"
#include <revolution/wpad/WPAD.h>
#include <revolution/vi/vi.h>

u32 isEventPending();

class CScnNw4r;
class CView;
class CFileHandle;
class CEventFile;

namespace cf {
class CTaskREvent;
}

// Object pointed at by cf::CTaskREvent::field_0xB0; only byte +0x39 is touched
// (evtTeardownActive clears it to 1 while tearing an event down).
struct CEventMgrB0 {
    u8 field_0x00[0x39];
    u8 field_0x39;          // +0x39 byte flag
};

// 32-slot event data table filled by evtInitDataTable: byte slots at +0x00
// (0x28 each, 20-byte sub-slots set to 1) and word slots at +0x500 (0x20
// each, 16-byte sub-slots zeroed), plus per-slot u8/u16 flags.
struct CEventDataTable {
    struct ByteSlot {
        u8 data[0x14];
    };
    struct WordSlot {
        u32 data[4];
    };
    ByteSlot mBytes[32][2];  // +0x000 (32 x 0x28)
    WordSlot mWords[32][2];  // +0x500 (32 x 0x20)
    u8 mFlags900[32];        // +0x900
    u16 mIds920[32];         // +0x920
};

// Event-file view consumed by cf::CTaskREvent::OnFileEvent. The
// shared monolib CEventFile only declares the head/tail; this TU reads the
// mid fields (type, handle, packed word, data buffer).
struct CTaskREventFileEvent {
    s32 field_00;           // +0x00 event type (1 = data loaded)
    CFileHandle* field_04;  // +0x04 owning file handle
    u8 field_08[0xC - 0x08];
    u32 field_0C;           // +0x0C
    u32 field_10;           // +0x10 loaded-data buffer pointer
};

// Loaded event-data buffer walked by OnFileEvent: entries start at +0x08
// (an offset into the buffer), count at +0x20.
struct CTaskREventDataBuf {
    u8 field_0x00[0x8];
    u32 field_0x8;          // +0x08 offset of the first entry
    u8 field_0xC[0x20 - 0xC];
    u32 field_0x20;         // +0x20 entry count
};

// Linked-list entry inside the event-data buffer (id -1 terminates the walk,
// id 3 is the target record; size advances to the next entry).
struct CTaskREventDataEntry {
    s32 field_0x0;          // +0x00 record id
    u32 field_0x4;          // +0x04 size (advance to next)
    u8 field_0x8[0x20 - 0x8];
    u32 field_0x20;         // +0x20 packed word passed to Tok_Unpack
    u8 field_0x24[0x28 - 0x24];
    u32 field_0x28;         // +0x28 parse flag (1 = parse)
};

// Character/party data blob behind CtrlRemote_GetFileEventIds (recovered layout; only the
// regions this TU reads are declared). Byte rows at +0x388B are
// [index][row][col] (8 rows of 5 bytes, row 0 unused), word rows
// at +0x3D8C are [index][row], then per-index byte flags and halfwords.
struct CEventCharBlob {
    u8 field_0x00[0x388B];
    u8 mByteRows[32][8][5];   // +0x388B ([index][row][col])
    u8 field_0x3D8B;          // +0x3D8B
    u32 mWordRows[32][8];     // +0x3D8C (32 x 0x20)
    u8 field_0x418C[0x4190 - 0x418C];
    u8 mByteFlags[32];        // +0x4190
    u16 mHalfSlots[32];       // +0x41B0
};

// CtrlRemote_GetFileEventIds returns the CtrlObjectParamWork buffer; this TU
// walks its event-table region (+0x3890) through this offset view, funnelled
// through one cast helper until the CEventDataTable layout is recovered.
inline CEventCharBlob* evtCharBlob() {
    return reinterpret_cast<CEventCharBlob*>(CtrlRemote_GetFileEventIds());
}

// View of the embedded sub-object dispatched by cf::CTaskREvent::Move():
// only the vtable slot 0x168 (index 88) fade call is exercised.
struct REvtMoveSub {
    virtual void* m00(); virtual void* m01(); virtual void* m02(); virtual void* m03();
    virtual void* m04(); virtual void* m05(); virtual void* m06(); virtual void* m07();
    virtual void* m08(); virtual void* m09(); virtual void* m10(); virtual void* m11();
    virtual void* m12(); virtual void* m13(); virtual void* m14(); virtual void* m15();
    virtual void* m16(); virtual void* m17(); virtual void* m18(); virtual void* m19();
    virtual void* m20(); virtual void* m21(); virtual void* m22(); virtual void* m23();
    virtual void* m24(); virtual void* m25(); virtual void* m26(); virtual void* m27();
    virtual void* m28(); virtual void* m29(); virtual void* m30(); virtual void* m31();
    virtual void* m32(); virtual void* m33(); virtual void* m34(); virtual void* m35();
    virtual void* m36(); virtual void* m37(); virtual void* m38(); virtual void* m39();
    virtual void* m40(); virtual void* m41(); virtual void* m42(); virtual void* m43();
    virtual void* m44(); virtual void* m45(); virtual void* m46(); virtual void* m47();
    virtual void* m48(); virtual void* m49(); virtual void* m50(); virtual void* m51();
    virtual void* m52(); virtual void* m53(); virtual void* m54(); virtual void* m55();
    virtual void* m56(); virtual void* m57(); virtual void* m58(); virtual void* m59();
    virtual void* m60(); virtual void* m61(); virtual void* m62(); virtual void* m63();
    virtual void* m64(); virtual void* m65(); virtual void* m66(); virtual void* m67();
    virtual void* m68(); virtual void* m69(); virtual void* m70(); virtual void* m71();
    virtual void* m72(); virtual void* m73(); virtual void* m74(); virtual void* m75();
    virtual void* m76(); virtual void* m77(); virtual void* m78(); virtual void* m79();
    virtual void* m80(); virtual void* m81(); virtual void* m82(); virtual void* m83();
    virtual void* m84(); virtual void* m85(); virtual void* m86(); virtual void* m87();
    virtual void vfn88(f32 v);   // index 88 -> vtable 0x168 (fade)
};

// Battle gate object behind REvtActor::field_0x3F34 (bit 0x10 of +0x7A4).
struct REvtGateObj {
    u8 _00[0x7A4];
    u32 field_0x7A4;
};

// Actor/move-object view walked by Move()'s battle fade loops.
struct REvtActor {
    u8 _0000[0x3E9C];
    REvtMoveSub mSub;                       // +0x3E9C (own vtable)
    u8 _3EA0[0x3F0C - 0x3EA0];
    u32 field_0x3F0C;                       // packed word for Tok_Unpack
    u8 _3F10[0x3F34 - 0x3F10];
    REvtGateObj* field_0x3F34;
};

// Circular list node over actors (+0x00 next, +0x08 item).
struct REvtListNode {
    REvtListNode* next;
    REvtActor* item;
};
struct REvtListHead { REvtListNode* first; };

// Manager view returned by getGimmickListHead/getGimmickList (+0x04 list head).
struct REvtMgrView {
    u8 _00[0x4];
    REvtListHead* list;
};

// Data symbols (retail linker names - global scope, no extern "C" needed)
extern const char* gpEventBaseName; // base event-name string (evtGetBaseNameAddr returns it as u32)
extern u32 gStreamVolumeLevel;
extern u16 gmGlobalFlag42; // OnFileEvent expected event-id halfword
extern u16 gmGlobalFlag44; // OnFileEvent expected event-id halfword
// Event-name table blob (retail .data:0x80530300): byte table at +0x130
// indexes the pointer table at +0x98; the +0x158 pointer table is indexed
// directly by the event id.
extern u8 lbl_eu_80530300[];
extern cf::CTaskREvent* gEventMgr; // the live event task (set by the ctor, cleared by the dtor)
extern u32 gAutoSleepState; // auto-sleep/dimming state word written by the ctor + siblings
// Frame-target word: getTargetFramerate() * 300 (ctor + evtSyncBusyDimming/80166150).
extern u32 gEventFrameCounter[2];
extern u32 gmPauseFlags; // event flag word (bit7 tested by isEventPending)
extern const char lbl_eu_80503008[];  // Init: base string copied into each entry
// Init: 0xAE suffix strings appended to each entry (walked by pointer).
extern const char* lbl_eu_80530458[];
// Event-name suffix table walked by evtLookupEntryWord (32 const char* entries).
extern const char* lbl_eu_80530710[];
// 0x26-byte array shuffled by evtBeginShuffledSeq (retail .data:0x80530430).
extern u8 gEventShuffleOrder[];
// C-linkage imports (retail symbol names - keep linkage/signatures verbatim)
extern "C" {
    int evtIsBusyBitSet();
    void evtClearMoviePause();
    float evtCalcStreamVolume();
    int evtIsMoviePaused();
    void evtSetAutoSleepFlag(cf::CTaskREvent* mgr, u32 arg);
    // Value-returning tail call through the CRI movie controller: CLibCri.hpp
    // declares isMovieGlobalPaused as void, but retail evtIsMoviePaused performs a
    // value tail call through it, so import the mangled symbol with an
    // explicit value signature.
    u32 isMovieGlobalPaused__7CLibCriFv(CLibCri* self);
    void evtStopMoviePlayback();
    void evtUpdateBusyDimming(cf::CTaskREvent* self, int arg);
    void evtSyncBusyDimming(cf::CTaskREvent* task, int arg);
    void evtFillCharEntry(u32 index);
    // CRI movie-player setup: retail evtStartMoviePlayback passes 4 extra words even
    // though the retail symbol is Fv; declared here with the caller's shape.
    CLibCri* startMovie__7CLibCriFv(const char* self, u32 memHandle, u32 buffer, int flag, int zero);

    void evtStartMoviePlayback(const char* path, int flag, u8* handle);
    int evtIsFullyIdle();
    void evtTeardownActive();
    void evtInitDataTable(CEventDataTable* self);
    u32 evtLookupCmdWord(const char* key, u32 type, u32 slot);
    // Targets defined in this TU (declared here so the definitions keep C
    // linkage and emit the retail unmangled symbol names).
    int evtIsActiveSeq();
    void evtUpdateSequenceKick();
    int evtLookupEntryWord(const char* key, int slot);
    int evtBeginShuffledSeq();
    // Event-file load kick (C linkage keeps the retail unmangled symbol).
    int evtStartSeqFromPath(const char* path, int arg1, int arg2);
    // Imports for evtUpdateSequenceKick


    // Imports for cf::CTaskREvent::cbRenderBefore
    // (CView::getCurrentView() is the real member, declared by CView.hpp.)

    void renderMovie__7CLibCriFv(CLibCri* self, ml::CRect& rect);

    // Imports for evtStartSeqFromPath
    // Spawns the realtime-event task for `name` under `parent` and returns
    // its gate object (same signature as CTaskREvtSequence.hpp).

    // Imports for OnFileEvent
    void EvtSeqXorSeqBuffer(u32 a, u32 b, u32 c);

    // Imports for evtUpdateBusyDimming

    // (Class_80296898::getInstance() is declared in its own header.)
    bool TalkWin_IsActive_CD24();
    // Imports for Move (CRI player state / frame timing / object lists)

    u32 isMoviePlaying__7CLibCriFv(CLibCri* self);
    void setMoviePause__7CLibCriFv(CLibCri* self, u32 arg);
    REvtMgrView* getGimmickListHead__Q22cf13CfGameManagerFv();
    REvtMgrView* getGimmickList__Q22cf13CfGameManagerFv();
    REvtActor* getCfObjectPc__FPQ22cf12CfObjectMove(REvtActor* obj);
    // Imports for cf::CTaskREvent::Move


    // (CDeviceFile::readFile is declared in CDeviceFile.hpp.)
    //
}
void CtrlRemote_ResetSlotArrayObj(void* obj);
u16 getReloadParam0();
void CTaskGame_resetStream();
int CTaskGame_playTimeGate();
s32 CTaskGame_getStreamPos();
void CTaskGame_setStreamVol(float v);
extern "C" int CTaskGame_isStreamPaused();
u32 EvtSeqGetSharedState();
void EvtSeqSetBgmGateFlag(int arg);
CEventMgrB0* EvtSeqCreateTask(CProcess* parent, const char* name);
u8* getGlobalSda();

namespace cf{
    // Realtime-event task. Real MI class: CTTask<CTaskREvent> at +0x00 (0x54),
    // then the CDeviceVICb (+0x54), IFlagEvent (+0x58), IScnRender (+0x5C) and
    // IWorkEvent (+0x60) vptr-only bases. Retail CTaskREvent.o carries the
    // composite __vt__Q22cf11CTaskREvent (primary + four sub-vtables + the
    // appended override slots), __vt__26CTTask<Q22cf11CTaskREvent>, their RTTI,
    // the @84/@88/@92/@96 adjustor thunks, and EH cleanup records for every
    // base and the CInfoCf/CREvtMem members, all of which the compiler emits
    // from this declaration. The task doubles as the event manager reached
    // through gEventMgr.
    class CTaskREvent : public CTTask<CTaskREvent>, public CDeviceVICb, public IFlagEvent,
                        public IScnRender, public IWorkEvent {
    public:
        CTaskREvent(CScnNw4r* pScene, CView* pView);
        virtual ~CTaskREvent();
        static CTaskREvent* create(CProcess* pParent, CScnNw4r* pScene, CView* pView);

        virtual void Init();
        virtual void Term();
        virtual void Move();
        virtual void Draw();
        // Overrides of the secondary bases; retail appends their primary slots
        // after the sub-vtables in this order.
        virtual bool OnFileEvent(CEventFile* pEventFile);
        virtual void FlagEvent1(int type, int upper, int lower);
        virtual void cbRenderBefore(CScn* scene);
        virtual void viBeginFrame();

        u32 field_0x64;             //0x064
        u32 field_0x68;             //0x068
        // 0x06C flag word. viBeginFrame (VI callback) sets/clears 0x100. Volatile:
        // retail evtSetAutoSleepFlag reloads +0x6C in each set/clear arm, which
        // no non-volatile shape reproduces (residual: the ctor schedule then
        // misses by one hoisted addi; see orchestrator_followups "trereal").
        volatile u32 field_0x6C;    //0x06C
        CInfoCf mInfoCf;            //0x070 settings singleton (0x14 bytes)
        CREvtMem mEvtMem;           //0x084 realtime-event memory subobject (0x2C bytes)
        CEventMgrB0* field_0xB0;    //0x0B0 gate object (null-checked by viBeginFrame)
        char mNameBuf[0x100];       //0x0B4 event-name string buffer (length in field_0x1B4)
        u32 field_0x1B4;            //0x1B4
        u32 field_0x1B8;            //0x1B8
        u8 field_0x1BC;             //0x1BC byte flag
        CFileHandle* field_0x1C0;   //0x1C0 file handle (cancelled by Term)
        CFileHandle* field_0x1C4;   //0x1C4 file handle (cancelled by Term)
        u8* mBuf;                   //0x1C8 Init: allocated string-table buffer (0x1400 bytes)
        u32 mIdx;                   //0x1CC Init: current table entry index
        u32 field_0x1D0;            //0x1D0
        s32 field_0x1D4;            //0x1D4
        u32 field_0x1D8;            //0x1D8
        u32 field_0x1DC;            //0x1DC
        CLibCri* mCri;              //0x1E0 CRI movie-play controller, or (CLibCri*)-1
        f32 field_0x1E4;            //0x1E4
        f32 field_0x1E8;            //0x1E8
        u16 field_0x1EC;            //0x1EC
        u16 field_0x1EE;            //0x1EE
        u32 field_0x1F0;            //0x1F0
        u32 field_0x1F4;            //0x1F4
    }; //size = 0x1F8
} //namespace cf
