
#include "kyoshin/cf/CfBdat.hpp"
#include "kyoshin/cf/object/CfObject.hpp"
#include "kyoshin/menu/CMenuBattleDamage.hpp"
#include "kyoshin/cf/object/CActorParam.hpp"

#include "monolib/device/CDeviceVI.hpp"
#include "monolib/util/MemManager.hpp"
#include "monolib/work/CProcess.hpp"
#include "monolib/work/CWorkThreadSystem.hpp"

#include "kyoshin/CTaskGame.hpp"
#include "monolib/device/CDeviceVI.hpp"
#include "monolib/util/MemManager.hpp"
#include "monolib/work/CProcess.hpp"
#include "monolib/work/CWorkThreadSystem.hpp"

#include <nw4r/lyt.h>
#include <nw4r/math.h>
#include <revolution/GX.h>
#include <stdio.h>
#include <string.h>

#include "monolib/util/FixStr.hpp"
#include "kyoshin/code_80135FDC_Lyt.hpp"
#include "kyoshin/CUICfManager.hpp"

CMenuBattleDamage* spBattleDamageMenu;

CMenuBattleDamage::CMenuBattleDamage(CScn* scene) : mScn(scene) {
    mDamageType = cf::DAMAGE_TYPE_HIT;
    mDamageDir = 0;
    mActiveCount = 0;
    mAsteriskNum = 0;
    mShowEfctPic = 0;
    mSelectAnim2Flag = 0;
    for (u8 i = 0; i < 0x20; i++) {
        mEntries[i] = CMenuBattleDamageEntry();
    }
}

CMenuBattleDamage::~CMenuBattleDamage() {}

void CMenuBattleDamage::Init() {
    mtl::ALLOC_HANDLE handle = mtl::MemManager::getHandleMEM2();
    mMemRegion.createRegion(handle, 0x53000, "CMenuBattleDamage", 0);
    CLayoutRegionScope scoped(&mMemRegion);

    for (u8 i = 0; i < 0x20; i++) {
        CMenuBattleDamageEntry& e = mEntries[i];

        nw4r::lyt::ArcResourceAccessor* acc = CUICfManager::getArcResourceAccessor();
        buildLayout(&e.mDamageLayout, acc, "mf71_battle15_damege.brlyt");
        acc = CUICfManager::getArcResourceAccessor();
        bindLayoutAnimTransform(e.mDamageLayout, &e.mAnimDot, acc, "mf71_battle15_damege_dot.brlan");
        acc = CUICfManager::getArcResourceAccessor();
        bindLayoutAnimTransform(e.mDamageLayout, &e.mAnimDef, acc, "mf71_battle15_damege_def.brlan");
        acc = CUICfManager::getArcResourceAccessor();
        bindLayoutAnimTransform(e.mDamageLayout, &e.mAnimCritical, acc, "mf71_battle15_damege_cri.brlan");

        {
            nw4r::lyt::Pane* root = e.mDamageLayout->GetRootPane();
            nw4r::ut::PackedFont* font = CUICfManager::getBattleFont01();
            ApplyFontToTxtPanes(root, font);
        }
        e.mDamageLayout->UnbindAllAnimation();

        acc = CUICfManager::getArcResourceAccessor();
        buildLayout(&e.mBuffLayout, acc, "mf71_battle16_buf.brlyt");
        acc = CUICfManager::getArcResourceAccessor();
        bindLayoutAnimTransform(e.mBuffLayout, &e.mBuffAnimIn, acc, "mf71_battle16_buf_status_in.brlan");

        {
            nw4r::lyt::Pane* root = e.mBuffLayout->GetRootPane();
            IDeviceFontInfo* fontObj =
                CDeviceFont::getFontInfo(1);
            ApplyFontToTxtPanes(root, fontObj->getFont());
        }

        e.mBuffLayout->SetAnimationEnable(e.mBuffAnimIn, true);
        e.mBuffAnimIn->SetFrame(0.0f);
        e.mBuffLayout->Animate(0);
    }

    mScn->addRenderCB(this, 0x9, 0x0);
    mMemRegion.validateHeap();
}

