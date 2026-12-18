// Auto-scaffolded catalog TU for kyoshin/menu/CMenuMapSelectSC
// Replace stubs with high-level C/C++ during decomp.

#include "kyoshin/cf/CfGameManager.hpp"
#include <nw4r/lyt/lyt_drawInfo.h>
#include "kyoshin/menu/CMenuMapSelectSC.hpp"
#include "kyoshin/CSysWin.hpp"
#include "kyoshin/code_80135FDC_Bdat.hpp"
#include "kyoshin/code_80135FDC_State.hpp"
#include "kyoshin/code_80135FDC_Lyt.hpp"

// Retail-unmangled callee names (US strips mangling for these func_ helpers);
// declared extern "C" so call sites emit the literal retail reloc names.
// Mirrors the CMenuOption/CMenuGCItem pattern for the same helpers. Return
// types are int (not u8) so callers compare with cmpwi directly (no byte
// mask), matching retail.

// (memberized: CFade_FadeIn -> CFade::In; declaration moved into class CFade)

// warpToLandmark is declared in CfGameManager.hpp with its retail (u16,u32) form.



// World-map phase helpers (retail-unmangled callee names).
void MapSelectSCResetFloorMapIdle(CMenuMapSelectSC* menu);
void MapSelectSCCommitCursorIdle(CMenuMapSelectSC* menu);
void MapSelectSCBeginFadeIn(CMenuMapSelectSC* menu);
void MapSelectSCPrepFloorMap(CMenuMapSelectSC* menu);
void MapSelectSCShowMapText(CMenuMapSelectSC* menu);
void MapSelectSCHandleInput(CMenuMapSelectSC* menu);

// ---------------------------------------------------------------------------
// Additional retail-unmangled callee names for the world-map (SC) screen.
// ---------------------------------------------------------------------------
// CScn-side helpers: scene enable flag + render-callback management.
// int return (mismatched vs the (void*, u8) definition) blocks -ipa inlining
// of the 1-line body, keeping the retail `bl Scn_SetPauseFlag` call site.
// CFloorMap helpers (retail unmangles these member helpers).
// (memberized: FloorMap_SetMapTable -> CFloorMap::SetMapTable; declaration moved into class CFloorMap)
// CTitleAHelp / CFade draw + reset helpers.
// (memberized: CFade_Unload -> CFade::Unload; declaration moved into class CFade)
// UI/sound + scene-active helpers.
extern "C" void UIWin_ControlWindowLists(u32 a, u32 b);
// setPresentationFlag: canonical cf::CfGameManager::setPresentationFlag(bool).
// Ctor/re-init helpers for the embedded widgets (retail-unmangled).
extern "C" void __ct__11CTitleAHelpFPcUc(CTitleAHelp* self, char* name, u8 arg);
extern "C" void __as__17UnkClass_8045F564FRC17UnkClass_8045F564(void* dest, void* src);
// CTitleAHelp::CTitleAHelp_load() is declared in kyoshin/CTitleAHelp.hpp.
extern "C" void __dt__11CTitleAHelpFv(CTitleAHelp* _this, int flags);

#include "kyoshin/CScrollBar.hpp"
// playUISound__FUl / SetWideLocAdjust__FPQ34nw4r3lyt8DrawInfo.

// Data imports (MWCC does not mangle global-scope data names).
extern u32 gCurFldMapRow;   // current map id (bdat row) -> floor map select
extern u32 gmPauseFlags;   // global mode bitfield (bit 0x400 = world-map gate)
extern u32 __ptmf_null[3];    // null pointer-to-member-function constant

#include "kyoshin/CTaskGame.hpp"

#include <new>
#include <cstring>
#include <revolution/gx/GXPixel.h>
#include "kyoshin/CTitleAHelp.hpp"
#include "kyoshin/CTitleAHelpImports.hpp"

