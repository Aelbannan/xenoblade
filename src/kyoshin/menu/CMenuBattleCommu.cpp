#define CTTASK_INLINE_DTOR

// Catalog TU for kyoshin/menu/CMenuBattleCommu
// Battle commu menu screen process reconstruction.

#include "kyoshin/cf/CfBdat.hpp"
#include "kyoshin/menu/CMenuBattleCommu.hpp"
#include "kyoshin/cf/CfMapItemManager.hpp"
#include "kyoshin/CTaskGame.hpp"
#include "kyoshin/cf/CfGameManager.hpp"
#include "kyoshin/cfsys/CfObjectImpl.hpp"
#include "kyoshin/cf/object/CfObjectActor.hpp"
#include "kyoshin/code_80135FDC.hpp"
#include "monolib/device/CDeviceSC.hpp"
#include "monolib/device/CDeviceVI.hpp"
#include "monolib/lib/UnkClass_8045F564.hpp"
#include "monolib/scn/IScnRender.hpp"
#include "monolib/util/MemManager.hpp"
#include "monolib/work/CProcess.hpp"
#include "monolib/work/CWorkThreadSystem.hpp"

#include <cstdio>
#include <nw4r/lyt.h>
#include <revolution/GX.h>
#include "monolib/scn/CScn.hpp"

CMenuBattleCommu* spMenuBattleCommuInstance = 0;

CMenuBattleCommu::CMenuBattleCommu(CScn* scene)
    : mScene(scene), mLayout(0), mField78(0), mField7C(0), mField80(0),
      mField84(0), mField88(0), mField8C(0), mField90(0) {}

CMenuBattleCommu::~CMenuBattleCommu() {}