void CMenuBattleDamage::Term() {
    CDeviceVI::waitForDrawDone();
    mScn->removeRenderCB(this);
    for (u8 i = 0; i < 0x20; i++) {
        if (mEntries[i].mDamageLayout != nullptr) {
            delete mEntries[i].mDamageLayout;
            mEntries[i].mDamageLayout = nullptr;
        }
        if (mEntries[i].mBuffLayout != nullptr) {
            delete mEntries[i].mBuffLayout;
            mEntries[i].mBuffLayout = nullptr;
        }
    }
    mMemRegion.deleteRegion();
    spBattleDamageMenu = nullptr;
}

// Moves every number with its actor on the screen and advances its animation.
void CMenuBattleDamage::Move() {
    if (CTaskGame::getInstance()->isExiting() ||
        (gmPauseFlags & PAUSE_FLAG_EXITING))
        return;
    if (!isMenuEnabled()) return;
    if (mActiveCount == 0) return;

    for (u8 i = 0; i < 0x20; i++) {
        CMenuBattleDamageEntry& e = mEntries[i];
        if (e.mActive == 0) {
            continue;
        }

        ml::CVec3 screen(e.mScreenX, e.mScreenY, 0.0f);
        cf::CfObject* actor = findObjectById(e.mActorId);
        if (actor != nullptr) {
            const ml::CMat34* bone = actor->getEffectPointMatrix(0xfa);
            ml::CVec3 world = bone != nullptr ? bone->getTranslation() : *actor->getPosVector();
            if (bone == nullptr) {
                world.y += 1.0f;
            }
            CScnItemCamera* camera = mScn->findCamera(-1);
            CamMan_ProjectToScreen(&screen, camera, world);
            screen.x -= 320.0f;
            screen.y -= 224.0f;
            screen.y *= -1.0f;
            screen.z = 0.0f;
            switch (e.mDirection) {
            case 1:
                screen.x -= 25.0f;
                break;
            case 2:
                screen.x += 25.0f;
                break;
            }
            e.mScreenX = screen.x;
            // Only the horizontal position follows the actor.
            screen.y = e.mScreenY;
        }

        nw4r::lyt::AnimTransform* anim;
        nw4r::lyt::Layout* layout;
        if (e.mUseBigLayout != 0) {
            layout = e.mDamageLayout;
            anim = e.mSelectedAnim;
        } else {
            layout = e.mBuffLayout;
            anim = e.mBuffAnimIn;
        }

        layout->GetRootPane()->SetTranslate(*static_cast<nw4r::math::VEC3*>(screen));

        if (e.mLifetime >= 0.0f) {
            // Count down the popup lifetime.
            e.mLifetime -= 1.0f;
        } else {
            // The time is up: the slot is free once the animation ends.
            layout->GetRootPane()->SetVisible(true);
            if (advanceAnimTransform(anim, 1.0f) != 0) {
                e.mActive = 0;
                mActiveCount -= 1;
            }
        }
        layout->Animate(0);
    }

    if (mCloseRequest != 0) {
        mRemoveRequest = 1;
    }
}

void CMenuBattleDamage::cbRenderBefore(CScn*) {
    if (CTaskGame::getInstance()->isExiting() ||
        (gmPauseFlags & PAUSE_FLAG_EXITING))
        return;
    if (!isMenuEnabled()) return;
    if (mActiveCount == 0) return;

    GXSetZMode(GX_FALSE, GX_NEVER, GX_FALSE);
    nw4r::lyt::DrawInfo drawInfo;
    SetWideLocAdjust(&drawInfo);

    // Lowest mZOrder first, the unused entries last.
    u8 order[0x20];
    for (u8 i = 0; i < 0x20; i++) {
        order[i] = i;
    }
    for (u8 i = 0; i < 0x1f; i++) {
        bool swapped = false;
        for (u8 j = 0; j < 0x1f - i; j++) {
            CMenuBattleDamageEntry& entry = mEntries[order[j]];
            CMenuBattleDamageEntry& next = mEntries[order[j + 1]];
            if (entry.mActive && next.mActive) {
                if (entry.mZOrder > next.mZOrder) {
                    order[j] ^= order[j + 1];
                    order[j + 1] ^= order[j];
                    order[j] ^= order[j + 1];
                    swapped = true;
                }
            } else if (!entry.mActive && next.mActive) {
                order[j] ^= order[j + 1];
                order[j + 1] ^= order[j];
                order[j] ^= order[j + 1];
                swapped = true;
            }
        }
        if (!swapped) {
            break;
        }
    }

    for (u8 i = 0; i < 0x20; i++) {
        CMenuBattleDamageEntry& e = mEntries[order[i]];
        if (e.mActive == 0) {
            break;
        }
        nw4r::lyt::Layout* layout =
            (e.mUseBigLayout != 0) ? e.mDamageLayout : e.mBuffLayout;
        drawLayout(layout, &drawInfo, 0, 1);
    }
}

