// kyoshin/menu/CMenuZeal - Zeal (collective) menu screen controller.

#include "kyoshin/menu/CMenuZeal.hpp"

#include "kyoshin/cf/CfGameManager.hpp"
#include "kyoshin/cf/CfGameManagerData.hpp"  // gmScene
#include "monolib/device/CDeviceVI.hpp"
#include "monolib/scn/CScn.hpp"
#include "monolib/util/MemManager.hpp"
#include "monolib/work/CWorkThreadSystem.hpp"
#include "kyoshin/CTaskGame.hpp"
#include "kyoshin/CTaskGameEff.hpp"
#include "kyoshin/code_80135FDC.hpp"

#include <revolution/GX.h>
#include "kyoshin/code_80135FDC_State.hpp"
#include <types.h>
#include "kyoshin/CUICfManager.hpp"

// ---------------------------------------------------------------------------
// Ctor: retail keeps this as a separate out-of-line function (create() calls
// it), so it is defined here rather than inlined into the class body. The
// IUICf base (CTTask, null PMF slots, fields 0x54/0x55) and the vtables are
// set up by the compiler; the members initialise in declaration order.
// ---------------------------------------------------------------------------
CMenuZeal::CMenuZeal(CScn* scene, int a3, float f1)
    : mScn(scene), mGaugeLayout(nullptr), mGaugeAnimIn(nullptr), mGaugeAnimGo(nullptr),
      mGaugeAnimVeryGood(nullptr), mGaugeAnimOut(nullptr), mPointerLayout(nullptr), mPointerAnimIn(nullptr),
      mPointerAnimGo(nullptr), mPointerAnimVeryGood(nullptr), mPointerAnimOut(nullptr), mHitLayout(nullptr),
      mHitAnimGlowIn(nullptr), mButtonTimer(100.0f), mFrame(0.0f), mEffectTimer(0.0f),
      mDrawHit(0), mPressed(0), mKind(a3), mPointerActive(1), mVisible(1),
      mWaitEffect(0), mReplaced(0), mResultTimer(0.0f), mState(ZEAL_IN) {
    mSpeed = 5.0f * f1;
}

// ---------------------------------------------------------------------------
// Dtor: the CLayoutRegion scratch member and the IUICf/IWorkEvent/IScnRender
// bases are destroyed by the compiler.
// ---------------------------------------------------------------------------
CMenuZeal::~CMenuZeal() {}

