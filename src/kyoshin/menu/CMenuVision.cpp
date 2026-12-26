
#include "kyoshin/cf/CfBdat.hpp"
#include <nw4r/lyt/lyt_drawInfo.h>
#include <nw4r/ut/ut_PackedFont.h>

#include "kyoshin/menu/CMenuVision.hpp"
#include "kyoshin/CItemBoxGrid_Color.hpp"
#include "kyoshin/cf/CfGameManager.hpp"
#include "kyoshin/code_80135FDC_Bdat.hpp"

#include "kyoshin/CTaskGame.hpp"
#include "kyoshin/code_80135FDC.hpp"
#include "monolib/device/CDeviceFont.hpp"
#include "monolib/device/CDeviceVI.hpp"
#include "monolib/util/MemManager.hpp"
#include "monolib/lib/CLibStaticData.hpp"
#include "monolib/work/CProcess.hpp"
#include "monolib/work/CWorkThreadSystem.hpp"
#include "kyoshin/cf/CfGameManagerData.hpp"
#include <revolution/gx/GXPixel.h>
#include "kyoshin/code_80135FDC_Lyt.hpp"
#include "kyoshin/code_80135FDC_State.hpp"

// Effect objects spawned when a vision slot's break animation completes.
cf::CfObject* sVisionBreakEffects[6];

#include "kyoshin/cf/CBattleManager.hpp"
#include "kyoshin/cf/CVision.hpp"
#include "kyoshin/cf/object/CfObjectActor.hpp"
#include "kyoshin/cf/CtrlObjectParam.hpp"

#include "kyoshin/cf/CActParamAnimGame.hpp"
#include "kyoshin/CUICfManager.hpp"

static inline void menuVisionCopyQuad(GXColorS10& dst, const GXColorS10& src) {
    dst.r = src.r;
    dst.g = src.g;
    dst.b = src.b;
    dst.a = src.a;
}

// Colours of the damage text.
u32 visionTextColorDefault = 0x3C738AFF;
u32 visionPaneColorDefaultTop = 0xF0F0FAFF;
u32 visionPaneColorDefaultBottom = 0xF0F0FAFF;
u32 visionTextColorEther = 0x4014D2FF;
u32 visionTextColorPhysical = 0xD42D1DFF;
u32 visionTextColorTalent = 0x0F0F0FFF;
u32 visionPaneColorEtherTop = 0xFFFFFFFF;
u32 visionPaneColorPhysicalTop = 0xFFFFFFFF;
u32 visionPaneColorArtsType10Top = 0xFFFFFFFF;
u32 visionPaneColorTalentTop = 0xFFFFFFFF;
u32 visionPaneColorEtherBottom = 0x785AFFFF;
u32 visionPaneColorPhysicalBottom = 0xFFAC98FF;
u32 visionPaneColorArtsType10Bottom = 0x79E56DFF;
u32 visionPaneColorTalentBottom = 0x808080FF;

// The same as material colours.
CColorS10 visionTevColorDefaultBlack(0x3C, 0x73, 0x8A, 0);
CColorS10 visionTevColorDefaultWhite(0xF0, 0xF0, 0xFA, 0xFF);
CColorS10 visionTevColorEtherBlack(0x40, 0x14, 0xD2, 0);
CColorS10 visionTevColorEtherWhite(0xFF, 0xFF, 0xFF, 0xFF);
CColorS10 visionTevColorPhysicalBlack(0xD4, 0x2D, 0x1D, 0);
CColorS10 visionTevColorPhysicalWhite(0xFF, 0xFF, 0xFF, 0xFF);
CColorS10 visionTevColorArtsType10Black(0x10, 0x9F, 0x10, 0);
CColorS10 visionTevColorArtsType10White(0xFF, 0xFF, 0xFF, 0xFF);
CColorS10 visionTevColorTalentBlack(0xF, 0xF, 0xF, 0);
CColorS10 visionTevColorTalentWhite(0xFF, 0xFF, 0xFF, 0xFF);

CMenuVision* CMenuVision::sInstance;

// name-guess: kinds of arts (CAttackParam::mArtsType) whose names and damage have colours of their own.
enum MenuVisionArtsType {
    MENU_VISION_ARTS_TALENT = 1,
    MENU_VISION_ARTS_10 = 10 // not known which
};

static inline TPLPalette* menuVisionResource(const char* name) {
    return static_cast<TPLPalette*>(CUICfManager::getArcResourceAccessor()->GetResource(nw4r::lyt::ArcResourceAccessor::RES_TYPE_TEXTURE,
        name, nullptr));
}

static inline cf::CfObjectActor* menuVisionActor(cf::CfObject* obj) {
    return static_cast<cf::CfObjectActor*>(obj);
}

static inline cf::CAttackParam* menuVisionActorInfo(cf::CfObjectActor* actor) {
    return actor->getMove()->mArts;
}

static inline void menuVisionSetVisible(nw4r::lyt::Pane* pane, bool visible) {
    if (pane != nullptr) {
        pane->SetVisible(visible);
    }
}

inline void CMenuVisionEntry::begin() {
    mLayout->SetAnimationEnable(mAnimOut, false);
    mLayout->SetAnimationEnable(mAnimRebirth, false);
    mLayout->SetAnimationEnable(mAnimBrightOut, false);
    mLayout->SetAnimationEnable(mAnimChangeOut, false);
    mLayout->SetAnimationEnable(mAnimChangeIn, false);
    mLayout->SetAnimationEnable(mAnimBreak, false);
    mLayout->SetAnimationEnable(mAnimTimeStop, false);
    mLayout->SetAnimationEnable(mAnimIn, true);
    mAnimIn->SetFrame(0.0f);
    mExpired = 0;
    mState = STATE_IN;
    playUISound(0x1C3);
}

inline void CMenuVisionEntry::beginSilent() {
    mLayout->SetAnimationEnable(mAnimOut, false);
    mLayout->SetAnimationEnable(mAnimRebirth, false);
    mLayout->SetAnimationEnable(mAnimBrightOut, false);
    mLayout->SetAnimationEnable(mAnimChangeOut, false);
    mLayout->SetAnimationEnable(mAnimChangeIn, false);
    mLayout->SetAnimationEnable(mAnimBreak, false);
    mLayout->SetAnimationEnable(mAnimTimeStop, false);
    mLayout->SetAnimationEnable(mAnimIn, true);
    mAnimIn->SetFrame(0.0f);
    mExpired = 0;
    mState = STATE_IN;
}

static inline void menuVisionReplacePaneImage(nw4r::lyt::Pane* pane, TPLPalette* image) {
    if (image != nullptr) {
        PaneSetTexPalette(pane, image);
        pane->SetVisible(true);
    }
}

CMenuVision::CMenuVision(CScn* scn) : mScn(scn) {
    for (u8 i = 0; i < 6; i++) {
        mEntries[i] = CMenuVisionEntry();
    }
}

