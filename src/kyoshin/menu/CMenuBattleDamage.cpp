#define CTTASK_INLINE_DTOR
#define IWORK_EVENT_INLINE_DTOR

// Auto-scaffolded catalog TU for kyoshin/menu/CMenuBattleDamage
// Replace stubs with high-level C/C++ during decomp.

#include "kyoshin/cf/CfBdat.hpp"
#include "kyoshin/menu/CMenuBattleDamage.hpp"

#include "monolib/device/CDeviceVI.hpp"
#include "monolib/util/MemManager.hpp"
#include "monolib/work/CProcess.hpp"
#include "monolib/work/CWorkThreadSystem.hpp"

#include <nw4r/lyt.h>
#include <nw4r/math.h>

#include "kyoshin/menu/CMenuBattleDamage.hpp"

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


// Defined below in this TU (damage-slot enqueue; also called by BtlDmg_NotifyDamage).
// (memberized: BtlDmg_SpawnPopup -> CMenuBattleDamage::BtlDmg_SpawnPopup; declaration moved into class CMenuBattleDamage)
//

CMenuBattleDamage::CMenuBattleDamage(CScn* scene) : mScn(scene) {
    mDamageType = CMenuBattleDamage::BATTLE_DAMAGE_TYPE_HIT;
    mDamageDir = 0;
    mActiveCount = 0;
    mByte777 = 0;
    mByte778 = 0;
    mSelectAnim2Flag = 0;
    for (u8 i = 0; i < 0x20; i++) {
        mEntries[i] = CMenuBattleDamageEntry();
    }
}

CMenuBattleDamage::~CMenuBattleDamage() {}

void CMenuBattleDamage::Init() {
    mtl::ALLOC_HANDLE handle = mtl::MemManager::getHandleMEM2();
    mMemRegion.createRegion(handle, 0x53000, lbl_eu_804FD524, 0);
    Class_8045F858 scoped(&mMemRegion);

    for (u8 i = 0; i < 0x20; i++) {
        CMenuBattleDamageEntry& e = mEntries[i];
        nw4r::lyt::ArcResourceAccessor* acc;

        acc = CUICfManager_getArcResourceAccessor();
        buildLayout(&e.mLayout0, acc, lbl_eu_804FD524 + 0x12);
        acc = CUICfManager_getArcResourceAccessor();
        bindLayoutAnimTransform(e.mLayout0, &e.mAnim0, acc, lbl_eu_804FD524 + 0x2d);
        acc = CUICfManager_getArcResourceAccessor();
        bindLayoutAnimTransform(e.mLayout0, &e.mAnim1, acc, lbl_eu_804FD524 + 0x4c);
        acc = CUICfManager_getArcResourceAccessor();
        bindLayoutAnimTransform(e.mLayout0, &e.mAnim2, acc, lbl_eu_804FD524 + 0x6b);

        {
            nw4r::lyt::Pane* root = e.mLayout0->GetRootPane();
            u32 font = (u32)getPackedFont();
            ApplyFontToTxtPanes(root, (const nw4r::ut::Font*)font);
        }
        e.mLayout0->UnbindAllAnimation();

        acc = CUICfManager_getArcResourceAccessor();
        buildLayout(&e.mLayout1, acc, lbl_eu_804FD524 + 0x8a);
        acc = CUICfManager_getArcResourceAccessor();
        bindLayoutAnimTransform(e.mLayout1, &e.mAnim3, acc, lbl_eu_804FD524 + 0xa2);

        {
            nw4r::lyt::Pane* root = e.mLayout1->GetRootPane();
            CMenuBattleDamageFontView* fontObj =
                static_cast<CMenuBattleDamageFontView*>(
                    CDeviceFont::getFontInfo(
                        1, e.mLayout1));
            ApplyFontToTxtPanes(root, (const nw4r::ut::Font*)fontObj->sf7());
        }

        e.mLayout1->SetAnimationEnable(e.mAnim3, true);
        e.mAnim3->SetFrame(lbl_eu_80666F68);
        e.mLayout1->Animate(0);
    }

    mScn->addRenderCB(this, 0x9, 0x0);
    mMemRegion.validateHeap();
}

