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
#include "kyoshin/MenuUtil.hpp"
#include "kyoshin/cf/CfBdat.hpp"

namespace nw4r { namespace lyt {
    class AnimTransform;
}}
class CScn;

struct QstEntry {
    QstEntry(int questId = 0, int targetId = 0, u8 count = 0, u8 goal = 0, u8 targetKind = 0);
    QstEntry(const QstEntry& other);
    QstEntry& operator=(const QstEntry& other);

    u16 questId;   // 0x00 quest id
    u16 targetId;   // 0x02
    u8  count;   // 0x04
    u8  goal;   // 0x05
    u8  targetKind;   // 0x06 0: row of the enemy list, 1: item
};

// The message that tells of the progress of a quest.
class CMenuQstCnt : public IUIWindow, public IWorkEvent, public IScnRender {
public:
    enum QstCntState {
        QST_CNT_STATE_WAIT,
        QST_CNT_STATE_OPENING,
        QST_CNT_STATE_OPEN,
        QST_CNT_STATE_CLOSING,
    };

    CMenuQstCnt(CScn* scene, u16 questId, u16 targetId, u8 count, u8 goal, u8 targetKind);
    virtual ~CMenuQstCnt();

    static CMenuQstCnt* create(CProcess* parent, CScn* scene, u16 questId, u16 targetId, u8 count, u8 goal, u8 targetKind);
    static bool isCreated();
    static CMenuQstCnt* sInstance;

    virtual void Init();
    virtual void Term();
    virtual void Move();
    virtual void cbRenderBefore(CScn* scene);
    void showEntry();
    void stepClosing();
    void stepWait();
    void stepOpening();
    void stepOpen();

    static void requestClose();

    CScn* mScene;                        // 0x74 owning scene
    CLayoutRegion mMemRegion;        // 0x78
    nw4r::lyt::AnimTransform* mInAnim;   // 0x88 opens the message, played backwards to close it
    int mState;                          // 0x8C QstCntState
    f32 mOpenFrames;                     // 0x90 time it has stayed open
    QstEntry mEntries[32];               // 0x94
    QstEntry mCurrent;                  // 0x194
    u8  mReady;                            // 0x19C the layout is built
};