// ---------------------------------------------------------------------------
// Init: allocate the MEM2 layout region, build the layout + six animation
// layers from the shared battle ARC, bind the font handle to the five info
// panes, enable the idle animation, then install the language-dependent tag
// text and register as an IScnRender callback (layer 10).
// ---------------------------------------------------------------------------
void CMenuBattleCommu::Init() {
    mtl::ALLOC_HANDLE handle = mtl::MemManager::getHandleMEM2();
    mMemRegion.createRegion(
        handle, 0x14000, "MenuBattleCommu", 0);
    // Scoped region guard - destructor releases the region when Init finishes.
    Class_8045F858 regionGuard(&mMemRegion);

    nw4r::lyt::ArcResourceAccessor* accessor = CUICfManager_getArcResourceAccessor();
    buildLayout(&mLayout, accessor,
                  "mf71_battle95_communi.brlyt");

    accessor = CUICfManager_getArcResourceAccessor();
    bindLayoutAnimTransform(mLayout, &mField78,
                  accessor, "mf71_battle95_communi_in.brlan");
    accessor = CUICfManager_getArcResourceAccessor();
    bindLayoutAnimTransform(mLayout, &mField7C,
                  accessor, "mf71_battle95_communi_ripple_in.brlan");
    accessor = CUICfManager_getArcResourceAccessor();
    bindLayoutAnimTransform(mLayout, &mField80,
                  accessor, "mf71_battle95_communi_ripple_roop.brlan");
    accessor = CUICfManager_getArcResourceAccessor();
    bindLayoutAnimTransform(mLayout, &mField84,
                  accessor, "mf71_battle95_communi_ripple_out.brlan");
    accessor = CUICfManager_getArcResourceAccessor();
    bindLayoutAnimTransform(mLayout, &mField88,
                  accessor, "mf71_battle95_communi_out.brlan");
    accessor = CUICfManager_getArcResourceAccessor();
    bindLayoutAnimTransform(mLayout, &mField8C,
                  accessor, "mf71_battle95_communi_bright_out.brlan");

    IDeviceFontInfo* font = getFontInfo__11CDeviceFontFUlPQ34nw4r3lyt6Layout(1);
    nw4r::ut::Font* devFont = font->getFont();

    setLayoutTextBoxFont(mLayout,
                  "txt_mess_l", devFont);
    setLayoutTextBoxFont(mLayout,
                  "txt_mess_r", devFont);
    setLayoutTextBoxFont(mLayout,
                  "txt_mess_o", devFont);
    setLayoutTextBoxFont(mLayout,
                  "txt_mess_u", devFont);
    setLayoutTextBoxFont(mLayout,
                  "txt_mess", devFont);

    mLayout->SetAnimationEnable(mField7C, false);
    mLayout->SetAnimationEnable(mField80, false);
    mLayout->SetAnimationEnable(mField84, false);
    mLayout->SetAnimationEnable(mField88, false);
    mLayout->SetAnimationEnable(mField8C, false);
    mLayout->SetAnimationEnable(mField78, true);
    mField78->SetFrame(0.0f);
    mLayout->Animate();

    LayoutSetTextBoxFmtValue(mLayout,
                  "txt_mess_l", "", 0);
    LayoutSetTextBoxFmtValue(mLayout,
                  "txt_mess_r", "", 0);
    LayoutSetTextBoxFmtValue(mLayout,
                  "txt_mess_o", "", 0);
    LayoutSetTextBoxFmtValue(mLayout,
                  "txt_mess_u", "", 0);
    LayoutSetTextBoxFmtValue(mLayout,
                  "txt_mess", "", 0);

    // Language/party-dependent tag text: the 4CC key 0x74696D67 ("timg")
    // selects the tag resource; when found it is bound to the pane names at
    // 0x158 / 0x182+0x18f.
    if (cf::CfGameManager::isClassicController(-1) != 0) {
        TPLPalette* res = static_cast<TPLPalette*>(
            CUICfManager_getArcResourceAccessor()->GetResource(0x74696D67, "mf71_btl90_chn_btn_c00.tpl", 0));
        if (res != 0) {
            PaneSetTexPaletteByName(mLayout, "pic_button_r", res);
        }
        void* glow = CUICfManager_getArcResourceAccessor()->GetResource(0x74696D67, "mf71_btl90_chn_btngl_c00.tpl", 0);
        if (glow) {
            TPLPalette* pal = static_cast<TPLPalette*>(glow);
            PaneSetTexPaletteByName(mLayout, "pic_line_r00", pal);
            PaneSetTexPaletteByName(mLayout, "pic_line_r01", pal);
        }
    } else {
        TPLPalette* res = static_cast<TPLPalette*>(
            CUICfManager_getArcResourceAccessor()->GetResource(0x74696D67, "mf71_btl90_chn_btn_r00.tpl", 0));
        if (res != 0) {
            PaneSetTexPaletteByName(mLayout, "pic_button_r", res);
        }
        void* glow = CUICfManager_getArcResourceAccessor()->GetResource(0x74696D67, "mf71_btl90_chn_btngl_r00.tpl", 0);
        if (glow) {
            TPLPalette* pal = static_cast<TPLPalette*>(glow);
            PaneSetTexPaletteByName(mLayout, "pic_line_r00", pal);
            PaneSetTexPaletteByName(mLayout, "pic_line_r01", pal);
        }
    }

    mScene->addRenderCB(this, 10, 0);
}

// ---------------------------------------------------------------------------
// Tear the battle commu screen down: wait for the draw callback to finish,
// remove the render callback from the owning scene, release the +0x74 layout
// object, clear the scratch region and null the singleton.
// ---------------------------------------------------------------------------
void CMenuBattleCommu::Term() {
    CDeviceVI::waitForDrawDone();

    mScene->removeRenderCB(this);

    if (mLayout != 0) {
        delete mLayout;
        mLayout = 0;
    }

    mMemRegion.deleteRegion();
    spMenuBattleCommuInstance = 0;
}