// Tear down the battle-damage singleton: detach the render callback, destroy
// both per-entry layouts (32 entries), release the scratch region and clear
// the singleton pointer.
void CMenuBattleDamage::Term() {
    CDeviceVI::waitForDrawDone();
    mScn->removeRenderCB(this);
    for (u8 i = 0; i < 0x20; i++) {
        if (mEntries[i].mLayout0 != NULL) {
            delete mEntries[i].mLayout0;
            mEntries[i].mLayout0 = NULL;
        }
        if (mEntries[i].mLayout1 != NULL) {
            delete mEntries[i].mLayout1;
            mEntries[i].mLayout1 = NULL;
        }
    }
    mMemRegion.deleteRegion();
    spBattleDamageMenu = NULL;
}

// Per-frame damage-popup update: for each active entry, project the actor's
// position to screen space, move the popup and advance/expire its animation.
void CMenuBattleDamage::Move() {
    // Retail gate: `bne done` (guard 1) then the branch-over-branch
    // `beq body; b done` (guard 2) - reproduced by the ||-chain early return
    // (same shape as the matched CMenuLvUp::Move).
    if (CTaskGame::getInstance()->isFlag01Set() ||
        (gmPauseFlags & 0x200000))
        return;
    if (!IsMenuState621F0()) return;
    if (mActiveCount == 0) return;

    // Constant pool values cached in callee-saved FPRs (retail f29..f31,
    // f26..f28 load order).
    const f32 xoff = 320.0f;
    const f32 one = 1.0f;
    const f32 zero = lbl_eu_80666F68;
    const f32 dirmod = 25.0f;
    const f32 yscale = -1.0f;
    const f32 yoff = 224.0f;

    for (u8 i = 0; i < 0x20; i++) {
        CMenuBattleDamageEntry& e = mEntries[i];
        if (e.mActive == 0) {
            continue;
        }

        // MWCC allocates locals in reverse declaration order to ascending
        // slots: screen +0x20, world +0x14, tmp +0x08.
        nw4r::math::VEC3 screen; // 0x20
        nw4r::math::VEC3 world;  // 0x14
        nw4r::math::VEC3 tmp;    // 0x08 (vfn12C strided components)
        screen.y = e.mScreenY;
        screen.x = e.mScreenX;
        screen.z = zero;

        CMenuBattleDamageActor* actor = static_cast<CMenuBattleDamageActor*>(findObjectById((int)e.mActorId));
        if (actor != 0) {
            const nw4r::math::VEC3* src;
            CMenuBattleDamageObjPos* obj = actor->vfn12C(0xfa);
            if (obj != 0) {
                // Load the strided components in retail's z,y,x order.
                tmp.x = obj->mPosX;
                tmp.y = obj->mPosY;
                tmp.z = obj->mPosZ;
                src = &tmp;
            } else {
                src = actor->vfnAC();
            }
            world.x = src->x;
            world.y = src->y;
            world.z = src->z;
            if (obj == 0) {
                world.y += one;
            }

            CMenuBattleDamagePose* pose = (CMenuBattleDamagePose*)mScn->findCamera(-1);
            CamMan_ProjectToScreen(&screen, pose, &world);

            screen.z = zero;
            screen.y = (screen.y - yoff) * yscale;
            screen.x = screen.x - xoff;

            if (e.mDirection == 1) {
                screen.x -= dirmod;
            } else if (e.mDirection == 2) {
                screen.x += dirmod;
            }
            e.mScreenX = screen.x;
            // Retail quirk: the y used for the pane translate is re-read
            // from the entry, discarding the projected value.
            screen.y = e.mScreenY;
        }

        nw4r::lyt::AnimTransform* anim;
        nw4r::lyt::Layout* layout;
        if (e.mUseBigLayout != 0) {
            layout = e.mLayout0;
            anim = e.mSelectedAnim;
        } else {
            layout = e.mLayout1;
            anim = e.mAnim3;
        }

        layout->GetRootPane()->SetTranslate(screen);

        if (e.mLifetime >= zero) {
            // Count down the popup lifetime.
            e.mLifetime -= one;
        } else {
            // Lifetime expired: show the pane, and free the slot once the
            // anim finishes. Retail re-derives the root pane here.
            layout->GetRootPane()->SetVisible(true);
            if (advanceAnimTransform(anim, 1.0f) != 0) {
                e.mActive = 0;
                mActiveCount -= 1;
            }
        }
        layout->Animate(0);
    }

    if (unk55 != 0) {
        unk54 = 1;
    }
}

