#pragma once

#include "kyoshin/menu/CMenuLandTelop.hpp"
#include <types.h>
#include "monolib/work/CProcess.hpp"
#include "monolib/lib/CLayoutRegion.hpp"
#include "monolib/scn/IScnRender.hpp"
#include "monolib/work/IWorkEvent.hpp"
#include "kyoshin/IUIWindow.hpp"
#include "kyoshin/QstData.hpp"
#include "kyoshin/cf/CfGameManagerData.hpp"
#include "kyoshin/code_80135FDC_State.hpp"
#include "kyoshin/cf/CfBdat.hpp"  // gQuestBdatTables

namespace nw4r { namespace lyt {
    class Layout;
    class AnimTransform;
}}
class CScn;

struct QstEntry {
    QstEntry(int a = 0, int b = 0, u8 c = 0, u8 d = 0, u8 e = 0);
    QstEntry(const QstEntry& other);
    QstEntry& operator=(const QstEntry& other);

    u16 questId;   // 0x00 quest id
    u16 targetId;   // 0x02
    u8  count;   // 0x04
    u8  goal;   // 0x05
    u8  targetKind;   // 0x06
};

// The message that tells of the progress of a quest.
class CMenuQstCnt : public IUIWindow, public IWorkEvent, public IScnRender {
public:
    CMenuQstCnt(CScn* scene, u16 a, u16 b, u8 c, u8 d, u8 e);
    virtual ~CMenuQstCnt();

    static CMenuQstCnt* create(CProcess* parent, CScn* scene, u16 a, u16 b, u8 c, u8 d, u8 e);
    static int isCreated();
    static CMenuQstCnt* sInstance;

    virtual void Init();
    virtual void Term();
    virtual void Move();
    virtual void cbRenderBefore(CScn* scene);
    void RefreshDisplay();
    void FinishAnim();
    void SignalReady();
    void AdvanceToOpen();
    void TickToOpened();

    static void invalidate();

    CScn* mScene;                        // 0x74 owning scene
    CLayoutRegion mMemRegion;        // 0x78
    nw4r::lyt::AnimTransform* mAnim88;   // 0x88 open animation
    int mState8C;                        // 0x8C
    f32 mValue90;                        // 0x90
    QstEntry mEntries[32];               // 0x94
    QstEntry mSelEntry;                  // 0x194
    u8  mReady;                            // 0x19C ready flag (set at end of Init)
};

extern "C" void __construct_array(void*, void*, void*, u32, u32);