void CMenuZeal::Init() {
    mLayoutMem.createRegion(mtl::MemManager::getHandleMEM2(), 0x2000, "CMenuZeal", 0);
    // Layout loading runs with the MEM2 region as the current heap.
    {
        CLayoutRegionScope regionGuard(&mLayoutMem);

        buildLayout(&mGaugeLayout, CUICfManager::getArcResourceAccessor(),
                    "mf71_battle90_chance_gage.brlyt");
        bindLayoutAnimTransform(mGaugeLayout, &mGaugeAnimIn, CUICfManager::getArcResourceAccessor(),
                                "mf71_battle90_chance_gage_in.brlan");
        bindLayoutAnimTransform(mGaugeLayout, &mGaugeAnimGo, CUICfManager::getArcResourceAccessor(),
                                "mf71_battle90_chance_gage_go.brlan");
        bindLayoutAnimTransform(mGaugeLayout, &mGaugeAnimVeryGood, CUICfManager::getArcResourceAccessor(),
                                "mf71_battle90_chance_gage_verrygood.brlan");
        bindLayoutAnimTransform(mGaugeLayout, &mGaugeAnimOut, CUICfManager::getArcResourceAccessor(),
                                "mf71_battle90_chance_gage_out.brlan");
        mGaugeLayout->SetAnimationEnable(mGaugeAnimGo, false);
        mGaugeLayout->SetAnimationEnable(mGaugeAnimVeryGood, false);
        mGaugeLayout->SetAnimationEnable(mGaugeAnimOut, false);
        mGaugeLayout->SetAnimationEnable(mGaugeAnimIn, true);
        mGaugeAnimIn->SetFrame(0.0f);
        mGaugeLayout->Animate(0);

        buildLayout(&mPointerLayout, CUICfManager::getArcResourceAccessor(),
                    "mf71_battle92_chance_pointer.brlyt");
        bindLayoutAnimTransform(mPointerLayout, &mPointerAnimIn, CUICfManager::getArcResourceAccessor(),
                                "mf71_battle92_chance_pointer_in.brlan");
        bindLayoutAnimTransform(mPointerLayout, &mPointerAnimGo, CUICfManager::getArcResourceAccessor(),
                                "mf71_battle92_chance_pointer_go.brlan");
        bindLayoutAnimTransform(mPointerLayout, &mPointerAnimVeryGood, CUICfManager::getArcResourceAccessor(),
                                "mf71_battle92_chance_pointer_verrygood.brlan");
        bindLayoutAnimTransform(mPointerLayout, &mPointerAnimOut, CUICfManager::getArcResourceAccessor(),
                                "mf71_battle92_chance_pointer_out.brlan");
        mPointerLayout->SetAnimationEnable(mPointerAnimGo, false);
        mPointerLayout->SetAnimationEnable(mPointerAnimVeryGood, false);
        mPointerLayout->SetAnimationEnable(mPointerAnimOut, false);
        mPointerLayout->SetAnimationEnable(mPointerAnimIn, true);
        mPointerAnimIn->SetFrame(0.0f);
        mPointerLayout->Animate(0);

        buildLayout(&mHitLayout, CUICfManager::getArcResourceAccessor(),
                    "mf71_battle91_chance_hit.brlyt");
        bindLayoutAnimTransform(mHitLayout, &mHitAnimGlowIn, CUICfManager::getArcResourceAccessor(),
                                "mf71_battle91_chance_hit_glow_in.brlan");
        mHitLayout->SetAnimationEnable(mHitAnimGlowIn, true);
        mHitAnimGlowIn->SetFrame(0.0f);
        mHitLayout->Animate(0);
        mLayoutMem.validateHeap();

        const char* buttonName = cf::CfGameManager::isClassicController(-1)
                                     ? "mf71_btl90_chn_btn_c01.tpl"
                                     : "mf71_btl90_chn_btn_r01.tpl";
        TPLPalette* buttonTex = static_cast<TPLPalette*>(
            CUICfManager::getArcResourceAccessor()->GetResource(0x74696D67, buttonName, 0));
        if (buttonTex != 0) {
            PaneSetTexPaletteByName(mGaugeLayout, "pic_button_r", buttonTex);
        }

        const char* glowName = cf::CfGameManager::isClassicController(-1)
                                   ? "mf71_btl90_chn_btngl_c00.tpl"
                                   : "mf71_btl90_chn_btngl_r00.tpl";
        void* glowTex = CUICfManager::getArcResourceAccessor()->GetResource(0x74696D67, glowName, 0);
        if (glowTex != 0) {
            TPLPalette* pal = static_cast<TPLPalette*>(glowTex);
            PaneSetTexPaletteByName(mHitLayout, "pic_line_r00", pal);
            PaneSetTexPaletteByName(mHitLayout, "pic_line_r01", pal);
        }
    }

    mScn->addRenderCB(static_cast<IScnRender*>(this), 0xA, 0);
    playUISound(0xa8);
    mFrame = 0.0f;
}

// ---------------------------------------------------------------------------
// Term: tear down the render callback, the three layouts, and the scratch
// region, then clear the singleton unless the 0xBF flag is still set.
// ---------------------------------------------------------------------------
void CMenuZeal::Term() {
    CDeviceVI::waitForDrawDone();

    mScn->removeRenderCB(this);

    if (mGaugeLayout != 0) {
        delete mGaugeLayout;
        mGaugeLayout = 0;
    }
    if (mPointerLayout != 0) {
        delete mPointerLayout;
        mPointerLayout = 0;
    }
    if (mHitLayout != 0) {
        delete mHitLayout;
        mHitLayout = 0;
    }

    mLayoutMem.deleteRegion();
    if (mReplaced == 0) {
        sInstance = 0;
    }
}

