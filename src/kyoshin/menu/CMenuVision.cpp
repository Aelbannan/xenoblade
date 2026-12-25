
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
#include <revolution/gx/GXPixel.h>                 // GXSetZMode
#include "kyoshin/code_80135FDC_Lyt.hpp"
#include "kyoshin/code_80135FDC_State.hpp"

// Effect objects spawned when a vision slot's break animation completes.
cf::CfObject* sVisionBreakEffects[6];

#include "kyoshin/cf/CBattleManager.hpp"
#include "kyoshin/cf/CVision.hpp"
#include "kyoshin/cf/object/CfObjectActor.hpp"


#include "kyoshin/cf/CActParamAnimGame.hpp"
#include "kyoshin/CUICfManager.hpp"

static inline void menuVisionCopyQuad(GXColorS10& dst, const GXColorS10& src) {
    dst.r = src.r;
    dst.g = src.g;
    dst.b = src.b;
    dst.a = src.a;
}

// Colours of the damage text.
u32 visionTextColorNeutral = 0x3C738AFF;
u32 visionPaneColorNeutralFirst = 0xF0F0FAFF;
u32 visionPaneColorNeutralSecond = 0xF0F0FAFF;
u32 visionTextColorMode42Ten = 0x4014D2FF;
u32 visionTextColorMode3COne = 0xD42D1DFF;
u32 visionTextColorMode42One = 0x0F0F0FFF;
u32 visionPaneColorMode42TenFirst = 0xFFFFFFFF;
u32 visionPaneColorMode3COneFirst = 0xFFFFFFFF;
u32 visionPaneColorMode42TenAltFirst = 0xFFFFFFFF;
u32 visionPaneColorMode42OneFirst = 0xFFFFFFFF;
u32 visionPaneColorMode42TenSecond = 0x785AFFFF;
u32 visionPaneColorMode3COneSecond = 0xFFAC98FF;
u32 visionPaneColorMode42TenAltSecond = 0x79E56DFF;
u32 visionPaneColorMode42OneSecond = 0x808080FF;

// The same as material colours.
CColorS10 visionTevColorDefaultFirst(0x3C, 0x73, 0x8A, 0);
CColorS10 visionTevColorDefaultSecond(0xF0, 0xF0, 0xFA, 0xFF);
CColorS10 visionTevColorMode3C23First(0x40, 0x14, 0xD2, 0);
CColorS10 visionTevColorMode3C23Second(0xFF, 0xFF, 0xFF, 0xFF);
CColorS10 visionTevColorMode3C1First(0xD4, 0x2D, 0x1D, 0);
CColorS10 visionTevColorMode3C1Second(0xFF, 0xFF, 0xFF, 0xFF);
CColorS10 visionTevColorMode42TenFirst(0x10, 0x9F, 0x10, 0);
CColorS10 visionTevColorMode42TenSecond(0xFF, 0xFF, 0xFF, 0xFF);
CColorS10 visionTevColorMode42OneFirst(0xF, 0xF, 0xF, 0);
CColorS10 visionTevColorMode42OneSecond(0xFF, 0xFF, 0xFF, 0xFF);

CMenuVision* CMenuVision::sInstance;

enum MenuVisionActorMode42 {
    MENU_VISION_MODE42_1 = 1,
    MENU_VISION_MODE42_10 = 10
};

enum MenuVisionActorMode3C {
    MENU_VISION_MODE3C_1 = 1,
    MENU_VISION_MODE3C_2 = 2,
    MENU_VISION_MODE3C_3 = 3
};

static inline TPLPalette* menuVisionResource(const char* name) {
    return static_cast<TPLPalette*>(static_cast<TPLPalette*>(CUICfManager::getArcResourceAccessor()->GetResource(nw4r::lyt::ArcResourceAccessor::RES_TYPE_TEXTURE, name, 0)));
}

static inline u32 menuVisionActorKind(cf::CfObjectActor* actor) {
    return actor->getFamily();
}

static inline cf::CfObjectActor* menuVisionActor(cf::CfObject* obj) {
    return static_cast<cf::CfObjectActor*>(static_cast<cf::CfObjectMove*>(obj));
}

static inline cf::CAttackParam* menuVisionActorInfo(cf::CfObjectActor* actor) {
    return actor->getMove()->mArts;
}

static inline void menuVisionSetVisible(nw4r::lyt::Pane* pane, bool visible) {
    if (pane != 0) {
        pane->SetVisible(visible);
    }
}

static inline void menuVisionBegin(CMenuVisionEntry& entry) {
    entry.mLayout->SetAnimationEnable(entry.mAnimOut, false);
    entry.mLayout->SetAnimationEnable(entry.mAnimRebirth, false);
    entry.mLayout->SetAnimationEnable(entry.mAnimBrightOut, false);
    entry.mLayout->SetAnimationEnable(entry.mAnimChangeOut, false);
    entry.mLayout->SetAnimationEnable(entry.mAnimChangeIn, false);
    entry.mLayout->SetAnimationEnable(entry.mAnimBreak, false);
    entry.mLayout->SetAnimationEnable(entry.mAnimTimeStop, false);
    entry.mLayout->SetAnimationEnable(entry.mAnimIn, true);
    entry.mAnimIn->SetFrame(0.0f);
    entry.mExpired = 0;
    entry.mState = 1;
    playUISound(0x1C3);
}

