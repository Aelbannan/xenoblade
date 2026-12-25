// The prompt that asks for a button at the right moment.

#include "kyoshin/menu/CMenuZeal.hpp"

#include "kyoshin/cf/CfGameManager.hpp"
#include "kyoshin/cf/CfGameManagerData.hpp"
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

CMenuZeal::CMenuZeal(CScn* scene, int kind, float speed)
    : mScn(scene), mGaugeLayout(nullptr), mGaugeAnimIn(nullptr), mGaugeAnimGo(nullptr),
      mGaugeAnimVeryGood(nullptr), mGaugeAnimOut(nullptr), mPointerLayout(nullptr), mPointerAnimIn(nullptr),
      mPointerAnimGo(nullptr), mPointerAnimVeryGood(nullptr), mPointerAnimOut(nullptr), mHitLayout(nullptr),
      mHitAnimGlowIn(nullptr), mButtonTimer(100.0f), mFrame(0.0f), mEffectTimer(0.0f),
      mDrawHit(0), mPressed(0), mKind(kind), mPointerActive(1), mVisible(1),
      mWaitEffect(0), mReplaced(0), mResultTimer(0.0f), mState(ZEAL_IN) {
    mSpeed = 5.0f * speed;
}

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
            CUICfManager::getArcResourceAccessor()->GetResource(nw4r::lyt::ArcResourceAccessor::RES_TYPE_TEXTURE, buttonName, nullptr));
        if (buttonTex != nullptr) {
            PaneSetTexPaletteByName(mGaugeLayout, "pic_button_r", buttonTex);
        }

        const char* glowName = cf::CfGameManager::isClassicController(-1)
                                   ? "mf71_btl90_chn_btngl_c00.tpl"
                                   : "mf71_btl90_chn_btngl_r00.tpl";
        void* glowTex = CUICfManager::getArcResourceAccessor()->GetResource(nw4r::lyt::ArcResourceAccessor::RES_TYPE_TEXTURE, glowName, nullptr);
        if (glowTex != nullptr) {
            TPLPalette* pal = static_cast<TPLPalette*>(glowTex);
            PaneSetTexPaletteByName(mHitLayout, "pic_line_r00", pal);
            PaneSetTexPaletteByName(mHitLayout, "pic_line_r01", pal);
        }
    }

    mScn->addRenderCB(this, 0xA, 0);
    playUISound(0xa8);
    mFrame = 0.0f;
}

void CMenuZeal::Term() {
    CDeviceVI::waitForDrawDone();

    mScn->removeRenderCB(this);

    if (mGaugeLayout != nullptr) {
        delete mGaugeLayout;
        mGaugeLayout = nullptr;
    }
    if (mPointerLayout != nullptr) {
        delete mPointerLayout;
        mPointerLayout = nullptr;
    }
    if (mHitLayout != nullptr) {
        delete mHitLayout;
        mHitLayout = nullptr;
    }

    mLayoutMem.deleteRegion();
    if (mReplaced == 0) {
        sInstance = nullptr;
    }
}

// The gauge fills and the prompt blinks until a button is pressed or the time is over; then the result is shown.
void CMenuZeal::Move() {
    CTaskGame::getInstance();
    if (CTaskGame::isExiting() || (gmPauseFlags & PAUSE_FLAG_EXITING))
        return;
    if (isMenuEnabled() == 0)
        return;
    if (cf::CfGameManager::isSceneStopped())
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
            TPLPalette* tex = static_cast<TPLPalette*>(CUICfManager::getArcResourceAccessor()->GetResource(nw4r::lyt::ArcResourceAccessor::RES_TYPE_TEXTURE, texName, nullptr));
            if (tex != nullptr) {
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

void CMenuZeal::cbRenderBefore(CScn*) {
    CTaskGame::getInstance();
    if (CTaskGame::isExiting() != 0 || (gmPauseFlags & PAUSE_FLAG_EXITING) != 0) {
        return;
    }
    if (!isMenuEnabled()) {
        return;
    }
    if (mVisible == 0) {
        return;
    }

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

// Opens the prompt. An open one is replaced only while it is closing, its button was pressed or its effect still runs.
CMenuZeal* CMenuZeal::sInstance;

CMenuZeal* CMenuZeal::create(CProcess* parent, CScn* scene, int kind, float speed) {
    if (sInstance != nullptr) {
        u8 flags = sInstance->mWaitEffect | sInstance->mRemoveRequest | sInstance->mPressed;
        if (flags == 0) {
            return nullptr;
        }
        sInstance->mReplaced = 1;
    }

    CMenuZeal* menu = new (CWorkThreadSystem::getWorkMem()) CMenuZeal(scene, kind, speed);
    sInstance = menu;
    menu->Regist(parent, false);
    return sInstance;
}

CMenuZeal* CMenuZeal::getInstance() { return CMenuZeal::sInstance; }

// The button was pressed: 0 for a miss or a second press, 2 with the gauge between 100 and one and a half steps more, else 1.
int CMenuZeal::getZealResult() {
    if (mPressed != 0) {
        return 0;
    }
    mDrawHit = 1;

    // White.
    GXColorS10 color1;  // {ff,ff,ff,0}  (src1, passed third)
    GXColorS10 color2;  // {ff,ff,ff,ff} (src2, passed fourth)
    color2.a = 0xff;
    color2.b = 0xff;
    color2.g = 0xff;
    color2.r = 0xff;
    color1.a = 0;
    color1.b = 0xff;
    color1.g = 0xff;
    color1.r = 0xff;
    PaneMatSetTevColorsByName(mPointerLayout, "pic_pointer_def", &color1, &color2);

    if (mButtonTimer >= 100.0f) {
        // Texture name depends on the detected pad type.
        const char* texName = cf::CfGameManager::isClassicController(-1)
                                  ? "mf71_btl90_chn_btn_c01.tpl"
                                  : "mf71_btl90_chn_btn_r01.tpl";
        TPLPalette* tex = static_cast<TPLPalette*>(
            CUICfManager::getArcResourceAccessor()->GetResource(nw4r::lyt::ArcResourceAccessor::RES_TYPE_TEXTURE, texName, nullptr));
        if (tex != nullptr) {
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

// Spawns the effect of a hit or a miss at the player.
void CMenuZeal::addEffect(int isHit) {
    cf::CfObjectMove* player = cf::CfGameManager::getPlayer(0);
    if (player != nullptr) {
        mEffectTimer = 34.0f;
        if (isHit != 0) {
            CTaskGameEff::bindIndexedEffect(0xc1, player);
        } else {
            CTaskGameEff::bindIndexedEffect(0xc2, player);
        }
    }
}