CMenuVision::~CMenuVision() {}

bool CMenuVision::isCreated() {
    return sInstance != nullptr;
}

// Whether the chosen picture is shown; only the lowest set bit counts.
bool CMenuVision::isSlotAnimating(u32 flags) {
    int index;
    if (flags & PICTURE_ATTACKER) {
        index = 0;
    } else if (flags & PICTURE_ARTS) {
        index = 1;
    } else if (flags & PICTURE_TARGET) {
        index = 2;
    } else if (flags & PICTURE_DAMAGE) {
        index = 3;
    } else if (flags & PICTURE_TIME) {
        index = 5;
    } else {
        return false;
    }
    if (CMenuVision::sInstance != nullptr &&
        CMenuVision::sInstance->mEntries[index].mState != CMenuVisionEntry::STATE_IDLE) {
        return true;
    }
    return false;
}

// Whether any picture is shown.
bool CMenuVision::isAnimating() {
    CMenuVision* menu = CMenuVision::sInstance;
    if (menu != nullptr) {
        for (u8 i = 0; i < 6; i++) {
            if (menu->mEntries[i].mState != CMenuVisionEntry::STATE_IDLE) {
                return true;
            }
        }
    }
    return false;
}
// The vision screen goes away.
void CMenuVision::requestClose() {
    if (CMenuVision::sInstance != nullptr) {
        CMenuVision::sInstance->mRemoveRequest = 1;
    }
}

void CMenuVision::Init() {
    mtl::ALLOC_HANDLE handle = mtl::MemManager::getHandleMEM2();
    mLayoutMem.createRegion(handle, 0x2C000, "MenuVision", 0);

    CLayoutRegionScope regionGuard(&mLayoutMem);

    const char* paneNames[6] = {"nul_enemmy", "nul_action", "nul_target",
                                "nul_damage", "nul_timegage", "nul_time"};

    nw4r::lyt::ArcResourceAccessor* accessor = CUICfManager::getArcResourceAccessor();

    for (u8 i = 0; i < 6; i++) {
        CMenuVisionEntry& e = mEntries[i];

        buildLayout(&e.mLayout, accessor, "mf71_battle81_future_base.brlyt");
        bindLayoutAnimTransform(e.mLayout, &e.mAnimIn, accessor, "mf71_battle81_future_base_in.brlan");
        bindLayoutAnimTransform(e.mLayout, &e.mAnimOut, accessor, "mf71_battle81_future_base_out.brlan");
        bindLayoutAnimTransform(e.mLayout, &e.mAnimRebirth, accessor, "mf71_battle81_future_base_rebirth.brlan");
        bindLayoutAnimTransform(e.mLayout, &e.mAnimBrightOut, accessor, "mf71_battle81_future_base_bright_out.brlan");
        bindLayoutAnimTransform(e.mLayout, &e.mAnimChangeOut, accessor, "mf71_battle81_future_base_cange_out.brlan");
        bindLayoutAnimTransform(e.mLayout, &e.mAnimChangeIn, accessor, "mf71_battle81_future_base_change_in.brlan");
        bindLayoutAnimTransform(e.mLayout, &e.mAnimBreak, accessor, "mf71_battle81_future_base_break.brlan");
        bindLayoutAnimTransform(e.mLayout, &e.mAnimTimeStop, accessor, "mf71_battle81_future_base_time_stop.brlan");

        e.mLayout->SetAnimationEnable(e.mAnimOut, false);
        e.mLayout->SetAnimationEnable(e.mAnimRebirth, false);
        e.mLayout->SetAnimationEnable(e.mAnimBrightOut, false);
        e.mLayout->SetAnimationEnable(e.mAnimChangeOut, false);
        e.mLayout->SetAnimationEnable(e.mAnimChangeIn, false);
        e.mLayout->SetAnimationEnable(e.mAnimBreak, false);
        e.mLayout->SetAnimationEnable(e.mAnimTimeStop, false);
        e.mLayout->SetAnimationEnable(e.mAnimIn, true);
        e.mAnimIn->SetFrame(0.0f);
        e.mLayout->Animate(0);

        nw4r::lyt::Pane* p = e.mLayout->GetRootPane()->FindPaneByName("nul_enemmy", true);
        p->SetVisible(false);
        p = e.mLayout->GetRootPane()->FindPaneByName("nul_action", true);
        p->SetVisible(false);
        p = e.mLayout->GetRootPane()->FindPaneByName("nul_target", true);
        p->SetVisible(false);
        p = e.mLayout->GetRootPane()->FindPaneByName("nul_damage", true);
        p->SetVisible(false);
        p = e.mLayout->GetRootPane()->FindPaneByName("nul_timegage", true);
        p->SetVisible(false);
        p = e.mLayout->GetRootPane()->FindPaneByName("nul_time", true);
        p->SetVisible(false);

        // The pane that belongs to this picture.
        p = e.mLayout->GetRootPane()->FindPaneByName(paneNames[i], true);
        p->SetVisible(true);

        if (i == 1) {
            IDeviceFontInfo* fontObj = CDeviceFont::getFontInfo(1);
            nw4r::ut::Font* devFont = fontObj->getFont();

            setLayoutTextBoxFont(e.mLayout, "txt_action_u", devFont);
            setLayoutTextBoxFont(e.mLayout, "txt_action_o", devFont);
            setLayoutTextBoxFont(e.mLayout, "txt_action_l", devFont);
            setLayoutTextBoxFont(e.mLayout, "txt_action_r", devFont);
            setLayoutTextBoxFont(e.mLayout, "txt_action_00", devFont);
            setLayoutTextBoxFont(e.mLayout, "txt_action_01", devFont);
        } else if (i == 3) {
            nw4r::ut::PackedFont* font = CUICfManager::getBattleFont01();
            setLayoutTextBoxFont(e.mLayout, "txt_damage_g", font);
        } else if (i == 5) {
            nw4r::ut::PackedFont* font = CUICfManager::getBattleFont01();
            setLayoutTextBoxFont(e.mLayout, "txt_time_num", font);
        }
    }

    mScn->addRenderCB(this, 0xF, 0);
}

void CMenuVision::Term() {
    CDeviceVI::waitForDrawDone();

    mScn->removeRenderCB(this);

    for (u8 i = 0; i < 6; i++) {
        if (mEntries[i].mLayout != nullptr) {
            delete mEntries[i].mLayout;
            mEntries[i].mLayout = nullptr;
        }
    }
    mLayoutMem.deleteRegion();
    CMenuVision::sInstance = nullptr;
}