static inline void menuVisionBeginWithoutSecond(CMenuVisionEntry& entry) {
    entry.mLayout->SetAnimationEnable(entry.mAnimOut, false);
    entry.mLayout->SetAnimationEnable(entry.mAnimRebirth, false);
    entry.mLayout->SetAnimationEnable(entry.mAnimBrightOut, false);
    entry.mLayout->SetAnimationEnable(entry.mAnimChangeOut, false);
    entry.mLayout->SetAnimationEnable(entry.mAnimChangeIn, false);
    entry.mLayout->SetAnimationEnable(entry.mAnimBreak, false);
    entry.mLayout->SetAnimationEnable(entry.mAnimTimeStop, false);
    entry.mLayout->SetAnimationEnable(entry.mAnimIn, true);
    entry.mAnimIn->SetFrame(0.0f);
    entry.mExpired = 0;
    entry.mState = 1;
    playUISound(0x1C3);
}

static inline void menuVisionBeginSilent(CMenuVisionEntry& entry) {
    entry.mLayout->SetAnimationEnable(entry.mAnimOut, false);
    entry.mLayout->SetAnimationEnable(entry.mAnimRebirth, false);
    entry.mLayout->SetAnimationEnable(entry.mAnimBrightOut, false);
    entry.mLayout->SetAnimationEnable(entry.mAnimChangeOut, false);
    entry.mLayout->SetAnimationEnable(entry.mAnimChangeIn, false);
    entry.mLayout->SetAnimationEnable(entry.mAnimBreak, false);
    entry.mLayout->SetAnimationEnable(entry.mAnimTimeStop, false);
    entry.mLayout->SetAnimationEnable(entry.mAnimIn, true);
    entry.mAnimIn->SetFrame(0.0f);
    entry.mExpired = 0;
    entry.mState = 1;
}

static inline void menuVisionReplacePaneImage(nw4r::lyt::Pane* pane, TPLPalette* image) {
    if (image != 0) {
        PaneSetTexPalette(pane, image);
        pane->SetVisible(true);
    }
}

struct PtmfWords;

CMenuVision::CMenuVision(CScn* scn) : mScn(scn) {
    for (u8 i = 0; i < 6; i++) {
        mEntries[i] = CMenuVisionEntry();
    }
}

CMenuVision::~CMenuVision() {}

u32 CMenuVision::isCreated() {
    return sInstance != nullptr;
}

// Whether the chosen picture is shown; only the lowest set bit counts. Bits 1, 2, 4, 8 and 0x10 are pictures 0, 1, 2, 3 and 5.
bool CMenuVision::isSlotAnimating(u32 flags) {
    int index;
    if (flags & 1) {
        index = 0;
    } else if (flags & 2) {
        index = 1;
    } else if (flags & 4) {
        index = 2;
    } else if (flags & 8) {
        index = 3;
    } else if (flags & 0x10) {
        index = 5;
    } else {
        return false;
    }
    if (CMenuVision::sInstance != 0 &&
        CMenuVision::sInstance->mEntries[index].mState != 0) {
        return true;
    }
    return false;
}

// Whether any picture is shown.
bool CMenuVision::isAnimating() {
    CMenuVision* menu = CMenuVision::sInstance;
    if (menu != 0) {
        for (u8 i = 0; i < 6; i++) {
            if (menu->mEntries[i].mState != 0) {
                return true;
            }
        }
    }
    return false;
}
// The vision screen goes away.
void CMenuVision::activate() {
    if (CMenuVision::sInstance != 0) {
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

        // Disable anims 2-8, enable anim1, reset to frame 0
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

        // Hide 6 standard panes.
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

        // Per-index special setup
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
        if (mEntries[i].mLayout != 0) {
            delete mEntries[i].mLayout;
            mEntries[i].mLayout = 0;
        }
    }
    mLayoutMem.deleteRegion();
    CMenuVision::sInstance = 0;
}

void CMenuVision::Move() {
    // Early-out guards: game paused, UI-suppression bits, or no active entry.
    if (CTaskGame::getInstance()->isFlag01Set() || (gmPauseFlags & 0x200000) != 0) {
        return;
    }
    if (!isMenuEnabled()) {
        return;
    }
    if (gmGameFlags & 0x2000000) {
        return;
    }

    // Nothing is shown.
    bool noActive = true;
    for (u8 i = 0; i < 6; i++) {
        if (mEntries[i].mState != 0) {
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
        case 1:
            // Intro anim (mAnimIn) finished -> switch to the sustain phase.
            if (advanceAnimTransform(e->mAnimIn, 1.0f)) {
                e->mState = 2;
            }
            break;

        case 2: {
            bmObj = cf::CBattleManager::getInstance()->CBattleMan_FetchVisionObj();
            if (bmObj != NULL) {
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
                e->mState = 3;
            }
            break;
        }

        case 3:
            // mAnimOut finished -> idle.
            if (advanceAnimTransform(e->mAnimOut, 1.0f)) {
                e->mState = 0;
            }
            break;

        case 4:
            // mAnimBrightOut finished -> idle.
            if (advanceAnimTransform(e->mAnimBrightOut, 1.0f)) {
                e->mState = 0;
            }
            break;

        case 5:
            tickExpiry(e);
            break;
        }

        e->mLayout->Animate(0);
    }
}