CMenuBattleDamage* CMenuBattleDamage::create(CProcess* parent, CScn* scene) {
    if (spBattleDamageMenu != nullptr) {
        return nullptr;
    }
    CMenuBattleDamage* obj = new (CWorkThreadSystem::getWorkMem()) CMenuBattleDamage(scene);
    spBattleDamageMenu = obj;
    obj->Regist(parent, false);
    return spBattleDamageMenu;
}

void CMenuBattleDamage::notifyDamage(int actorId, int value) {
    if (spBattleDamageMenu) {
        spBattleDamageMenu->spawnPopup(actorId, value, 0);
    }
}
void CMenuBattleDamage::setDamageType(u8 val) { CMenuBattleDamage* g = spBattleDamageMenu; if (g) g->mDamageType = val; }
void CMenuBattleDamage::setDamageDir(u8 val) { CMenuBattleDamage* g = spBattleDamageMenu; if (g) g->mDamageDir = val; }
void CMenuBattleDamage::filterNotifyDamage(int actorId, int value, u32 flags) {
    if (spBattleDamageMenu == nullptr) {
        return;
    }
    if (!isBattleTelopShown()) {
        return;
    }
    if (flags == 0) {
        return;
    }
    if (flags & LABEL_SKILL) {
        char* s = BdatGetPtrDirect(::cf::CfBdat::spBtlPssListFileData,
                                "name", value);
        if (strcmp(s, "") == 0) {
            return;
        }
    } else if ((flags & LABEL_BUFF) != 0 || (flags & LABEL_DEBUFF) != 0 ||
               (flags & LABEL_SPIKE) != 0 || (flags & LABEL_GEM) != 0) {
        const char* s = getTelopString(value);
        if (strcmp(s, "") == 0) {
            return;
        }
    }
    spBattleDamageMenu->spawnPopup(actorId, value, flags);
}

void CMenuBattleDamage::setAsteriskNum(u8 val) { CMenuBattleDamage* g = spBattleDamageMenu; if (g) g->mAsteriskNum = val; }
void CMenuBattleDamage::setShowEfctPic(u8 val) { CMenuBattleDamage* g = spBattleDamageMenu; if (g) g->mShowEfctPic = val; }
void CMenuBattleDamage::setSelectAnim2Flag(u8 val) { CMenuBattleDamage* g = spBattleDamageMenu; if (g) g->mSelectAnim2Flag = val; }