void CMenuVision::Move() {
    // Early-out guards: game paused, UI-suppression bits, or no active entry.
    if (CTaskGame::getInstance()->isExiting() || (gmPauseFlags & PAUSE_FLAG_EXITING) != 0) {
        return;
    }
    if (!isMenuEnabled()) {
        return;
    }
    if (gmGameFlags & GAME_FLAG_REALTIME_EVENT) {
        return;
    }

    // Nothing is shown.
    bool noActive = true;
    for (u8 i = 0; i < 6; i++) {
        if (mEntries[i].mState != CMenuVisionEntry::STATE_IDLE) {
            noActive = false;
            break;
        }
    }
    if (noActive) {
        return;
    }

    cf::CVisionSub* bmObj;
    for (u8 i = 0; i < 6; i++) {
        CMenuVisionEntry* e = &mEntries[i];

        switch (e->mState) {
        case CMenuVisionEntry::STATE_IN:
            // Intro anim (mAnimIn) finished -> switch to the sustain phase.
            if (advanceAnimTransform(e->mAnimIn, 1.0f)) {
                e->mState = CMenuVisionEntry::STATE_SHOWN;
            }
            break;

        case CMenuVisionEntry::STATE_SHOWN: {
            bmObj = cf::CBattleManager::getInstance()->getActiveVision();
            if (bmObj != nullptr) {
                // The gauge follows the target.
                nw4r::lyt::Pane* pane1 = e->mLayout->GetRootPane()->FindPaneByName("nul_timegage", true);
                if (pane1->IsVisible()) {
                    nw4r::lyt::Pane* posPane = e->mLayout->GetRootPane()->FindPaneByName("pic_bar", true);
                    nw4r::lyt::Size size = posPane->GetSize();
                    size.width = 298.0f * bmObj->getRatio();
                    posPane = e->mLayout->GetRootPane()->FindPaneByName("pic_bar", true);
                    posPane->SetSize(size);
                }
            } else {
                // Battle ended: stop every anim except mAnimOut and play it from 0.
                e->mLayout->SetAnimationEnable(e->mAnimRebirth, false);
                e->mLayout->SetAnimationEnable(e->mAnimBrightOut, false);
                e->mLayout->SetAnimationEnable(e->mAnimChangeOut, false);
                e->mLayout->SetAnimationEnable(e->mAnimChangeIn, false);
                e->mLayout->SetAnimationEnable(e->mAnimBreak, false);
                e->mLayout->SetAnimationEnable(e->mAnimTimeStop, false);
                e->mLayout->SetAnimationEnable(e->mAnimIn, false);
                e->mLayout->SetAnimationEnable(e->mAnimOut, true);
                e->mAnimOut->SetFrame(0.0f);
                e->mState = CMenuVisionEntry::STATE_OUT;
            }
            break;
        }

        case CMenuVisionEntry::STATE_OUT:
            // mAnimOut finished -> idle.
            if (advanceAnimTransform(e->mAnimOut, 1.0f)) {
                e->mState = CMenuVisionEntry::STATE_IDLE;
            }
            break;

        case CMenuVisionEntry::STATE_BRIGHT_OUT:
            // mAnimBrightOut finished -> idle.
            if (advanceAnimTransform(e->mAnimBrightOut, 1.0f)) {
                e->mState = CMenuVisionEntry::STATE_IDLE;
            }
            break;

        case CMenuVisionEntry::STATE_BREAK:
            tickExpiry(e);
            break;
        }

        e->mLayout->Animate(0);
    }
}

void CMenuVision::cbRenderBefore(CScn*) {
    if (CTaskGame::getInstance()->isExiting() || (gmPauseFlags & PAUSE_FLAG_EXITING)) {
        return;
    }
    if (!isMenuEnabled()) {
        return;
    }
    if (gmGameFlags & GAME_FLAG_REALTIME_EVENT) {
        return;
    }

    bool allIdle = true;
    for (u8 i = 0; i < 6; i++) {
        if (mEntries[i].mState != CMenuVisionEntry::STATE_IDLE) {
            allIdle = false;
            break;
        }
    }
    if (allIdle) {
        return;
    }

    GXSetZMode(GX_FALSE, GX_NEVER, GX_FALSE);

    nw4r::lyt::DrawInfo drawInfo;
    SetWideLocAdjust(&drawInfo);
    for (u8 i = 0; i < 6; i++) {
        drawLayout(mEntries[i].mLayout,
                      &drawInfo, 0, 1);
    }
}

CMenuVision* CMenuVision::create(CProcess* parent, CScn* scn) {
    if (sInstance != nullptr) {
        return nullptr;
    }
    CMenuVision* obj = new (CWorkThreadSystem::getWorkMem()) CMenuVision(scn);
    CMenuVision::sInstance = obj;
    obj->Regist(parent, false);
    return CMenuVision::sInstance;
}

// The picture breaks.
inline void CMenuVisionEntry::startBreak() {
    mLayout->SetAnimationEnable(mAnimTimeStop, false);
    mLayout->SetAnimationEnable(mAnimIn, false);
    mLayout->SetAnimationEnable(mAnimOut, false);
    mLayout->SetAnimationEnable(mAnimRebirth, false);
    mLayout->SetAnimationEnable(mAnimBrightOut, false);
    mLayout->SetAnimationEnable(mAnimChangeOut, false);
    mLayout->SetAnimationEnable(mAnimChangeIn, false);
    mLayout->SetAnimationEnable(mAnimBreak, true);
    mAnimBreak->SetFrame(0.0f);
    mState = STATE_BREAK;
}

// Disable/enable pass only (no SetFrame/state latch).
inline void CMenuVisionEntry::enableBreak() {
    mLayout->SetAnimationEnable(mAnimTimeStop, false);
    mLayout->SetAnimationEnable(mAnimIn, false);
    mLayout->SetAnimationEnable(mAnimOut, false);
    mLayout->SetAnimationEnable(mAnimRebirth, false);
    mLayout->SetAnimationEnable(mAnimBrightOut, false);
    mLayout->SetAnimationEnable(mAnimChangeOut, false);
    mLayout->SetAnimationEnable(mAnimChangeIn, false);
    mLayout->SetAnimationEnable(mAnimBreak, true);
}

