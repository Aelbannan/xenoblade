#include "kyoshin/makecrystal/CMenuMakeCrystal.hpp"
#include "kyoshin/CMainMenu.hpp" // CMainMenu_GetInstancePtr
#include "kyoshin/cf/CfGameManager.hpp"
#include "kyoshin/CBgTex.hpp"
#include "revolution/gx/GXPixel.h"
#include "monolib/util/MemManager.hpp"
#include "monolib/work/CWorkThreadSystem.hpp"
#include "monolib/core/CPadManager.hpp"
#include <nw4r/lyt/lyt_drawInfo.h>
#include "kyoshin/cf/CtrlRemoteApi.hpp"
#include "kyoshin/CTaskGame.hpp"
#include "kyoshin/code_80135FDC_State.hpp"
#include "monolib/scn/CScn.hpp"

// Render-gate mode bitfield (.sbss); bit 21 set means rendering is blocked.
extern u32 gmPauseFlags;

// ---------------------------------------------------------------------------
// Retail-unmangled callees bound literally (US relocs carry stripped names;
// see CTaskGameEvt.cpp / CSysWinScenarioLog.cpp precedent).
// ---------------------------------------------------------------------------
extern "C" {

void CUICfManager_createQueuedMenus();
// BgTex_Draw_3D7C: CBgTex member (kyoshin/CBgTex.hpp)
// BgTex_Tick_3D54: CBgTex member (kyoshin/CBgTex.hpp)

void mkCrystalTick(void* self);                            // CMakeCrystalWin tick
void ArtsInfo_SetReadyFlag();
// CBgTex and UnkClass_8045F564 copies use their real C++ declarations.
// BgTex_Release_3D9C: CBgTex member (kyoshin/CBgTex.hpp)
void mkCrystalTeardown(void*);
// setPresentationFlag: canonical cf::CfGameManager::setPresentationFlag(bool).
// Retail symbol keeps its Fv mangling even though it takes the pad index.
// Unmangled local helper (bound literally).

// BgTex_Acquire_3C14: CBgTex member (kyoshin/CBgTex.hpp)

// The render callback is registered through CScn::addRenderCB (see CScn.hpp).




}
void MakeCrystalInitWin(CMenuMakeCrystal* self);
void CTaskGame_stopVision();
void MenuSnd_StopAllSlots_89C88();
void CCharVoiceMan_FlushAll();

// Real C++ declarations from the owning CMakeCrystalWin.hpp.
u32 mkCrystalGetFlag4361(void* self);
u32 mkCrystalGetWord10(void* self);

// Defined in CMiniMap.cpp (C++ linkage, retail symbol MiniMapSetActiveFlag__Fv).
void MiniMapSetActiveFlag();

// Declared by kyoshin/CMainMenu.hpp.

// UI sound effect (playUISound__FUl).
// MakeCrystalInitWin helper: init the CBgTex sub-object and arm the state byte.
// (declared extern "C" above -- retail symbol is unmangled)

// Stack temporaries used by Init(). The retail frame is 0x43A0 bytes; these
// mirror the local objects at their frame offsets so the callee calls see the
// same sub-object layout.
// CBgTex-shaped temp (frame +0x08): UnkClass_8011C974 sub-object at +0x04,
// then three words and three bytes copied out to this+0x74..+0x7E.
struct MCBgTemp {
    u8 _00[0x04];       // +0x00
    u8 unk[0x10];       // +0x04: UnkClass_8011C974 sub-object
    u32 field_0x14;
    u32 field_0x18;
    u8 field_0x1C;
    u8 field_0x1D;
    u8 field_0x1E;
};
// CMakeCrystalWin-shaped temp (frame +0x28): four words at +0x08 copied to
// this+0x88..+0x94, remaining bytes consumed by ItemEx_CopyTitle.
struct MCWinTemp {
    u8 _00[0x08];
    u32 field_0x08;     // frame +0x30
    u32 field_0x0C;
    u32 field_0x10;
    u32 field_0x14;
    u8 tail[0x38];      // frame +0x40..+0x77
};
// Trailing state bytes of CMenuMakeCrystal written by Init.
struct MCTailState {
    u8 _00[0x74];
    CFileHandle* field_0x74;
    nw4r::lyt::Layout* field_0x78;
    u8 field_0x7C;
    u8 field_0x7D;
    u8 field_0x7E;
    u8 _7F[0x43E0 - 0x7F];
    u8 ready0;          // 0x43E0
    u8 ready1;          // 0x43E1
    u8 _e2[3];
    u8 gate;            // 0x43E5
};
// Bytes at frame +0x4388/+0x4389 inside the record temp.
struct MCRecTail {
    u8 _00[0x30];
    u8 b30;
    u8 b31;
};

