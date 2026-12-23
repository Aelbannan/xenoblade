#pragma once
#include "kyoshin/cf/CtrlRemoteApi.hpp"
#include "kyoshin/code_800B06A4Api.hpp"
#include "kyoshin/cf/CtrlObjectParamSymbols.hpp"
#include "kyoshin/cf/IFlagEvent.hpp"
#include "monolib/util/reslist.hpp"
#include "monolib/work/CTTask.hpp"
#include "monolib/util/MemManager.hpp"
#include "monolib/work/CWorkThreadSystem.hpp"
#include "kyoshin/plugin/ocBdat.hpp"
#include "kyoshin/cf/CfBdat.hpp"  // gQuestBdatTables
#include <new>
#include <string.h>
#include "kyoshin/cf/CfGameManagerData.hpp"  // H3 label-owner decl (gmScene; gmGameFlags)
#include "kyoshin/code_80135FDC_Bdat.hpp"
#include "kyoshin/code_80135FDC_State.hpp"
#include "kyoshin/CUICfManager_Res.hpp"
#include "kyoshin/CUICfManager.hpp"
#include "kyoshin/CUIWindowManagerApi.hpp"
#include "kyoshin/cf/CItemBlockApi.hpp"

class IUIWindow;
class IUIWindowSubView; // timer view behind IUIWindow::unk5C (defined in CUIWindowManager.cpp)
class CTalkWindow;
class CCol6Invite;
class CProcess;
class CScn;
class CSimpleEveTalkWin;
class CMenuKizunaTalk;
class CSysWinScenarioLog;
class CSysWinSave;


// C-ABI factory/guard imports used by the remaining window creators in this
// TU (retail unmangled symbols; owning TUs: CQuestWindow / CSystemWindow /
// CSimpleEveTalkWin / code_80135FDC). C linkage so call relocs bind to the
// literal retail names.
// Quest-menu open guard (owner: CMenuQstCnt.hpp): nonzero blocks creation.
int QstCnt_HasInstance_6B94();
class CMenuQstCnt;
CMenuQstCnt* QstCnt_GetOrCreate(CProcess* parent, CScn* scene, u16 a, u16 b, u8 c, u8 d, u8 e);
void GetItemMulti_ClearDoneLatch();
void TalkWin_ClearFlag_BDD0();

class CUIWindowManager : public CTTask<CUIWindowManager>, public cf::IFlagEvent{
public:
    // Retail instantiates CTTask<CUIWindowManager::CTest> too (34-char
    // mangling, same bodies as the 26-char one).
    class CTest : public CTTask<CTest> {
    public:
        virtual void Init();
        virtual void Term();
        virtual void Move();
        virtual void Draw();
    };

    static CUIWindowManager* create(CProcess* pParent, CScnNw4r* pScene, mtl::ALLOC_HANDLE mHandle);

    CUIWindowManager(CScn* pScene, mtl::ALLOC_HANDLE mHandle);

    void Term();
    void Move();

    // cf::IFlagEvent: window-open dispatch keyed on the flag-event id.
    virtual void FlagEvent1(int id, int arg2, int arg3);

public:
    //0x00-0x54 CTTask
    //0x54-0x58 cf::IFlagEvent
    CScn* mScene; //0x58 - scene stored from pScene and passed to the window factories
    reslist<IUIWindow*> mWindowList1; //0x5C - primary window queue
    reslist<IUIWindow*> mWindowList2; //0x7C - secondary window queue
    CProcess* mChildCTestProcess; //0x9C - child CTest process flagged for removal on Term
    bool mRequestRemoveAllWindows; //0xA0 - request: remove flagged/all windows in both queues
    bool mForceUpdateMarkRequest; //0xA1 - request: force update-mark on all windows in both queues
    char unkA2[0xA4 - 0xA2]; //0xA2

    // The retail window creators UIWin_Create5DCD0Win / UIWin_CreateSaveWin / UIWin_CreateBEDE0Win
    // / UIWin_CreateKizunaTalk / UIWin_CreateSysWinBuff are free functions (unmangled retail
    // symbols) that push newly created windows onto mWindowList1, so the data
    // members above are public for them. The singleton ctor/dtor stay private.

public:
    static CUIWindowManager* spInstance;

private:
    virtual ~CUIWindowManager();
    void Init();

}; //size = 0xA4

class CTTask_CUIWindowManager {
public:
    virtual ~CTTask_CUIWindowManager();

    // TODO: add fields
};