// Breaks the chosen pictures, one after another; bit 0x10 breaks picture 4 as well.
void CMenuVision::restartSlots(int flags) {
    if (CMenuVision::sInstance == nullptr) {
        return;
    }

    if (flags & PICTURE_ATTACKER) {
        CMenuVisionEntry& e = CMenuVision::sInstance->mEntries[0];
        if (e.mState == CMenuVisionEntry::STATE_IDLE) {
            return;
        }
        if (e.mState == CMenuVisionEntry::STATE_BRIGHT_OUT) {
            return;
        }
        e.startBreak();
        e.mTimer = 0.0f;
    }

    if (flags & PICTURE_ARTS) {
        CMenuVisionEntry& e = CMenuVision::sInstance->mEntries[1];
        if (e.mState == CMenuVisionEntry::STATE_IDLE) {
            return;
        }
        if (e.mState == CMenuVisionEntry::STATE_BRIGHT_OUT) {
            return;
        }
        e.startBreak();
        f32 t = 0.0f;
        if (CMenuVision::sInstance->mEntries[0].mState == CMenuVisionEntry::STATE_BREAK) {
            t = 8.0f;
        }
        e.mTimer = t;
    }

    if (flags & PICTURE_TARGET) {
        CMenuVisionEntry& e = CMenuVision::sInstance->mEntries[2];
        if (e.mState == CMenuVisionEntry::STATE_IDLE) {
            return;
        }
        if (e.mState == CMenuVisionEntry::STATE_BRIGHT_OUT) {
            return;
        }
        e.startBreak();
        f32 t = 0.0f;
        if (CMenuVision::sInstance->mEntries[1].mState == CMenuVisionEntry::STATE_BREAK) {
            t += 1.0f;
        }
        if (CMenuVision::sInstance->mEntries[0].mState == CMenuVisionEntry::STATE_BREAK) {
            t += 1.0f;
        }
        e.mTimer = 8.0f * t;
    }

    if (flags & PICTURE_DAMAGE) {
        CMenuVisionEntry& e = CMenuVision::sInstance->mEntries[3];
        if (e.mState == CMenuVisionEntry::STATE_IDLE) {
            return;
        }
        if (e.mState == CMenuVisionEntry::STATE_BRIGHT_OUT) {
            return;
        }
        e.startBreak();
        f32 t = 0.0f;
        if (CMenuVision::sInstance->mEntries[2].mState == CMenuVisionEntry::STATE_BREAK) {
            t += 1.0f;
        }
        if (CMenuVision::sInstance->mEntries[1].mState == CMenuVisionEntry::STATE_BREAK) {
            t += 1.0f;
        }
        if (CMenuVision::sInstance->mEntries[0].mState == CMenuVisionEntry::STATE_BREAK) {
            t += 1.0f;
        }
        e.mTimer = 8.0f * t;
    }

    if (flags & PICTURE_TIME) {
        // Picture 4 breaks together with picture 5.
        CMenuVisionEntry& entry = CMenuVision::sInstance->mEntries[5];
        if (entry.mState == CMenuVisionEntry::STATE_IDLE) {
            return;
        }
        if (entry.mState == CMenuVisionEntry::STATE_BRIGHT_OUT) {
            return;
        }
        entry.startBreak();
        CMenuVisionEntry& barEntry = CMenuVision::sInstance->mEntries[4];
        barEntry.enableBreak();
        CMenuVision::sInstance->mEntries[4].mAnimBreak->SetFrame(0.0f);
        CMenuVision::sInstance->mEntries[4].mState = CMenuVisionEntry::STATE_BREAK;
        f32 t = 0.0f;
        if (CMenuVision::sInstance->mEntries[3].mState == CMenuVisionEntry::STATE_BREAK) {
            t += 1.0f;
        }
        if (CMenuVision::sInstance->mEntries[2].mState == CMenuVisionEntry::STATE_BREAK) {
            t += 1.0f;
        }
        if (CMenuVision::sInstance->mEntries[1].mState == CMenuVisionEntry::STATE_BREAK) {
            t += 1.0f;
        }
        if (CMenuVision::sInstance->mEntries[0].mState == CMenuVisionEntry::STATE_BREAK) {
            t += 1.0f;
        }
        t = 8.0f * t;
        entry.mTimer = t;
        CMenuVision::sInstance->mEntries[4].mTimer = t;
    }
}