void CMenuBattleCommu::Move() {
    char* name;
    u8 value;
    CTaskGame::getInstance();
    if (CTaskGame::isFlag01Set() != 0 ||
        (gmPauseFlags & 0x200000) != 0) {
        return;
    }
    if (IsMenuState621F0() == 0) {
        return;
    }
    if (gmGameFlags & 0xafa40000) {
        return;
    }

    cf::CfObjectMove* player = cf::CfGameManager::getPlayer(0);
    cf::CfObjectActor* actor = MapFx_ResolveOwner(player);
    if (actor != 0) {
        if (actor->hasActorStatus(0x803) != 0) {
            cf::CfObjectImplPc* battle = static_cast<cf::CfObjectImplPc*>(player->mSubObj38);
            s32 count = battle->mChainPick.mVisionPick;
            s32 state = battle->mChainPick.mResult;
            if (count > 1) {
                count = 1;
            }
            switch (state) {
            case cf::CfObjectImplPc::PC_BATTLE_STATE_1: {
                char buf[0x40];
                char* name = BdatTouchStringCell("MNU_kyeassign", "help",
                                           count + 0x1b);
                sprintf(buf, "%s", name);
                LayoutSetTextBoxText(mLayout,
                              "txt_mess_l", buf, 0);
                LayoutSetTextBoxText(mLayout,
                              "txt_mess_r", buf, 0);
                LayoutSetTextBoxText(mLayout,
                              "txt_mess_o", buf, 0);
                LayoutSetTextBoxText(mLayout,
                              "txt_mess_u", buf, 0);
                LayoutSetTextBoxText(mLayout,
                              "txt_mess", buf, 0);
                break;
            }
            case cf::CfObjectImplPc::PC_BATTLE_STATE_2: {
                char buf[0x40];
                char* name = BdatTouchStringCell("MNU_kyeassign", "help",
                                           count + 0x1c);
                sprintf(buf, "%s", name);
                LayoutSetTextBoxText(mLayout,
                              "txt_mess_l", buf, 0);
                LayoutSetTextBoxText(mLayout,
                              "txt_mess_r", buf, 0);
                LayoutSetTextBoxText(mLayout,
                              "txt_mess_o", buf, 0);
                LayoutSetTextBoxText(mLayout,
                              "txt_mess_u", buf, 0);
                LayoutSetTextBoxText(mLayout,
                              "txt_mess", buf, 0);
                break;
            }
            case cf::CfObjectImplPc::PC_BATTLE_STATE_3: {
                char buf[0x40];
                char* name = BdatTouchStringCell("MNU_kyeassign", "help",
                                           count + 0x1d);
                sprintf(buf, "%s", name);
                LayoutSetTextBoxText(mLayout,
                              "txt_mess_l", buf, 0);
                LayoutSetTextBoxText(mLayout,
                              "txt_mess_r", buf, 0);
                LayoutSetTextBoxText(mLayout,
                              "txt_mess_o", buf, 0);
                LayoutSetTextBoxText(mLayout,
                              "txt_mess_u", buf, 0);
                LayoutSetTextBoxText(mLayout,
                              "txt_mess", buf, 0);
                break;
            }
            case cf::CfObjectImplPc::PC_BATTLE_STATE_4: {
                cf::CfObjectActor* target = battle->mChainPick.mTarget;
                if (count == 1) {
                    char buf[0x40];
                    char* name;
                    u8 value = (u8)target->unk8C_3;
                    name = BdatTouchStringCell("MNU_kyeassign", "help",
                                               0x1f);
                    if (value != 0) {
                        u8 lang = CDeviceSC::getLanguage();
                        int jp = 0;
                        if (lang == 2 || lang == 0) {
                            jp = 1;
                        }
                        if (jp != 0) {
                            sprintf(buf, "%s %s",
                                    BdatGetPtrDirect(::cf::CfBdat::spBtlPcListFileData, "name",
                                                  value),
                                    name);
                        } else {
                            sprintf(buf, "%s %s", name,
                                    BdatGetPtrDirect(::cf::CfBdat::spBtlPcListFileData, "name",
                                                  value));
                        }
                    } else {
                        sprintf(buf, "%s", name);
                    }
                    LayoutSetTextBoxText(mLayout,
                                  "txt_mess_l", buf, 0);
                    LayoutSetTextBoxText(mLayout,
                                  "txt_mess_r", buf, 0);
                    LayoutSetTextBoxText(mLayout,
                                  "txt_mess_o", buf, 0);
                    LayoutSetTextBoxText(mLayout,
                                  "txt_mess_u", buf, 0);
                    LayoutSetTextBoxText(mLayout,
                                  "txt_mess", buf, 0);
                } else {
                    char buf[0x40];
                    value = (u8)target->unk8C_3;
                    name = BdatTouchStringCell("MNU_kyeassign", "help",
                                               0x20);
                    if (value != 0) {
                        u8 lang = CDeviceSC::getLanguage();
                        int jp = 0;
                        if (lang == 2 || lang == 0) {
                            jp = 1;
                        }
                        if (jp != 0) {
                            sprintf(buf, "%s %s",
                                    BdatGetPtrDirect(::cf::CfBdat::spBtlPcListFileData, "name",
                                                  value),
                                    name);
                        } else {
                            sprintf(buf, "%s %s", name,
                                    BdatGetPtrDirect(::cf::CfBdat::spBtlPcListFileData, "name",
                                                  value));
                        }
                    } else {
                        sprintf(buf, "%s", name);
                    }
                    LayoutSetTextBoxText(mLayout,
                                  "txt_mess_l", buf, 0);
                    LayoutSetTextBoxText(mLayout,
                                  "txt_mess_r", buf, 0);
                    LayoutSetTextBoxText(mLayout,
                                  "txt_mess_o", buf, 0);
                    LayoutSetTextBoxText(mLayout,
                                  "txt_mess_u", buf, 0);
                    LayoutSetTextBoxText(mLayout,
                                  "txt_mess", buf, 0);
                }
                break;
            }
            case cf::CfObjectImplPc::PC_BATTLE_STATE_7: {
                char buf[0x40];
                char* name = BdatTouchStringCell("MNU_kyeassign", "help",
                                           count + 0x25);
                sprintf(buf, "%s", name);
                LayoutSetTextBoxText(mLayout,
                              "txt_mess_l", buf, 0);
                LayoutSetTextBoxText(mLayout,
                              "txt_mess_r", buf, 0);
                LayoutSetTextBoxText(mLayout,
                              "txt_mess_o", buf, 0);
                LayoutSetTextBoxText(mLayout,
                              "txt_mess_u", buf, 0);
                LayoutSetTextBoxText(mLayout,
                              "txt_mess", buf, 0);
                break;
            }
            case cf::CfObjectImplPc::PC_BATTLE_STATE_8: {
                char buf[0x40];
                char* name = BdatTouchStringCell("MNU_kyeassign", "help",
                                           count + 0x26);
                sprintf(buf, "%s", name);
                LayoutSetTextBoxText(mLayout,
                              "txt_mess_l", buf, 0);
                LayoutSetTextBoxText(mLayout,
                              "txt_mess_r", buf, 0);
                LayoutSetTextBoxText(mLayout,
                              "txt_mess_o", buf, 0);
                LayoutSetTextBoxText(mLayout,
                              "txt_mess_u", buf, 0);
                LayoutSetTextBoxText(mLayout,
                              "txt_mess", buf, 0);
                break;
            }
            default:
                break;
            }
        }
    }

    switch (mField90) {
    case 0:
        show();
        break;
    case 1:
        if (advanceAnimTransform(mField78, 1.0f)) {
            mLayout->SetAnimationEnable(mField80, false);
            mLayout->SetAnimationEnable(mField84, false);
            mLayout->SetAnimationEnable(mField88, false);
            mLayout->SetAnimationEnable(mField8C, false);
            mLayout->SetAnimationEnable(mField78, false);
            mLayout->SetAnimationEnable(mField7C, true);
            mField7C->SetFrame(0.0f);
            mField90 = 2;
        }
        break;
    case 2:
        if (advanceAnimTransform(mField7C, 1.0f)) {
            mLayout->SetAnimationEnable(mField84, false);
            mLayout->SetAnimationEnable(mField88, false);
            mLayout->SetAnimationEnable(mField8C, false);
            mLayout->SetAnimationEnable(mField78, false);
            mLayout->SetAnimationEnable(mField7C, false);
            mLayout->SetAnimationEnable(mField80, true);
            mField80->SetFrame(0.0f);
            mField90 = 3;
        }
        break;
    case 3:
        advanceAnim80();
        break;
    case 4:
        if (advanceAnimTransform(mField84, 1.0f)) {
            mLayout->SetAnimationEnable(mField8C, false);
            mLayout->SetAnimationEnable(mField78, false);
            mLayout->SetAnimationEnable(mField7C, false);
            mLayout->SetAnimationEnable(mField80, false);
            mLayout->SetAnimationEnable(mField84, false);
            mLayout->SetAnimationEnable(mField88, true);
            mField88->SetFrame(0.0f);
            mField90 = 5;
        }
        break;
    case 5:
        if (advanceAnimTransform(mField88, 1.0f)) {
            mField90 = 0;
        }
        break;
    case 6:
        if (advanceAnimTransform(mField8C, 1.0f)) {
            mField90 = 0;
        }
        break;
    }
    mLayout->Animate();
}

