#pragma once

#include "monolib/device/CFileHandle.hpp"
#include "kyoshin/menu/CMenuArtsSelectApi.hpp"
#include "kyoshin/code_80135FDC_Bdat.hpp"
#include "monolib/util/reslist.hpp"
#include "monolib/work.hpp"
#include "monolib/work/CTTask.hpp"
#include "monolib/work/CEventFile.hpp"
#include <nw4r/lyt/lyt_arcResourceAccessor.h>
#include <revolution/tpl/TPL.h>
#include "kyoshin/code_80135FDC_State.hpp"
#include "kyoshin/code_80135FDC_Lyt.hpp"
#include "kyoshin/cf/CfMapEffectManager.hpp"

class CProcess;
class CScn;
class CUIBattleManager;

// Real retail IUIBattle base: CTTask<IUIBattle> (0x00-0x53) plus the two
// tail bytes at +0x54/+0x55.  The former byte-array view hid the inheritance
// that CMenuVision's retail vtable and base list prove.
class IUIBattle : public CTTask<IUIBattle> {
public:
    // Retail CMenuVision / CMenuBattlePlayerState ctors both store the two
    // tail bytes after the CTTask ptmf init and before the derived vptr.
    IUIBattle() : unk54(0), unk55(0) {}

    void SetRemove() { CProcess::SetRemove(); }

    u8 unk54; // 0x54 - pending-remove request
    u8 unk55; // 0x55 - pending update-mark
};

typedef IUIBattle CUIBattleChild;

// Battle-UI helpers (defined in CUIBattleManager.cpp).
CUIBattleChild* UIBattleCreatePlayerState();
CUIBattleChild* UIBattleCreateVisionMenu(u32 arg);
void UIBattleReleaseAll();
void UIBattleRemoveAll(u32 arg);
void UIBattleMarkFlags82();
int UIBattleGetFlagE8();
TPLPalette* (*UIBattleGetTableB8())[3];
mtl::ALLOC_HANDLE UIBattleGetWordEC();

// Texture lookup helpers over the private arc accessors (defined in
// CUIBattleManager.cpp; friends of the class).
void* UIBattleFindSysTimg(const char* name);
void* UIBattleFindElemTimg(const char* name);
void* UIBattleFindPartyTimg(const char* name);

class CUIBattleManager : public CTTask<CUIBattleManager>, public IWorkEvent {
public:
    static CUIBattleManager* spInstance;

    CUIBattleManager(CScnNw4r* pScene, mtl::ALLOC_HANDLE handle);

    virtual void Init();
    virtual void Term();
    virtual bool OnFileEvent(CEventFile* evt);
    void Move();
    void parkMoveHandler();
    void UIBattleMoveNoopMember();
    void cancelPendingLoads();

    // Battle-UI child task type (retail nested class). The CTTask<CTest>
    // out-of-line Move/Draw specializations are emitted in CUIBattleManager.cpp
    // (mangling Q216CUIBattleManager5CTest); CTest's vtable is emitted from
    // these real member functions.
    class CTest : public CTTask<CTest> {
    public:
        ~CTest();
        void Init();
        void Term();
        void Move();
        void Draw();
    };

private:
    // 0x00-0x54 CTTask
    // 0x54-0x58 IWorkEvent
    CScn* unk58;                         // 0x58 - scene / create arg
    reslist<IUIBattle*> mChildList;       // 0x5C
    CProcess* unk7C;                       // 0x7C - Init child process
    u8 unk80;                              // 0x80 - remove-all request
    u8 unk81;                              // 0x81 - mark-all request
    u8 unk82;                              // 0x82 - create/bind request bits
    u8 unk83;                              // 0x83
    CFileHandle* mFileArtsElem;                        // 0x84 - raw arc handle (cleared once accessor is built)
    nw4r::lyt::ArcResourceAccessor* mFileArtsElemDone; // 0x88 - elem arc accessor (set by OnFileEvent)
    CFileHandle* mFileArtsSys;                         // 0x8C - raw arc handle
    nw4r::lyt::ArcResourceAccessor* mFileArtsSysDone;  // 0x90 - sys arc accessor (set by OnFileEvent)
    CFileHandle* mFileArtsPc[3];                       // 0x94 - raw per-party arc handles
    nw4r::lyt::ArcResourceAccessor* mFileArtsPcBusy[3]; // 0xA0 - per-party accessors (set by OnFileEvent)
    CFileHandle* mFileFacePc[3];                       // 0xAC - raw face arc handles
    TPLPalette* mFaceTex[3][3];                        // 0xB8 - 3 'timg' face textures per party (icon_type2/3/1)
    nw4r::lyt::ArcResourceAccessor* mFaceAccessor[3];  // 0xDC - face arc accessors (set by OnFileEvent)
    u8 unkE8;                              // 0xE8 - assets ready
    u8 unkE9;                              // 0xE9 - assets requested
    u8 unkEA[0xEC - 0xEA];                 // 0xEA
    mtl::ALLOC_HANDLE mHeap;               // 0xEC

    friend void* UIBattleFindSysTimg(const char* name);
    friend void* UIBattleFindElemTimg(const char* name);
    friend void* UIBattleFindPartyTimg(const char* name);
    // Busy-flag query over the private handles.
    friend int UIBattleHasPendingLoads();
    // Teardown / create-bind / release helpers over the private fields.
    friend CUIBattleChild* UIBattleCreatePlayerState();
    friend CUIBattleChild* UIBattleCreateVisionMenu(u32 arg);
    friend void UIBattleReleaseAll();
    friend void UIBattleRemoveAll(u32 arg);
    // Flag / table / heap getters used by the battle menus and CfGameManager.
    friend void UIBattleMarkFlags82();
    friend int UIBattleGetFlagE8();
    friend TPLPalette* (*UIBattleGetTableB8())[3];
    friend mtl::ALLOC_HANDLE UIBattleGetWordEC();
    virtual ~CUIBattleManager();
}; // size = 0xF0

// Free functions defined in this TU (real C++ linkage, retail-mangled names).
class CScnNw4r;
int UIBattleHasPendingLoads();
CUIBattleManager* UIBattleGetOrCreate(CProcess* pParent, CScnNw4r* pScene,
                                      u32 handle);

// 3-word member-function-pointer pool in retail .data (split1 unit).
// parkMoveHandler copies this pmf ({0, -1, no-op member}) into mMoveFunc.
extern CUIBattleManager::MoveFunc UIBattleParkMovePmf;