// name-guess: menuVisionEnemyIcon. The picture of an enemy, by its family and for some by its number. It stays as it is
// for an enemy that has none.
static inline void menuVisionEnemyIcon(TPLPalette*& image, cf::CfObjectActor* actorBase) {
    switch (actorBase->getFamily()) {
    case 3: case 4: case 5: case 6: case 8: case 12:
        image = static_cast<TPLPalette*>(CUICfManager::getArcResourceAccessor()->GetResource(nw4r::lyt::ArcResourceAccessor::RES_TYPE_TEXTURE,
            "mf71_btl81_enm00.tpl", nullptr)); break;
    case cf::CActorParam::FAMILY_ARMOURED:
        if (actorBase->mDataIndex == 0x1A1) {
            image = static_cast<TPLPalette*>(CUICfManager::getArcResourceAccessor()->GetResource(nw4r::lyt::ArcResourceAccessor::RES_TYPE_TEXTURE,
                "mf71_btl81_enm05.tpl", nullptr));
        } else {
            image = static_cast<TPLPalette*>(CUICfManager::getArcResourceAccessor()->GetResource(nw4r::lyt::ArcResourceAccessor::RES_TYPE_TEXTURE,
                "mf71_btl81_enm01.tpl", nullptr));
        }
        break;
    case 9:
        image = static_cast<TPLPalette*>(CUICfManager::getArcResourceAccessor()->GetResource(nw4r::lyt::ArcResourceAccessor::RES_TYPE_TEXTURE,
            "mf71_btl81_enm02.tpl", nullptr)); break;
    case 7:
        image = static_cast<TPLPalette*>(CUICfManager::getArcResourceAccessor()->GetResource(nw4r::lyt::ArcResourceAccessor::RES_TYPE_TEXTURE,
            "mf71_btl81_enm03.tpl", nullptr)); break;
    case 10:
        image = static_cast<TPLPalette*>(CUICfManager::getArcResourceAccessor()->GetResource(nw4r::lyt::ArcResourceAccessor::RES_TYPE_TEXTURE,
            "mf71_btl81_enm11.tpl", nullptr)); break;
    case cf::CActorParam::FAMILY_FULLY_ARMOURED:
        switch (actorBase->mDataIndex) {
        case 0x3D: case 0x3E: case 0x4B5:
        case 0x5FF: case 0x600: case 0x601: case 0x961:
            image = static_cast<TPLPalette*>(CUICfManager::getArcResourceAccessor()->GetResource(nw4r::lyt::ArcResourceAccessor::RES_TYPE_TEXTURE,
                "mf71_btl81_enm04.tpl", nullptr)); break;
        case 0x10C: case 0x1A0: case 0x1A1: case 0x602:
        case 0x835: case 0x8A8: case 0x8AC: case 0x962: case 0x963:
            image = static_cast<TPLPalette*>(CUICfManager::getArcResourceAccessor()->GetResource(nw4r::lyt::ArcResourceAccessor::RES_TYPE_TEXTURE,
                "mf71_btl81_enm05.tpl", nullptr)); break;
        case 0x77A: case 0x843: case 0x844: case 0x964:
            image = static_cast<TPLPalette*>(CUICfManager::getArcResourceAccessor()->GetResource(nw4r::lyt::ArcResourceAccessor::RES_TYPE_TEXTURE,
                "mf71_btl81_enm06.tpl", nullptr)); break;
        case 0x656: case 0x84B: case 0x9C5: case 0x9C6: case 0x9C7:
            image = static_cast<TPLPalette*>(CUICfManager::getArcResourceAccessor()->GetResource(nw4r::lyt::ArcResourceAccessor::RES_TYPE_TEXTURE,
                "mf71_btl81_enm07.tpl", nullptr)); break;
        case 0x652: case 0x653:
            image = static_cast<TPLPalette*>(CUICfManager::getArcResourceAccessor()->GetResource(nw4r::lyt::ArcResourceAccessor::RES_TYPE_TEXTURE,
                "mf71_btl81_enm08.tpl", nullptr)); break;
        case 0x59C:
            image = static_cast<TPLPalette*>(CUICfManager::getArcResourceAccessor()->GetResource(nw4r::lyt::ArcResourceAccessor::RES_TYPE_TEXTURE,
                "mf71_btl81_enm09.tpl", nullptr)); break;
        case 0x845:
            image = static_cast<TPLPalette*>(CUICfManager::getArcResourceAccessor()->GetResource(nw4r::lyt::ArcResourceAccessor::RES_TYPE_TEXTURE,
                "mf71_btl81_enm10.tpl", nullptr)); break;
        }
        break;
    case 11:
        switch (actorBase->mDataIndex) {
        case 0x965: image = static_cast<TPLPalette*>(CUICfManager::getArcResourceAccessor()->GetResource(nw4r::lyt::ArcResourceAccessor::RES_TYPE_TEXTURE,
            "mf71_btl81_enm02.tpl", nullptr)); break;
        case 0x961: image = static_cast<TPLPalette*>(CUICfManager::getArcResourceAccessor()->GetResource(nw4r::lyt::ArcResourceAccessor::RES_TYPE_TEXTURE,
            "mf71_btl81_enm04.tpl", nullptr)); break;
        case 0x962: case 0x963: image =
            static_cast<TPLPalette*>(CUICfManager::getArcResourceAccessor()->GetResource(nw4r::lyt::ArcResourceAccessor::RES_TYPE_TEXTURE, "mf71_btl81_enm05.tpl",
            nullptr)); break;
        case 0x964: image = static_cast<TPLPalette*>(CUICfManager::getArcResourceAccessor()->GetResource(nw4r::lyt::ArcResourceAccessor::RES_TYPE_TEXTURE,
            "mf71_btl81_enm06.tpl", nullptr)); break;
        case 0x524: case 0x525: image =
            static_cast<TPLPalette*>(CUICfManager::getArcResourceAccessor()->GetResource(nw4r::lyt::ArcResourceAccessor::RES_TYPE_TEXTURE, "mf71_btl81_enm12.tpl",
            nullptr)); break;
        case 0x905: image = static_cast<TPLPalette*>(CUICfManager::getArcResourceAccessor()->GetResource(nw4r::lyt::ArcResourceAccessor::RES_TYPE_TEXTURE,
            "mf71_btl81_enm13.tpl", nullptr)); break;
        case 0x9C9: image = static_cast<TPLPalette*>(CUICfManager::getArcResourceAccessor()->GetResource(nw4r::lyt::ArcResourceAccessor::RES_TYPE_TEXTURE,
            "mf71_btl81_enm16.tpl", nullptr)); break;
        case 0x969: case 0x96A: case 0x96C: image =
            static_cast<TPLPalette*>(CUICfManager::getArcResourceAccessor()->GetResource(nw4r::lyt::ArcResourceAccessor::RES_TYPE_TEXTURE, "mf71_btl81_enm18.tpl",
            nullptr)); break;
        case 0x96B: image = static_cast<TPLPalette*>(CUICfManager::getArcResourceAccessor()->GetResource(nw4r::lyt::ArcResourceAccessor::RES_TYPE_TEXTURE,
            "mf71_btl81_enm14.tpl", nullptr)); break;
        case 0x967: case 0x968: image =
            static_cast<TPLPalette*>(CUICfManager::getArcResourceAccessor()->GetResource(nw4r::lyt::ArcResourceAccessor::RES_TYPE_TEXTURE, "mf71_btl81_enm15.tpl",
            nullptr)); break;
        default: image = static_cast<TPLPalette*>(CUICfManager::getArcResourceAccessor()->GetResource(nw4r::lyt::ArcResourceAccessor::RES_TYPE_TEXTURE,
            "mf71_btl81_enm17.tpl", nullptr)); break;
        }
        break;
    }
}