// Out-of-line constructor (retail keeps it as its own function; the member
// initialisers run in declaration order: parent ref, CTitleAHelp, CFade,
// CFloorMap, then the state byte and timer).
CMenuMapSelectSC::CMenuMapSelectSC(CProcess* parent)
    : mParentRef(parent), mTitleAHelp(0, 0), mState(MAP_SELECT_SC_STATE_WAIT_READY), mTimer(0.0f) {}

CMenuMapSelectSC::~CMenuMapSelectSC() {}

void CMenuMapSelectSC::Init() {
    cf::CfGameManager::setPresentationFlag(1);

    // --- Re-initialise the embedded CTitleAHelp via a temporary ---
    char* name = BdatTouchStringCell("MNU_map", "name", 1);

    u8 tempTitle[0x38];
    __ct__11CTitleAHelpFPcUc(reinterpret_cast<CTitleAHelp*>(tempTitle), name, 0x4a);

    __as__17UnkClass_8045F564FRC17UnkClass_8045F564(&mTitleAHelp.unk4, &reinterpret_cast<CTitleAHelp*>(tempTitle)->unk4);
    CTitleAHelp* tmpTitle = reinterpret_cast<CTitleAHelp*>(tempTitle);
    mTitleAHelp.mFileHandle = tmpTitle->mFileHandle;
    mTitleAHelp.mArcResourceAccessor = tmpTitle->mArcResourceAccessor;
    mTitleAHelp.mLayout = tmpTitle->mLayout;
    mTitleAHelp.mAnimTrans20 = tmpTitle->mAnimTrans20;
    mTitleAHelp.mAnimTrans24 = tmpTitle->mAnimTrans24;
    mTitleAHelp.unk28 = tmpTitle->unk28;
    mTitleAHelp.unk2c = tmpTitle->unk2c;
    mTitleAHelp.mName = tmpTitle->mName;
    mTitleAHelp.unk34 = tmpTitle->unk34;
    mTitleAHelp.unk35 = tmpTitle->unk35;
    mTitleAHelp.unk36 = tmpTitle->unk36;
    mTitleAHelp.unk37 = tmpTitle->unk37;
    __dt__11CTitleAHelpFv(tmpTitle, -1);

    mTitleAHelp.CTitleAHelp_load();

    // --- Re-initialise the embedded CFade via a temporary ---
    {
        CFade tmpFade;
        __as__17UnkClass_8045F564FRC17UnkClass_8045F564(&mFade.mMemRegion, &tmpFade.mMemRegion);
        mFade.mFileHandle = tmpFade.mFileHandle;
        mFade.mArcResAcc = tmpFade.mArcResAcc;
        mFade.mLayout = tmpFade.mLayout;
        mFade.mAnimTrans = tmpFade.mAnimTrans;
        mFade.mIsLoaded = tmpFade.mIsLoaded;
        mFade.mFadeState = tmpFade.mFadeState;
        mFade.mReady = tmpFade.mReady;
        mFade.mVisible = tmpFade.mVisible;
    }

    mFade.StartLoad();

    // --- Re-initialise the embedded CFloorMap via a temporary ---
    mFloorMap = CFloorMap();

    // Register the widget as an IScnRender render callback on its parent scene.
    reinterpret_cast<CScn*>(mParentRef)->addRenderCB(this, 0xd, 1);
}

void CMenuMapSelectSC::Term() {
    CDeviceVI::waitForDrawDone();
    (reinterpret_cast<CScn*>(mParentRef))->setPauseFlag(1);

    reinterpret_cast<CScn*>(mParentRef)->removeRenderCB(this);

    mTitleAHelp.teardown();
    (&mFade)->Unload();
    mFloorMap.Teardown();

    sInstance = 0;
    cf::CfGameManager::setPresentationFlag(0);
}

