#pragma once

#include <types.h>
#include <monolib/scn/IScnRender.hpp>

#include "kyoshin/IUICf.hpp"
#include "kyoshin/CBgTex.hpp"
#include "kyoshin/CTitleAHelp.hpp"
#include "kyoshin/CCollepedia.hpp"
#include "kyoshin/code_80135FDC_Bdat.hpp"

// Forward declaration for the owning scene (CScn.hpp pulls broken monolib
// umbrella headers; keep the pointer opaque, same scheme as CMenuBattleEnd).
class CScn;

/*
 * Collepedia (encyclopedia) menu screen.
 *
 * Layout:
 *   0x00: IUICf           -- common in-game menu task base (0x58 bytes)
 *   0x58: IScnRender      -- render-callback subobject (secondary base, vptr)
 *   0x5C: CScn*           -- owning scene (removeRenderCB target in Term)
 *   0x60: CBgTex          -- background layout widget
 *   0x80: CTitleAHelp     -- title/help bar
 *   0xB8: CCollepedia     -- core collepedia data/logic (0x28FC bytes)
 *  0x29B4: u8 mState      -- phase/state indicator
 *  0x29B8: f32 mTimer     -- animation/open timer
 *  0x29BC: total size     -- sizeof(CMenuCollepedia) = 0x29BC
 */
class CMenuCollepedia : public IUICf, public IScnRender {
public:
    CMenuCollepedia(CScn* scene);
    virtual ~CMenuCollepedia();

    virtual void Init();
    virtual void Term();
    virtual void Move();
    virtual void cbRenderBefore(CScn* scene);

    void Colle_NavigateBack();
    void Colle_CloseMenu();
    void Colle_OpenMenu();
    void Colle_HandleInput();
    void Colle_BeginOpen();
    void Colle_MarkClosing();

    CScn* mScene;                 // 0x5C: owning scene
    CBgTex mBgTex;                // 0x60
    CTitleAHelp mTitleAHelp;      // 0x80
    CCollepedia mCollepedia;      // 0xB8 (0x28FC bytes -> 0x29B4)
    u8 mState;                    // 0x29B4
    f32 mTimer;                   // 0x29B8

    enum State {
        COLLEPEDIA_STATE_BEGIN_OPEN = 0,
        COLLEPEDIA_STATE_OPEN_MENU = 1,
        COLLEPEDIA_STATE_HANDLE_INPUT = 2,
        COLLEPEDIA_STATE_MARK_CLOSING = 3,
        COLLEPEDIA_STATE_CLOSED = 4
    };

};

// Singleton factory (us-8013C8F0 region): NULL when an instance already exists.
CMenuCollepedia* CollepediaCreateSingleton(CProcess* registParent, CScn* scene);

// C-linkage imports (retail symbol names - keep linkage/signatures verbatim).

// setPresentationFlag: canonical cf::CfGameManager::setPresentationFlag(bool).
// Declared by kyoshin/CMainMenu.hpp.
extern "C" void ArtsInfo_SetReadyFlag();
// BgTex_Release_3D9C: CBgTex member (kyoshin/CBgTex.hpp)
// isIdle declared int (not u8) so callers compare with cmpwi directly (no byte mask).

// CCollepedia callees (retail-unmangled func_ names).
extern "C" int clpGetInputOk(CCollepedia* self);
int clpIsOverlay(CCollepedia* self);
u32 clpIsBusy(CCollepedia* self);

// Widget ctor/dtor and Init helper calls (US retail strips these names).
extern "C" void __ct__CCollepedia(CCollepedia* self);
// CTitleAHelp::CTitleAHelp_load() is declared in kyoshin/CTitleAHelp.hpp.
// BgTex_Acquire_3C14: CBgTex member (kyoshin/CBgTex.hpp)

// Colle_HandleInput callees (retail-unmangled func_ names).
void clpPrevCatPg(CCollepedia* self);
void clpNextCatPg(CCollepedia* self);
void clpOnConfirm(CCollepedia* self);
// CfGameManager controller-type query: retail loads r3=-1 into the symbol
// (the no-arg member wrapper drops it), so call through the C name directly.

// One 8-byte element of the CCollepedia sub-array copied by Init's loop
// (0x500 entries at CCollepedia+0xE8, stride 8).
struct CollepediaSubEntry {
    u32 field_0;
    u32 field_4;
};

// vtable / PMF / shared data (MWCC does not mangle global-scope data names).
extern u32 __ptmf_null[3];

