#pragma once
#include "kyoshin/code_8025FB10.hpp"

#include "kyoshin/CSystemWindowApi.hpp"
#include <types.h>
#include "kyoshin/menu/MenuSndApi.hpp"

#include "monolib/work/CProcess.hpp"
#include "monolib/scn/IScnRender.hpp"
#include "monolib/work/IWorkEvent.hpp"
#include "kyoshin/IUIWindow.hpp"
#include "monolib/lib/UnkClass_8045F564.hpp"
#include "kyoshin/cf/CfGameManagerData.hpp"  // H3 label-owner decl (gmScene; gmGameFlags)
#include "kyoshin/code_80135FDC_Bdat.hpp"
#include "kyoshin/code_80135FDC_State.hpp"
#include "kyoshin/code_80135FDC_Lyt.hpp"
#include "kyoshin/CUICfManager_Res.hpp"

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

// 4-byte land-telop entry record (array at +0x9A, scanned in consumeTelopEntry).
struct CLandTelopEntry {
    CLandTelopEntry() : f0(0), f2(0) {}

    u16 f0;   // 0x00
    u8  f2;   // 0x02
};

/*
 * Land-telop menu screen process (singleton landTelopInstance, created by
 * createLandTelop). CTTask<IUIWindow> primary, IWorkEvent@0x6C,
 * IScnRender@0x70. Size 0xE4.
 *
 *   0x74 CScn* owning scene
 *   0x78 UnkClass_8045F564 embedded region (0x10 bytes)
 *   0x88..0xE0 layout-anim / control fields (0x8C u16, 0x8E u8 set from the
 *             ctor args; 0x9A..0xDA the 16-entry queue)
 *   0xE0 bool flag (restored from QstCnt_HasInstance_6B94 in Init)
 */
class CMenuLandTelop : public IUIWindow, public IWorkEvent, public IScnRender {
public:
    CMenuLandTelop(CScn* scene, u16 opt, u8 param);
    virtual ~CMenuLandTelop();
    virtual void Init();
    virtual void Term();
    virtual void Move();
    virtual void cbRenderBefore(CScn* scene);

    CScn* mScene;                        // 0x74 owning scene
    UnkClass_8045F564 mMemRegion;        // 0x78 embedded scratch region (0x10)
    nw4r::lyt::AnimTransform* mAnimTransform;  // 0x88 layout anim transform (bound in buildTelopLayout)
    u16 mLandmarkId;                           // 0x8C landmarklist row id (ctor opt)
    u8  mTelopMode;                            // 0x8E screen variant/mode (ctor param: 0 syswin, 1 sideinfo)
    s32 mState;                                // 0x90 show/animate/hold/hide state machine
    f32 mStateTimer;                           // 0x94 frame counter while mState == 2
    u8  mGetItemActive;                        // 0x98 cached CMenuGetItem_IsActive()
    CLandTelopEntry mEntries[16];              // 0x9A (16 * 4 = 0x40 bytes -> 0xDA)
    u8  mBannerBlocked;                        // 0xDA set while a blocking screen parks the banner (mode 0)
    f32 mBannerBlockTimer;                     // 0xDC frames since unblock; clears mBannerBlocked after >3
    u8  mQstCntActive;                         // 0xE0 cached QstCnt_HasInstance_6B94()

    enum TelopMode {
        TELOP_MODE_SYSWIN = 0,
        TELOP_MODE_SIDEINFO = 1
    };
};

#include "monolib/scn/CScn.hpp"

#include "kyoshin/CTaskGame.hpp"

// cf::CBattleManager battle-list view (only the +0x8 list head is touched by
// createLandTelop's non-empty check).
struct CBattleListNode {
    CBattleListNode* next;   // 0x0
};
struct CBattleListHead {     // view at cf::CBattleManager + 0
    u8 _0[0x8];
    CBattleListNode* list;   // 0x8
};

namespace cf {
class CBattleManager;  // forward decl only (list head at +0x8 via CBattleListHead)
}

// C-linkage imports/definitions: retail symbols in this TU are unmangled, so
// they are declared `extern "C"` to stop MWCC suffixing the reloc name
// (CSysWinSave.hpp / CMenuQstCnt.hpp idiom). The cpp definitions inherit the
// linkage; __dt__14CMenuLandTelopFv satisfies the member dtor at link time.
extern "C" {
CMenuLandTelop* createLandTelop(CProcess* parent, CScn* scene, u16 opt, u8 param);
int consumeTelopEntry(CMenuLandTelop* telop);
void retargetLandTelop(CMenuLandTelop* telop, u16 opt, u8 param);

int QstCnt_HasInstance_6B94();
// getBdatStringColumnValue / getInstance__Q22cf14CBattleManagerFv come from
// their canonical headers via the include chain (u32 / void* from
// kyoshin/cf/CBattleManager.hpp).
int isLandTelopActive();
int isLandTelopIdle();
void requestLandTelop();
unsigned char getLandTelopE0(void);
void buildTelopLayout(CMenuLandTelop* self);
}

// C++-linkage helpers (retail symbols are their mangled forms).


// Font handles dispatch through IDeviceFontInfo::getFont at +0x24 (real
// owner in monolib/device/CDeviceFont.hpp); no TU-local view is kept.

// Timing values in Move / buildTelopLayout are plain float literals.








// Font lookups use CDeviceFont::getFontInfo from its canonical header.














u32 PTNotice_IsActive_3C10();                      // party-change notice gate
u32 GetItemMulti_IsActiveFlag();                      // block-condition gate
u32 MenuTutorialIsCreated();                      // party-change notice gate
void* BpsStateSingletonToInt();                    // system menu open gate
unsigned char CMenuGetItem_IsActive();
int CMenuGetItem_GetField90();
u32 hasQuestWindow();                      // quest-menu gate

// C++-linkage import (retail symbol is the mangled playUISound__FUl).

// Global data imports (sbss/rodata; MWCC does not mangle global-scope data).
extern CMenuLandTelop* landTelopInstance;

extern u32 gmPauseFlags;      // render-gate mode bitfield (.sbss; bit 21 = busy)

