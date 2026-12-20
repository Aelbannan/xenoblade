#pragma once

#include "kyoshin/CItemBoxLine.hpp"

#include <types.h>

#include <monolib/util/FixStr.hpp>

#include "kyoshin/CTitleAHelp.hpp"
#include "kyoshin/CBgTex.hpp"
#include "kyoshin/CItemBoxGrid.hpp"
#include "kyoshin/code_80135FDC_State.hpp"
#include "kyoshin/code_80135FDC_Lyt.hpp"

class CScn;
class IScnRender;

// IUIWindow region (0x6C): CProcess base (0x00-0x3B) + vtable + Move/Draw
// Window bases: the canonical IUIWindow (kyoshin/IUIWindow.hpp) plus the
// monolib IScnRender interface at +0x6C. Both sub-vtables are compiler-emitted
// here (this TU owns the key function ~CMenuItemExchange).
#include "kyoshin/IUIWindow.hpp"
#include "monolib/scn/IScnRender.hpp"

/**
 * Menu item exchange / equipment screen controller.
 *
 *   0x00 IUIWindow base (0x6C)
 *   0x6C IScnRender sub-object vptr (composite vtable + 0x24)
 *   0x70 CScn* mScene (owning scene, addRenderCB target in Init)
 *   0x74 u32 mPageId (u16 pageId passed to the item-box ctors)
 *   0x78 CBgTex, 0x98 CTitleAHelp, 0xD0 CItemBoxLine, 0x70C CItemBoxGrid
 *   0x5118 u8 mPhase, 0x511C/0x5120 timers
 */
class CMenuItemExchange : public IUIWindow, public IScnRender {
public:
    CMenuItemExchange(CScn* scene, u32 arg);
    virtual ~CMenuItemExchange();
    virtual void Init();
    virtual void Term();
    virtual void Move();
    virtual void cbRenderBefore(CScn* scene);

    void Phase0Load();
    void GateFrom1();
    void Phase2Idle();
    void GateFrom3();
    void Phase4Fade();
    void GateFrom5();
    void Phase6Input();
    void Phase7Entry();
    void GateFrom8();

    CScn* mScene;                    // 0x70 owning scene
    u32 mPageId;                   // 0x74 (u16 pageId passed to the item-box ctors; name-guess: pageId is CItemBoxLine's ctor param name)
    CBgTex mBgTex;                   // 0x78
    CTitleAHelp mTitleAHelp;         // 0x98
    CItemBoxLine mItemBoxLine;       // 0xD0
    CItemBoxGrid mItemBoxGrid;       // 0x70C
    u8  mPhase;                      // 0x5118 phase (Move() switch dispatch 0..8; name-guess)
    f32 mFloat511C;                  // 0x511C (input-handler timer)
    f32 mFloat5120;                  // 0x5120 (state-4 fade float)

    enum Phase {
        ITEM_EXCHANGE_PHASE_LOAD = 0,
        ITEM_EXCHANGE_PHASE_GATE_FROM_1 = 1,
        ITEM_EXCHANGE_PHASE_IDLE = 2,
        ITEM_EXCHANGE_PHASE_GATE_FROM_3 = 3,
        ITEM_EXCHANGE_PHASE_FADE = 4,
        ITEM_EXCHANGE_PHASE_GATE_FROM_5 = 5,
        ITEM_EXCHANGE_PHASE_INPUT = 6,
        ITEM_EXCHANGE_PHASE_ENTRY = 7,
        ITEM_EXCHANGE_PHASE_GATE_FROM_8 = 8
    };
};

// Singleton factory: NULL when the screen already exists.
CMenuItemExchange* ItemEx_Create(CProcess* registParent, CScn* scene, u32 arg);

#include "monolib/scn/CScn.hpp"

// Retail-unmangled callee names (US strips the member manglings for the
// func_ helpers; isIdle keeps its C++ mangling). int returns keep the caller's
// `!= 0` as a plain cmpwi (no u8 mask) like retail. These names ARE the
// retail linker symbols - do not rename or "fix" the mangled forms.

// BgTex_Acquire_3C14: CBgTex member (kyoshin/CBgTex.hpp)
// CTitleAHelp::CTitleAHelp_load() is declared in kyoshin/CTitleAHelp.hpp.

// Load/anim hooks used by the phase gates (retail unmangled names).
// BgTex_IsLoaded_3E34: CBgTex member (kyoshin/CBgTex.hpp)

// cbRenderBefore gates / draw pipeline (retail verbatim names).
namespace nw4r { namespace lyt { class DrawInfo; } }
// BgTex_Draw_3D7C: CBgTex member (kyoshin/CBgTex.hpp)
extern u32 gmPauseFlags;   // cbRenderBefore mode-flag word (.sbss)

// Input-handler callees (retail unmangled names). isClassicController keeps the
// u32 return declared by CItemBoxGrid.hpp (included above) - do not redeclare.
// setPresentationFlag: canonical cf::CfGameManager::setPresentationFlag(bool).
u32 MenuTutorialIsCreated();

// Move()/phase-handler callees (retail unmangled names).
// BgTex_Tick_3D54: CBgTex member (kyoshin/CBgTex.hpp)

// Shared data imports (MWCC does not mangle global-scope data names).
extern char lbl_eu_80505324[];   // split1 .rodata string pool (Init title name)
