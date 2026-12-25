#pragma once

#include "monolib/util/CFlag.hpp"
#include <types.h>
#include "monolib/work/CTTask.hpp"
#include "monolib/work/IWorkEvent.hpp"
#include "monolib/scn/IScnRender.hpp"
#include "monolib/core/CException.hpp" // IGameException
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
    // Title-menu result callback (CTaskGame stores the chosen mode).
    virtual void onTitleMenuSelect(int sel) = 0;
};

class IErrMesWinSel{
public:
    virtual ~IErrMesWinSel(){}
    // Error-message window selection callback.
    virtual void onErrMesWinSelect(int sel) = 0;
};

// Voice that waits until the one before it has ended. name-guess
struct CTaskGameVoiceReq{
    void set(u8 a1, float a2, int a3, u32 a4, u32 a5, u32 a6, u32 a7) {
        unk0 = a1;
        mVolume = a2;
        mHeap = a3;
        mPriority = a4;
        mKeepOnPause = a5;
        mVoiceIndex = a6;
        mVoiceNo = a7;
    }

    u8 unk0;
    float mVolume; /* 0x04 */
    int mHeap; /* 0x08 */
    u32 mPriority; /* 0x0C */
    u8 mKeepOnPause; /* 0x10 */
    u32 mVoiceIndex; /* 0x14 */
    u32 mVoiceNo; /* 0x18 */
};


// The interfaces are private bases: retail's RTTI base list has only the CTTask chain.
class CTaskGame : public CTTask<CTaskGame>,
                  IWorkEvent,
                  IScnRender,
                  IGameException,
                  ITitleMenu,
                  IErrMesWinSel {
public:
    CTaskGame(CView* pView, CWorkThread* pThread, int initFlag);
    virtual ~CTaskGame();

    static CTaskGame* getInstance();
    static u32 isFlag2000Set();
    virtual void Init();

    // Whether f is the current step. Passed by value, as in retail.
    bool isMoveFunc(CTTask<CTaskGame>::MoveFunc f) const {
        return mMoveFunc == f;
    }

    void reqMission(u16 titleId, u16 textId, const char* caption, s16 capMode);
    static bool isFlag01Set();
    void setInitFlag();

    // Steps of the task (values of mMoveFunc) and results of the NAND jobs.
    void moveWaitReady();
    void movePrepDual();
    void moveHook8M();
    void moveHook24();
    void setFlag200(u32 a, u32 b);
    void setFlag400(u32 a, u32 b, u32 c);
    void setFlag100000(u32 a, u32 b, u32 c);
    void setFlag1000000(u32 enabled);
    void setFlag800000(int enabled);
    // ITitleMenu override. Declaration order of the overrides (this one,
    // cbRenderBefore, OnFileEvent, gameExceptionCB, onErrMesWinSelect) fixes
    // their order in the tail of the primary vtable, as in retail.
    virtual void onTitleMenuSelect(int sel);
    void moveFadeOut();
    void movePrepFade();
    void moveFadeTick();
    void moveWaitPad();
    void moveTeardown();
    void moveNandReset();
    void moveSelectErrWin();
    void moveClrErrWin();
    void moveNandChkFc();
    void moveErrWin56();
    void moveNandChk860();
    void moveErrWin56b();
    void moveNandChkBA0();
    void moveErrWin54();
    void moveNandChk690();
    void moveErrWin56c();
    void moveNandChkCCC();
    void moveNandChk5CC();
    void moveClrErrWin2();
    void moveShowTitle();
    void moveTitleTick();
    void moveLoadCaption();
    void moveAfterSave();
    void moveAfterOpt();
    void moveExitFade();
    void moveStartMission();
    void moveReqExit();
    void moveIdle();
    void moveSetCaption();
    void moveResetFx();
    u32 windowGate();
    int padConfirm();
    s32 isMoveHook();
    void updateStream();
    void setNandFlag80000(u32 a, u32 b, u32 c);
    void setNandFlag800(u32 a, u32 b, u32 c);
    void requestGameExit();
    static CTaskGame* create(CView* pView, CWorkThread* pThread, int initFlag);
    static s32 isMoveFuncActive();
    // Pooled enum lists (mEnumLists): take a free one / give one back.
    static cf::CfObjEnumList* allocEnumList();
    static void freeEnumList(cf::CfObjEnumList* list);

    virtual void Term();
    void stub_80040A3C();

    CScnNw4r* getScene() const {
        return mScene;
    }

    CWorkThread* getThread() const {
        return mThread;
    }

    CView* getView() const {
        return mView;
    }

    // Show the loading caption when a save-load load operation is pending.
    static void offerLoadCap();
    static int hasLoadScreen();
    static void deleteLoad();
    static void setLoadScreen(int a, int b);
    static void nandCallback(u32 type, u32 slot, u32 ok, s32 result, void* payload);
    static void initCGame();
    static void openStream(u32 a1, const char* path, float volume, u32 a3, u32 a4, u32 a5, u32 a6);
    static int playVoice(u32 a, u32 b, float f, u32 c, u32 d, u32 e);
    static void setStreamVolume(float f1);
    static s32 getStreamPos();
    static int isStreamPaused();
    static void closeStream();
    static void stopVoice();
    static void fadeStream(int frames, float volume);
    static int isStreamOpen();

    //0x0: vtable (CTTask)
    //0x4-3C: CProcess
    //0x3C-54: CTTask
    //0x54: vtable 2 (IWorkEvent)
    //0x58: vtable 3 (IScnRender)
    //0x5C: vtable 4 (IGameException)
    //0x60: vtable 5 (ITitleMenu)
    //0x64: vtable 6 (IErrMesWinSel)
    // name-guess: the members below, except the two scripts and what the constructor stores.
    CFlag32 mFlags; /* 0x68 */
    CWorkThread* mThread; /* 0x6C */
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
    u8 unkC9[0xCC - 0xC9]; /* 0xC9 */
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
    s32 mTitleSelect; /* 0xF4 0 start, 1 load, 2 options */
    int mErrWinSelect; /* 0xF8 answer of the last error window, not read */
    u32 unkFC; /* 0xFC file number of the NAND job; selects the error text */
    u32 mBootFrames; /* 0x100 frames since the start of the game */
    ml::FixStr<32> mMissionName; /* 0x104 name of the running mission */
    u32 mStartMode; /* 0x128 1 new game, 2 continue, 3 mission */
    u8 unk12C[0x130 - 0x12C]; /* 0x12C */
    ml::FixStr<64> mStreamPath; /* 0x130 path of the open stream */
    cf::CfObjEnumList* mEnumLists[4]; /* 0x174 object lists handed out by allocEnumList */
    u8 mEnumListBusy[4]; /* 0x184 */
    u8 mWasFadeSettled; /* 0x188 the fade was over when the menu opened */
    u8 unk189[0x18C - 0x189]; //padding? /* 0x189 */
    CTaskGameVoiceReq mVoiceReq; /* 0x18C */

protected:
    CTaskGame();
    virtual void cbRenderBefore(CScn* scene);
    virtual bool OnFileEvent(CEventFile* pEventFile);
    virtual bool gameExceptionCB(u32 exceptionCode);
    virtual void onErrMesWinSelect(int sel);
    void Draw();
};