// ---------------------------------------------------------------------------
// Move: tick the hit timer (0x9C, sound 0x96 when it runs out) and the gauge.
// Once the menu is closing (0xBE) it waits for the timer and then closes.
// Otherwise the gauge (0x98) fills by the step (0xB4), the button prompt
// switches texture once its blink timer (0x94) reaches 45, and the state
// machine (0xC4) runs the in -> go -> verrygood -> out animations on both
// layouts (the pointer layout only while 0xBC is set). State 6 waits six
// ticks after a result before playing the out animation.
// ---------------------------------------------------------------------------
void CMenuZeal::Move() {
    CTaskGame::getInstance();
    if (CTaskGame::isFlag01Set() || (gmPauseFlags & 0x200000))
        return;
    if (isMenuEnabled() == 0)
        return;
    if (cf::CfGameManager::isSceneLoading())
        return;

    if (mEffectTimer) {
        mEffectTimer -= gmScene->getFrameDelta();
        if (mEffectTimer <= 0.0f) {
            mEffectTimer = 0.0f;
            playUISound(0x96);
        }
    }

    if (mWaitEffect != 0) {
        if (mEffectTimer == 0.0f) {
            mRemoveRequest = 1;
        }
        mVisible = 0;
        return;
    }

    mFrame += getAnimSpeed();
    if (mButtonTimer < 100.0f && mButtonTimer < 50.0f) {
        mButtonTimer += getAnimSpeed();
        if (mButtonTimer >= 45.0f) {
            const char* texName = cf::CfGameManager::isClassicController(-1)
                                      ? "mf71_btl90_chn_btn_c01.tpl"
                                      : "mf71_btl90_chn_btn_r01.tpl";
            TPLPalette* tex = static_cast<TPLPalette*>(CUICfManager::getArcResourceAccessor()->GetResource(0x74696D67, texName, 0));
            if (tex != 0) {
                PaneSetTexPaletteByName(mGaugeLayout, "pic_button_r", tex);
            }
            mButtonTimer = 50.0f;
        }
    }

    switch (mState) {
    case ZEAL_IN: {
        u32 gaugeDone = advanceAnimTransform(mGaugeAnimIn, 1.0f);
        u32 pointerDone;
        if (mPointerActive != 0) {
            pointerDone = advanceAnimTransform(mPointerAnimIn, 1.0f);
        } else {
            pointerDone = 1;
        }
        if (gaugeDone != 0 && pointerDone != 0) {
            mGaugeLayout->SetAnimationEnable(mGaugeAnimVeryGood, false);
            mGaugeLayout->SetAnimationEnable(mGaugeAnimOut, false);
            mGaugeLayout->SetAnimationEnable(mGaugeAnimIn, false);
            mGaugeLayout->SetAnimationEnable(mGaugeAnimGo, true);
            if (mPointerActive != 0) {
                mPointerLayout->SetAnimationEnable(mPointerAnimVeryGood, false);
                mPointerLayout->SetAnimationEnable(mPointerAnimOut, false);
                mPointerLayout->SetAnimationEnable(mPointerAnimIn, false);
                mPointerLayout->SetAnimationEnable(mPointerAnimGo, true);
            }
            mState = ZEAL_GO;
        }
        break;
    }
    case ZEAL_GO: {
        u32 gaugeDone = advanceAnimTransform(mGaugeAnimGo, getAnimSpeed());
        u32 pointerDone;
        if (mPointerActive != 0) {
            pointerDone = advanceAnimTransform(mPointerAnimGo, getAnimSpeed());
        } else {
            pointerDone = 1;
        }
        if (gaugeDone != 0 && pointerDone != 0) {
            mGaugeLayout->SetAnimationEnable(mGaugeAnimOut, false);
            mGaugeLayout->SetAnimationEnable(mGaugeAnimIn, false);
            mGaugeLayout->SetAnimationEnable(mGaugeAnimGo, false);
            mGaugeLayout->SetAnimationEnable(mGaugeAnimVeryGood, true);
            if (mPointerActive != 0) {
                mPointerLayout->SetAnimationEnable(mPointerAnimOut, false);
                mPointerLayout->SetAnimationEnable(mPointerAnimIn, false);
                mPointerLayout->SetAnimationEnable(mPointerAnimGo, false);
                mPointerLayout->SetAnimationEnable(mPointerAnimVeryGood, true);
            }
            mState = ZEAL_VERY_GOOD;
        }
        break;
    }
    case ZEAL_VERY_GOOD: {
        u32 gaugeDone = advanceAnimTransform(mGaugeAnimVeryGood, getAnimSpeed());
        u32 pointerDone;
        if (mPointerActive != 0) {
            pointerDone = advanceAnimTransform(mPointerAnimVeryGood, getAnimSpeed());
        } else {
            pointerDone = 1;
        }
        if (gaugeDone != 0 && pointerDone != 0) {
            mGaugeLayout->SetAnimationEnable(mGaugeAnimIn, false);
            mGaugeLayout->SetAnimationEnable(mGaugeAnimGo, false);
            mGaugeLayout->SetAnimationEnable(mGaugeAnimVeryGood, false);
            mGaugeLayout->SetAnimationEnable(mGaugeAnimOut, true);
            if (mPointerActive != 0) {
                mPointerLayout->SetAnimationEnable(mPointerAnimIn, false);
                mPointerLayout->SetAnimationEnable(mPointerAnimGo, false);
                mPointerLayout->SetAnimationEnable(mPointerAnimVeryGood, false);
                mPointerLayout->SetAnimationEnable(mPointerAnimOut, true);
            }
            mState = ZEAL_OUT;
        }
        break;
    }
    case ZEAL_OUT: {
        u32 gaugeDone = advanceAnimTransform(mGaugeAnimOut, getAnimSpeed());
        u32 pointerDone;
        if (mPointerActive != 0) {
            pointerDone = advanceAnimTransform(mPointerAnimOut, getAnimSpeed());
        } else {
            pointerDone = 1;
        }
        if (mPointerActive == 0) {
            nw4r::lyt::Pane* root = mPointerLayout->GetRootPane();
            int alpha = root->GetAlpha() - 43;
            if ((s16)alpha < 0) {
                alpha = 0;
            }
            root->SetAlpha(alpha);
        }
        if (gaugeDone != 0 && pointerDone != 0) {
            if (mEffectTimer) {
                mWaitEffect = 1;
            } else {
                mRemoveRequest = 1;
            }
        }
        break;
    }
    case ZEAL_PRESSED:
        mResultTimer += 1.0f;
        if (mResultTimer >= 6.0f) {
            mGaugeLayout->SetAnimationEnable(mGaugeAnimIn, false);
            mGaugeLayout->SetAnimationEnable(mGaugeAnimGo, false);
            mGaugeLayout->SetAnimationEnable(mGaugeAnimVeryGood, false);
            mGaugeLayout->SetAnimationEnable(mGaugeAnimOut, true);
            if (mPointerActive != 0) {
                mPointerLayout->SetAnimationEnable(mPointerAnimIn, false);
                mPointerLayout->SetAnimationEnable(mPointerAnimGo, false);
                mPointerLayout->SetAnimationEnable(mPointerAnimVeryGood, false);
                mPointerLayout->SetAnimationEnable(mPointerAnimOut, true);
            }
            mState = ZEAL_OUT;
        }
        break;
    }

    mGaugeLayout->Animate(0);
    mPointerLayout->Animate(0);
    if (mDrawHit != 0) {
        if (advanceAnimTransform(mHitAnimGlowIn, 1.0f) != 0) {
            mDrawHit = 0;
        }
    }
    mHitLayout->Animate(0);
}

