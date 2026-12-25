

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
#include "monolib/lib/CLayoutRegion.hpp"
#include "monolib/scn/IScnRender.hpp"
#include "monolib/util/MemManager.hpp"
#include "monolib/work/CProcess.hpp"
#include "monolib/work/CWorkThreadSystem.hpp"

#include <cstdio>
#include <nw4r/lyt.h>
#include <revolution/GX.h>
#include "monolib/scn/CScn.hpp"
#include "kyoshin/CUICfManager.hpp"

CMenuBattleCommu* CMenuBattleCommu::sInstance = nullptr;

CMenuBattleCommu::CMenuBattleCommu(CScn* scene)
    : mScene(scene), mLayout(nullptr), mAnimIn(nullptr), mAnimRippleIn(nullptr), mAnimRippleLoop(nullptr),
      mAnimRippleOut(nullptr), mAnimOut(nullptr), mAnimBrightOut(nullptr), mState(BATTLE_COMMU_HIDDEN) {}

CMenuBattleCommu::~CMenuBattleCommu() {}

void CMenuBattleCommu::Init() {
    mtl::ALLOC_HANDLE handle = mtl::MemManager::getHandleMEM2();
    mMemRegion.createRegion(
        handle, 0x14000, "MenuBattleCommu", 0);
    CLayoutRegionScope regionGuard(&mMemRegion);

    nw4r::lyt::ArcResourceAccessor* accessor = CUICfManager::getArcResourceAccessor();
    buildLayout(&mLayout, accessor,
                  "mf71_battle95_communi.brlyt");

    accessor = CUICfManager::getArcResourceAccessor();
    bindLayoutAnimTransform(mLayout, &mAnimIn,
                  accessor, "mf71_battle95_communi_in.brlan");
    accessor = CUICfManager::getArcResourceAccessor();
    bindLayoutAnimTransform(mLayout, &mAnimRippleIn,
                  accessor, "mf71_battle95_communi_ripple_in.brlan");
    accessor = CUICfManager::getArcResourceAccessor();
    bindLayoutAnimTransform(mLayout, &mAnimRippleLoop,
                  accessor, "mf71_battle95_communi_ripple_roop.brlan");
    accessor = CUICfManager::getArcResourceAccessor();
    bindLayoutAnimTransform(mLayout, &mAnimRippleOut,
                  accessor, "mf71_battle95_communi_ripple_out.brlan");
    accessor = CUICfManager::getArcResourceAccessor();
    bindLayoutAnimTransform(mLayout, &mAnimOut,
                  accessor, "mf71_battle95_communi_out.brlan");
    accessor = CUICfManager::getArcResourceAccessor();
    bindLayoutAnimTransform(mLayout, &mAnimBrightOut,
                  accessor, "mf71_battle95_communi_bright_out.brlan");

    IDeviceFontInfo* font = CDeviceFont::getFontInfo(1);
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

    mLayout->SetAnimationEnable(mAnimRippleIn, false);
    mLayout->SetAnimationEnable(mAnimRippleLoop, false);
    mLayout->SetAnimationEnable(mAnimRippleOut, false);
    mLayout->SetAnimationEnable(mAnimOut, false);
    mLayout->SetAnimationEnable(mAnimBrightOut, false);
    mLayout->SetAnimationEnable(mAnimIn, true);
    mAnimIn->SetFrame(0.0f);
    mLayout->Animate();

    LayoutSetTextBoxFmtValue(mLayout,
                  "txt_mess_l", "", nullptr);
    LayoutSetTextBoxFmtValue(mLayout,
                  "txt_mess_r", "", nullptr);
    LayoutSetTextBoxFmtValue(mLayout,
                  "txt_mess_o", "", nullptr);
    LayoutSetTextBoxFmtValue(mLayout,
                  "txt_mess_u", "", nullptr);
    LayoutSetTextBoxFmtValue(mLayout,
                  "txt_mess", "", nullptr);

    // Button picture of the controller in use.
    if (cf::CfGameManager::isClassicController(-1) != 0) {
        TPLPalette* res = static_cast<TPLPalette*>(
            CUICfManager::getArcResourceAccessor()->GetResource(nw4r::lyt::ArcResourceAccessor::RES_TYPE_TEXTURE, "mf71_btl90_chn_btn_c00.tpl", nullptr));
        if (res != nullptr) {
            PaneSetTexPaletteByName(mLayout, "pic_button_r", res);
        }
        void* glow = CUICfManager::getArcResourceAccessor()->GetResource(nw4r::lyt::ArcResourceAccessor::RES_TYPE_TEXTURE, "mf71_btl90_chn_btngl_c00.tpl", nullptr);
        if (glow) {
            TPLPalette* pal = static_cast<TPLPalette*>(glow);
            PaneSetTexPaletteByName(mLayout, "pic_line_r00", pal);
            PaneSetTexPaletteByName(mLayout, "pic_line_r01", pal);
        }
    } else {
        TPLPalette* res = static_cast<TPLPalette*>(
            CUICfManager::getArcResourceAccessor()->GetResource(nw4r::lyt::ArcResourceAccessor::RES_TYPE_TEXTURE, "mf71_btl90_chn_btn_r00.tpl", nullptr));
        if (res != nullptr) {
            PaneSetTexPaletteByName(mLayout, "pic_button_r", res);
        }
        void* glow = CUICfManager::getArcResourceAccessor()->GetResource(nw4r::lyt::ArcResourceAccessor::RES_TYPE_TEXTURE, "mf71_btl90_chn_btngl_r00.tpl", nullptr);
        if (glow) {
            TPLPalette* pal = static_cast<TPLPalette*>(glow);
            PaneSetTexPaletteByName(mLayout, "pic_line_r00", pal);
            PaneSetTexPaletteByName(mLayout, "pic_line_r01", pal);
        }
    }

    mScene->addRenderCB(this, 10, 0);
}

