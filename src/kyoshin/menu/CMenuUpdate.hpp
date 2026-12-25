#pragma once
#include "kyoshin/cf/CtrlRemoteApi.hpp"
#include "kyoshin/cf/CfCamSymbols.hpp"
#include <types.h>
#include "kyoshin/code_80135FDC_Bdat.hpp"
#include "monolib/lib/CLayoutRegion.hpp"
#include "kyoshin/code_80135FDC_Lyt.hpp"
#include "kyoshin/code_80135FDC_State.hpp"

namespace nw4r { namespace lyt {
    class Layout;
    class AnimTransform;
    class DrawInfo;
    class ArcResourceAccessor;
}}

class CProcess;
class CScn;
namespace cf { class CHelpManager; }

// One window that waits to open.
struct CMenuUpdateEntry {
    s32 mType; // 0x00: window type (0 = free slot)
    s32 mArg1; // 0x04: e.g. help / quest id
    s32 mArg2; // 0x08
    s32 mArg3; // 0x0C: signed delta

    CMenuUpdateEntry() : mType(0), mArg1(0), mArg2(0), mArg3(0) {}
    CMenuUpdateEntry(u32 type, u32 arg1, u32 arg2, u32 arg3)
        : mType(type), mArg1(arg1), mArg2(arg2), mArg3(arg3) {}
};

#include "kyoshin/IUIWindow.hpp"
#include "monolib/work/IWorkEvent.hpp"
#include "monolib/scn/IScnRender.hpp"
#include "kyoshin/CUICfManager.hpp"

class CMenuUpdate : public IUIWindow, public IWorkEvent, public IScnRender {
public:
    CScn* mScene; // 0x74
    CLayoutRegion mMemRegion; // 0x78 (size 0x10)
    nw4r::lyt::AnimTransform* mAnimIn; // 0x88
    nw4r::lyt::AnimTransform* mAnimKizunaIn; // 0x8C
    nw4r::lyt::AnimTransform* mActiveAnim; // 0x90
    CMenuUpdateEntry mEntries[8]; // 0x94 - 0x113 (queued requests)
    CMenuUpdateEntry mCurrent; // 0x114: request being shown
    u32 mMode; // 0x124, default 2
    f32 mFloat128; // 0x128
    f32 mTutorialWait; // 0x12C frames to wait after a tutorial

    CMenuUpdate(CScn* scene, u32 type, u32 arg1, u32 arg2, u32 arg3);
    virtual ~CMenuUpdate();
    virtual void Init();
    virtual void Term();
    virtual void Move();
    virtual void cbRenderBefore(CScn* scene);
    void UpsertEntry(int type, u32 arg1, u32 arg2, u32 arg3);
    void FormatNotifyText(const char* name, const char* fmtArg);
    void RebindLayout();
    int CheckBootGates();
    void EnterMode1Chime();
    void MaintainActive();
    void GuardFirstEntry();

    // Accessors
    void setBlocking(u8 val) { mIsBlocking = val; }
    int isRemoveRequested() { return mRemoveRequest; }
    void setRemoveRequest(u8 val) { mRemoveRequest = val; }

    static CMenuUpdate* create(CProcess* process, CScn* scene, int mode, int arg1, int arg2, int arg3);
    static void requestRemove();
};

class IUIWindow;

class CScn;

CScn* CfRes_getGameScene();
#include "kyoshin/cf/CfGameFlag.hpp"

BdatHeader* getGlobal0E0();
f32 getSceneFadeRemain(CScn* scene);