void CMenuBattleDamage::cbRenderBefore(CScn*) {
    CTaskGame::getInstance();
    // Retail: guard 1 folds to `bne done`; guard 2 (rlwinm. bit test) is the
    // branch-over-branch `beq body; b done` - reproduced by the &&-chain
    // gate (first condition folds, second becomes the gate).
    if (CTaskGame::isFlag01Set() == 0 &&
        (gmPauseFlags & 0x200000) == 0) {
        goto body;
    }
    goto done;
done:
    return;
body:
    if (!IsMenuState621F0()) {
        goto done;
    }
    if (mActiveCount == 0) {
        goto done;
    }

    GXSetZMode(GX_FALSE, GX_NEVER, GX_FALSE);
    nw4r::lyt::DrawInfo drawInfo;
    SetWideLocAdjust(&drawInfo);

    // Draw order: start with 0..31, then bubble-sort active entries to
    // the front (by ascending mZOrder), leaving inactive entries last.
    u8 order[0x20];
    for (u8 i = 0; i < 0x20; i++) {
        order[i] = i;
    }
    for (u8 i = 0; i < 0x1f; i++) {
        u8 swapped = 0;
        for (u8 j = 0; j < 0x1f - i; j++) {
            u8 a = order[j];
            u8 b = order[j + 1];
            CMenuBattleDamageEntry& ea = mEntries[a];
            CMenuBattleDamageEntry& eb = mEntries[b];
            if (ea.mActive != 0) {
                if (eb.mActive != 0) {
                    if (ea.mZOrder > eb.mZOrder) {
                        // u8 temp swap: MWCC emits the retail xor-swap form
                        u8 tmp = order[j];
                        order[j] = order[j + 1];
                        order[j + 1] = tmp;
                        swapped = 1;
                    }
                }
            } else if (eb.mActive != 0) {
                u8 tmp = order[j];
                order[j] = order[j + 1];
                order[j + 1] = tmp;
                swapped = 1;
            }
        }
        if (swapped == 0) {
            break;
        }
    }

    for (u8 i = 0; i < 0x20; i++) {
        CMenuBattleDamageEntry& e = mEntries[order[i]];
        if (e.mActive == 0) {
            break;
        }
        nw4r::lyt::Layout* layout =
            (e.mUseBigLayout != 0) ? e.mLayout0 : e.mLayout1;
        drawLayout(layout, &drawInfo, 0, 1);
    }
}

extern CMenuBattleDamage* spBattleDamageMenu;

void BtlDmg_SetByte777(u8 val) { CMenuBattleDamage* g = spBattleDamageMenu; if (g) g->mByte777 = val; }
void BtlDmg_SetByte778(u8 val) { CMenuBattleDamage* g = spBattleDamageMenu; if (g) g->mByte778 = val; }
void BtlDmg_SetField779(u8 val) { CMenuBattleDamage* g = spBattleDamageMenu; if (g) g->mSelectAnim2Flag = val; }

// Battle-damage singleton factory. Returns null when one already exists;
// otherwise allocates the 0x77c-byte object from the work-thread region,
// constructs it with the owning scene, registers it under `parent` and
// returns the singleton.
CMenuBattleDamage* BtlDmg_Create(CProcess* parent, CScn* scene) {
    if (spBattleDamageMenu != 0) {
        return 0;
    }
    CMenuBattleDamage* obj = new (CWorkThreadSystem::getWorkMem()) CMenuBattleDamage(scene);
    spBattleDamageMenu = obj;
    obj->Regist(parent, false);
    return spBattleDamageMenu;
}

