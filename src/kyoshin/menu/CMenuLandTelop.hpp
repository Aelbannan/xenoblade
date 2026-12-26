#pragma once
#include "kyoshin/cf/object/CActorParamStatusTable.hpp"

#include <types.h>
#include "kyoshin/menu/MenuSnd.hpp"

#include "monolib/work/CProcess.hpp"
#include "monolib/scn/IScnRender.hpp"
#include "monolib/work/IWorkEvent.hpp"
#include "kyoshin/IUIWindow.hpp"
#include "monolib/lib/CLayoutRegion.hpp"
#include "kyoshin/cf/CfGameManagerData.hpp"
#include "kyoshin/code_80135FDC_Bdat.hpp"
#include "kyoshin/code_80135FDC_State.hpp"
#include "kyoshin/code_80135FDC_Lyt.hpp"
#include "kyoshin/CQuestWindowApi.hpp"

namespace nw4r {
namespace lyt {
class Layout;
class DrawInfo;
class ArcResourceAccessor;
class AnimTransform;
class Pane;
}
}
class CScn;

// A queued name.
struct CLandTelopEntry {
    CLandTelopEntry() : telopId(0), mode(0) {}

    u16 telopId;   // 0x00
    u8  mode;   // 0x02
};

// The banner with the name of an area or a landmark.
class CMenuLandTelop : public IUIWindow, public IWorkEvent, public IScnRender {
public:
    CMenuLandTelop(CScn* scene, u16 landmark, u8 mode);
    virtual ~CMenuLandTelop();
    virtual void Init();
    virtual void Term();
    virtual void Move();
    virtual void cbRenderBefore(CScn* scene);

    static CMenuLandTelop* create(CProcess* parent, CScn* scene, u16 landmark, u8 mode);
    static bool isSideInfo();
    static CMenuLandTelop* sInstance;
    void buildTelopLayout();
    void retarget(u16 landmark, u8 mode);
    int consumeEntry();

    static bool isIdle();
    static void requestClose();
    static bool isQstCntActive();

    CScn* mScene;                        // 0x74 owning scene
    CLayoutRegion mMemRegion;        // 0x78
    nw4r::lyt::AnimTransform* mAnimTransform;  // 0x88 layout anim transform (bound in buildTelopLayout)
    u16 mLandmarkId;                           // 0x8C row in landmarklist
    u8  mTelopMode;                            // 0x8E 0: system window, 1: side info
    s32 mState;                                // 0x90 a TelopState
    f32 mStateTimer;                           // 0x94 frames in TELOP_STATE_HOLD
    u8  mGetItemActive;                        // 0x98 cached CMenuGetItem::isCreated()
    CLandTelopEntry mEntries[16];              // 0x9A (16 * 4 = 0x40 bytes -> 0xDA)
    u8  mBannerBlocked;                        // 0xDA set while a blocking screen parks the banner (mode 0)
    f32 mBannerBlockTimer;                     // 0xDC frames since unblock; clears mBannerBlocked after >3
    bool  mQstCntActive;                         // 0xE0 cached CMenuQstCnt::isCreated()

    enum TelopMode {
        TELOP_MODE_SYSWIN = 0,
        TELOP_MODE_SIDEINFO = 1
    };

    // Column "category" of landmarklist, after the panes that show it. name-guess
    enum LandCategory {
        LAND_CATEGORY_LANDMARK = 0,
        LAND_CATEGORY_SECRET = 1,
        LAND_CATEGORY_AREA = 2
    };

    // name-guess. The system window plays its whole animation in TELOP_STATE_OUT.
    enum TelopState {
        TELOP_STATE_START = 0,
        TELOP_STATE_IN = 1,
        TELOP_STATE_HOLD = 2,
        TELOP_STATE_OUT = 3
    };
};

#include "monolib/scn/CScn.hpp"

#include "kyoshin/CTaskGame.hpp"