// ---------------------------------------------------------------------------
// Draw callback: guard against task/event/busy states, verify the player is
// in battle, then draw the layout with Z-testing disabled.
// ---------------------------------------------------------------------------
void CMenuBattleCommu::cbRenderBefore(CScn*) {
    CTaskGame::getInstance();
    // OR-combined guard: MWCC emits the second disjunct as the unreduced
    // `beq cont; b exit` pair (retail shape, MWCC_CASES RFCOMM OR-guard).
    if (CTaskGame::isFlag01Set() != 0 ||
        (gmPauseFlags & 0x200000) != 0) {
        return;
    }
draw:
    if (IsMenuState621F0() == 0) {
        return;
    }
    if (gmGameFlags & 0xafa40000) {
        return;
    }
    if (mField90 == 0) {
        return;
    }

    cf::CfObjectMove* player = cf::CfGameManager::getPlayer(0);
    cf::CfObjectActor* actor = MapFx_ResolveOwner(player);
    if (actor != 0) {
        if (actor->hasActorStatus(0x803) != 0) {
            cf::CfObjectImplPc* battle = dynamic_cast<cf::CfObjectImplPc*>(player->mSubObj38);
            if (battle->mChainPick.mResult == cf::CfObjectImplPc::PC_BATTLE_STATE_NONE) {
                return;
            }
        }
    }

    GXSetZMode(GX_FALSE, GX_NEVER, GX_FALSE);  // disable Z compare, always pass
    {
        nw4r::lyt::DrawInfo drawInfo;
        SetWideLocAdjust(&drawInfo);
        drawLayout(mLayout,
                      &drawInfo, 0, 1);
    }
}