void CMenuVision::driveUpdate(int flags) {
    if (CMenuVision::sInstance == nullptr) {
        return;
    }

    cf::CVisionSub* battle = cf::CBattleManager::getInstance()->getActiveVision();
    if (battle == nullptr) {
        return;
    }

    if (flags & PICTURE_ATTACKER) {
        CMenuVision* menu = CMenuVision::sInstance;
        CMenuVisionEntry& entry = menu->mEntries[0];
        if (entry.mState != CMenuVisionEntry::STATE_IDLE) {
            return;
        }
        TPLPalette* image = nullptr;
        cf::CfObject* actor = findObjectById(battle->mActorId);
        if (actor == nullptr) {
            return;
        }
        if (actor->mKindFlags & cf::CfObject::KIND_ENE) {
            cf::CfObjectActor* actorBase = menuVisionActor(actor);
            if (battle->mFlags & cf::CVisionSub::VISION_FATAL) {
                image = static_cast<TPLPalette*>(CUICfManager::getArcResourceAccessor()->GetResource(nw4r::lyt::ArcResourceAccessor::RES_TYPE_TEXTURE, "mf71_btl81_god01.tpl",
                    nullptr));
            } else {
                menuVisionEnemyIcon(image, actorBase);
            }
        }
        {
            nw4r::lyt::Pane* pane = entry.mLayout->GetRootPane()->FindPaneByName("pic_enemmyicon", true);
            menuVisionSetVisible(pane, false);
            if (image != nullptr) {
                PaneSetTexPaletteByName(entry.mLayout, "pic_enemmyicon", image);
                menuVisionSetVisible(pane, true);
            }
        }
        entry.begin();
    }

    if (flags & PICTURE_ARTS) {
        CMenuVision* menu = CMenuVision::sInstance;
        CMenuVisionEntry& entry = menu->mEntries[1];
        const char* artsName = battle->getOptArts()->mName.c_str();
        LayoutSetTextBoxFmtValue(entry.mLayout, "txt_action_u", artsName, nullptr);
        LayoutSetTextBoxFmtValue(entry.mLayout, "txt_action_o", artsName, nullptr);
        LayoutSetTextBoxFmtValue(entry.mLayout, "txt_action_l", artsName, nullptr);
        LayoutSetTextBoxFmtValue(entry.mLayout, "txt_action_r", artsName, nullptr);
        LayoutSetTextBoxFmtValue(entry.mLayout, "txt_action_00", artsName, nullptr);
        LayoutSetTextBoxFmtValue(entry.mLayout, "txt_action_01", artsName, nullptr);

        u32 color1 = visionTextColorDefault;
        u32 color2 = visionPaneColorDefaultTop;
        u32 color3 = visionPaneColorDefaultBottom;
        cf::CfObjectActor* actor = menuVisionActor(findObjectById(battle->mActorId));
        if (actor == nullptr) {
            return;
        }
        cf::CAttackParam* info = menuVisionActorInfo(actor);
        if (info == nullptr) {
            return;
        }
        switch ((int)info->mArtsType) {
        case MENU_VISION_ARTS_TALENT:
            color1 = visionTextColorTalent;
            color2 = visionPaneColorTalentTop;
            color3 = visionPaneColorTalentBottom;
            break;
        case MENU_VISION_ARTS_10:
            color1 = visionTextColorEther;
            color2 = visionPaneColorEtherTop;
            color3 = visionPaneColorEtherBottom;
            break;
        default:
            switch ((int)info->mAtkType) {
            case cf::CAttackParam::ARTS_ATK_TYPE_PHYSICAL:
                color1 = visionTextColorPhysical;
                color2 = visionPaneColorPhysicalTop;
                color3 = visionPaneColorPhysicalBottom;
                break;
            case cf::CAttackParam::ARTS_ATK_TYPE_ETHER:
            case cf::CAttackParam::ARTS_ATK_TYPE_EFFECT:
                color1 = visionTextColorEther;
                color2 = visionPaneColorEtherTop;
                color3 = visionPaneColorEtherBottom;
                break;
            }
            break;
        }
        PaneSetColorFieldSingle(entry.mLayout, "txt_action_u", color1);
        PaneSetColorFieldSingle(entry.mLayout, "txt_action_o", color1);
        PaneSetColorFieldSingle(entry.mLayout, "txt_action_l", color1);
        PaneSetColorFieldSingle(entry.mLayout, "txt_action_r", color1);
        PaneSetColorFieldPair(entry.mLayout, "txt_action_01", color2, color3);

        u16 range = battle->getArts()->mRangeType;
        TPLPalette* image;
        switch (range) {
        case cf::CAttackParam::ARTS_RANGE_TYPE_RANGE:
        case cf::CAttackParam::ARTS_RANGE_TYPE_TARGET_RANGE:
            image = static_cast<TPLPalette*>(CUICfManager::getArcResourceAccessor()->GetResource(nw4r::lyt::ArcResourceAccessor::RES_TYPE_TEXTURE, "mf71_btl81_rng00.tpl", nullptr));
            break;
        case cf::CAttackParam::ARTS_RANGE_TYPE_CONE:
            image = static_cast<TPLPalette*>(CUICfManager::getArcResourceAccessor()->GetResource(nw4r::lyt::ArcResourceAccessor::RES_TYPE_TEXTURE, "mf71_btl81_rng01.tpl", nullptr));
            break;
        case cf::CAttackParam::ARTS_RANGE_TYPE_SWEEP:
            image = static_cast<TPLPalette*>(CUICfManager::getArcResourceAccessor()->GetResource(nw4r::lyt::ArcResourceAccessor::RES_TYPE_TEXTURE, "mf71_btl81_rng02.tpl", nullptr));
            break;
        default:
            image = static_cast<TPLPalette*>(CUICfManager::getArcResourceAccessor()->GetResource(nw4r::lyt::ArcResourceAccessor::RES_TYPE_TEXTURE, "mf00_com00_dmy.tpl", nullptr));
            break;
        }
        if (image != nullptr) {
            PaneSetTexPaletteByName(entry.mLayout, "pic_rng", image);
        }
        entry.begin();
    }

    if (flags & PICTURE_TARGET) {
        CMenuVision* menu = CMenuVision::sInstance;
        CMenuVisionEntry& entry = menu->mEntries[2];
        nw4r::lyt::Pane* pane =
            entry.mLayout->GetRootPane()->FindPaneByName("pic_targeticon", true);
        pane->SetVisible(true);
        TPLPalette* image = nullptr;
        if (battle->mFlags & cf::CVisionSub::VISION_FATAL) {
            image = static_cast<TPLPalette*>(CUICfManager::getArcResourceAccessor()->GetResource(nw4r::lyt::ArcResourceAccessor::RES_TYPE_TEXTURE, "mf71_btl81_god00.tpl", nullptr));
        } else {
            cf::CfObject* actor = findObjectById(battle->mTargetId);
            if (actor == nullptr) {
                return;
            }
            u32 actorFlags = actor->mKindFlags;
            if (actorFlags & cf::CfObject::KIND_ENE) {
                cf::CfObjectActor* actorBase = menuVisionActor(actor);
                menuVisionEnemyIcon(image, actorBase);
            } else if (actorFlags & cf::CfObject::KIND_PC) {
                switch (menuVisionActor(actor)->mDataIndex) {
                case cf::CHARA_SHULK: image = static_cast<TPLPalette*>(CUICfManager::getArcResourceAccessor()->GetResource(nw4r::lyt::ArcResourceAccessor::RES_TYPE_TEXTURE,
                    "mf71_btl81_pc01.tpl", nullptr)); break;
                case cf::CHARA_REYN: image = static_cast<TPLPalette*>(CUICfManager::getArcResourceAccessor()->GetResource(nw4r::lyt::ArcResourceAccessor::RES_TYPE_TEXTURE,
                    "mf71_btl81_pc02.tpl", nullptr)); break;
                case cf::CHARA_FIORA: image = static_cast<TPLPalette*>(CUICfManager::getArcResourceAccessor()->GetResource(nw4r::lyt::ArcResourceAccessor::RES_TYPE_TEXTURE,
                    "mf71_btl81_pc03.tpl", nullptr)); break;
                case cf::CHARA_DUNBAN: image = static_cast<TPLPalette*>(CUICfManager::getArcResourceAccessor()->GetResource(nw4r::lyt::ArcResourceAccessor::RES_TYPE_TEXTURE,
                    "mf71_btl81_pc04.tpl", nullptr)); break;
                case cf::CHARA_SHARLA: image = static_cast<TPLPalette*>(CUICfManager::getArcResourceAccessor()->GetResource(nw4r::lyt::ArcResourceAccessor::RES_TYPE_TEXTURE,
                    "mf71_btl81_pc05.tpl", nullptr)); break;
                case cf::CHARA_RIKI: image = static_cast<TPLPalette*>(CUICfManager::getArcResourceAccessor()->GetResource(nw4r::lyt::ArcResourceAccessor::RES_TYPE_TEXTURE,
                    "mf71_btl81_pc06.tpl", nullptr)); break;
                case cf::CHARA_MELIA: image = static_cast<TPLPalette*>(CUICfManager::getArcResourceAccessor()->GetResource(nw4r::lyt::ArcResourceAccessor::RES_TYPE_TEXTURE,
                    "mf71_btl81_pc07.tpl", nullptr)); break;
                case cf::CHARA_FIORA_MECHON: image = static_cast<TPLPalette*>(CUICfManager::getArcResourceAccessor()->GetResource(nw4r::lyt::ArcResourceAccessor::RES_TYPE_TEXTURE,
                    "mf71_btl81_pc08.tpl", nullptr)); break;
                case 9: image = static_cast<TPLPalette*>(CUICfManager::getArcResourceAccessor()->GetResource(nw4r::lyt::ArcResourceAccessor::RES_TYPE_TEXTURE,
                    "mf71_btl81_pc09.tpl", nullptr)); break;
                case 10: image = static_cast<TPLPalette*>(CUICfManager::getArcResourceAccessor()->GetResource(nw4r::lyt::ArcResourceAccessor::RES_TYPE_TEXTURE,
                    "mf71_btl81_pc10.tpl", nullptr)); break;
                case 11: image = static_cast<TPLPalette*>(CUICfManager::getArcResourceAccessor()->GetResource(nw4r::lyt::ArcResourceAccessor::RES_TYPE_TEXTURE,
                    "mf71_btl81_pc11.tpl", nullptr)); break;
                }
            }
        }
        {
            nw4r::lyt::Pane* pane = entry.mLayout->GetRootPane()->FindPaneByName("pic_targeticon", true);
            menuVisionSetVisible(pane, false);
            if (image != nullptr) {
                PaneSetTexPaletteByName(entry.mLayout, "pic_targeticon", image);
                menuVisionSetVisible(pane, true);
            }
        }
        entry.begin();
    }

    if (flags & PICTURE_DAMAGE) {
        CMenuVision* menu = CMenuVision::sInstance;
        CMenuVisionEntry& entry = menu->mEntries[3];
        nw4r::lyt::Pane* status = entry.mLayout->GetRootPane()->FindPaneByName("pic_status_b", true);
        nw4r::lyt::Pane* statusAlt = entry.mLayout->GetRootPane()->FindPaneByName("pic_status_b01", true);
        nw4r::lyt::Pane* panic = entry.mLayout->GetRootPane()->FindPaneByName("pic_panic", true);
        entry.mLayout->GetRootPane()->FindPaneByName("txt_damage_g", true)->SetVisible(false);
        entry.mLayout->GetRootPane()->FindPaneByName("pic_infinity", true)->SetVisible(false);
        entry.mLayout->GetRootPane()->FindPaneByName("pic_pic_death", true)->SetVisible(false);
        status->SetVisible(false);
        statusAlt->SetVisible(false);
        panic->SetVisible(false);

        if (battle->mFlags & cf::CVisionSub::VISION_FATAL) {
            entry.mLayout->GetRootPane()->FindPaneByName("pic_infinity", true)->SetVisible(true);
        } else {
            entry.mLayout->GetRootPane()->FindPaneByName("txt_damage_g", true)->SetVisible(true);
            if ((battle->mMove.mFlags[0].flags & cf::CActorMove::RESULT_HIT) ||
                (battle->mMove.mFlags[1].flags & cf::CActorMove::MOVE_EVENT) || battle->getVisionDamage() > 0) {
                setLayoutTextBoxNumber(
                    entry.mLayout, "txt_damage_g", battle->getVisionDamage());
                entry.mLayout->GetRootPane()->FindPaneByName("txt_damage_g", true)->SetScale(nw4r::math::VEC2(0.63f, 0.63f));
            } else {
                char* text = BdatTouchStringCell("MNU_battle", "name", 11);
                LayoutSetTextBoxFmtValue(entry.mLayout, "txt_damage_g", text, nullptr);
                entry.mLayout->GetRootPane()->FindPaneByName("txt_damage_g", true)->SetScale(nw4r::math::VEC2(1.0f, 1.0f));
            }

            GXColorS10 first = visionTevColorDefaultBlack;
            GXColorS10 second = visionTevColorDefaultWhite;
            u32 color1 = visionPaneColorDefaultTop;
            u32 color2 = visionPaneColorDefaultBottom;
            cf::CfObjectActor* actor = menuVisionActor(findObjectById(battle->mActorId));
            if (actor == nullptr) {
                return;
            }
            cf::CAttackParam* info = menuVisionActorInfo(actor);
            if (info == nullptr) {
                return;
            }
            switch ((int)info->mArtsType) {
            case MENU_VISION_ARTS_TALENT:
                menuVisionCopyQuad(first, visionTevColorTalentBlack);
                menuVisionCopyQuad(second, visionTevColorTalentWhite);
                color1 = visionPaneColorTalentTop;
                color2 = visionPaneColorTalentBottom;
                break;
            case MENU_VISION_ARTS_10:
                menuVisionCopyQuad(first, visionTevColorArtsType10Black);
                menuVisionCopyQuad(second, visionTevColorArtsType10White);
                color1 = visionPaneColorArtsType10Top;
                color2 = visionPaneColorArtsType10Bottom;
                break;
            default:
                switch ((int)info->mAtkType) {
                case cf::CAttackParam::ARTS_ATK_TYPE_PHYSICAL:
                    menuVisionCopyQuad(first, visionTevColorPhysicalBlack);
                    menuVisionCopyQuad(second, visionTevColorPhysicalWhite);
                    color1 = visionPaneColorPhysicalTop;
                    color2 = visionPaneColorPhysicalBottom;
                    break;
                case cf::CAttackParam::ARTS_ATK_TYPE_ETHER:
                    menuVisionCopyQuad(first, visionTevColorEtherBlack);
                    menuVisionCopyQuad(second, visionTevColorEtherWhite);
                    color1 = visionPaneColorEtherTop;
                    color2 = visionPaneColorEtherBottom;
                    break;
                }
                break;
            }
            PaneSetColorFieldPair(entry.mLayout, "txt_damage_g", color1, color2);
            PaneMatSetTevColorsByName(entry.mLayout, "txt_damage_g", &first, &second);

            u32 buffIds[2] = {battle->mStatusIds[0], battle->mStatusIds[1]};
            if (buffIds[0] == buffIds[1]) {
                buffIds[1] = 0;
            }
            u8 ids[4] = {cf::BATTLE_STATUS_FAINT, cf::BATTLE_STATUS_SLEEP, cf::BATTLE_STATUS_DOWN, cf::BATTLE_STATUS_BREAK};
            bool known = false;
            if (buffIds[1] == ids[0]) {
                known = true;
            } else if (buffIds[1] == ids[1]) {
                known = true;
            } else if (buffIds[1] == ids[2]) {
                known = true;
            } else if (buffIds[1] == ids[3]) {
                known = true;
            }
            if (known) {
                if (buffIds[1] != 0) {
                    const char* images[4] = {"mf71_btl00_pnmk00.tpl", "mf71_btl00_pnmk01.tpl",
                                             "mf71_btl00_pnmk02.tpl", "mf71_btl00_pnmk03.tpl"};
                    for (u8 i = 0; i < 4; i++) {
                        if (buffIds[1] == ids[i]) {
                            TPLPalette* image = static_cast<TPLPalette*>(CUICfManager::getArcResourceAccessor()->GetResource(nw4r::lyt::ArcResourceAccessor::RES_TYPE_TEXTURE,
                                images[i], nullptr));
                            if (image != nullptr) {
                                PaneSetTexPalette(panic, image);
                                panic->SetVisible(true);
                                break;
                            }
                        }
                    }
                    if (!panic->IsVisible()) {
                        u16 id = BdatGetU16Direct(::cf::CfBdat::spBtlBuffListFileData, "icon", buffIds[1]);
                        if (id != 0) {
                            menuVisionReplacePaneImage(status, menuVisionResource(MakeTplNameSysFile(id)));
                        }
                    }
                }
                if (buffIds[0] != 0) {
                    u16 id = BdatGetU16Direct(::cf::CfBdat::spBtlBuffListFileData, "icon", buffIds[0]);
                    if (id != 0) {
                        menuVisionReplacePaneImage(statusAlt, menuVisionResource(MakeTplNameSysFile(id)));
                    }
                }
            } else {
                if (buffIds[0] != 0) {
                    const char* images[4] = {"mf71_btl00_pnmk00.tpl", "mf71_btl00_pnmk01.tpl",
                                             "mf71_btl00_pnmk02.tpl", "mf71_btl00_pnmk03.tpl"};
                    for (u8 i = 0; i < 4; i++) {
                        if (buffIds[0] == ids[i]) {
                            TPLPalette* image = static_cast<TPLPalette*>(CUICfManager::getArcResourceAccessor()->GetResource(nw4r::lyt::ArcResourceAccessor::RES_TYPE_TEXTURE,
                                images[i], nullptr));
                            if (image != nullptr) {
                                PaneSetTexPalette(panic, image);
                                panic->SetVisible(true);
                                break;
                            }
                        }
                    }
                    if (!panic->IsVisible()) {
                        u16 id = BdatGetU16Direct(::cf::CfBdat::spBtlBuffListFileData, "icon", buffIds[0]);
                        if (id != 0) {
                            menuVisionReplacePaneImage(status, menuVisionResource(MakeTplNameSysFile(id)));
                        }
                    }
                }
                if (buffIds[1] != 0) {
                    u16 id = BdatGetU16Direct(::cf::CfBdat::spBtlBuffListFileData, "icon", buffIds[1]);
                    if (id != 0) {
                        menuVisionReplacePaneImage(statusAlt, menuVisionResource(MakeTplNameSysFile(id)));
                    }
                }
            }

            if (battle->mTargetId != 0) {
                cf::CfObjectActor* target = menuVisionActor(findObjectById(battle->mTargetId));
                if (target != nullptr && (battle->mFlags & cf::CVisionSub::VISION_TARGET_DIES)) {
                    entry.mLayout->GetRootPane()->FindPaneByName("pic_pic_death", true)->SetVisible(true);
                }
            }
        }
        entry.begin();
    }

    if (flags & PICTURE_TIME) {
        CMenuVision* menu = CMenuVision::sInstance;
        CMenuVisionEntry& entry = menu->mEntries[5];
        int value = (int)battle->getTimeLeft();
        if (value > 999) {
            value = 999;
        } else if (value < 0) {
            value = 0;
        }
        setLayoutTextBoxNumber(
            entry.mLayout, "txt_time_num", value);
        entry.beginSilent();

        CMenuVisionEntry& barEntry = menu->mEntries[4];
        nw4r::lyt::Pane* bar = barEntry.mLayout->GetRootPane()->FindPaneByName("pic_bar", true);
        nw4r::lyt::Size size = bar->GetSize();
        size.width = 298.0f * battle->getRatio();
        bar = barEntry.mLayout->GetRootPane()->FindPaneByName("pic_bar", true);
        bar->SetSize(size);
        barEntry.begin();
    }
}

