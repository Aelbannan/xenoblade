#pragma once

#include <types.h>

#include "kyoshin/IUICf.hpp"
#include "monolib/scn/IScnRender.hpp"
#include "kyoshin/CBgTex.hpp"
#include "kyoshin/CTitleAHelp.hpp"
#include "kyoshin/cf/CfPadData.hpp"
#include "kyoshin/CPassiveSkill.hpp"
#include <nw4r/lyt.h>

class CScn;
class CMenuPassiveSkill;


/*
 * Passive skill menu screen. IUICf is the common menu task base (0x00..0x57);
 * the IScnRender subobject sits at 0x58 and is registered with the scene.
 */
class CMenuPassiveSkill : public IUICf, public IScnRender {
public:
    CMenuPassiveSkill(CScn* scene);
    virtual ~CMenuPassiveSkill();

    virtual void Init();
    virtual void Term();
    virtual void Move();
    virtual void cbRenderBefore(CScn* scene);

    static CMenuPassiveSkill* create(CProcess* parent, CScn* scene);
    static CMenuPassiveSkill* sInstance;

    /* 0x5C */ CScn* mScnRef;            // owning scene (addRenderCB / removeRenderCB target)
    /* 0x60 */ CBgTex mBgTex;
    /* 0x80 */ CTitleAHelp mTitleAHelp;
    /* 0xB8 */ UI::CPassiveSkill mPassiveSkill;
    u8 mState;                  // 0x2AC - screen state machine dispatched by Move (0=poll ready, 1=update, 2=input dispatch, 3=set ready, 4=closed)
    u8 _pad2AD[3];            // 0x2AD..0x2AF
    f32 mIdleTimer;             // 0x2B0 - idle timer, seeded with 0.0f, ticked +1.0f/frame clamped at 10.0f

    enum State {
        PASSIVE_SKILL_MENU_STATE_POLL_READY = 0,
        PASSIVE_SKILL_MENU_STATE_UPDATE = 1,
        PASSIVE_SKILL_MENU_STATE_INPUT = 2,
        PASSIVE_SKILL_MENU_STATE_SET_READY = 3,
        PASSIVE_SKILL_MENU_STATE_CLOSED = 4
    };
};

// Canonical TU-private imports and layout views for CMenuPassiveSkill.cpp.
#include "kyoshin/code_80135FDC_Bdat.hpp"
#include "kyoshin/code_80135FDC_State.hpp"
#include "kyoshin/code_80135FDC_Lyt.hpp"

unsigned long hasPassiveSkillMenu();
void pollPassiveSkillReady(CMenuPassiveSkill* menu);
void updatePassiveSkillMenu(CMenuPassiveSkill* menu);
void dispatchPassiveSkillInput(CMenuPassiveSkill* menu);
// BgTex_Tick_3D54: CBgTex member (kyoshin/CBgTex.hpp)
extern "C" void setPassiveSkillReady(CMenuPassiveSkill* menu);
void advancePassiveSkillState(CMenuPassiveSkill* menu);
void tryOpenPassiveSkill(CMenuPassiveSkill* menu);
void confirmPassiveSkillMenu(CMenuPassiveSkill* menu);
// Declared by kyoshin/CMainMenu.hpp.
extern "C" void ArtsInfo_SetReadyFlag();



// mIdleTimer is seeded with 0.0f by the constructor.


// Widget-rebuild imports used by Init (retail-unmangled C symbols).
extern "C" void __as__17UnkClass_8045F564FRC17UnkClass_8045F564(void* dst, void* src);
extern "C" void __ct__6CBgTexFUc(CBgTex* self, u8 arg);
extern "C" void __ct__11CTitleAHelpFPcUc(CTitleAHelp* self, char* name, u8 arg);
// BgTex_Acquire_3C14: CBgTex member (kyoshin/CBgTex.hpp)
// CTitleAHelp::CTitleAHelp_load() is declared in kyoshin/CTitleAHelp.hpp.
// CScn::addRenderCB is declared in monolib/scn/CScn.hpp.
// No premangled decl needed: the call site uses the real member.
// CPassiveSkill_loadSkillData is now UI::CPassiveSkill::loadSkillData.


// Game-progress flag getter (shared split1 helper, retail-unmangled name).
#include "kyoshin/cf/CtrlRemoteApi.hpp"

// unmangled; each takes the +0xB8 sub-object).

// +0x180 state-byte setter / pending-transition poller on the +0xB8 object.
// UI_CPassiveSkill_setByte180 is now UI::CPassiveSkill::setByte180.

// Timer tick uses 1.0f / 10.0f literals around mIdleTimer.

// ---------------------------------------------------------------------------
// Retail-unmangled imports (US strips these member manglings; C linkage binds
// the verbatim symbol names).
// ---------------------------------------------------------------------------
// CScn::removeRenderCB is declared in monolib/scn/CScn.hpp.
// BgTex_Release_3D9C: CBgTex member (kyoshin/CBgTex.hpp)
// int (not u8): callers compare r3 directly with cmpi, no rlwinm mask.
// BgTex_IsLoaded_3E34: CBgTex member (kyoshin/CBgTex.hpp)
// BgTex_Draw_3D7C: CBgTex member (kyoshin/CBgTex.hpp)

// UI::CPassiveSkill helpers (first arg is the +0xB8 sub-object).
// CPassiveSkill_teardown / CPassiveSkill_draw are now UI::CPassiveSkill members.
// (line-neutral)
// UI::CPassiveSkill::~CPassiveSkill is declared in kyoshin/CPassiveSkill.hpp.

// Destructors declared in kyoshin/CTitleAHelp.hpp and kyoshin/CBgTex.hpp;
// game-side CProcess D2 wrapper lives in CMainMenu.cpp.
// Both are real virtual members of their classes.

// cf pad enable/disable (retail pre-mangled name), sound-op helper.
// setPresentationFlag: canonical cf::CfGameManager::setPresentationFlag(bool).

// Scene-active gate + TaskGame queries used by cbRenderBefore.

// DrawInfo setup helper; the C++ declaration mangles to the retail name
// SetWideLocAdjust__FPQ34nw4r3lyt8DrawInfo.

// Shared mode bitfield (bit 21 / IBM bit 10 gates cbRenderBefore draws).
extern u32 gmPauseFlags;