// ---------------------------------------------------------------------------
// cbRenderBefore: gate prefix (task busy / global bit 21 / scene active /
// draw-enabled flag), then draw the layouts through a stack DrawInfo. The
// third layout only draws when mDrawHit is set.
// ---------------------------------------------------------------------------
void CMenuZeal::cbRenderBefore(CScn*) {
    CTaskGame::getInstance();
    if (CTaskGame::isFlag01Set() != 0 || (gmPauseFlags & 0x200000) != 0) {
        return;
    }
    if (!isMenuEnabled()) {
        return;
    }
    if (mVisible == 0) {
        return;
    }

    // Inner block: the DrawInfo's scope-exit dtor is auto-emitted as the
    // retail direct `bl __dt__Q34nw4r3lyt8DrawInfoFv(drawInfo, -1)`; an
    // explicit `drawInfo.~DrawInfo()` would make MWCC ALSO emit a
    // virtual-dispatched scope-exit dtor, so none is written here.
    {
        GXSetZMode(GX_FALSE, GX_NEVER, GX_FALSE);
        nw4r::lyt::DrawInfo drawInfo;
        SetWideLocAdjust(&drawInfo);
        drawLayout(mGaugeLayout, &drawInfo, 0, 1);
        drawLayout(mPointerLayout, &drawInfo, 0, 1);
        if (mDrawHit != 0) {
            drawLayout(mHitLayout, &drawInfo, 0, 1);
        }
    }
}

// ---------------------------------------------------------------------------
// create: allocate and register the Zeal singleton.
// If a singleton already exists and none of its gate flags (0xBE/0x54/0xA1)
// are set, returns null; otherwise marks the existing singleton's 0xBF flag
// and (re)builds a fresh instance in work memory, stores the singleton, and
// registers it under `parent`.
// ---------------------------------------------------------------------------
CMenuZeal* CMenuZeal::sInstance;

