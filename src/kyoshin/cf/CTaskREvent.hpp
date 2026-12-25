#pragma once
#include "kyoshin/cf/CtrlRemoteApi.hpp"
#include "kyoshin/cf/CEventDataTable.hpp"
#include "kyoshin/cf/EvtSeqApi.hpp"
#include "kyoshin/cf/CfWeather.hpp"

class CScnItemCamera;

#include <types.h>

#include "monolib/work/CTTask.hpp"
#include "monolib/lib/CLibCri.hpp"
#include "monolib/math/CRect16.hpp"
#include "monolib/device/CDeviceVI.hpp"
#include "monolib/device/CDeviceVICb.hpp"
#include "monolib/scn/CScn.hpp"
#include "monolib/scn/IScnRender.hpp"
#include "monolib/work/CProcess.hpp"
#include "monolib/math.hpp"
#include "monolib/util/FixStr.hpp"
#include "kyoshin/CGame.hpp"
#include "kyoshin/cf/CfGameManager.hpp"
#include "kyoshin/cf/IFlagEvent.hpp"
#include "kyoshin/cf/CInfoCf.hpp"
#include "monolib/work/IWorkEvent.hpp"
#include "kyoshin/realtimeevt/CREvtMem.hpp"
#include "kyoshin/CGameOption.hpp"
#include <revolution/wpad/WPAD.h>
#include <revolution/vi/vi.h>

u32 isEventPending();
void setAutoSleep(u32 value);
// Lets the sequence start that waits (FLAG_HOLD_START).
void evtReleaseSeqStart();

class CScnNw4r;
class CView;
class CFileHandle;
class CEventFile;

namespace cf {
class CTaskREvent;
class CTaskREvtSequence;
}


extern const char* gpEventBaseName; // base event-name string (returned by evtGetBaseNameAddr)
extern u32 gStreamVolumeLevel;
extern u16 gmMapId;
extern u16 gmAreaId;
extern cf::CTaskREvent* gEventMgr; // the live event task (set by the ctor, cleared by the dtor)
extern s32 gAutoSleepState; // frames until the screen may dim
// Frames until the Wii Remote may sleep.
extern s32 gEventFrameCounter[2];
#include "kyoshin/cf/CfGameManagerData.hpp"
// Every event name without its "vs".
extern const char* sCTaskREventNameSuffixes[];
// The 32 events whose characters are recorded, without "vs".
extern const char* sEvtCmdWordSuffixTable[];
// Order of the title screen events, shuffled by CTaskREvent::beginShuffledSeq.
extern u8 gEventShuffleOrder[];
// The events FlagEvent1 looks through.
extern const s16 sEventIdTable[0x20];
float evtCalcStreamVolume();
void evtFillCharEntry(u32 index);
u32 evtLookupCmdWord(const char* key, u32 type, u32 slot);
int evtLookupEntryWord(const char* key, u32 slot);

namespace cf{
    // The event manager (gEventMgr): finds and starts the realtime events, plays their movies
    // and keeps the screen and the Wii Remote awake.
    class CTaskREvent : public CTTask<CTaskREvent>, private CDeviceVICb, private IFlagEvent,
                        private IScnRender, private IWorkEvent {
    public:
        enum FileState {
            EVENT_FILE_STATE_IDLE = 0,
            EVENT_FILE_STATE_DELAY = 1,
            EVENT_FILE_STATE_LOADING = 2,
            EVENT_FILE_STATE_LOADED = 3,
            EVENT_FILE_STATE_START_SEQ = 4
        };

        CTaskREvent(CScnNw4r* pScene, CView* pView);
        virtual ~CTaskREvent();
        static CTaskREvent* create(CProcess* pParent, CScnNw4r* pScene, CView* pView);

        virtual void Init();
        virtual void Term();
        virtual void Move();
        virtual void Draw();
        virtual bool OnFileEvent(CEventFile* pEventFile);
        virtual void FlagEvent1(int id, int value, int oldValue);
        virtual void cbRenderBefore(CScn* scene);
        virtual void viBeginFrame();

        void updateBusyDimming(int force);
        void syncBusyDimming(int force);
        void setAutoSleepFlag(u32 enable);
        // Clock of the title screen events, inlined into Move.
        void startClock();
        void updateClockSpeed();
        void setClock();

        static int isActiveSeq();
        // returns gEventMgr
        static CTaskREvent* getInstance();
        static int beginShuffledSeq();
        static int startSeqFromPath(const char* path, int force, int hold);
        static bool isSequenceRunning();
        static int isFullyIdle();
        static void endSequence();
        static void skipSequence();
        static void startMovie(const char* path, bool flag, u32 useMem2);
        static void stopMovie();
        static int isMoviePaused();
        static int hasMoviePlayer();
        static void clearMoviePause();

        enum Flags {
            FLAG_SEQUENCE = 0x1,        // a sequence is running
            FLAG_HOLD_START = 0x2,      // the next sequence waits for evtReleaseSeqStart
            FLAG_REPEAT = 0x4,          // nothing sets it; the event list does not move on
            FLAG_UNKNOWN_10 = 0x10,     // only cleared
            FLAG_KEEP_AWAKE = 0x20,     // the player only watches (updateBusyDimming)
            FLAG_AUTO_SLEEP = 0x40,     // setAutoSleepFlag
            FLAG_SCENE_LOADING = 0x80,
            FLAG_CATCHING_UP = 0x100,   // the game moves several frames at once (viBeginFrame)
            FLAG_STREAM_STALLED = 0x200,
            FLAG_ACTORS_FADED = 0x400,
            FLAG_DIMMING = 0x800        // VIEnableDimming is on
        };

        // Names below are guesses from their use (name-guess).
        u32 field_0x64;                 //0x064 only cleared
        u32 field_0x68;                 //0x068 only cleared
        ml::CFlags<u32> mEventFlags;    //0x06C
        CInfoCf mInfoCf;                //0x070 settings singleton (0x14 bytes)
        CREvtMem mEvtMem;               //0x084 realtime-event memory subobject (0x2C bytes)
        CTaskREvtSequence* mSequence;   //0x0B0 running sequence
        ml::FixStr<256> mFileName;      //0x0B4 path of the event file to load, empty when idle
        s32 mFlushDelay;                //0x1B8 frames until the MPF buffer of the map is flushed
        u8 mListEvent;                  //0x1BC the running event comes from the list of all events
        CFileHandle* mOtherFile;        //0x1C0 never set; cancelled by Term
        CFileHandle* mCheckFile;        //0x1C4 head of the next event file, read to find its map
        char (*mEventNames)[0x14];      //0x1C8 names of all events, room for 256
        u32 mEventNameCount;            //0x1CC
        FileState mFileState;           //0x1D0
        s32 mListIndex;                 //0x1D4 next event of the list, -1 when no list is played
        u32 mCurrentIndex;              //0x1D8 event of the list that plays now
        s32 mStartDelay;                //0x1DC frames
        s32 mMovie;                     //0x1E0 CRI movie-play handle, or -1
        f32 mClock;                     //0x1E4 time of day (ms)
        f32 mClockSpeed;                //0x1E8 time of day added per frame
        s16 mClockKey;                  //0x1EC clock key being approached
        s32 mStreamPos;                 //0x1F0 of the last frame
        s32 mStallFrames;               //0x1F4 frames the stream has not moved
    }; //size = 0x1F8
} //namespace cf