void CMenuBattleCommu::Term() {
    CDeviceVI::waitForDrawDone();

    mScene->removeRenderCB(this);

    if (mLayout != nullptr) {
        delete mLayout;
        mLayout = nullptr;
    }

    mMemRegion.deleteRegion();
    CMenuBattleCommu::sInstance = nullptr;
}

void CMenuBattleCommu::Move() {
    CTaskGame::getInstance();
    if (CTaskGame::isExiting() != 0 ||
        (gmPauseFlags & PAUSE_FLAG_EXITING) != 0) {
        return;
    }
    if (isMenuEnabled() == 0) {
        return;
    }
    if (gmGameFlags & GAME_MASK_BUSY) {
        return;
    }

    cf::CfObjectMove* player = cf::CfGameManager::getPlayer(0);
    cf::CfObjectActor* actor = getObjectActor(player);
    if (actor != nullptr) {
        if (actor->hasActorStatus(cf::ACTOR_STATE_IN_BATTLE) != 0) {
            cf::CfObjectImplPc* battle = static_cast<cf::CfObjectImplPc*>(player->mImpl);
            s32 count = battle->mChainPick.mVisionPick;
            s32 state = battle->mChainPick.mResult;
            if (count > 1) {
                count = 1;
            }
            switch (state) {
            case cf::CfObjectImplPc::PC_BATTLE_STATE_1: {
                showHelp(count + 0x1b);
                break;
            }
            case cf::CfObjectImplPc::PC_BATTLE_STATE_2: {
                showHelp(count + 0x1c);
                break;
            }
            case cf::CfObjectImplPc::PC_BATTLE_STATE_3: {
                showHelp(count + 0x1d);
                break;
            }
            case cf::CfObjectImplPc::PC_BATTLE_STATE_4: {
                cf::CfObjectActor* target = battle->mChainPick.mTarget;
                if (count == 1) {
                    showHelpWithName(0x1f, (u8)target->mDataIndex);
                } else {
                    showHelpWithName(0x20, (u8)target->mDataIndex);
                }
                break;
            }
            case cf::CfObjectImplPc::PC_BATTLE_STATE_7: {
                showHelp(count + 0x25);
                break;
            }
            case cf::CfObjectImplPc::PC_BATTLE_STATE_8: {
                showHelp(count + 0x26);
                break;
            }
            default:
                break;
            }
        }
    }

    switch (mState) {
    case BATTLE_COMMU_HIDDEN:
        show();
        break;
    case BATTLE_COMMU_IN:
        if (advanceAnimTransform(mAnimIn, 1.0f)) {
            mLayout->SetAnimationEnable(mAnimRippleLoop, false);
            mLayout->SetAnimationEnable(mAnimRippleOut, false);
            mLayout->SetAnimationEnable(mAnimOut, false);
            mLayout->SetAnimationEnable(mAnimBrightOut, false);
            mLayout->SetAnimationEnable(mAnimIn, false);
            mLayout->SetAnimationEnable(mAnimRippleIn, true);
            mAnimRippleIn->SetFrame(0.0f);
            mState = BATTLE_COMMU_RIPPLE_IN;
        }
        break;
    case BATTLE_COMMU_RIPPLE_IN:
        if (advanceAnimTransform(mAnimRippleIn, 1.0f)) {
            mLayout->SetAnimationEnable(mAnimRippleOut, false);
            mLayout->SetAnimationEnable(mAnimOut, false);
            mLayout->SetAnimationEnable(mAnimBrightOut, false);
            mLayout->SetAnimationEnable(mAnimIn, false);
            mLayout->SetAnimationEnable(mAnimRippleIn, false);
            mLayout->SetAnimationEnable(mAnimRippleLoop, true);
            mAnimRippleLoop->SetFrame(0.0f);
            mState = BATTLE_COMMU_RIPPLE_LOOP;
        }
        break;
    case BATTLE_COMMU_RIPPLE_LOOP:
        stepRippleLoop();
        break;
    case BATTLE_COMMU_RIPPLE_OUT:
        if (advanceAnimTransform(mAnimRippleOut, 1.0f)) {
            mLayout->SetAnimationEnable(mAnimBrightOut, false);
            mLayout->SetAnimationEnable(mAnimIn, false);
            mLayout->SetAnimationEnable(mAnimRippleIn, false);
            mLayout->SetAnimationEnable(mAnimRippleLoop, false);
            mLayout->SetAnimationEnable(mAnimRippleOut, false);
            mLayout->SetAnimationEnable(mAnimOut, true);
            mAnimOut->SetFrame(0.0f);
            mState = BATTLE_COMMU_OUT;
        }
        break;
    case BATTLE_COMMU_OUT:
        if (advanceAnimTransform(mAnimOut, 1.0f)) {
            mState = BATTLE_COMMU_HIDDEN;
        }
        break;
    case BATTLE_COMMU_BRIGHT_OUT:
        if (advanceAnimTransform(mAnimBrightOut, 1.0f)) {
            mState = BATTLE_COMMU_HIDDEN;
        }
        break;
    }
    mLayout->Animate();
}