// Takes away the shown pictures, or only picture sel when it is not 0.
void CMenuVision::resetSlots(int sel) {
    if (CMenuVision::sInstance == nullptr) {
        return;
    }
    if (cf::CBattleManager::getInstance()->getActiveVision() == nullptr) {
        return;
    }

    for (u8 i = 0; i < 6; i++) {
        CMenuVisionEntry& e = CMenuVision::sInstance->mEntries[i];
        if (e.mState == CMenuVisionEntry::STATE_IDLE) {
            continue;
        }
        if ((signed char)sel != 0 && (signed char)sel != (int)i) {
            continue;
        }
        e.mLayout->SetAnimationEnable(e.mAnimChangeOut, false);
        e.mLayout->SetAnimationEnable(e.mAnimChangeIn, false);
        e.mLayout->SetAnimationEnable(e.mAnimBreak, false);
        e.mLayout->SetAnimationEnable(e.mAnimTimeStop, false);
        e.mLayout->SetAnimationEnable(e.mAnimIn, false);
        e.mLayout->SetAnimationEnable(e.mAnimOut, false);
        e.mLayout->SetAnimationEnable(e.mAnimRebirth, false);
        e.mLayout->SetAnimationEnable(e.mAnimBrightOut, true);
        e.mAnimBrightOut->SetFrame(0.0f);
        e.mState = CMenuVisionEntry::STATE_BRIGHT_OUT;
    }
}

