#pragma once

#include "monolib/util/CFlag.hpp"
#include <types.h>
#include "monolib/work/CTTask.hpp"
#include "monolib/work/IWorkEvent.hpp"
#include "monolib/scn/IScnRender.hpp"
#include "monolib/core/CException.hpp" // IGameException
#include "monolib/util/FixStr.hpp"

// Canonical CTaskGame class definition (header-consolidation pilot 2026-10-23).
// Kept lean so every kyoshin TU can include it; the CTaskGame TU's private
// retail-name imports live in kyoshin/CTaskGameImports.hpp.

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

struct UnkClass_8004041C{
    void setVisionParam(u8 a1, float a2, int a3, u32 a4, u32 a5, u32 a6, u32 a7) {
        unk0 = a1;
        unk4 = a2;
        unk8 = a3;
        unkC = a4;
        unk10 = a5;
        unk14 = a6;
        unk18 = a7;
    }

    u8 unk0;
    float unk4; /* 0x04 */
    int unk8; /* 0x08 */
    u32 unkC; /* 0x0C */
    u8 unk10; /* 0x10 */
    u32 unk14; /* 0x14 */
    u32 unk18; /* 0x18 */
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
    static u32 isFlag2000Set(); // isUnk68Bit13Set: (spInstance->unk68 >> 13) & 1
    virtual void Init();

    // Compares the inherited CTTask move-hook ptmf. Passed by value so MWCC
    // materializes the &CTaskGame::moveX constant on the stack before __ptmf_cmpr.
    bool isMoveFunc(CTTask<CTaskGame>::MoveFunc f) const {
        return mMoveFunc == f;
    }

    void setLoadingCaption(u16 titleId, u16 textId, const char* caption, s16 capMode);
    static bool isFlag01Set();
    void setInitFlag();

    // Move hooks (mMoveFunc targets) and NAND/flag helpers.
    void moveWaitReady();
    void movePrepDual();
    void moveHook8M();
    void moveHook24();
    int checkBusy7C();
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
        return unk74;
    }

    CWorkThread* getThread() const {
        return unk6C;
    }

    CView* getView() const {
        return unk70;
    }

    //0x0: vtable (CTTask)
    //0x4-3C: CProcess
    //0x3C-54: CTTask
    //0x54: vtable 2 (IWorkEvent)
    //0x58: vtable 3 (IScnRender)
    //0x5C: vtable 4 (IGameException)
    //0x60: vtable 5 (ITitleMenu)
    //0x64: vtable 6 (IErrMesWinSel)
    CFlag32 unk68; /* 0x68 */
    CWorkThread* unk6C; /* 0x6C */
    CView* unk70; /* 0x70 */
    CScnNw4r* unk74; /* 0x74 */
    u32 unk78; /* 0x78 */
    u32 unk7C; /* 0x7C */
    u16 unk80; /* 0x80 */
    u16 unk82; /* 0x82 */
    s16 unk84;   // mission/save id; retail CTaskGame_moveStartMission sign-extends it (lha) /* 0x84 */
    u16 unk86; /* 0x86 */
    u16 unk88; /* 0x88 */
    s16 unk8A;   // retail CTaskGame_moveStartMission sign-extends it (lha) into the format vararg /* 0x8A */
    s16 unk8C;   // retail lha/sth/extsh (cbRenderBefore frame counter) /* 0x8C */
    s16 unk8E; /* 0x8E */
    ml::FixStr<16> unk90;  // mission script name /* 0x90 */
    ml::FixStr<32> unkA4; /* 0xA4 */
    u8 unkC8; /* 0xC8 */
    u8 unkC9[0xCC - 0xC9]; /* 0xC9 */
    CTaskGamePic* unkCC; /* 0xCC */
    CTaskGamePic* unkD0; /* 0xD0 */
    CTaskGameEvt* unkD4; /* 0xD4 */
    int unkD8; /* 0xD8 */
    u32 unkDC; /* 0xDC */
    float unkE0; /* 0xE0 */
    u32 unkE4; /* 0xE4 */
    int unkE8; /* 0xE8 */
    u32 unkEC; /* 0xEC */
    CMenuTitle* unkF0; /* 0xF0 */
    s32 unkF4; /* 0xF4 */
    int unkF8; /* 0xF8 */
    u32 unkFC; /* 0xFC */
    u32 unk100; /* 0x100 */
    ml::FixStr<32> unk104; // mission caption /* 0x104 */
    u32 unk128; /* 0x128 */
    u8 unk12C[0x130 - 0x12C]; /* 0x12C */
    ml::FixStr<64> unk130; // path of the open stream /* 0x130 */
    cf::CfObjEnumList* mEnumLists[4]; /* 0x174 pooled enum lists */
    u8 mEnumListBusy[4]; /* 0x184 */
    u8 unk188; /* 0x188 */
    u8 unk189[0x18C - 0x189]; //padding? /* 0x189 */
    UnkClass_8004041C unk18C; /* 0x18C */

protected:
    CTaskGame();
    virtual void cbRenderBefore(CScn* scene);
    virtual bool OnFileEvent(CEventFile* pEventFile);
    virtual bool gameExceptionCB(u32 exceptionCode);
    virtual void onErrMesWinSelect(int sel);
    void Draw();
};

// Drop the game task's pending load (CTaskGame.cpp).
void CTaskGame_deleteLoad();
// Show the loading caption when a save-load load operation is pending.
void CTaskGame_offerLoadCap();

// Flat retail-name CRI streaming helper defined in CTaskGame.cpp. Callers in
// other TUs (e.g. CCollepedia) use this one canonical declaration.
extern "C" void CTaskGame_openStream(u32 a1, const char* path, float volume, u32 a3, u32 a4,
                              u32 a5, u32 a6);
