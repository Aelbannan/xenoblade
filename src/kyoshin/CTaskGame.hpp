#pragma once

#include "monolib/util/CFlag.hpp"
#include <types.h>
#include "monolib/work/CTTask.hpp"
#include "monolib/work/IWorkEvent.hpp"
#include "monolib/scn/IScnRender.hpp"
#include "monolib/core/CException.hpp"
#include "monolib/util/FixStr.hpp"

// Root task of the game: wrist strap pictures, save data checks, title screen, then one mission task (cf::CTaskGameCf)
// after the other. Also plays the music stream and the voices.

class CView;
class CWorkThread;
class CScnNw4r;
class CTaskGameEvt;
class CTaskGamePic;
class CMenuTitle;

namespace cf { class CfObjEnumList; }

class ITitleMenu{
public:
    virtual ~ITitleMenu(){}

    // name-guess
    enum Entry {
        TITLE_ENTRY_START = 0,
        TITLE_ENTRY_LOAD = 1,
        TITLE_ENTRY_OPTIONS = 2,
        TITLE_ENTRY_NUM = 3
    };

    // Tells the chosen Entry.
    virtual void onTitleMenuSelect(int entry) = 0;
};

class IErrMesWinSel{
public:
    virtual ~IErrMesWinSel(){}
    // Error-message window selection callback.
    virtual void onErrMesWinSelect(int sel) = 0;
};

// Voice that waits until the one before it has ended. name-guess
struct CTaskGameVoiceReq{
    void set(u8 unk, float volume, int heap, u32 priority, u32 keepOnPause, u32 voiceId, u32 voiceNo) {
        unk0 = unk;
        mVolume = volume;
        mHeap = heap;
        mPriority = priority;
        mKeepOnPause = keepOnPause;
        mVoiceId = voiceId;
        mVoiceNo = voiceNo;
    }

    u8 unk0;
    float mVolume; /* 0x04 */
    int mHeap; /* 0x08 */
    u32 mPriority; /* 0x0C */
    u8 mKeepOnPause; /* 0x10 */
    u32 mVoiceId; /* 0x14 */
    u32 mVoiceNo; /* 0x18 */
};