// ---------------------------------------------------------------------------
// Factory: if the singleton already exists, return 0; otherwise allocate
// 0x94 bytes from work memory, construct and register the screen under
// `parent`. The singleton store + Regist run even when the allocation failed
// (r3 stays NULL).
// ---------------------------------------------------------------------------
CMenuBattleCommu* battleCommuCreateRegister(CProcess* parent, CScn* scene) {
    if (spMenuBattleCommuInstance != 0) {
        return 0;
    }

    CMenuBattleCommu* obj = new (CWorkThreadSystem::getWorkMem()) CMenuBattleCommu(scene);
    spMenuBattleCommuInstance = obj;
    obj->Regist(parent, false);
    return spMenuBattleCommuInstance;
}

// ---------------------------------------------------------------------------
// Publish the battle commu screen: once the singleton is up and not already
// in state 6, play through the six animation layers (0x78..0x88 disabled,
// then 0x8C enabled), reset the 0x8C animation frame, mark state 6 and play
// the "open" cue.
// ---------------------------------------------------------------------------
void battleCommuDisableAnims() {
    CMenuBattleCommu* self = spMenuBattleCommuInstance;
    if (self == 0) {
        return;
    }
    if (self->mField90 == 6) {
        return;
    }

    self->mLayout->SetAnimationEnable(self->mField78, false);
    self->mLayout->SetAnimationEnable(self->mField7C, false);
    self->mLayout->SetAnimationEnable(self->mField80, false);
    self->mLayout->SetAnimationEnable(self->mField84, false);
    self->mLayout->SetAnimationEnable(self->mField88, false);
    self->mLayout->SetAnimationEnable(self->mField8C, true);
    self->mField8C->SetFrame(0.0f);
    // The virtual calls above may alias the global, so re-read the singleton
    // for the final store (retail reloads it).
    spMenuBattleCommuInstance->mField90 = 6;
    playUISound(0x3f);
}