// When the time is up the breaking picture spawns its effect, once.
void CMenuVision::tickExpiry(CMenuVisionEntry* entry) {
    entry->mTimer -= 1.0f;
    if (entry->mTimer >= 0.0f) {
        return;
    }
    // Cue-frame jingle once the timer lapses to the exact cue value.
    if (!(-1.0f == entry->mTimer)) {
    } else {
        playUISound(0x1c4);
    }
    if (advanceAnimTransform(entry->mAnimBreak, 1.0f)) {
        entry->mState = CMenuVisionEntry::STATE_IDLE;
    }
    if (!(entry->mAnimBreak->GetFrame() >= 3.0f)) {
        return;
    }
    if (entry->mExpired != 0) {
        return;
    }

    nw4r::lyt::Pane* root = entry->mLayout->GetRootPane();
    int index = -1;
    int kind = 0;
    nw4r::lyt::Pane* pane = root->FindPaneByName("nul_enemmy", true);
    if (pane->IsVisible()) {
        index = 0; kind = 4;
    } else {
    pane = root->FindPaneByName("nul_action", true);
    if (pane->IsVisible()) {
        index = 1; kind = 5;
    } else {
    pane = root->FindPaneByName("nul_target", true);
    if (pane->IsVisible()) {
        index = 2; kind = 6;
    } else {
    pane = root->FindPaneByName("nul_damage", true);
    if (pane->IsVisible()) {
        index = 3; kind = 7;
    } else {
    pane = root->FindPaneByName("nul_timegage", true);
    if (pane->IsVisible()) {
        index = 4; kind = 8;
    } else {
    pane = root->FindPaneByName("nul_time", true);
    if (pane->IsVisible()) {
        index = 5; kind = 9;
    }
    }}}}}
    if (index < 0) {
        return;
    }
    sVisionBreakEffects[index] = cf::CfGameManager::createCommonEffect(kind);
    entry->mExpired = 1;
}