extern "C" void BtlDmg_NotifyDamage(int actorId, int value) {
    CMenuBattleDamage* g = spBattleDamageMenu;
    if (g) {
        g->BtlDmg_SpawnPopup(actorId, value, 0);
    }
}
void BtlDmg_SetDamageType(u8 val) { CMenuBattleDamage* g = spBattleDamageMenu; if (g) g->mDamageType = val; }
void BtlDmg_SetDamageDir(u8 val) { CMenuBattleDamage* g = spBattleDamageMenu; if (g) g->mDamageDir = val; }
extern "C" void BtlDmg_FilterNotifyDamage(int actorId, int value, u32 flags) {
    if (spBattleDamageMenu == NULL) {
        return;
    }
    if (!GetSysStateFlag24()) {
        return;
    }
    if (flags == 0) {
        return;
    }
    if (flags & 0x8) {
        char* s = BdatGetPtrDirect(::cf::CfBdat::spBtlPssListFileData,
                                lbl_eu_804FD524 + 0xc4, value);
        if (strcmp(s, lbl_eu_804FD524 + 0xc9) == 0) {
            return;
        }
    } else if ((flags & 1) != 0 || (flags & 2) != 0 ||
               (flags & 0x20) != 0 || (flags & 4) != 0) {
        const char* s = getTelopString(value);
        if (strcmp(s, lbl_eu_804FD524 + 0xc9) == 0) {
            return;
        }
    }
    spBattleDamageMenu->BtlDmg_SpawnPopup(actorId, value, flags);
}