// The interfaces are private bases: the type information names only the CTTask chain.
class CTaskGame : public CTTask<CTaskGame>,
                  IWorkEvent,
                  IScnRender,
                  IGameException,
                  ITitleMenu,
                  IErrMesWinSel {
public:
    CTaskGame(CView* pView, CProc* pThread, int initFlag);
    virtual ~CTaskGame();

    // name-guess: bits of mFlags, named after their use.
    enum Flag {
        FLAG_EXIT = 0x1,                 // the game shuts down
        FLAG_NEW_MISSION = 0x2,          // reqMission named the next one
        FLAG_MISSION_RUNNING = 0x4,
        FLAG_MISSION_ENDING = 0x8,
        FLAG_FINISHED = 0x10,            // all is released, CGame can go on
        FLAG_STREAM_NO_PAUSE = 0x40,     // the stream also plays while the scene stands still
        FLAG_STREAM_DUCKS_BGM = 0x80,    // the other music is quieter meanwhile
        FLAG_NAND_BUSY = 0x100,          // the result of a NAND job is awaited
        FLAG_SPACE_OK = 0x200,           // room for the save files
        FLAG_SLOTS_OK = 0x400,           // the three save files are valid
        FLAG_SLOTS_CREATED = 0x800,
        FLAG_TITLE_SELECTED = 0x1000,    // the title menu has a choice
        FLAG_NO_SAVING = 0x2000,         // the checks failed: play without save data
        FLAG_NO_SLOT_FILE = 0x4000,
        FLAG_SLOT_DAMAGED = 0x8000,      // file mNandFileNo is damaged
        FLAG_DAMAGED_WIN = 0x10000,      // its error window is open
        FLAG_NO_BLOCKS = 0x20000,        // too few free blocks: error window 0x54
        FLAG_NO_FILES = 0x40000,         // too many files: error window 0x55
        FLAG_SLOT_REMOVED = 0x80000,
        FLAG_SLOT_CLEARED = 0x100000,
        FLAG_CHECKING_SAVES = 0x200000,
        FLAG_TITLE_SHOWN = 0x400000,
        FLAG_BANNER_LOADED = 0x800000,
        FLAG_BANNER_SAVED = 0x1000000,
        FLAG_NAND_ALL = 0x19FCF00
    };

    static CTaskGame* getInstance();
    static bool isSaveDisabled();
    virtual void Init();

    // Whether f is the current step.
    bool isMoveFunc(CTTask<CTaskGame>::MoveFunc f) const {
        return mMoveFunc == f;
    }

    // Without a script name the mission is a map: number and area.
    void reqMission(u16 mapId, u16 mapSub, const char* scriptName, s16 scriptNameIndex);
    // FLAG_EXIT. Also true when there is no game.
    static bool isExiting();
    void requestExit(); // CGame ends the game with it

    // name-guess: values of mStartMode.
    enum StartMode {
        START_NEW_GAME = 1,
        START_CONTINUE = 2,
        START_MISSION = 3
    };

    // Steps of the task (values of mMoveFunc) and results of the NAND jobs (on...). name-guess: the steps of the save data
    // checks and the results are named after the job that CfNandManager runs for them, the others after what is shown.
    void moveWaitStrapA();
    void moveShowStrapB();
    void moveBannerLoadWait();
    void moveBannerSaveWait();
    void onSpaceChecked(u32 ok, u32 result);
    void onSlotsChecked(u32 ok, u32 result, u32 slot);
    void onSlotCleared(u32 ok, u32 result, u32 slot);
    void onBannerSaved(u32 ok);
    void onBannerLoaded(int ok);
    // The order of the overrides is their order in the vtable.
    virtual void onTitleMenuSelect(int entry);
    void moveFadeInStrapA();
    void moveShowStrapA();
    void moveStrapA();
    void moveStrapB();
    void moveRemoveStraps();
    void moveSlotsCheck();
    void moveSlotsCheckWait();
    void moveDamagedWinWait();
    void moveSlotRemove();
    void moveSlotRemoveWait();
    void moveSlotClear();
    void moveSlotClearWait();
    void moveSpaceCheck();
    void moveSpaceCheckWait();
    void moveSlotsCreate();
    void moveSlotsCreateWait();
    void moveBannerLoad();
    void moveBannerSave();
    void moveErrWinWait();
    void moveShowTitle();
    void moveTitle();
    void moveTitleSelected();
    void moveLoadMenu();
    void moveOptionMenu();
    void moveEndScene();
    void moveStartMission();
    void moveMission();
    void moveIdle();
    void moveWaitMissionEnd();
    void moveFinish();
    u32 checkInterrupt();
    int isAnyButtonPressed();
    bool isInTitle();
    void updateStream();
    void onSlotRemoved(u32 ok, u32 result, u32 slot);
    void onSlotsCreated(u32 ok, u32 result, u32 slot);
    void endMission();
    static CTaskGame* create(CView* pView, CProc* pThread, int initFlag);
    static bool isTitleRunning();
    // Pooled enum lists (mEnumLists): take a free one / give one back.
    static cf::CfObjEnumList* allocEnumList();
    static void freeEnumList(cf::CfObjEnumList* list);

    virtual void Term();

    CScnNw4r* getScene() const {
        return mScene;
    }

    CProc* getThread() const {
        return mThread;
    }

    CView* getView() const {
        return mView;
    }

    // From the title screen: starts the game that the load menu has read.
    static void startLoadedGame();
    static bool hasLoadScreen();
    static void deleteLoad();
    static void setLoadScreen(int isShown, int atHeapEnd);
    static void nandCallback(u32 type, u32 slot, u32 ok, s32 result, void* payload);
    static void restartGame();
    static void openStream(u32 fileHandle, const char* path, float volume, u32 heap, u32 priority, u32 noPause, u32 duckFrames);
    static int playVoice(u32 voiceId, u32 voiceNo, float volume, u32 heap, u32 priority, u32 noPause);
    static void setStreamVolume(float volume);
    static s32 getStreamPos();
    static bool isStreamPaused();
    static void closeStream();
    static void stopVoice();
    static void fadeStream(int frames, float volume);
    static bool isStreamOpen();

    // name-guess: the members below, except the two scripts and what the constructor stores.
    CFlag32 mFlags; /* 0x68 */
    CProc* mThread; /* 0x6C */
    CView* mView; /* 0x70 */
    CScnNw4r* mScene; /* 0x74 */
    u32 mWaitFrames; /* 0x78 frames left in the current step */
    u32 mStrapLoops; /* 0x7C how often both strap pictures were shown */
    u16 mMapId; /* 0x80 number of the running mission */
    u16 mMapSub; /* 0x82 */
    s16 mScriptNameIndex; // signed; second part of the name of a scripted mission
    u16 mReqMapId; /* 0x86 the requested mission, taken over by moveStartMission */
    u16 mReqMapSub; /* 0x88 */
    s16 mReqScriptNameIndex; /* 0x8A signed */
    s16 mBlackFrames; // signed; frames the screen has been black without a load screen
    s16 mDuckFrames; /* 0x8E frames until the music gets its volume back */
    ml::FixStr<16> mScriptName;  // mission script name /* 0x90 */
    ml::FixStr<32> mReqScriptName; /* 0xA4 */
    u8 mInitFlag; /* 0xC8 */
    u8 pad_C9[0xCC - 0xC9]; /* 0xC9 */
    CTaskGamePic* mStrapPicA; /* 0xCC wrist strap pictures */
    CTaskGamePic* mStrapPicB; /* 0xD0 */
    CTaskGameEvt* mEvt; /* 0xD4 */
    int mStreamHandle; /* 0xD8 music stream, -1 for none */
    u32 mStreamPriority; /* 0xDC a stream with a higher number does not replace it */
    float unkE0; /* 0xE0 */
    u32 mStreamVoiceId; /* 0xE4 voice played as the music stream */
    int mVoiceHandle; /* 0xE8 voice stream beside the music, -1 for none */
    u32 mVoiceId; /* 0xEC */
    CMenuTitle* mMenuTitle; /* 0xF0 */
    s32 mTitleSelect; /* 0xF4 an ITitleMenu::Entry */
    int mErrWinSelect; /* 0xF8 answer of the last error window, not read */
    u32 mNandFileNo; /* 0xFC file number of the NAND job; selects the error text */
    u32 mBootFrames; /* 0x100 frames since the start of the game */
    ml::FixStr<32> mMissionName; /* 0x104 name of the running mission */
    u32 mStartMode; /* 0x128 a StartMode; only START_MISSION is ever set */
    u8 pad_12C[0x130 - 0x12C]; /* 0x12C */
    ml::FixStr<64> mStreamPath; /* 0x130 path of the open stream */
    cf::CfObjEnumList* mEnumLists[4]; /* 0x174 object lists handed out by allocEnumList */
    u8 mEnumListBusy[4]; /* 0x184 */
    bool mWasFadeSettled; /* 0x188 the fade was over when the menu opened */
    u8 pad_189[0x18C - 0x189]; //padding? /* 0x189 */
    CTaskGameVoiceReq mVoiceReq; /* 0x18C */

protected:
    CTaskGame();
    virtual void cbRenderBefore(CScn* scene);
    virtual bool OnFileEvent(CEventFile* pEventFile);
    virtual bool gameExceptionCB(u32 exceptionCode);
    virtual void onErrMesWinSelect(int sel);
    void Draw();
};