void CMenuBattleCommu::cbRenderBefore(CScn*) {
    CTaskGame::getInstance();
    if (CTaskGame::isExiting() != 0 ||
        (gmPauseFlags & PAUSE_FLAG_EXITING) != 0) {
        return;
    }
    if (isMenuEnabled() == 0) {
        return;
    }
    if (gmGameFlags & GAME_MASK_BUSY) {
        return;
    }
    if (mState == BATTLE_COMMU_HIDDEN) {
        return;
    }

    cf::CfObjectMove* player = cf::CfGameManager::getPlayer(0);
    cf::CfObjectActor* actor = getObjectActor(player);
    if (actor != nullptr) {
        if (actor->hasActorStatus(cf::ACTOR_STATE_IN_BATTLE) != 0) {
            cf::CfObjectImplPc* battle = dynamic_cast<cf::CfObjectImplPc*>(player->mImpl);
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

CMenuBattleCommu* CMenuBattleCommu::create(CProcess* parent, CScn* scene) {
    if (sInstance != nullptr) {
        return nullptr;
    }

    CMenuBattleCommu* obj = new (CWorkThreadSystem::getWorkMem()) CMenuBattleCommu(scene);
    CMenuBattleCommu::sInstance = obj;
    obj->Regist(parent, false);
    return CMenuBattleCommu::sInstance;
}

// The bright animation ends the prompt.
void CMenuBattleCommu::brightOut() {
    CMenuBattleCommu* menu = CMenuBattleCommu::sInstance;
    if (menu == nullptr) {
        return;
    }
    if (menu->mState == CMenuBattleCommu::BATTLE_COMMU_BRIGHT_OUT) {
        return;
    }

    menu->mLayout->SetAnimationEnable(menu->mAnimIn, false);
    menu->mLayout->SetAnimationEnable(menu->mAnimRippleIn, false);
    menu->mLayout->SetAnimationEnable(menu->mAnimRippleLoop, false);
    menu->mLayout->SetAnimationEnable(menu->mAnimRippleOut, false);
    menu->mLayout->SetAnimationEnable(menu->mAnimOut, false);
    menu->mLayout->SetAnimationEnable(menu->mAnimBrightOut, true);
    menu->mAnimBrightOut->SetFrame(0.0f);
    // The original reads sInstance again here.
    CMenuBattleCommu::sInstance->mState = CMenuBattleCommu::BATTLE_COMMU_BRIGHT_OUT;
    playUISound(0x3f);
}

// Whether the prompt is on the screen.
bool CMenuBattleCommu::isActive() {
    bool ret = false;
    if (sInstance != nullptr && sInstance->mState != BATTLE_COMMU_HIDDEN) {
        ret = true;
    }
    return ret;
}

// Shows the prompt for the battle state of the player's character.
void CMenuBattleCommu::show() {
    cf::CfObjectMove* player = cf::CfGameManager::getPlayer(0);
    cf::CfObjectActor* actor = getObjectActor(player);
    if (actor == nullptr) {
        return;
    }
    if (actor->hasActorStatus(cf::ACTOR_STATE_IN_BATTLE) == 0) {
        return;
    }

    cf::CfObjectImplPc* battle = static_cast<cf::CfObjectImplPc*>(player->mImpl);
    int handled = 0;
    s32 state = battle->mChainPick.mResult;
    s32 count = battle->mChainPick.mVisionPick;
    if (count > 1) {
        count = 1;
    }
    switch (state) {
    case cf::CfObjectImplPc::PC_BATTLE_STATE_1: {
        showHelp(count + 0x1b);
        handled = 1;
        break;
    }
    case cf::CfObjectImplPc::PC_BATTLE_STATE_2: {
        showHelp(count + 0x1c);
        handled = 1;
        break;
    }
    case cf::CfObjectImplPc::PC_BATTLE_STATE_3: {
        showHelp(count + 0x1d);
        handled = 1;
        break;
    }
    case cf::CfObjectImplPc::PC_BATTLE_STATE_4: {
        cf::CfObjectActor* target = battle->mChainPick.mTarget;
        if (count == 1) {
            showHelpWithName(0x1f, (u8)target->mDataIndex);
        } else {
            showHelpWithName(0x20, (u8)target->mDataIndex);
        }
        handled = 1;
        break;
    }
    case cf::CfObjectImplPc::PC_BATTLE_STATE_7: {
        showHelp(count + 0x25);
        handled = 1;
        break;
    }
    case cf::CfObjectImplPc::PC_BATTLE_STATE_8: {
        showHelp(count + 0x26);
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
    mLayout->SetAnimationEnable(mAnimRippleIn, false);
    mLayout->SetAnimationEnable(mAnimRippleLoop, false);
    mLayout->SetAnimationEnable(mAnimRippleOut, false);
    mLayout->SetAnimationEnable(mAnimOut, false);
    mLayout->SetAnimationEnable(mAnimBrightOut, false);
    mLayout->SetAnimationEnable(mAnimIn, true);
    mAnimIn->SetFrame(0.0f);
    playUISound(0x60);
    mState = BATTLE_COMMU_IN;
}

// name-guess: CMenuBattleCommu::setMessage. The letters and the four copies that make their outline.
// This and the next two are not in the retail image, which has them inline at every call.
void CMenuBattleCommu::setMessage(const char* text) {
    LayoutSetTextBoxText(mLayout, "txt_mess_l", text, nullptr);
    LayoutSetTextBoxText(mLayout, "txt_mess_r", text, nullptr);
    LayoutSetTextBoxText(mLayout, "txt_mess_o", text, nullptr);
    LayoutSetTextBoxText(mLayout, "txt_mess_u", text, nullptr);
    LayoutSetTextBoxText(mLayout, "txt_mess", text, nullptr);
}

// name-guess: CMenuBattleCommu::showHelp. A row of the help table.
void CMenuBattleCommu::showHelp(int row) {
    char* name = BdatTouchStringCell("MNU_kyeassign", "help", row);
    char buf[0x40];
    sprintf(buf, "%s", name);
    setMessage(buf);
}

// name-guess: CMenuBattleCommu::showHelpWithName. A row of the help table with the name of a character, which comes first in
// two of the languages.
void CMenuBattleCommu::showHelpWithName(int row, u8 pc) {
    char* name = BdatTouchStringCell("MNU_kyeassign", "help", row);
    char buf[0x40];
    if (pc != 0) {
        u8 lang = CDeviceSC::getLanguage();
        int nameFirst = 0;
        if (lang == 2 || lang == 0) {
            nameFirst = 1;
        }
        if (nameFirst != 0) {
            sprintf(buf, "%s %s", BdatGetPtrDirect(::cf::CfBdat::spBtlPcListFileData, "name", pc), name);
        } else {
            sprintf(buf, "%s %s", name, BdatGetPtrDirect(::cf::CfBdat::spBtlPcListFileData, "name", pc));
        }
    } else {
        sprintf(buf, "%s", name);
    }
    setMessage(buf);
}

// The prompt stays while that battle state is 1 to 4, 7 or 8.
void CMenuBattleCommu::stepRippleLoop() {
    if (advanceAnimTransform(mAnimRippleLoop, 1.0f) == 0) {
        return;
    }

    cf::CfObjectMove* player = cf::CfGameManager::getPlayer(0);
    cf::CfObjectActor* actor = getObjectActor(player);
    if (actor != nullptr) {
        if (actor->hasActorStatus(cf::ACTOR_STATE_IN_BATTLE) != 0) {
            int isSpecial = 0;
            cf::CfObjectImplPc* battle = dynamic_cast<cf::CfObjectImplPc*>(player->mImpl);
            switch (battle->mChainPick.mResult) {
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
            startRippleOut();
            return;
        }
    }
    // No valid actor (or not in battle): same transition.
    startRippleOut();
}

// name-guess: CMenuBattleCommu::startRippleOut
inline void CMenuBattleCommu::startRippleOut() {
    mLayout->SetAnimationEnable(mAnimOut, false);
    mLayout->SetAnimationEnable(mAnimBrightOut, false);
    mLayout->SetAnimationEnable(mAnimIn, false);
    mLayout->SetAnimationEnable(mAnimRippleIn, false);
    mLayout->SetAnimationEnable(mAnimRippleLoop, false);
    mLayout->SetAnimationEnable(mAnimRippleOut, true);
    mAnimRippleOut->SetFrame(0.0f);
    mState = BATTLE_COMMU_RIPPLE_OUT;
}
