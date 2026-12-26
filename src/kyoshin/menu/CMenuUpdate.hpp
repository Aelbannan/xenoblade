#pragma once
#include <types.h>
#include "kyoshin/MenuUtil.hpp"
#include "monolib/lib/CLayoutRegion.hpp"

namespace nw4r { namespace lyt {
    class AnimTransform;
}}

class CProcess;
class CScn;
namespace cf { class CHelpManager; }

// One window that waits to open.
struct CMenuUpdateEntry {
    s32 mType; // 0x00: a CUIWindowManager::NoticeType, NOTICE_NONE = free slot
    s32 mId; // 0x04: row of the quest, tutorial or buff, or the member whose town affinity changed
    s32 mTarget; // 0x08: town, or row of "JNL_PClinelist"
    s32 mDelta; // 0x0C: change of the affinity

    CMenuUpdateEntry() : mType(0), mId(0), mTarget(0), mDelta(0) {}
    CMenuUpdateEntry(u32 type, u32 id, u32 target, u32 delta)
        : mType(type), mId(id), mTarget(target), mDelta(delta) {}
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
    // name-guess
    enum Mode {
        MODE_START = 0, // plays the sound
        MODE_SHOW = 1,
        MODE_IDLE = 2 // until the next message may be shown
    };

    u32 mMode; // 0x124 a Mode
    f32 mFloat128; // 0x128 written, never read
    f32 mTutorialWait; // 0x12C frames to wait after a tutorial

    CMenuUpdate(CScn* scene, u32 type, u32 id, u32 target, u32 delta);
    virtual ~CMenuUpdate();
    virtual void Init();
    virtual void Term();
    virtual void Move();
    virtual void cbRenderBefore(CScn* scene);
    void addMessage(int type, u32 id, u32 target, u32 delta);
    void setPicture(const char* paneName, const char* tplName);
    void showCurrent();
    bool isHeldBack();
    void stepStart();
    void stepShow();
    void stepIdle();

    // Accessors
    void setBlocking(bool val) { mIsBlocking = val; }
    bool isRemoveRequested() { return mRemoveRequest; }
    void setRemoveRequest(bool val) { mRemoveRequest = val; }

    static CMenuUpdate* create(CProcess* process, CScn* scene, int type, int id, int target, int delta);
    static void requestRemove();
};

class IUIWindow;

class CScn;

CScn* CfRes_getGameScene();
#include "kyoshin/cf/CfGameFlag.hpp"

BdatHeader* getBuffTable();
f32 getSceneFadeRemain(CScn* scene);