void CMenuMapSelectSC::Move() {
    CTaskGame::getInstance();
    if (CTaskGame::isFlag01Set() || (gmPauseFlags & 0x200000)) return;
    switch (mState) {
    case MAP_SELECT_SC_STATE_WAIT_READY:
        MapSelectSCBeginFadeIn(this);
        break;
    case MAP_SELECT_SC_STATE_PREP_FLOOR_MAP:
        MapSelectSCPrepFloorMap(this);
        break;
    case MAP_SELECT_SC_STATE_SHOW_MAP_TEXT:
        MapSelectSCShowMapText(this);
        break;
    case MAP_SELECT_SC_STATE_FADE_OUT:
        if (mFade.IsVisible() != 0) {
            mState = MAP_SELECT_SC_STATE_HANDLE_INPUT;
        }
        break;
    case MAP_SELECT_SC_STATE_HANDLE_INPUT:
        MapSelectSCHandleInput(this);
        break;
    case MAP_SELECT_SC_STATE_RESET_IDLE:
        MapSelectSCResetFloorMapIdle(this);
        break;
    case MAP_SELECT_SC_STATE_COMMIT_IDLE:
        MapSelectSCCommitCursorIdle(this);
        break;
    case MAP_SELECT_SC_STATE_DONE:
        mField54 = 1;
        break;
    }
    mTitleAHelp.updateHelp();
    mFade.Update();
    mFloorMap.UpdateFrame();
}

void CMenuMapSelectSC::cbRenderBefore(CScn*) {
    CTaskGame::getInstance();
    if (CTaskGame::isFlag01Set() || (gmPauseFlags & 0x200000)) return;
    if (IsMenuState621F0() == 0) return;
    GXSetZMode(GX_FALSE, GX_NEVER, GX_FALSE);
    nw4r::lyt::DrawInfo drawInfo;
    SetWideLocAdjust(&drawInfo);
    mFloorMap.Draw(&drawInfo);
    mTitleAHelp.drawHelp(&drawInfo);
    mFade.Draw(&drawInfo);
}

CMenuMapSelectSC* CMenuMapSelectSC::sInstance;

// Create the world-map (SC) singleton: returns 0 when it already exists,
// otherwise allocates the object (0x3410 bytes), constructs it in place, stores
// the singleton and registers it as a CProcess child of `parent`.
extern "C" CMenuMapSelectSC* MapSelectSCCreate(CProcess* parent, CProcess* arg) {
    if (CMenuMapSelectSC::sInstance != 0) {
        return 0;
    }

    playUISound(4);
    CMenuMapSelectSC* obj = new (CWorkThreadSystem::getWorkMem()) CMenuMapSelectSC(arg);
    CMenuMapSelectSC::sInstance = obj;
    obj->Regist(parent, false);
    return CMenuMapSelectSC::sInstance;
}

// (sInstance != 0)
bool MapSelectSCIsCreated() { return CMenuMapSelectSC::sInstance != 0; }

// World-map phase 0: wait for the title/help bar and fade to be ready, then
// start the fade-in animation and advance to phase 1.
void MapSelectSCBeginFadeIn(CMenuMapSelectSC* menu) {
    if (menu->mTitleAHelp.isInitialized() && menu->mFade.IsReady()) {
        (&menu->mFade)->In();
        menu->mState = CMenuMapSelectSC::MAP_SELECT_SC_STATE_PREP_FLOOR_MAP;
    }
}

// World-map phase 2: once the fade has finished hiding, prepare the floor map
// for the current map id, start its file loads, advance to phase 3 and play
// the confirm sound.
void MapSelectSCPrepFloorMap(CMenuMapSelectSC* menu) {
    if (menu->mFade.IsVisible() != 0) {
        (reinterpret_cast<CScn*>(menu->mParentRef))->setPauseFlag(0);
        (&menu->mFloorMap)->SetMapTable((u8)gCurFldMapRow);
        menu->mFloorMap.LoadMapFiles();
        menu->mState = CMenuMapSelectSC::MAP_SELECT_SC_STATE_SHOW_MAP_TEXT;
        UIWin_ControlWindowLists(1, 0);
    }
}