// Shows a number, or a label when flags is set, over an actor. Several for one actor start staggered.
void CMenuBattleDamage::spawnPopup(int actorId, int value, u32 flags) {
    s8 found = -1;
    for (u8 i = 0; i < 0x20; i++) {
        if (mEntries[i].mActive == 0) {
            found = (s8)i;
            break;
        }
    }
    if (found < 0) {
        return;
    }

    // The popups this actor already has, and the highest z order.
    int aliveCount = 0;
    int maxZ = 0;
    for (u8 i = 0; i < 0x20; i++) {
        CMenuBattleDamageEntry& o = mEntries[i];
        if (o.mActive != 0) {
            cf::CfObject* a = findObjectById(o.mActorId);
            if (a != nullptr && (a->mKindFlags & cf::CfObject::KIND_PC)) {
                aliveCount++;
            }
            if (o.mZOrder > maxZ) {
                maxZ = o.mZOrder;
            }
        }
    }

    CMenuBattleDamageEntry& e = mEntries[found];
    e.mActive = 1;
    e.mDamageValue = value;
    e.mActorId = actorId;
    e.mDirection = mDamageDir;
    e.mZOrder = maxZ + 1;

    ml::CVec3 screen(0.0f, 0.0f, 0.0f);
    bool fromParty = false;
    cf::CfObject* actor = findObjectById(e.mActorId);
    if (actor != nullptr) {
        const ml::CMat34* bone = actor->getEffectPointMatrix(0xfa);
        ml::CVec3 world = bone != nullptr ? bone->getTranslation() : *actor->getPosVector();
        if (bone == nullptr) {
            world.y += 1.0f;
        }
        CScnItemCamera* camera = mScn->findCamera(-1);
        CamMan_ProjectToScreen(&screen, camera, world);
        screen.x -= 320.0f;
        screen.y -= 224.0f;
        screen.y *= -1.0f;
        screen.z = 0.0f;
        // Actors with bit 1 spread their popups left and right by the number already shown.
        fromParty = (actor->mKindFlags & cf::CfObject::KIND_PC) != 0;
        if (fromParty) {
            switch (aliveCount % 3) {
            case 0:
                e.mDirection = 0;
                break;
            case 1:
                e.mDirection = 1;
                break;
            case 2:
                e.mDirection = 2;
                break;
            }
        }
        switch (e.mDirection) {
        case 1:
            screen.x -= 25.0f;
            break;
        case 2:
            screen.x += 25.0f;
            break;
        }
    }

    e.mScreenX = screen.x;
    e.mScreenY = screen.y;

    if (flags == 0) {
        nw4r::lyt::Pane* pane = e.mDamageLayout->GetRootPane();
        pane->SetTranslate(*static_cast<nw4r::math::VEC3*>(screen));

        char buf8[0x8];
        switch (mAsteriskNum) {
        case 0:
            sprintf(buf8, "");
            break;
        case 1:
            sprintf(buf8, "*");
            break;
        case 2:
            sprintf(buf8, "**");
            break;
        }

        ml::FixStr<32> buf; // 0x34
        switch (mDamageType) {
        case cf::DAMAGE_TYPE_HIT:
            buf.format("%s%d", buf8, e.mDamageValue);
            break;
        case cf::DAMAGE_TYPE_DOT:
            buf.format("%s%d", buf8, e.mDamageValue);
            break;
        case cf::DAMAGE_TYPE_SPIKE:
            buf.format("%s%d", buf8, e.mDamageValue);
            break;
        case cf::DAMAGE_TYPE_RECOVERY:
            buf.format("%s%d", buf8, e.mDamageValue);
            break;
        case cf::DAMAGE_TYPE_4:
            buf.format("%s",
                       BdatTouchStringCell("MNU_battle", "name", 0xb));
            break;
        case cf::DAMAGE_TYPE_5:
            buf.format("%s%d %s", buf8, e.mDamageValue,
                       BdatTouchStringCell("MNU_battle", "name", 0xc));
            break;
        case cf::DAMAGE_TYPE_6:
            buf.format("%s%d %s", buf8, e.mDamageValue,
                       BdatTouchStringCell("MNU_battle", "name", 0xe));
            break;
        case cf::DAMAGE_TYPE_7:
            buf.format("%s%d %s", buf8, e.mDamageValue,
                       BdatTouchStringCell("MNU_battle", "name", 0xd));
            break;
        case cf::DAMAGE_TYPE_8:
            buf.format("%s",
                       BdatTouchStringCell("MNU_battle", "name", 0xe));
            break;
        case cf::DAMAGE_TYPE_9:
            buf.format("%s",
                       BdatTouchStringCell("MNU_battle", "name", 0xd));
            break;
        case cf::DAMAGE_TYPE_ADD:
            buf.format("%s%d", buf8, e.mDamageValue);
            break;
        }

        // Hide every damage-type pane, then reveal the one selected below.
        e.mDamageLayout->GetRootPane()->FindPaneByName("txt_damage",
                                                  true)
            ->SetVisible(false);
        e.mDamageLayout->GetRootPane()->FindPaneByName("txt_hit",
                                                  true)
            ->SetVisible(false);
        e.mDamageLayout->GetRootPane()->FindPaneByName("txt_recovery",
                                                  true)
            ->SetVisible(false);
        e.mDamageLayout->GetRootPane()->FindPaneByName("txt_add",
                                                  true)
            ->SetVisible(false);
        e.mDamageLayout->GetRootPane()->FindPaneByName("txt_dot",
                                                  true)
            ->SetVisible(false);
        e.mDamageLayout->GetRootPane()->FindPaneByName("txt_spike",
                                                  true)
            ->SetVisible(false);
        e.mDamageLayout->GetRootPane()->FindPaneByName("pic_efct",
                                                  true)
            ->SetVisible(false);

        const char* animName = "txt_hit";
        if (mDamageType == cf::DAMAGE_TYPE_RECOVERY) {
            animName = "txt_recovery";
        } else if (mDamageType == cf::DAMAGE_TYPE_DOT) {
            animName = "txt_dot";
        } else if (mDamageType == cf::DAMAGE_TYPE_SPIKE) {
            animName = "txt_spike";
        } else if (mDamageType == cf::DAMAGE_TYPE_ADD) {
            animName = "txt_add";
        } else {
            animName = "txt_hit";
            if (fromParty) {
                animName = "txt_damage";
            }
        }
        e.mDamageLayout->GetRootPane()
            ->FindPaneByName(animName, true)
            ->SetVisible(true);
        LayoutSetTextBoxFmtValue(e.mDamageLayout, animName, buf.c_str(), nullptr);

        if (mShowEfctPic != 0) {
            e.mDamageLayout->GetRootPane()
                ->FindPaneByName("pic_efct", true)
                ->SetVisible(true);
        }

        // Select the damage anim: mAnimDef by default, mAnimDot for the plain
        // numeric types, mAnimCritical when the extra style flag is set.
        e.mUseBigLayout = 1;
        e.mSelectedAnim = e.mAnimDef;
        if (mDamageType == cf::DAMAGE_TYPE_SPIKE ||
            mDamageType == cf::DAMAGE_TYPE_DOT ||
            mDamageType == cf::DAMAGE_TYPE_ADD) {
            e.mSelectedAnim = e.mAnimDot;
        }
        if (mSelectAnim2Flag != 0) {
            e.mSelectedAnim = e.mAnimCritical;
        }
        e.mDamageLayout->UnbindAllAnimation();
        e.mDamageLayout->BindAnimation(e.mSelectedAnim);
        e.mDamageLayout->SetAnimationEnable(e.mSelectedAnim, true);
        e.mSelectedAnim->SetFrame(0.0f);
        e.mDamageLayout->Animate(0);

        e.mLifetime = 0.0f;
        for (s8 j = found - 1; j >= 0; j--) {
            CMenuBattleDamageEntry& p = mEntries[j];
            if (p.mActive == 0) {
                continue;
            }
            if (p.mUseBigLayout == 0) {
                continue;
            }
            if (p.mActorId != e.mActorId) {
                continue;
            }
            // Wait until the previous popup of this actor is half way through its animation.
            f32 frame = p.mSelectedAnim->GetFrame();
            f32 halfTime = p.mSelectedAnim->GetFrameSize() - 1.0f;
            halfTime *= 0.5f;
            e.mLifetime = p.mLifetime + (halfTime - frame);
            if (e.mLifetime < 0.0f) {
                e.mLifetime = 0.0f;
            }
            e.mDamageLayout->GetRootPane()->SetVisible(false);
            break;
        }
    } else {
        nw4r::lyt::Pane* pane = e.mBuffLayout->GetRootPane();
        pane->SetTranslate(*static_cast<nw4r::math::VEC3*>(screen));

        // Pick the label text for the small layout by flag bits.
        const char* text = getTelopString(value);
        if (flags & LABEL_GEM) {
            text = BdatGetPtrDirect(
                ::cf::CfBdat::spBtlBuffListFileData,
                "name", value);
        } else if (flags & LABEL_SKILL) {
            text = BdatGetPtrDirect(
                ::cf::CfBdat::spBtlPssListFileData,
                "name", value);
        } else if (flags & LABEL_MESSAGE) {
            switch (value) {
            case 1:
                text = getErrMesText12();
                break;
            case 2:
                text = getErrMesText13();
                break;
            case 3:
                text = getErrMesText14();
                break;
            }
        }

        e.mBuffLayout->GetRootPane()->FindPaneByName("nul_g",
                                                  true)
            ->SetVisible(false);
        e.mBuffLayout->GetRootPane()->FindPaneByName("nul_b",
                                                  true)
            ->SetVisible(false);
        if (flags & (LABEL_DEBUFF | LABEL_SPIKE)) {
            e.mBuffLayout->GetRootPane()
                ->FindPaneByName("nul_b", true)
                ->SetVisible(true);
            LayoutSetTextBoxFmtValue(e.mBuffLayout, "txt_status_b00", text, nullptr);
        } else {
            e.mBuffLayout->GetRootPane()
                ->FindPaneByName("nul_g", true)
                ->SetVisible(true);
            LayoutSetTextBoxFmtValue(e.mBuffLayout, "txt_status_g00", text, nullptr);
        }

        // Bind a "timg" resource to the small layout (name depends on the
        // flag bits), then set the fixed label string if one was found.
        TPLPalette* res = static_cast<TPLPalette*>(CUICfManager::getArcResourceAccessor()->GetResource(
            nw4r::lyt::ArcResourceAccessor::RES_TYPE_TEXTURE, "mf71_btl16_bufmk02.tpl", nullptr));
        if (flags & LABEL_GEM) {
            res = static_cast<TPLPalette*>(CUICfManager::getArcResourceAccessor()->GetResource(
                nw4r::lyt::ArcResourceAccessor::RES_TYPE_TEXTURE, "mf71_btl16_bufmk01.tpl", nullptr));
        } else if (flags & LABEL_SKILL) {
            res = static_cast<TPLPalette*>(CUICfManager::getArcResourceAccessor()->GetResource(
                nw4r::lyt::ArcResourceAccessor::RES_TYPE_TEXTURE, "mf71_btl16_bufmk00.tpl", nullptr));
        } else if (flags & LABEL_MESSAGE) {
            res = static_cast<TPLPalette*>(CUICfManager::getArcResourceAccessor()->GetResource(
                nw4r::lyt::ArcResourceAccessor::RES_TYPE_TEXTURE, "mf00_com00_dmy.tpl", nullptr));
        } else if (flags & LABEL_SPIKE) {
            res = static_cast<TPLPalette*>(CUICfManager::getArcResourceAccessor()->GetResource(
                nw4r::lyt::ArcResourceAccessor::RES_TYPE_TEXTURE, "mf00_com00_dmy.tpl", nullptr));
        }
        if (res != nullptr) {
            PaneSetTexPaletteByName(e.mBuffLayout, "pic_ic", res);
        }

        e.mUseBigLayout = 0;
        e.mBuffAnimIn->SetFrame(0.0f);
        e.mBuffLayout->Animate(0);

        e.mLifetime = 0.0f;
        for (s8 j = found - 1; j >= 0; j--) {
            CMenuBattleDamageEntry& p = mEntries[j];
            if (p.mActive == 0) {
                continue;
            }
            if (p.mUseBigLayout != 0) {
                continue;
            }
            if (p.mActorId != e.mActorId) {
                continue;
            }
            f32 frame = p.mBuffAnimIn->GetFrame();
            f32 halfTime = p.mBuffAnimIn->GetFrameSize() - 1.0f;
            halfTime *= 0.5f;
            e.mLifetime = p.mLifetime + (halfTime - frame);
            if (e.mLifetime < 0.0f) {
                e.mLifetime = 0.0f;
            }
            e.mBuffLayout->GetRootPane()->SetVisible(false);
            break;
        }
    }

    mActiveCount += 1;
}