// Builds the IUICf task base (CProcess + composite vtables + null PTMF callbacks
// are done by the compiler), stores the owning scene, constructs CBgTex and the
// raw CMakeCrystalWin block, then arms the state bytes.
CMenuMakeCrystal::CMenuMakeCrystal(CScn* scene) : mScene(scene), mBgTex(0), mCrystalWin(0, 0) {
    mField43E4 = MAKE_CRYSTAL_STATE_0;
    mField43E5 = 1;
}

CMenuMakeCrystal::~CMenuMakeCrystal() {}

void CMenuMakeCrystal::Init() {
    CCharVoiceMan_FlushAll();
    MenuSnd_StopAllSlots_89C88();
    CTaskGame_stopVision();
    cf::CfGameManager::setPresentationFlag(1);

    // Build a temporary CBgTex, clone its UnkClass sub-object into this+0x64
    // plus its scalar fields into this+0x74..+0x7E, then destroy the temp.
    {
        CBgTex bg(0);
        mBgTex.mMemRegion = bg.mMemRegion;
        reinterpret_cast<MCTailState*>(this)->field_0x74 = bg.mFileHandle;
        reinterpret_cast<MCTailState*>(this)->field_0x78 = bg.mLayout;
        reinterpret_cast<MCTailState*>(this)->field_0x7C = bg.mLayoutReady;
        reinterpret_cast<MCTailState*>(this)->field_0x7D = bg.mLoaded;
        reinterpret_cast<MCTailState*>(this)->field_0x7E = bg.mPtmMode;
    }

    mBgTex.BgTex_Acquire_3C14();

    // Reset the window by assigning a freshly built one. The implicit
    // CMakeCrystalWin::operator= is inlined here; the member assignments it
    // calls (CModelDispMakeCrystal, CMCCrystalBox, CLoad, ...) are emitted
    // out of line in this unit.
    mCrystalWin = CMakeCrystalWin(reinterpret_cast<u32>(this),
                                  *reinterpret_cast<u32*>(reinterpret_cast<u8*>(this) + 0x5C));

    // Register the render callback (the IScnRender sub-object at +0x58) with
    // the owning scene.
    void* render = this;
    if (this != NULL) {
        render = reinterpret_cast<u8*>(this) + 0x58;
    }
    mScene->addRenderCB(static_cast<IScnRender*>(render), 0xD, 1);
    mScene->setPauseFlag(0);

    reinterpret_cast<MCTailState*>(this)->gate = (CtrlRemote_TouchBitByArg(0x3386) != 0);
    MiniMapSetActiveFlag();
}

#include "kyoshin/code_80135FDC_Lyt.hpp"

// CScn is included above, next to the other monolib headers.

void CMenuMakeCrystal::Term() {
    CDeviceVI::waitForDrawDone();
    CUICfManager_createQueuedMenus();
    mScene->setPauseFlag(1);
    IScnRender* render = this;
    mScene->removeRenderCB(render);
    mBgTex.BgTex_Release_3D9C();
    mkCrystalTeardown(&mCrystalWin);
    sInstance = nullptr;
    cf::CfGameManager::setPresentationFlag(0);
}

// State byte at +0x43E4 plus its "ready" flag at +0x43E5.
struct MCStateBytes {
    u8 _00[0x43E4];
    u8 state;     // 0x43E4
    u8 ready;     // 0x43E5
};