// Singleton active check: true when the instance exists and its +0x90 state
// word is set.
bool battleCommuIsActive() {
    bool ret = false;
    if (spMenuBattleCommuInstance != 0 && spMenuBattleCommuInstance->mField90 != 0) {
        ret = true;
    }
    return ret;
}

// ---------------------------------------------------------------------------
// Move state 0: show the battle commu. When the player is in battle, resolve
// the actor id and write the language-dependent tag text into the five info
// panes, then enable the entry animation and move to state 1.
// ---------------------------------------------------------------------------
void CMenuBattleCommu::show() {
    char* name;
    u8 value;
    cf::CfObjectMove* player = cf::CfGameManager::getPlayer(0);
    cf::CfObjectActor* actor = MapFx_ResolveOwner(player);
    if (actor == 0) {
        return;
    }
    if (actor->hasActorStatus(0x803) == 0) {
        return;
    }

    cf::CfObjectImplPc* battle = static_cast<cf::CfObjectImplPc*>(player->mSubObj38);
    int handled = 0;
    s32 state = battle->mChainPick.mResult;
    s32 count = battle->mChainPick.mVisionPick;
    if (count > 1) {
        count = 1;
    }
    switch (state) {
    case cf::CfObjectImplPc::PC_BATTLE_STATE_1: {
        char buf[0x40];
        char* name = BdatTouchStringCell("MNU_kyeassign", "help",
                                   count + 0x1b);
        sprintf(buf, "%s", name);
        LayoutSetTextBoxText(mLayout,
                      "txt_mess_l", buf, 0);
        LayoutSetTextBoxText(mLayout,
                      "txt_mess_r", buf, 0);
        LayoutSetTextBoxText(mLayout,
                      "txt_mess_o", buf, 0);
        LayoutSetTextBoxText(mLayout,
                      "txt_mess_u", buf, 0);
        LayoutSetTextBoxText(mLayout,
                      "txt_mess", buf, 0);
        handled = 1;
        break;
    }
    case cf::CfObjectImplPc::PC_BATTLE_STATE_2: {
        char buf[0x40];
        char* name = BdatTouchStringCell("MNU_kyeassign", "help",
                                   count + 0x1c);
        sprintf(buf, "%s", name);
        LayoutSetTextBoxText(mLayout,
                      "txt_mess_l", buf, 0);
        LayoutSetTextBoxText(mLayout,
                      "txt_mess_r", buf, 0);
        LayoutSetTextBoxText(mLayout,
                      "txt_mess_o", buf, 0);
        LayoutSetTextBoxText(mLayout,
                      "txt_mess_u", buf, 0);
        LayoutSetTextBoxText(mLayout,
                      "txt_mess", buf, 0);
        handled = 1;
        break;
    }
    case cf::CfObjectImplPc::PC_BATTLE_STATE_3: {
        char buf[0x40];
        char* name = BdatTouchStringCell("MNU_kyeassign", "help",
                                   count + 0x1d);
        sprintf(buf, "%s", name);
        LayoutSetTextBoxText(mLayout,
                      "txt_mess_l", buf, 0);
        LayoutSetTextBoxText(mLayout,
                      "txt_mess_r", buf, 0);
        LayoutSetTextBoxText(mLayout,
                      "txt_mess_o", buf, 0);
        LayoutSetTextBoxText(mLayout,
                      "txt_mess_u", buf, 0);
        LayoutSetTextBoxText(mLayout,
                      "txt_mess", buf, 0);
        handled = 1;
        break;
    }
    case cf::CfObjectImplPc::PC_BATTLE_STATE_4: {
        cf::CfObjectActor* target = battle->mChainPick.mTarget;
        if (count == 1) {
            char buf[0x40];
            char* name;
            u8 value = (u8)target->unk8C_3;
            name = BdatTouchStringCell("MNU_kyeassign", "help",
                                       0x1f);
            if (value != 0) {
                u8 lang = CDeviceSC::getLanguage();
                int jp = 0;
                if (lang == 2 || lang == 0) {
                    jp = 1;
                }
                if (jp != 0) {
                    sprintf(buf, "%s %s",
                            BdatGetPtrDirect(::cf::CfBdat::spBtlPcListFileData, "name",
                                          value),
                            name);
                } else {
                    sprintf(buf, "%s %s", name,
                            BdatGetPtrDirect(::cf::CfBdat::spBtlPcListFileData, "name",
                                          value));
                }
            } else {
                sprintf(buf, "%s", name);
            }
            LayoutSetTextBoxText(mLayout,
                          "txt_mess_l", buf, 0);
            LayoutSetTextBoxText(mLayout,
                          "txt_mess_r", buf, 0);
            LayoutSetTextBoxText(mLayout,
                          "txt_mess_o", buf, 0);
            LayoutSetTextBoxText(mLayout,
                          "txt_mess_u", buf, 0);
            LayoutSetTextBoxText(mLayout,
                          "txt_mess", buf, 0);
        } else {
            char buf[0x40];
            value = (u8)target->unk8C_3;
            name = BdatTouchStringCell("MNU_kyeassign", "help",
                                       0x20);
            if (value != 0) {
                u8 lang = CDeviceSC::getLanguage();
                int jp = 0;
                if (lang == 2 || lang == 0) {
                    jp = 1;
                }
                if (jp != 0) {
                    sprintf(buf, "%s %s",
                            BdatGetPtrDirect(::cf::CfBdat::spBtlPcListFileData, "name",
                                          value),
                            name);
                } else {
                    sprintf(buf, "%s %s", name,
                            BdatGetPtrDirect(::cf::CfBdat::spBtlPcListFileData, "name",
                                          value));
                }
            } else {
                sprintf(buf, "%s", name);
            }
            LayoutSetTextBoxText(mLayout,
                          "txt_mess_l", buf, 0);
            LayoutSetTextBoxText(mLayout,
                          "txt_mess_r", buf, 0);
            LayoutSetTextBoxText(mLayout,
                          "txt_mess_o", buf, 0);
            LayoutSetTextBoxText(mLayout,
                          "txt_mess_u", buf, 0);
            LayoutSetTextBoxText(mLayout,
                          "txt_mess", buf, 0);
        }
        handled = 1;
        break;
    }
    case cf::CfObjectImplPc::PC_BATTLE_STATE_7: {
        char buf[0x40];
        char* name = BdatTouchStringCell("MNU_kyeassign", "help",
                                   count + 0x25);
        sprintf(buf, "%s", name);
        LayoutSetTextBoxText(mLayout,
                      "txt_mess_l", buf, 0);
        LayoutSetTextBoxText(mLayout,
                      "txt_mess_r", buf, 0);
        LayoutSetTextBoxText(mLayout,
                      "txt_mess_o", buf, 0);
        LayoutSetTextBoxText(mLayout,
                      "txt_mess_u", buf, 0);
        LayoutSetTextBoxText(mLayout,
                      "txt_mess", buf, 0);
        handled = 1;
        break;
    }
    case cf::CfObjectImplPc::PC_BATTLE_STATE_8: {
        char buf[0x40];
        char* name = BdatTouchStringCell("MNU_kyeassign", "help",
                                   count + 0x26);
        sprintf(buf, "%s", name);
        LayoutSetTextBoxText(mLayout,
                      "txt_mess_l", buf, 0);
        LayoutSetTextBoxText(mLayout,
                      "txt_mess_r", buf, 0);
        LayoutSetTextBoxText(mLayout,
                      "txt_mess_o", buf, 0);
        LayoutSetTextBoxText(mLayout,
                      "txt_mess_u", buf, 0);
        LayoutSetTextBoxText(mLayout,
                      "txt_mess", buf, 0);
        handled = 1;
        break;
    }
    default:
        break;
    }
    if (handled == 0) {
        return;
    }

    // Enable the entry animation and move to state 1.
    mLayout->SetAnimationEnable(mField7C, false);
    mLayout->SetAnimationEnable(mField80, false);
    mLayout->SetAnimationEnable(mField84, false);
    mLayout->SetAnimationEnable(mField88, false);
    mLayout->SetAnimationEnable(mField8C, false);
    mLayout->SetAnimationEnable(mField78, true);
    mField78->SetFrame(0.0f);
    playUISound(0x60);
    mField90 = 1;
}