// World-map phase 2: once the scrollbar is visible, populate the title/help
// bar text for the current map, start its animation and advance to phase 3.
void MapSelectSCShowMapText(CMenuMapSelectSC* menu) {
    if (menu->mFloorMap.GetField42Gated() != 0) {
        menu->mTitleAHelp.setTitleVisible(false);
        char* name = BdatTouchStringCell("MNU_map", "name", 3);
        menu->mTitleAHelp.setInfoText(name);
        if (CtrlRemote_TouchBitByArg(0x3212) != 0) {
            menu->mTitleAHelp.setCautionVisible(true);
        }
        menu->mTitleAHelp.layoutHelpRow(0);
        menu->mTitleAHelp.func_801C412C();
        menu->mFloorMap.LoadStageLayout();
        playUISound(0x6d);
        menu->mFade.FadeOut();
        menu->mState = CMenuMapSelectSC::MAP_SELECT_SC_STATE_FADE_OUT;
    }
}

// World-map phase 4: floor-map input handler. Accumulates a per-frame timer,
// then dispatches the current pad state to the cursor/selection helpers. The
// pad layout differs between Classic (bits 21-23/25-26) and Wiimote/Nunchuk
// (bits 4-5/10/12) controllers.
void MapSelectSCHandleInput(CMenuMapSelectSC* menu) {
    if (menu->mFloorMap.ClassifyByte41() != 0) {
        return;
    }

    menu->mTimer += 1.0f;
    if (menu->mTimer > 10.0f) {
        menu->mTimer = 10.0f;
    }

    if (cf::CfGameManager::isClassicController(-1) != 0) {
        // Classic controller layout.
        if (menu->mFloorMap.CheckRowVisited() != 0) {
            if (menu->mFloorMap.GetBdatMaxRow() > 1 && menu->mFloorMap.GetField208Plain() != 0) {
                menu->mTitleAHelp.layoutHelpRow(0x4b);
            } else {
                menu->mTitleAHelp.layoutHelpRow(0x4c);
            }
        } else {
            if (menu->mFloorMap.GetBdatMaxRow() > 1 && menu->mFloorMap.GetField208Plain() != 0) {
                menu->mTitleAHelp.layoutHelpRow(0x4d);
            } else {
                menu->mTitleAHelp.layoutHelpRow(0x4e);
            }
        }
        menu->mFloorMap.SetPaneFlag(0);

        CPad* pad = cf::CfGameManager::getCurrentPad();
        if ((pad->mTurboPressButtonFlags & 0x02000000) != 0 &&
            menu->mFloorMap.GetBdatMaxRow() > 1 &&
            menu->mFloorMap.GetField208Gated() != 0 &&
            menu->mFloorMap.IsSysWinBusy() == 0) {
            menu->mFloorMap.UpdateRowPanePos();
            return;
        }
        if ((pad->mTurboPressButtonFlags & 0x04000000) != 0 &&
            menu->mFloorMap.GetBdatMaxRow() > 1 &&
            menu->mFloorMap.GetField208Gated() != 0 &&
            menu->mFloorMap.IsSysWinBusy() == 0) {
            menu->mFloorMap.CursorNextFloor();
            return;
        }

        if ((pad->mPressedButtonFlags & 0x00200000) != 0) {
            menu->mFloorMap.OpenRowWindow();
            if (menu->mFloorMap.GetU16Field5A() != 0) {
                (&menu->mFade)->In();
                menu->mState = CMenuMapSelectSC::MAP_SELECT_SC_STATE_COMMIT_IDLE;
            }
        } else if ((pad->mPressedButtonFlags & 0x00400000) != 0) {
            if (menu->mFloorMap.GetActiveFlag58() != 0) {
                menu->mFloorMap.ConfirmSelect();
            } else if (menu->mFloorMap.IsSysWinBusy() == 0) {
                (&menu->mFade)->In();
                menu->mState = CMenuMapSelectSC::MAP_SELECT_SC_STATE_RESET_IDLE;
                playUISound(6);
            } else {
                menu->mFloorMap.OpenRowWindow();
            }
        } else if ((pad->mPressedButtonFlags & 0x00800000) != 0) {
            if (menu->mFloorMap.IsSysWinBusy() == 0) {
                (&menu->mFade)->In();
                menu->mState = CMenuMapSelectSC::MAP_SELECT_SC_STATE_RESET_IDLE;
                playUISound(6);
            }
        } else if ((pad->mTurboPressButtonFlags & 0x4) != 0) {
            menu->mFloorMap.UpdateCursorMove();
        } else if ((pad->mTurboPressButtonFlags & 0x8) != 0) {
            menu->mFloorMap.UpdateWorldMap();
        } else if ((pad->mTurboPressButtonFlags & 0x1) != 0) {
            menu->mFloorMap.HandleMapDown();
        } else if ((pad->mTurboPressButtonFlags & 0x2) != 0) {
            menu->mFloorMap.NormalizeMapPos();
        } else if ((pad->mPressedButtonFlags & 0x01000000) != 0) {
            menu->mFloorMap.Log2Field208();
        } else if ((pad->mPressedButtonFlags & 0x200) != 0) {
            menu->mFloorMap.Log2Field333C();
        } else {
            // D-pad held: each direction moves the cursor once per press
            // transition; when no direction is held, confirm the selection.
            u32 flag = 1;
            if ((pad->mHeldButtonFlags & 0x8000) != 0) {
                menu->mFloorMap.ScrollDown();
                flag = 0;
            }
            if ((pad->mHeldButtonFlags & 0x10000) != 0) {
                menu->mFloorMap.ScrollUp();
                flag = 0;
            }
            if ((pad->mHeldButtonFlags & 0x2000) != 0) {
                menu->mFloorMap.ScrollRight();
                flag = 0;
            }
            if ((pad->mHeldButtonFlags & 0x4000) != 0) {
                menu->mFloorMap.ScrollLeft();
                flag = 0;
            }
            if (flag != 0) {
                menu->mFloorMap.MoveToCursorRow();
            }
        }
    } else {
        // Wiimote/Nunchuk layout.
        if (menu->mFloorMap.CheckRowVisited() != 0) {
            if (menu->mFloorMap.GetBdatMaxRow() > 1 && menu->mFloorMap.GetField208Plain() != 0) {
                menu->mTitleAHelp.layoutHelpRow(0x4b);
            } else {
                menu->mTitleAHelp.layoutHelpRow(0x4c);
            }
        } else {
            if (menu->mFloorMap.GetBdatMaxRow() > 1 && menu->mFloorMap.GetField208Plain() != 0) {
                menu->mTitleAHelp.layoutHelpRow(0x4d);
            } else {
                menu->mTitleAHelp.layoutHelpRow(0x4e);
            }
        }
        menu->mFloorMap.SetPaneFlag(0);

        CPad* pad = cf::CfGameManager::getCurrentPad();
        if ((pad->mHeldButtonFlags & 0x1000) != 0 &&
            menu->mFloorMap.GetBdatMaxRow() > 1 &&
            menu->mFloorMap.GetField208Gated() != 0 &&
            menu->mFloorMap.IsSysWinBusy() == 0) {
            menu->mTitleAHelp.layoutHelpRow(0x4f);
            if (menu->mTimer > 1.0f) {
                playUISound(2);
            }
            menu->mTimer = 0.0f;
            menu->mFloorMap.SetPaneFlag(1);
            if ((pad->mTurboPressButtonFlags & 0x4) != 0) {
                menu->mFloorMap.UpdateRowPanePos();
            } else if ((pad->mTurboPressButtonFlags & 0x8) != 0) {
                menu->mFloorMap.CursorNextFloor();
            }
        } else {
            if ((pad->mPressedButtonFlags & 0x10) != 0) {
                menu->mFloorMap.OpenRowWindow();
                if (menu->mFloorMap.GetU16Field5A() != 0) {
                    (&menu->mFade)->In();
                    menu->mState = CMenuMapSelectSC::MAP_SELECT_SC_STATE_COMMIT_IDLE;
                }
            } else if ((pad->mPressedButtonFlags & 0x20) != 0) {
                if (menu->mFloorMap.GetActiveFlag58() != 0) {
                    menu->mFloorMap.ConfirmSelect();
                } else if (menu->mFloorMap.IsSysWinBusy() == 0) {
                    (&menu->mFade)->In();
                    menu->mState = CMenuMapSelectSC::MAP_SELECT_SC_STATE_RESET_IDLE;
                    playUISound(6);
                } else {
                    menu->mFloorMap.OpenRowWindow();
                }
            } else if ((pad->mPressedButtonFlags & 0x400) != 0) {
                if (menu->mFloorMap.IsSysWinBusy() == 0) {
                    (&menu->mFade)->In();
                    menu->mState = CMenuMapSelectSC::MAP_SELECT_SC_STATE_RESET_IDLE;
                    playUISound(6);
                }
            } else if ((pad->mTurboPressButtonFlags & 0x4) != 0) {
                menu->mFloorMap.UpdateCursorMove();
            } else if ((pad->mTurboPressButtonFlags & 0x8) != 0) {
                menu->mFloorMap.UpdateWorldMap();
            } else if ((pad->mTurboPressButtonFlags & 0x1) != 0) {
                menu->mFloorMap.HandleMapDown();
            } else if ((pad->mTurboPressButtonFlags & 0x2) != 0) {
                menu->mFloorMap.NormalizeMapPos();
            } else if ((pad->mPressedButtonFlags & 0x800) != 0) {
                menu->mFloorMap.Log2Field208();
            } else if ((pad->mPressedButtonFlags & 0x200) != 0) {
                menu->mFloorMap.Log2Field333C();
            } else {
                u32 flag = 1;
                if ((pad->mHeldButtonFlags & 0x8000) != 0) {
                    menu->mFloorMap.ScrollDown();
                    flag = 0;
                }
                if ((pad->mHeldButtonFlags & 0x10000) != 0) {
                    menu->mFloorMap.ScrollUp();
                    flag = 0;
                }
                if ((pad->mHeldButtonFlags & 0x2000) != 0) {
                    menu->mFloorMap.ScrollRight();
                    flag = 0;
                }
                if ((pad->mHeldButtonFlags & 0x4000) != 0) {
                    menu->mFloorMap.ScrollLeft();
                    flag = 0;
                }
                if (flag != 0) {
                    menu->mFloorMap.MoveToCursorRow();
                }
            }
        }
    }
}

// World-map phase 6: wait for the fade to finish hiding, then reset the
// floor map and move to phase 7 (idle).
void MapSelectSCResetFloorMapIdle(CMenuMapSelectSC* menu) {
    if (menu->mFade.IsVisible()) {
        menu->mFloorMap.Teardown();
        menu->mState = CMenuMapSelectSC::MAP_SELECT_SC_STATE_DONE;
    }
}

// World-map phase 6 variant: after the fade completes, hand the selected
// floor-map cursor index to the game manager and move to phase 7 (idle).
void MapSelectSCCommitCursorIdle(CMenuMapSelectSC* menu) {
    if (menu->mFade.IsVisible()) {
        cf::CfGameManager::warpToLandmark(menu->mFloorMap.GetU16Field5A(), 0);
        menu->mState = CMenuMapSelectSC::MAP_SELECT_SC_STATE_DONE;
    }
}