// Callback-era flag byte at +0x54 (set when the menu finishes).
struct MCDoneFlag {
    u8 _00[0x54];
    u8 done;
};

void CMenuMakeCrystal::Move() {
    if (CTaskGame::getInstance()->isFlag01Set() || (gmPauseFlags & 0x200000))
        return;
    MCStateBytes* st = reinterpret_cast<MCStateBytes*>(this);
    MCDoneFlag* done = reinterpret_cast<MCDoneFlag*>(this);

    if (mCrystalWin.mkCrystalIsBusyState() == 0) {
        CPad* pad = cf::CfGameManager::getCurrentPad();
        u32 btn;
        // Button bit depends on the controller type (classic vs Wii).
        if (cf::CfGameManager::isClassicController(-1) != 0) {
            btn = (pad->mPressedButtonFlags >> 23) & 1;
        } else {
            btn = (pad->mPressedButtonFlags >> 10) & 1;
        }
        if (btn != 0) {
            if (CMainMenu_GetInstancePtr() != 0) {
                ArtsInfo_SetReadyFlag();
                playUISound(6);
            }
            st->state = MAKE_CRYSTAL_STATE_3;
        }
    }

    switch (st->state) {
    case MAKE_CRYSTAL_STATE_0:
        MakeCrystalInitWin(this);
        break;
    case MAKE_CRYSTAL_STATE_1:
        st->state = MAKE_CRYSTAL_STATE_2;
        break;
    case MAKE_CRYSTAL_STATE_2:
        if (mkCrystalGetFlag4361(&mCrystalWin) != 0) {
            st->state = MAKE_CRYSTAL_STATE_3;
        }
        break;
    case MAKE_CRYSTAL_STATE_3:
        done->done = 1;
        break;
    }

    mBgTex.BgTex_Tick_3D54();
    mkCrystalTick(&mCrystalWin);
}

void CMenuMakeCrystal::cbRenderBefore(CScn*) {
    if (CTaskGame::getInstance()->isFlag01Set() || (gmPauseFlags & 0x200000))
        return;
    if (IsMenuState621F0() == 0)
        return;
    GXSetZMode(GX_DISABLE, GX_NEVER, GX_DISABLE);
    nw4r::lyt::DrawInfo drawInfo;
    SetWideLocAdjust(&drawInfo);
    mBgTex.BgTex_Draw_3D7C(&drawInfo);
}

// Singleton instance of the crystal-crafting menu.
CMenuMakeCrystal* CMenuMakeCrystal::sInstance;

// Factory: create the singleton under `parent`. Returns NULL when it already
// exists; otherwise allocates the object from work memory, constructs it,
// registers it and returns the stored singleton.
CMenuMakeCrystal* CMenuMakeCrystal::create(CProcess* parent, CScn* scene) {
    if (sInstance != nullptr) {
        return nullptr;
    }

    CMenuMakeCrystal* menu = new (CWorkThreadSystem::getWorkMem()) CMenuMakeCrystal(scene);
    sInstance = menu;
    menu->Regist(parent, false);
    return sInstance;
}

bool MakeCrystalIsCreated() { return CMenuMakeCrystal::sInstance != nullptr; }
void* MakeCrystalGetWinData() {
    unsigned char* p = reinterpret_cast<unsigned char*>(CMenuMakeCrystal::sInstance);
    if (p != 0) {
        return reinterpret_cast<void*>(mkCrystalGetWord10(p + 0x80));
    }
    return 0;
}

// BgTex_IsLoaded_3E34: CBgTex member (kyoshin/CBgTex.hpp)
extern "C" void mkCrystalBuildWin(void*);

// Init the +0x60 sub-object when it reports active, then set the +0x43E4 flag.
void MakeCrystalInitWin(CMenuMakeCrystal* self) {
    if (self->mBgTex.BgTex_IsLoaded_3E34() != 0) {
        mkCrystalBuildWin(&self->mCrystalWin);
        self->mField43E4 = CMenuMakeCrystal::MAKE_CRYSTAL_STATE_1;
    }
}
