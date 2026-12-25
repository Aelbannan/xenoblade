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

class CProcess;
class CScn;
class CUIBattleManager;

// A battle menu that the manager can close and remove.
class IUIBattle : public CTTask<IUIBattle> {
public:
    IUIBattle() : mRemoveRequest(0), mCloseRequest(0) {}

    void SetRemove() { CProcess::SetRemove(); }

    u8 mRemoveRequest; // 0x54 the manager removes it. name-guess
    u8 mCloseRequest; // 0x55 it closes itself; the request of one goes to all. name-guess
};

typedef IUIBattle CUIBattleChild;

// Battle-UI helpers (defined in CUIBattleManager.cpp).
CUIBattleChild* UIBattleCreatePlayerState();
CUIBattleChild* UIBattleCreateVisionMenu();
void UIBattleReleaseAll();
void UIBattleRemoveAll(u32 arg);
void UIBattleRequestAll(); // name-guess
int UIBattleIsReady();
TPLPalette* (*UIBattleGetFaceTextures())[3];
mtl::ALLOC_HANDLE UIBattleGetHeap();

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

    // Battle-UI child task type (retail nested class).
    class CTest : public CTTask<CTest> {
    public:
        virtual void Init();
        virtual void Term();
        virtual void Move();
        virtual void Draw();
    };

private:
    // 0x00-0x54 CTTask
    // 0x54-0x58 IWorkEvent
    CScn* mScene; // 0x58
    reslist<IUIBattle*> mChildList;       // 0x5C
    CProcess* mUiParent; // 0x7C parent process of the menus. name-guess
    u8 mRemoveAll; // 0x80 remove every menu. name-guess
    u8 mCloseAll; // 0x81 tell every menu to close. name-guess
    u8 mRequests; // 0x82 menus to create (Request). name-guess
    u8 pad_83; // 0x83
    CFileHandle* mFileArtsElem;                        // 0x84
    nw4r::lyt::ArcResourceAccessor* mArtsElemArcResAcc; // 0x88
    CFileHandle* mFileArtsSys;                         // 0x8C
    nw4r::lyt::ArcResourceAccessor* mArtsSysArcResAcc; // 0x90
    CFileHandle* mFileArtsPc[3];                       // 0x94
    nw4r::lyt::ArcResourceAccessor* mArtsPcArcResAcc[3]; // 0xA0
    CFileHandle* mFileFacePc[3];                       // 0xAC
    TPLPalette* mFaceTex[3][3];                        // 0xB8 - 3 'timg' face textures per party (icon_type2/3/1)
    nw4r::lyt::ArcResourceAccessor* mFaceArcResAcc[3]; // 0xDC
    u8 mReady; // 0xE8 every arc has arrived
    u8 mRequested; // 0xE9 the arcs were asked for. name-guess
    u8 pad_EA[0xEC - 0xEA];                 // 0xEA
    mtl::ALLOC_HANDLE mHeap;               // 0xEC
    // Bits of mRequests. name-guess
    enum Request {
        REQ_PLAYER_STATE = 1 << 0,
        REQ_DAMAGE = 1 << 1,
        REQ_VISION = 1 << 3,
        REQ_PT_GAUGE = 1 << 4,
        REQ_COMMU = 1 << 5,
        REQ_ALL = REQ_PLAYER_STATE | REQ_DAMAGE | REQ_VISION | REQ_PT_GAUGE | REQ_COMMU
    };

    friend void* UIBattleFindSysTimg(const char* name);
    friend void* UIBattleFindElemTimg(const char* name);
    friend void* UIBattleFindPartyTimg(const char* name);
    // Busy-flag query over the private handles.
    friend int UIBattleHasPendingLoads();
    // Teardown / create-bind / release helpers over the private fields.
    friend CUIBattleChild* UIBattleCreatePlayerState();
    friend CUIBattleChild* UIBattleCreateVisionMenu();
    friend void UIBattleReleaseAll();
    friend void UIBattleRemoveAll(u32 arg);
    // Flag / table / heap getters used by the battle menus and CfGameManager.
    friend void UIBattleRequestAll();
    friend int UIBattleIsReady();
    friend TPLPalette* (*UIBattleGetFaceTextures())[3];
    friend mtl::ALLOC_HANDLE UIBattleGetHeap();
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