CMenuZeal* CMenuZeal::create(CProcess* parent, CScn* scene, int a3, float f1) {
    CMenuZeal* existing = sInstance;
    if (existing != 0) {
        // Bitwise-OR the three gate flags into a local so MWCC keeps the
        // retail `lbz/or/or.` shape instead of short-circuiting to branches.
        u8 flags = existing->mWaitEffect | existing->mRemoveRequest | existing->mPressed;
        if (flags == 0) {
            return 0;
        }
        existing->mReplaced = 1;
    }

    CMenuZeal* menu = new (CWorkThreadSystem::getWorkMem()) CMenuZeal(scene, a3, f1);
    sInstance = menu;
    menu->Regist(parent, false);
    return sInstance;
}

CMenuZeal* CMenuZeal::getInstance() { return CMenuZeal::sInstance; }

// ---------------------------------------------------------------------------
// getZealResult: advance the Zeal menu state when the collective-gauge intro
// has played. Sets the 0xA0 draw flag, binds the second layout's anim colours
// (two 0xff s16 quads), then when the 0x94 timer passes the threshold binds
// the layout-1 texture (name depends on classic-controller detection) and
// picks the menu state based on the 0xC4 stage: stage 3 moves to stage 6
// with result 1/2 (2 when 0x98 is inside the b4-scaled window), otherwise
// the fallback path plays sound 0xaa and returns 0.
// ---------------------------------------------------------------------------
int CMenuZeal::getZealResult() {
    if (mPressed != 0) {
        return 0;
    }
    mDrawHit = 1;

    // Bind the second layout's animation colours: src1 = {ff,ff,ff,0} and
    // src2 = {ff,ff,ff,ff} s16 quads, filled descending (retail store order
    // 0xe..0x8 then 0x16..0x10). Individual stores -- MWCC pools a
    // brace-initialised local array into sdata2 (lwz/stw copies) where retail
    // emits per-element sth stores.
    s16 quadP[4];  // {ff,ff,ff,0}  (src1, passed third)
    s16 quadQ[4];  // {ff,ff,ff,ff} (src2, passed fourth)
    quadQ[3] = 0xff;
    quadQ[2] = 0xff;
    quadQ[1] = 0xff;
    quadQ[0] = 0xff;
    quadP[3] = 0;
    quadP[2] = 0xff;
    quadP[1] = 0xff;
    quadP[0] = 0xff;
    PaneMatSetTevColorsByName(mPointerLayout, "pic_pointer_def", (const GXColorS10*)quadP, (const GXColorS10*)quadQ);

    if (mButtonTimer >= 100.0f) {
        // Texture name depends on the detected pad type.
        const char* texName = cf::CfGameManager::isClassicController(-1)
                                  ? "mf71_btl90_chn_btn_c01.tpl"
                                  : "mf71_btl90_chn_btn_r01.tpl";
        TPLPalette* tex = static_cast<TPLPalette*>(
            CUICfManager::getArcResourceAccessor()->GetResource(0x74696D67, texName, 0));
        if (tex != 0) {
            PaneSetTexPaletteByName(mGaugeLayout, "pic_button_r", tex);
        }

        mButtonTimer = 0.0f;
        if (mState == ZEAL_VERY_GOOD) {
            // Stage-3 timing: result 2 while the gauge sits in
            // [100, 100 + 1.5 * speed], else 1.
            int result;
            u32 sound;
            if (100.0f <= mFrame && mFrame <= 100.0f + 1.5f * getAnimSpeed()) {
                result = 2;
                sound = 0xa9;
            } else {
                result = 1;
                sound = 0xa9;
            }
            playUISound(sound);
            mPressed = 1;
            mPointerActive = 0;
            mState = ZEAL_PRESSED;
            return result;
        }
    }

    playUISound(0xaa);
    mPressed = 1;
    mPointerActive = 0;
    mState = ZEAL_PRESSED;
    return 0;
}

// ---------------------------------------------------------------------------
// CMenuZeal::addEffect: position the collective menu relative to the player.
// Gets the player object; if present, stores the sdata2 constant into
// mEffectTimer and routes the effect lookup through the 0xc1 (or 0xc2 when
// arg2 is zero) effect table entry.
// ---------------------------------------------------------------------------
void CMenuZeal::addEffect(int arg2) {
    cf::CfObjectMove* player = cf::CfGameManager::getPlayer(0);
    if (player != 0) {
        mEffectTimer = 34.0f;
        if (arg2 != 0) {
            CTaskGameEff::bindIndexedEffect(0xc1, player);
        } else {
            CTaskGameEff::bindIndexedEffect(0xc2, player);
        }
    }
}