// ---------------------------------------------------------------------------
// Move state 3: once the 0x80 animation has run its course, transition to
// state 4 unless the player is in a special battle state (1,2,3,4,7,8) that
// keeps the commu up.
// ---------------------------------------------------------------------------
void CMenuBattleCommu::advanceAnim80() {
    if (advanceAnimTransform(mField80, 1.0f) == 0) {
        return;
    }

    cf::CfObjectMove* player = cf::CfGameManager::getPlayer(0);
    cf::CfObjectActor* actor = MapFx_ResolveOwner(player);
    if (actor != 0) {
        if (actor->hasActorStatus(0x803) != 0) {
            int isSpecial = 0;
            cf::CfObjectImplPc* battle = dynamic_cast<cf::CfObjectImplPc*>(player->mSubObj38);
            s32 state = battle->mChainPick.mResult;
            switch (state) {
            case cf::CfObjectImplPc::PC_BATTLE_STATE_1: isSpecial = 1; break;
            case cf::CfObjectImplPc::PC_BATTLE_STATE_2: isSpecial = 1; break;
            case cf::CfObjectImplPc::PC_BATTLE_STATE_3: isSpecial = 1; break;
            case cf::CfObjectImplPc::PC_BATTLE_STATE_4: isSpecial = 1; break;
            case cf::CfObjectImplPc::PC_BATTLE_STATE_7: isSpecial = 1; break;
            case cf::CfObjectImplPc::PC_BATTLE_STATE_8: isSpecial = 1; break;
            default: break;
            }
            if (isSpecial != 0) {
                return;
            }
            // Normal path: switch to the state-4 animation set.
            mLayout->SetAnimationEnable(mField88, false);
            mLayout->SetAnimationEnable(mField8C, false);
            mLayout->SetAnimationEnable(mField78, false);
            mLayout->SetAnimationEnable(mField7C, false);
            mLayout->SetAnimationEnable(mField80, false);
            mLayout->SetAnimationEnable(mField84, true);
            mField84->SetFrame(0.0f);
            mField90 = 4;
            return;
        }
    }
    // No valid actor (or not in battle): same transition.
    mLayout->SetAnimationEnable(mField88, false);
    mLayout->SetAnimationEnable(mField8C, false);
    mLayout->SetAnimationEnable(mField78, false);
    mLayout->SetAnimationEnable(mField7C, false);
    mLayout->SetAnimationEnable(mField80, false);
    mLayout->SetAnimationEnable(mField84, true);
    mField84->SetFrame(0.0f);
    mField90 = 4;
}