// Spawn a battle-damage popup. Finds a free slot (first 8 only), picks the
// next z-order, projects the actor's position to screen space, then builds
// either the big damage layout (flags == 0) or the small label layout
// (flags != 0), chaining the animation start frame to a previous entry of
// the same actor so popups don't overlap.
void CMenuBattleDamage::BtlDmg_SpawnPopup(int actorId, int value, u32 flags) {
    s8 found = -1;
    for (u8 i = 0; i < 8; i++) {
        if (this->mEntries[i].mActive == 0) {
            found = (s8)i;
            break;
        }
    }
    if (found < 0) {
        return;
    }

    // Count live same-action actors and the highest z-order in use.
    u32 aliveCount = 0;
    u8 maxZ = 0;
    for (u8 i = 0; i < 0x20; i++) {
        CMenuBattleDamageEntry& o = this->mEntries[i];
        if (o.mActive != 0) {
            CMenuBattleDamageActor* a = static_cast<CMenuBattleDamageActor*>(findObjectById((int)o.mActorId));
            if (a != 0 && (a->mActionSourceFlag & 2) != 0) {
                aliveCount++;
            }
        }
        if (o.mZOrder > maxZ) {
            maxZ = o.mZOrder;
        }
    }

    CMenuBattleDamageEntry& e = this->mEntries[found];
    e.mActive = 1;
    e.mDamageValue = value;
    e.mActorId = actorId;
    e.mDirection = this->mDamageDir;
    e.mZOrder = maxZ + 1;

    nw4r::math::VEC3 tmp;    // 0x10 (vfn12C strided components)
    nw4r::math::VEC3 world;  // 0x1c
    nw4r::math::VEC3 screen; // 0x28
    screen.x = lbl_eu_80666F68;
    screen.y = lbl_eu_80666F68;
    screen.z = lbl_eu_80666F68;

    CMenuBattleDamageActor* actor = static_cast<CMenuBattleDamageActor*>(findObjectById((int)e.mActorId));
    u32 dirFlag = 0;
    if (actor != 0) {
        const nw4r::math::VEC3* src;
        CMenuBattleDamageObjPos* obj = actor->vfn12C(0xfa);
        if (obj != 0) {
            // Load the strided components in retail's z,y,x order.
            f32 az = obj->mPosZ;
            f32 ay = obj->mPosY;
            f32 ax = obj->mPosX;
            tmp.x = ax;
            tmp.y = ay;
            tmp.z = az;
            src = &tmp;
        } else {
            src = actor->vfnAC();
        }
        world.x = src->x;
        world.y = src->y;
        world.z = src->z;
        if (obj == 0) {
            world.y += 1.0f;
        }

        CMenuBattleDamagePose* pose = (CMenuBattleDamagePose*)this->mScn->findCamera(-1);
        CamMan_ProjectToScreen(&screen, pose, &world);

        screen.y = (screen.y - 224.0f) * -1.0f;
        screen.z = lbl_eu_80666F68;
        screen.x = screen.x - 320.0f;

        // Direction: actors with the "action source" bit cycle the popup
        // direction through the live-actor count modulo 3.
        dirFlag = (actor->mActionSourceFlag >> 1) & 1;
        if (dirFlag != 0) {
            e.mDirection = aliveCount % 3;
        }
        if (e.mDirection == 1) {
            screen.x -= 25.0f;
        } else if (e.mDirection == 2) {
            screen.x += 25.0f;
        }
    }

    e.mScreenX = screen.x;
    e.mScreenY = screen.y;

    if (flags == 0) {
        char buf8[0x8]; // 0x08 sprintf scratch

        nw4r::lyt::Pane* pane = e.mLayout0->GetRootPane();
        pane->SetTranslate(screen);

        switch (this->mDamageType) {
        case CMenuBattleDamage::BATTLE_DAMAGE_TYPE_HIT:
            sprintf(buf8, "*");
            break;
        case CMenuBattleDamage::BATTLE_DAMAGE_TYPE_DOT:
            sprintf(buf8, "*");
            break;
        case CMenuBattleDamage::BATTLE_DAMAGE_TYPE_SPIKE:
            sprintf(buf8, "**");
            break;
        }

        ml::FixStr<32> buf; // 0x34
        switch (this->mDamageType) {
        case CMenuBattleDamage::BATTLE_DAMAGE_TYPE_HIT:
            buf.format("%s%d", buf8, e.mDamageValue);
            break;
        case CMenuBattleDamage::BATTLE_DAMAGE_TYPE_DOT:
            buf.format("%s%d", buf8, e.mDamageValue);
            break;
        case CMenuBattleDamage::BATTLE_DAMAGE_TYPE_SPIKE:
            buf.format("%s%d", buf8, e.mDamageValue);
            break;
        case CMenuBattleDamage::BATTLE_DAMAGE_TYPE_RECOVERY:
            buf.format("%s%d", buf8, e.mDamageValue);
            break;
        case CMenuBattleDamage::BATTLE_DAMAGE_TYPE_4:
            buf.format("%s",
                       BdatTouchStringCell("MNU_battle",
                                     "MNU_battle", 0xb));
            break;
        case CMenuBattleDamage::BATTLE_DAMAGE_TYPE_5:
            buf.format("%s%d %s", buf8, e.mDamageValue,
                       BdatTouchStringCell("MNU_battle",
                                     "MNU_battle", 0xc));
            break;
        case CMenuBattleDamage::BATTLE_DAMAGE_TYPE_6:
            buf.format("%s%d %s", buf8, e.mDamageValue,
                       BdatTouchStringCell("MNU_battle",
                                     "MNU_battle", 0xe));
            break;
        case CMenuBattleDamage::BATTLE_DAMAGE_TYPE_7:
            buf.format("%s%d %s", buf8, e.mDamageValue,
                       BdatTouchStringCell("MNU_battle",
                                     "MNU_battle", 0xd));
            break;
        case CMenuBattleDamage::BATTLE_DAMAGE_TYPE_8:
            buf.format("%s",
                       BdatTouchStringCell("MNU_battle",
                                     "MNU_battle", 0xe));
            break;
        case CMenuBattleDamage::BATTLE_DAMAGE_TYPE_9:
            buf.format("%s",
                       BdatTouchStringCell("MNU_battle",
                                     "MNU_battle", 0xd));
            break;
        case CMenuBattleDamage::BATTLE_DAMAGE_TYPE_ADD:
            buf.format("%s%d", buf8, e.mDamageValue);
            break;
        }

        // Hide every damage-type pane, then reveal the one selected below.
        e.mLayout0->GetRootPane()->FindPaneByName("txt_damage",
                                                  true)
            ->SetVisible(false);
        e.mLayout0->GetRootPane()->FindPaneByName("txt_hit",
                                                  true)
            ->SetVisible(false);
        e.mLayout0->GetRootPane()->FindPaneByName("txt_recovery",
                                                  true)
            ->SetVisible(false);
        e.mLayout0->GetRootPane()->FindPaneByName("txt_add",
                                                  true)
            ->SetVisible(false);
        e.mLayout0->GetRootPane()->FindPaneByName("txt_dot",
                                                  true)
            ->SetVisible(false);
        e.mLayout0->GetRootPane()->FindPaneByName("txt_spike",
                                                  true)
            ->SetVisible(false);
        e.mLayout0->GetRootPane()->FindPaneByName("pic_efct",
                                                  true)
            ->SetVisible(false);

        const char* animName = "txt_hit";
        if (this->mDamageType == CMenuBattleDamage::BATTLE_DAMAGE_TYPE_RECOVERY) {
            animName = "txt_recovery";
        } else if (this->mDamageType == CMenuBattleDamage::BATTLE_DAMAGE_TYPE_DOT) {
            animName = "txt_dot";
        } else if (this->mDamageType == CMenuBattleDamage::BATTLE_DAMAGE_TYPE_SPIKE) {
            animName = "txt_spike";
        } else if (this->mDamageType == CMenuBattleDamage::BATTLE_DAMAGE_TYPE_ADD) {
            animName = "txt_add";
        } else {
            animName = "txt_hit";
            if (dirFlag != 0) {
                animName = "txt_damage";
            }
        }
        e.mLayout0->GetRootPane()
            ->FindPaneByName(animName, true)
            ->SetVisible(true);
        LayoutSetTextBoxFmtValue(e.mLayout0, animName, buf.c_str(), 0);

        if (this->mByte777 != 0) {
            e.mLayout0->GetRootPane()
                ->FindPaneByName("pic_efct", true)
                ->SetVisible(true);
        }

        // Select the damage anim: mAnim1 by default, mAnim0 for the plain
        // numeric types, mAnim2 when the extra style flag is set.
        e.mUseBigLayout = 1;
        e.mSelectedAnim = e.mAnim1;
        if (this->mDamageType == CMenuBattleDamage::BATTLE_DAMAGE_TYPE_SPIKE ||
            this->mDamageType == CMenuBattleDamage::BATTLE_DAMAGE_TYPE_DOT ||
            this->mDamageType == CMenuBattleDamage::BATTLE_DAMAGE_TYPE_ADD) {
            e.mSelectedAnim = e.mAnim0;
        }
        if (this->mSelectAnim2Flag != 0) {
            e.mSelectedAnim = e.mAnim2;
        }
        e.mLayout0->UnbindAllAnimation();
        e.mLayout0->BindAnimation(e.mSelectedAnim);
        e.mLayout0->SetAnimationEnable(e.mSelectedAnim, true);
        e.mSelectedAnim->SetFrame(lbl_eu_80666F68);
        e.mLayout0->Animate(0);

        e.mLifetime = lbl_eu_80666F68;
        for (s8 j = found - 1; j >= 0; j--) {
            CMenuBattleDamageEntry& p = this->mEntries[j];
            if (p.mActive == 0) {
                continue;
            }
            if (p.mUseBigLayout == 0) {
                continue;
            }
            if (p.mActorId != e.mActorId) {
                continue;
            }
            // Chain the start frame to the previous popup of this actor so
            // they don't overlap: prev + (frameSize - 1)*scale - frame.
            f32 mf = p.mSelectedAnim->GetFrame();
            u16 fs = p.mSelectedAnim->GetFrameSize();
            e.mLifetime = p.mLifetime +
                         ((static_cast<f64>(fs) - 1.0f) *
                              0.5f -
                          mf);
            if (e.mLifetime < lbl_eu_80666F68) {
                e.mLifetime = lbl_eu_80666F68;
            }
            e.mLayout0->GetRootPane()->SetVisible(false);
            break;
        }
    } else {
        nw4r::lyt::Pane* pane = e.mLayout1->GetRootPane();
        pane->SetTranslate(screen);

        // Pick the label text for the small layout by flag bits.
        const char* text = getTelopString(value);
        if (flags & 0x8) {
            text = BdatGetPtrDirect(
                reinterpret_cast<const void*>(::cf::CfBdat::spBtlBuffListFileData),
                "MNU_battle", value);
        } else if (flags & 0x10) {
            text = BdatGetPtrDirect(
                ::cf::CfBdat::spBtlPssListFileData,
                "MNU_battle", value);
        } else if (flags & 0x20) {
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

        e.mLayout1->GetRootPane()->FindPaneByName("nul_g",
                                                  true)
            ->SetVisible(false);
        e.mLayout1->GetRootPane()->FindPaneByName("nul_b",
                                                  true)
            ->SetVisible(false);
        if (flags & 0x22) {
            e.mLayout1->GetRootPane()
                ->FindPaneByName("nul_b", true)
                ->SetVisible(true);
            LayoutSetTextBoxFmtValue(e.mLayout1, "txt_status_b00", text, 0);
        } else {
            e.mLayout1->GetRootPane()
                ->FindPaneByName("nul_g", true)
                ->SetVisible(true);
            LayoutSetTextBoxFmtValue(e.mLayout1, "txt_status_g00", text, 0);
        }

        // Bind a "timg" resource to the small layout (name depends on the
        // flag bits), then set the fixed label string if one was found.
        u8* res = static_cast<u8*>(CUICfManager_getArcResourceAccessor()->GetResource(
            0x74696D67, "mf71_btl16_bufmk02.tpl", 0));
        if (flags & 0x8) {
            res = static_cast<u8*>(CUICfManager_getArcResourceAccessor()->GetResource(
                0x74696D67, "mf71_btl16_bufmk01.tpl", 0));
        } else if (flags & 0x10) {
            res = static_cast<u8*>(CUICfManager_getArcResourceAccessor()->GetResource(
                0x74696D67, "mf71_btl16_bufmk00.tpl", 0));
        } else if (flags & 0x20) {
            res = static_cast<u8*>(CUICfManager_getArcResourceAccessor()->GetResource(
                0x74696D67, "mf00_com00_dmy.tpl", 0));
        } else if (flags & 0x40) {
            res = static_cast<u8*>(CUICfManager_getArcResourceAccessor()->GetResource(
                0x74696D67, "mf00_com00_dmy.tpl", 0));
        }
        if (res != 0) {
            PaneSetTexPaletteByName(e.mLayout1, "pic_ic", (TPLPalette*)res);
        }

        e.mUseBigLayout = 0;
        e.mAnim3->SetFrame(lbl_eu_80666F68);
        e.mLayout1->Animate(0);

        e.mLifetime = lbl_eu_80666F68;
        for (s8 j = found - 1; j >= 0; j--) {
            CMenuBattleDamageEntry& p = this->mEntries[j];
            if (p.mActive == 0) {
                continue;
            }
            if (p.mUseBigLayout != 0) {
                continue;
            }
            if (p.mActorId != e.mActorId) {
                continue;
            }
            f32 mf = p.mAnim3->GetFrame();
            u16 fs = p.mAnim3->GetFrameSize();
            e.mLifetime = p.mLifetime +
                         ((static_cast<f64>(fs) - 1.0f) *
                              0.5f -
                          mf);
            if (e.mLifetime < lbl_eu_80666F68) {
                e.mLifetime = lbl_eu_80666F68;
            }
            e.mLayout1->GetRootPane()->SetVisible(false);
            break;
        }
    }

    this->mActiveCount += 1;
}