void CMenuVision::cbRenderBefore(CScn*) {
    if (CTaskGame::getInstance()->isFlag01Set() || (gmPauseFlags & 0x200000)) {
        return;
    }
    if (!isMenuEnabled()) {
        return;
    }
    if (gmGameFlags & 0x2000000) {
        return;
    }

    bool allIdle = true;
    for (u8 i = 0; i < 6; i++) {
        if (mEntries[i].mState != 0) {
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
        return 0;
    }
    CMenuVision* obj = new (CWorkThreadSystem::getWorkMem()) CMenuVision(scn);
    CMenuVision::sInstance = obj;
    obj->Regist(parent, false);
    return CMenuVision::sInstance;
}

// The picture breaks.
static inline void menuVisionStartSustain(CMenuVisionEntry& e) {
    e.mLayout->SetAnimationEnable(e.mAnimTimeStop, false);
    e.mLayout->SetAnimationEnable(e.mAnimIn, false);
    e.mLayout->SetAnimationEnable(e.mAnimOut, false);
    e.mLayout->SetAnimationEnable(e.mAnimRebirth, false);
    e.mLayout->SetAnimationEnable(e.mAnimBrightOut, false);
    e.mLayout->SetAnimationEnable(e.mAnimChangeOut, false);
    e.mLayout->SetAnimationEnable(e.mAnimChangeIn, false);
    e.mLayout->SetAnimationEnable(e.mAnimBreak, true);
    e.mAnimBreak->SetFrame(0.0f);
    e.mState = 5;
}

// Disable/enable pass only (no SetFrame/state latch).
static inline void menuVisionResetAnims(CMenuVisionEntry& e) {
    e.mLayout->SetAnimationEnable(e.mAnimTimeStop, false);
    e.mLayout->SetAnimationEnable(e.mAnimIn, false);
    e.mLayout->SetAnimationEnable(e.mAnimOut, false);
    e.mLayout->SetAnimationEnable(e.mAnimRebirth, false);
    e.mLayout->SetAnimationEnable(e.mAnimBrightOut, false);
    e.mLayout->SetAnimationEnable(e.mAnimChangeOut, false);
    e.mLayout->SetAnimationEnable(e.mAnimChangeIn, false);
    e.mLayout->SetAnimationEnable(e.mAnimBreak, true);
}

// Breaks the chosen pictures, one after another; bit 0x10 breaks picture 4 as well.
void CMenuVision::restartSlots(int flags) {
    if (CMenuVision::sInstance == 0) {
        return;
    }

    if (flags & 1) {
        CMenuVisionEntry& e = CMenuVision::sInstance->mEntries[0];
        if (e.mState == 0) {
            return;
        }
        if (e.mState == 4) {
            return;
        }
        menuVisionStartSustain(e);
        e.mTimer = 0.0f;
    }

    if (flags & 2) {
        CMenuVisionEntry& e = CMenuVision::sInstance->mEntries[1];
        if (e.mState == 0) {
            return;
        }
        if (e.mState == 4) {
            return;
        }
        menuVisionStartSustain(e);
        f32 t = 0.0f;
        if (CMenuVision::sInstance->mEntries[0].mState == 5) {
            t = 8.0f;
        }
        e.mTimer = t;
    }

    if (flags & 4) {
        CMenuVisionEntry& e = CMenuVision::sInstance->mEntries[2];
        if (e.mState == 0) {
            return;
        }
        if (e.mState == 4) {
            return;
        }
        menuVisionStartSustain(e);
        f32 t = 0.0f;
        if (CMenuVision::sInstance->mEntries[1].mState == 5) {
            t += 1.0f;
        }
        if (CMenuVision::sInstance->mEntries[0].mState == 5) {
            t += 1.0f;
        }
        e.mTimer = 8.0f * t;
    }

    if (flags & 8) {
        CMenuVisionEntry& e = CMenuVision::sInstance->mEntries[3];
        if (e.mState == 0) {
            return;
        }
        if (e.mState == 4) {
            return;
        }
        menuVisionStartSustain(e);
        f32 t = 0.0f;
        if (CMenuVision::sInstance->mEntries[2].mState == 5) {
            t += 1.0f;
        }
        if (CMenuVision::sInstance->mEntries[1].mState == 5) {
            t += 1.0f;
        }
        if (CMenuVision::sInstance->mEntries[0].mState == 5) {
            t += 1.0f;
        }
        e.mTimer = 8.0f * t;
    }

    if (flags & 0x10) {
        // Picture 4 breaks together with picture 5.
        CMenuVisionEntry& e5 = CMenuVision::sInstance->mEntries[5];
        if (e5.mState == 0) {
            return;
        }
        if (e5.mState == 4) {
            return;
        }
        menuVisionStartSustain(e5);
        CMenuVisionEntry& e4 = CMenuVision::sInstance->mEntries[4];
        menuVisionResetAnims(e4);
        CMenuVision::sInstance->mEntries[4].mAnimBreak->SetFrame(0.0f);
        CMenuVision::sInstance->mEntries[4].mState = 5;
        f32 t = 0.0f;
        if (CMenuVision::sInstance->mEntries[3].mState == 5) {
            t += 1.0f;
        }
        if (CMenuVision::sInstance->mEntries[2].mState == 5) {
            t += 1.0f;
        }
        if (CMenuVision::sInstance->mEntries[1].mState == 5) {
            t += 1.0f;
        }
        if (CMenuVision::sInstance->mEntries[0].mState == 5) {
            t += 1.0f;
        }
        t = 8.0f * t;
        e5.mTimer = t;
        CMenuVision::sInstance->mEntries[4].mTimer = t;
    }
}

void CMenuVision::driveUpdate(int flags) {
    if (CMenuVision::sInstance == 0) {
        return;
    }

    cf::CVisionSub* battle = cf::CBattleManager::getInstance()->CBattleMan_FetchVisionObj();
    if (battle == 0) {
        return;
    }

    if (flags & 1) {
        CMenuVision* menu = CMenuVision::sInstance;
        CMenuVisionEntry& entry = menu->mEntries[0];
        if (entry.mState != 0) {
            return;
        }
        TPLPalette* image = 0;
        cf::CfObject* actor = findObjectById(battle->mActorId);
        if (actor == 0) {
            return;
        }
        if (actor->mKindFlags & cf::CfObject::KIND_ENE) {
            cf::CfObjectActor* actorBase = menuVisionActor(actor);
            if (battle->mFlags & 0x20000) {
                image = static_cast<TPLPalette*>(CUICfManager::getArcResourceAccessor()->GetResource(nw4r::lyt::ArcResourceAccessor::RES_TYPE_TEXTURE, "mf71_btl81_god01.tpl",
                    0));
            } else {
                switch (menuVisionActorKind(actorBase)) {
                case 3: case 4: case 5: case 6: case 8: case 12:
                    image = static_cast<TPLPalette*>(CUICfManager::getArcResourceAccessor()->GetResource(nw4r::lyt::ArcResourceAccessor::RES_TYPE_TEXTURE,
                        "mf71_btl81_enm00.tpl", 0)); break;
                case 1:
                    if (actorBase->mDataIndex == 0x1A1) {
                        image = static_cast<TPLPalette*>(CUICfManager::getArcResourceAccessor()->GetResource(nw4r::lyt::ArcResourceAccessor::RES_TYPE_TEXTURE,
                            "mf71_btl81_enm05.tpl", 0));
                    } else {
                        image = static_cast<TPLPalette*>(CUICfManager::getArcResourceAccessor()->GetResource(nw4r::lyt::ArcResourceAccessor::RES_TYPE_TEXTURE,
                            "mf71_btl81_enm01.tpl", 0));
                    }
                    break;
                case 9:
                    image = static_cast<TPLPalette*>(CUICfManager::getArcResourceAccessor()->GetResource(nw4r::lyt::ArcResourceAccessor::RES_TYPE_TEXTURE,
                        "mf71_btl81_enm02.tpl", 0)); break;
                case 7:
                    image = static_cast<TPLPalette*>(CUICfManager::getArcResourceAccessor()->GetResource(nw4r::lyt::ArcResourceAccessor::RES_TYPE_TEXTURE,
                        "mf71_btl81_enm03.tpl", 0)); break;
                case 10:
                    image = static_cast<TPLPalette*>(CUICfManager::getArcResourceAccessor()->GetResource(nw4r::lyt::ArcResourceAccessor::RES_TYPE_TEXTURE,
                        "mf71_btl81_enm11.tpl", 0)); break;
                case 2:
                    switch (actorBase->mDataIndex) {
                    case 0x3D: case 0x3E: case 0x4B5:
                    case 0x5FF: case 0x600: case 0x601: case 0x961:
                        image = static_cast<TPLPalette*>(CUICfManager::getArcResourceAccessor()->GetResource(nw4r::lyt::ArcResourceAccessor::RES_TYPE_TEXTURE,
                            "mf71_btl81_enm04.tpl", 0)); break;
                    case 0x10C: case 0x1A0: case 0x1A1: case 0x602:
                    case 0x835: case 0x8A8: case 0x8AC: case 0x962: case 0x963:
                        image = static_cast<TPLPalette*>(CUICfManager::getArcResourceAccessor()->GetResource(nw4r::lyt::ArcResourceAccessor::RES_TYPE_TEXTURE,
                            "mf71_btl81_enm05.tpl", 0)); break;
                    case 0x77A: case 0x843: case 0x844: case 0x964:
                        image = static_cast<TPLPalette*>(CUICfManager::getArcResourceAccessor()->GetResource(nw4r::lyt::ArcResourceAccessor::RES_TYPE_TEXTURE,
                            "mf71_btl81_enm06.tpl", 0)); break;
                    case 0x656: case 0x84B: case 0x9C5: case 0x9C6: case 0x9C7:
                        image = static_cast<TPLPalette*>(CUICfManager::getArcResourceAccessor()->GetResource(nw4r::lyt::ArcResourceAccessor::RES_TYPE_TEXTURE,
                            "mf71_btl81_enm07.tpl", 0)); break;
                    case 0x652: case 0x653:
                        image = static_cast<TPLPalette*>(CUICfManager::getArcResourceAccessor()->GetResource(nw4r::lyt::ArcResourceAccessor::RES_TYPE_TEXTURE,
                            "mf71_btl81_enm08.tpl", 0)); break;
                    case 0x59C:
                        image = static_cast<TPLPalette*>(CUICfManager::getArcResourceAccessor()->GetResource(nw4r::lyt::ArcResourceAccessor::RES_TYPE_TEXTURE,
                            "mf71_btl81_enm09.tpl", 0)); break;
                    case 0x845:
                        image = static_cast<TPLPalette*>(CUICfManager::getArcResourceAccessor()->GetResource(nw4r::lyt::ArcResourceAccessor::RES_TYPE_TEXTURE,
                            "mf71_btl81_enm10.tpl", 0)); break;
                    }
                    break;
                case 11:
                    switch (actorBase->mDataIndex) {
                    case 0x965: image = static_cast<TPLPalette*>(CUICfManager::getArcResourceAccessor()->GetResource(nw4r::lyt::ArcResourceAccessor::RES_TYPE_TEXTURE,
                        "mf71_btl81_enm02.tpl", 0)); break;
                    case 0x961: image = static_cast<TPLPalette*>(CUICfManager::getArcResourceAccessor()->GetResource(nw4r::lyt::ArcResourceAccessor::RES_TYPE_TEXTURE,
                        "mf71_btl81_enm04.tpl", 0)); break;
                    case 0x962: case 0x963: image =
                        static_cast<TPLPalette*>(CUICfManager::getArcResourceAccessor()->GetResource(nw4r::lyt::ArcResourceAccessor::RES_TYPE_TEXTURE, "mf71_btl81_enm05.tpl",
                        0)); break;
                    case 0x964: image = static_cast<TPLPalette*>(CUICfManager::getArcResourceAccessor()->GetResource(nw4r::lyt::ArcResourceAccessor::RES_TYPE_TEXTURE,
                        "mf71_btl81_enm06.tpl", 0)); break;
                    case 0x524: case 0x525: image =
                        static_cast<TPLPalette*>(CUICfManager::getArcResourceAccessor()->GetResource(nw4r::lyt::ArcResourceAccessor::RES_TYPE_TEXTURE, "mf71_btl81_enm12.tpl",
                        0)); break;
                    case 0x905: image = static_cast<TPLPalette*>(CUICfManager::getArcResourceAccessor()->GetResource(nw4r::lyt::ArcResourceAccessor::RES_TYPE_TEXTURE,
                        "mf71_btl81_enm13.tpl", 0)); break;
                    case 0x9C9: image = static_cast<TPLPalette*>(CUICfManager::getArcResourceAccessor()->GetResource(nw4r::lyt::ArcResourceAccessor::RES_TYPE_TEXTURE,
                        "mf71_btl81_enm16.tpl", 0)); break;
                    case 0x969: case 0x96A: case 0x96C: image =
                        static_cast<TPLPalette*>(CUICfManager::getArcResourceAccessor()->GetResource(nw4r::lyt::ArcResourceAccessor::RES_TYPE_TEXTURE, "mf71_btl81_enm18.tpl",
                        0)); break;
                    case 0x96B: image = static_cast<TPLPalette*>(CUICfManager::getArcResourceAccessor()->GetResource(nw4r::lyt::ArcResourceAccessor::RES_TYPE_TEXTURE,
                        "mf71_btl81_enm14.tpl", 0)); break;
                    case 0x967: case 0x968: image =
                        static_cast<TPLPalette*>(CUICfManager::getArcResourceAccessor()->GetResource(nw4r::lyt::ArcResourceAccessor::RES_TYPE_TEXTURE, "mf71_btl81_enm15.tpl",
                        0)); break;
                    default: image = static_cast<TPLPalette*>(CUICfManager::getArcResourceAccessor()->GetResource(nw4r::lyt::ArcResourceAccessor::RES_TYPE_TEXTURE,
                        "mf71_btl81_enm17.tpl", 0)); break;
                    }
                    break;
                }
            }
        }
        {
            nw4r::lyt::Pane* pane = entry.mLayout->GetRootPane()->FindPaneByName("pic_enemmyicon", true);
            menuVisionSetVisible(pane, false);
            if (image != 0) {
                PaneSetTexPaletteByName(entry.mLayout, "pic_enemmyicon", image);
                menuVisionSetVisible(pane, true);
            }
        }
        menuVisionBegin(entry);
    }

    if (flags & 2) {
        CMenuVision* menu = CMenuVision::sInstance;
        CMenuVisionEntry& entry = menu->mEntries[1];
        const char* artsName = battle->getOptArts()->mName.c_str();
        LayoutSetTextBoxFmtValue(entry.mLayout, "txt_action_u", artsName, 0);
        LayoutSetTextBoxFmtValue(entry.mLayout, "txt_action_o", artsName, 0);
        LayoutSetTextBoxFmtValue(entry.mLayout, "txt_action_l", artsName, 0);
        LayoutSetTextBoxFmtValue(entry.mLayout, "txt_action_r", artsName, 0);
        LayoutSetTextBoxFmtValue(entry.mLayout, "txt_action_00", artsName, 0);
        LayoutSetTextBoxFmtValue(entry.mLayout, "txt_action_01", artsName, 0);

        u32 color1 = visionTextColorNeutral;
        u32 color2 = visionPaneColorNeutralFirst;
        u32 color3 = visionPaneColorNeutralSecond;
        cf::CfObjectActor* actor = menuVisionActor(findObjectById(battle->mActorId));
        if (actor == 0) {
            return;
        }
        cf::CAttackParam* info = menuVisionActorInfo(actor);
        if (info == 0) {
            return;
        }
        switch ((int)info->mArtsType) {
        case MENU_VISION_MODE42_1:
            color1 = visionTextColorMode42One;
            color2 = visionPaneColorMode42OneFirst;
            color3 = visionPaneColorMode42OneSecond;
            break;
        case MENU_VISION_MODE42_10:
            color1 = visionTextColorMode42Ten;
            color2 = visionPaneColorMode42TenFirst;
            color3 = visionPaneColorMode42TenSecond;
            break;
        default:
            switch ((int)info->mAtkType) {
            case MENU_VISION_MODE3C_1:
                color1 = visionTextColorMode3COne;
                color2 = visionPaneColorMode3COneFirst;
                color3 = visionPaneColorMode3COneSecond;
                break;
            case MENU_VISION_MODE3C_2:
            case MENU_VISION_MODE3C_3:
                color1 = visionTextColorMode42Ten;
                color2 = visionPaneColorMode42TenFirst;
                color3 = visionPaneColorMode42TenSecond;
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
        case 4:
        case 6:
            image = static_cast<TPLPalette*>(CUICfManager::getArcResourceAccessor()->GetResource(nw4r::lyt::ArcResourceAccessor::RES_TYPE_TEXTURE, "mf71_btl81_rng00.tpl", 0));
            break;
        case 1:
            image = static_cast<TPLPalette*>(CUICfManager::getArcResourceAccessor()->GetResource(nw4r::lyt::ArcResourceAccessor::RES_TYPE_TEXTURE, "mf71_btl81_rng01.tpl", 0));
            break;
        case 5:
            image = static_cast<TPLPalette*>(CUICfManager::getArcResourceAccessor()->GetResource(nw4r::lyt::ArcResourceAccessor::RES_TYPE_TEXTURE, "mf71_btl81_rng02.tpl", 0));
            break;
        default:
            image = static_cast<TPLPalette*>(CUICfManager::getArcResourceAccessor()->GetResource(nw4r::lyt::ArcResourceAccessor::RES_TYPE_TEXTURE, "mf00_com00_dmy.tpl", 0));
            break;
        }
        if (image != 0) {
            PaneSetTexPaletteByName(entry.mLayout, "pic_rng", image);
        }
        menuVisionBeginWithoutSecond(entry);
    }

    if (flags & 4) {
        CMenuVision* menu = CMenuVision::sInstance;
        CMenuVisionEntry& entry = menu->mEntries[2];
        nw4r::lyt::Pane* pane =
            entry.mLayout->GetRootPane()->FindPaneByName("pic_targeticon", true);
        pane->SetVisible(true);
        TPLPalette* image = 0;
        if (battle->mFlags & 0x20000) {
            image = static_cast<TPLPalette*>(CUICfManager::getArcResourceAccessor()->GetResource(nw4r::lyt::ArcResourceAccessor::RES_TYPE_TEXTURE, "mf71_btl81_god00.tpl", 0));
        } else {
            cf::CfObject* actor = findObjectById(battle->mTargetId);
            if (actor == 0) {
                return;
            }
            u32 actorFlags = actor->mKindFlags;
            if (actorFlags & 4) {
                cf::CfObjectActor* actorBase = menuVisionActor(actor);
                switch (menuVisionActorKind(actorBase)) {
                case 3: case 4: case 5: case 6: case 8: case 12:
                    image = static_cast<TPLPalette*>(CUICfManager::getArcResourceAccessor()->GetResource(nw4r::lyt::ArcResourceAccessor::RES_TYPE_TEXTURE,
                        "mf71_btl81_enm00.tpl", 0)); break;
                case 1:
                    if (actorBase->mDataIndex == 0x1A1) {
                        image = static_cast<TPLPalette*>(CUICfManager::getArcResourceAccessor()->GetResource(nw4r::lyt::ArcResourceAccessor::RES_TYPE_TEXTURE,
                            "mf71_btl81_enm05.tpl", 0));
                    } else {
                        image = static_cast<TPLPalette*>(CUICfManager::getArcResourceAccessor()->GetResource(nw4r::lyt::ArcResourceAccessor::RES_TYPE_TEXTURE,
                            "mf71_btl81_enm01.tpl", 0));
                    }
                    break;
                case 9:
                    image = static_cast<TPLPalette*>(CUICfManager::getArcResourceAccessor()->GetResource(nw4r::lyt::ArcResourceAccessor::RES_TYPE_TEXTURE,
                        "mf71_btl81_enm02.tpl", 0)); break;
                case 7:
                    image = static_cast<TPLPalette*>(CUICfManager::getArcResourceAccessor()->GetResource(nw4r::lyt::ArcResourceAccessor::RES_TYPE_TEXTURE,
                        "mf71_btl81_enm03.tpl", 0)); break;
                case 10:
                    image = static_cast<TPLPalette*>(CUICfManager::getArcResourceAccessor()->GetResource(nw4r::lyt::ArcResourceAccessor::RES_TYPE_TEXTURE,
                        "mf71_btl81_enm11.tpl", 0)); break;
                case 2:
                    switch (actorBase->mDataIndex) {
                    case 0x3D: case 0x3E: case 0x4B5:
                    case 0x5FF: case 0x600: case 0x601: case 0x961:
                        image = static_cast<TPLPalette*>(CUICfManager::getArcResourceAccessor()->GetResource(nw4r::lyt::ArcResourceAccessor::RES_TYPE_TEXTURE,
                            "mf71_btl81_enm04.tpl", 0)); break;
                    case 0x10C: case 0x1A0: case 0x1A1: case 0x602:
                    case 0x835: case 0x8A8: case 0x8AC: case 0x962: case 0x963:
                        image = static_cast<TPLPalette*>(CUICfManager::getArcResourceAccessor()->GetResource(nw4r::lyt::ArcResourceAccessor::RES_TYPE_TEXTURE,
                            "mf71_btl81_enm05.tpl", 0)); break;
                    case 0x77A: case 0x843: case 0x844: case 0x964:
                        image = static_cast<TPLPalette*>(CUICfManager::getArcResourceAccessor()->GetResource(nw4r::lyt::ArcResourceAccessor::RES_TYPE_TEXTURE,
                            "mf71_btl81_enm06.tpl", 0)); break;
                    case 0x656: case 0x84B: case 0x9C5: case 0x9C6: case 0x9C7:
                        image = static_cast<TPLPalette*>(CUICfManager::getArcResourceAccessor()->GetResource(nw4r::lyt::ArcResourceAccessor::RES_TYPE_TEXTURE,
                            "mf71_btl81_enm07.tpl", 0)); break;
                    case 0x652: case 0x653:
                        image = static_cast<TPLPalette*>(CUICfManager::getArcResourceAccessor()->GetResource(nw4r::lyt::ArcResourceAccessor::RES_TYPE_TEXTURE,
                            "mf71_btl81_enm08.tpl", 0)); break;
                    case 0x59C:
                        image = static_cast<TPLPalette*>(CUICfManager::getArcResourceAccessor()->GetResource(nw4r::lyt::ArcResourceAccessor::RES_TYPE_TEXTURE,
                            "mf71_btl81_enm09.tpl", 0)); break;
                    case 0x845:
                        image = static_cast<TPLPalette*>(CUICfManager::getArcResourceAccessor()->GetResource(nw4r::lyt::ArcResourceAccessor::RES_TYPE_TEXTURE,
                            "mf71_btl81_enm10.tpl", 0)); break;
                    }
                    break;
                case 11:
                    switch (actorBase->mDataIndex) {
                    case 0x965: image = static_cast<TPLPalette*>(CUICfManager::getArcResourceAccessor()->GetResource(nw4r::lyt::ArcResourceAccessor::RES_TYPE_TEXTURE,
                        "mf71_btl81_enm02.tpl", 0)); break;
                    case 0x961: image = static_cast<TPLPalette*>(CUICfManager::getArcResourceAccessor()->GetResource(nw4r::lyt::ArcResourceAccessor::RES_TYPE_TEXTURE,
                        "mf71_btl81_enm04.tpl", 0)); break;
                    case 0x962: case 0x963: image =
                        static_cast<TPLPalette*>(CUICfManager::getArcResourceAccessor()->GetResource(nw4r::lyt::ArcResourceAccessor::RES_TYPE_TEXTURE, "mf71_btl81_enm05.tpl",
                        0)); break;
                    case 0x964: image = static_cast<TPLPalette*>(CUICfManager::getArcResourceAccessor()->GetResource(nw4r::lyt::ArcResourceAccessor::RES_TYPE_TEXTURE,
                        "mf71_btl81_enm06.tpl", 0)); break;
                    case 0x524: case 0x525: image =
                        static_cast<TPLPalette*>(CUICfManager::getArcResourceAccessor()->GetResource(nw4r::lyt::ArcResourceAccessor::RES_TYPE_TEXTURE, "mf71_btl81_enm12.tpl",
                        0)); break;
                    case 0x905: image = static_cast<TPLPalette*>(CUICfManager::getArcResourceAccessor()->GetResource(nw4r::lyt::ArcResourceAccessor::RES_TYPE_TEXTURE,
                        "mf71_btl81_enm13.tpl", 0)); break;
                    case 0x9C9: image = static_cast<TPLPalette*>(CUICfManager::getArcResourceAccessor()->GetResource(nw4r::lyt::ArcResourceAccessor::RES_TYPE_TEXTURE,
                        "mf71_btl81_enm16.tpl", 0)); break;
                    case 0x969: case 0x96A: case 0x96C: image =
                        static_cast<TPLPalette*>(CUICfManager::getArcResourceAccessor()->GetResource(nw4r::lyt::ArcResourceAccessor::RES_TYPE_TEXTURE, "mf71_btl81_enm18.tpl",
                        0)); break;
                    case 0x96B: image = static_cast<TPLPalette*>(CUICfManager::getArcResourceAccessor()->GetResource(nw4r::lyt::ArcResourceAccessor::RES_TYPE_TEXTURE,
                        "mf71_btl81_enm14.tpl", 0)); break;
                    case 0x967: case 0x968: image =
                        static_cast<TPLPalette*>(CUICfManager::getArcResourceAccessor()->GetResource(nw4r::lyt::ArcResourceAccessor::RES_TYPE_TEXTURE, "mf71_btl81_enm15.tpl",
                        0)); break;
                    default: image = static_cast<TPLPalette*>(CUICfManager::getArcResourceAccessor()->GetResource(nw4r::lyt::ArcResourceAccessor::RES_TYPE_TEXTURE,
                        "mf71_btl81_enm17.tpl", 0)); break;
                    }
                    break;
                }
            } else if (actorFlags & 2) {
                switch (menuVisionActor(actor)->mDataIndex) {
                case 1: image = static_cast<TPLPalette*>(CUICfManager::getArcResourceAccessor()->GetResource(nw4r::lyt::ArcResourceAccessor::RES_TYPE_TEXTURE,
                    "mf71_btl81_pc01.tpl", 0)); break;
                case 2: image = static_cast<TPLPalette*>(CUICfManager::getArcResourceAccessor()->GetResource(nw4r::lyt::ArcResourceAccessor::RES_TYPE_TEXTURE,
                    "mf71_btl81_pc02.tpl", 0)); break;
                case 3: image = static_cast<TPLPalette*>(CUICfManager::getArcResourceAccessor()->GetResource(nw4r::lyt::ArcResourceAccessor::RES_TYPE_TEXTURE,
                    "mf71_btl81_pc03.tpl", 0)); break;
                case 4: image = static_cast<TPLPalette*>(CUICfManager::getArcResourceAccessor()->GetResource(nw4r::lyt::ArcResourceAccessor::RES_TYPE_TEXTURE,
                    "mf71_btl81_pc04.tpl", 0)); break;
                case 5: image = static_cast<TPLPalette*>(CUICfManager::getArcResourceAccessor()->GetResource(nw4r::lyt::ArcResourceAccessor::RES_TYPE_TEXTURE,
                    "mf71_btl81_pc05.tpl", 0)); break;
                case 6: image = static_cast<TPLPalette*>(CUICfManager::getArcResourceAccessor()->GetResource(nw4r::lyt::ArcResourceAccessor::RES_TYPE_TEXTURE,
                    "mf71_btl81_pc06.tpl", 0)); break;
                case 7: image = static_cast<TPLPalette*>(CUICfManager::getArcResourceAccessor()->GetResource(nw4r::lyt::ArcResourceAccessor::RES_TYPE_TEXTURE,
                    "mf71_btl81_pc07.tpl", 0)); break;
                case 8: image = static_cast<TPLPalette*>(CUICfManager::getArcResourceAccessor()->GetResource(nw4r::lyt::ArcResourceAccessor::RES_TYPE_TEXTURE,
                    "mf71_btl81_pc08.tpl", 0)); break;
                case 9: image = static_cast<TPLPalette*>(CUICfManager::getArcResourceAccessor()->GetResource(nw4r::lyt::ArcResourceAccessor::RES_TYPE_TEXTURE,
                    "mf71_btl81_pc09.tpl", 0)); break;
                case 10: image = static_cast<TPLPalette*>(CUICfManager::getArcResourceAccessor()->GetResource(nw4r::lyt::ArcResourceAccessor::RES_TYPE_TEXTURE,
                    "mf71_btl81_pc10.tpl", 0)); break;
                case 11: image = static_cast<TPLPalette*>(CUICfManager::getArcResourceAccessor()->GetResource(nw4r::lyt::ArcResourceAccessor::RES_TYPE_TEXTURE,
                    "mf71_btl81_pc11.tpl", 0)); break;
                }
            }
        }
        {
            nw4r::lyt::Pane* pane = entry.mLayout->GetRootPane()->FindPaneByName("pic_targeticon", true);
            menuVisionSetVisible(pane, false);
            if (image != 0) {
                PaneSetTexPaletteByName(entry.mLayout, "pic_targeticon", image);
                menuVisionSetVisible(pane, true);
            }
        }
        menuVisionBegin(entry);
    }

    if (flags & 8) {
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

        if (battle->mFlags & 0x20000) {
            entry.mLayout->GetRootPane()->FindPaneByName("pic_infinity", true)->SetVisible(true);
        } else {
            entry.mLayout->GetRootPane()->FindPaneByName("txt_damage_g", true)->SetVisible(true);
            if ((battle->mMove.mFlags[0].flags & 1) || (battle->mMove.mFlags[1].flags & 0x100) || battle->getVisionDamage() > 0) {
                setLayoutTextBoxNumber(
                    entry.mLayout, "txt_damage_g", battle->getVisionDamage());
                entry.mLayout->GetRootPane()->FindPaneByName("txt_damage_g", true)->SetScale(nw4r::math::VEC2(0.63f, 0.63f));
            } else {
                char* text = BdatTouchStringCell("MNU_battle", "name", 11);
                LayoutSetTextBoxFmtValue(entry.mLayout, "txt_damage_g", text, 0);
                entry.mLayout->GetRootPane()->FindPaneByName("txt_damage_g", true)->SetScale(nw4r::math::VEC2(1.0f, 1.0f));
            }

            GXColorS10 first = visionTevColorDefaultFirst;
            GXColorS10 second = visionTevColorDefaultSecond;
            u32 color1 = visionPaneColorNeutralFirst;
            u32 color2 = visionPaneColorNeutralSecond;
            cf::CfObjectActor* actor = menuVisionActor(findObjectById(battle->mActorId));
            if (actor == 0) {
                return;
            }
            cf::CAttackParam* info = menuVisionActorInfo(actor);
            if (info == 0) {
                return;
            }
            switch ((int)info->mArtsType) {
            case MENU_VISION_MODE42_1:
                menuVisionCopyQuad(first, visionTevColorMode42OneFirst);
                menuVisionCopyQuad(second, visionTevColorMode42OneSecond);
                color1 = visionPaneColorMode42OneFirst;
                color2 = visionPaneColorMode42OneSecond;
                break;
            case MENU_VISION_MODE42_10:
                menuVisionCopyQuad(first, visionTevColorMode42TenFirst);
                menuVisionCopyQuad(second, visionTevColorMode42TenSecond);
                color1 = visionPaneColorMode42TenAltFirst;
                color2 = visionPaneColorMode42TenAltSecond;
                break;
            default:
                switch ((int)info->mAtkType) {
                case MENU_VISION_MODE3C_1:
                    menuVisionCopyQuad(first, visionTevColorMode3C1First);
                    menuVisionCopyQuad(second, visionTevColorMode3C1Second);
                    color1 = visionPaneColorMode3COneFirst;
                    color2 = visionPaneColorMode3COneSecond;
                    break;
                case MENU_VISION_MODE3C_2:
                    menuVisionCopyQuad(first, visionTevColorMode3C23First);
                    menuVisionCopyQuad(second, visionTevColorMode3C23Second);
                    color1 = visionPaneColorMode42TenFirst;
                    color2 = visionPaneColorMode42TenSecond;
                    break;
                }
                break;
            }
            PaneSetColorFieldPair(entry.mLayout, "txt_damage_g", color1, color2);
            PaneMatSetTevColorsByName(entry.mLayout, "txt_damage_g", (const GXColorS10*)&first, (const GXColorS10*)&second);

            u32 buffIds[2] = {battle->mStatusIds[0], battle->mStatusIds[1]};
            if (buffIds[0] == buffIds[1]) {
                buffIds[1] = 0;
            }
            u8 ids[4] = {0x0F, 0x09, 0x10, 0x12};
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
                                images[i], 0));
                            if (image != 0) {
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
                                images[i], 0));
                            if (image != 0) {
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
                if (target != 0 && (battle->mFlags & 0x400)) {
                    entry.mLayout->GetRootPane()->FindPaneByName("pic_pic_death", true)->SetVisible(true);
                }
            }
        }
        menuVisionBegin(entry);
    }

    if (flags & 0x10) {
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
        menuVisionBeginSilent(entry);

        CMenuVisionEntry& barEntry = menu->mEntries[4];
        nw4r::lyt::Pane* bar = barEntry.mLayout->GetRootPane()->FindPaneByName("pic_bar", true);
        nw4r::lyt::Size size = bar->GetSize();
        size.width = 298.0f * battle->getRatio();
        bar = barEntry.mLayout->GetRootPane()->FindPaneByName("pic_bar", true);
        bar->SetSize(size);
        menuVisionBegin(barEntry);
    }
}

// Takes away the shown pictures, or only picture sel when it is not 0.
void CMenuVision::resetSlots(int sel) {
    if (CMenuVision::sInstance == 0) {
        return;
    }
    if (cf::CBattleManager::getInstance()->CBattleMan_FetchVisionObj() == 0) {
        return;
    }

    for (u8 i = 0; i < 6; i++) {
        CMenuVisionEntry& e = CMenuVision::sInstance->mEntries[i];
        if (e.mState == 0) {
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
        e.mState = 4;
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
        entry->mState = 0;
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
    nw4r::lyt::Pane* pane;
    pane = root->FindPaneByName("nul_enemmy", true);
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
