#pragma once

#include "kyoshin/CItemBoxGrid_Color.hpp"
#include <types.h>

#include "monolib/work/CProcess.hpp"
#include "monolib/work/IWorkEvent.hpp"
#include "monolib/lib/CLayoutRegion.hpp"
#include "monolib/scn/IScnRender.hpp"
#include "kyoshin/IUIWindow.hpp"
#include "kyoshin/CItemBoxGrid_Color.hpp"
#include "kyoshin/code_80135FDC_Lyt.hpp"
#include "kyoshin/menu/CBattleChainMenuState.hpp"

namespace cf {
class CfObjectMove;
}

namespace nw4r {
namespace lyt {
class Layout;
class AnimTransform;
class Pane;
class ArcResourceAccessor;
class DrawInfo;
}
}

class CScn;

#include "kyoshin/CTaskGame.hpp"
#include "kyoshin/menu/CMenuArtsSelectApi.hpp"

// The counter and the type of a running battle chain.
class CMenuBattleChain : public IUIWindow, public IWorkEvent, public IScnRender {
public:
    CMenuBattleChain(CScn* parent, u8 chainType);
    virtual ~CMenuBattleChain();

    virtual void Init();
    virtual void Term();
    virtual void Move();
    virtual void cbRenderBefore(CScn* scene);

    CScn* mScn; // 0x74
    CLayoutRegion mRegion; // 0x78
    nw4r::lyt::AnimTransform* mAnimIn; // 0x88 "_in"
    nw4r::lyt::AnimTransform* mAnimGlow; // 0x8C
    nw4r::lyt::AnimTransform* mAnimChangeOut; // 0x90
    nw4r::lyt::AnimTransform* mAnimChangeIn; // 0x94
    nw4r::lyt::AnimTransform* mAnimBreak; // 0x98
    u8 mState; // 0x9C a State
    u8 mChainType; // 0x9D a ChainType
    u8 mCount; // 0x9E frames
    u8 _pad9F;                        // 0x9F

    enum State {
        CHAIN_MENU_STATE_START = 0,
        CHAIN_MENU_STATE_IN = 1,
        CHAIN_MENU_STATE_GLOW = 2,
        CHAIN_MENU_STATE_IDLE = 3,
        CHAIN_MENU_STATE_OLD_TYPE_OUT = 4,
        CHAIN_MENU_STATE_NEW_TYPE_IN = 5,
        CHAIN_MENU_STATE_BREAK = 6,
        CHAIN_MENU_STATE_CANCEL_REWIND = 7,
        CHAIN_MENU_STATE_FINISHED = 8
    };

    enum ChainType {
        CHAIN_MENU_TYPE_0 = 0,
        CHAIN_MENU_TYPE_1 = 1,
        CHAIN_MENU_TYPE_2 = 2,
        CHAIN_MENU_TYPE_3 = 3,
        CHAIN_MENU_TYPE_4 = 4,
        CHAIN_MENU_TYPE_5 = 5,
        CHAIN_MENU_TYPE_6 = 6,
        CHAIN_MENU_TYPE_7 = 7,
        CHAIN_MENU_TYPE_8 = 8
    };

    void switchChainType(u8 chainType);

    static CMenuBattleChain* create(CProcess* parent, CScn* scene, u8 chainType);

    // Switches the chain menu (if open) to its cancel animation.
    static void requestCancel();
    void applyColorScheme();
    void tickCounter();
    static CMenuBattleChain* sInstance;
}; // size: 0xA0

#include "kyoshin/cf/CfGameManagerData.hpp"

// Battle-chain pane colour records (set by the static initialiser, passed as pairs to PaneMatSetTevColorsByName). name-guess
extern CColorS10 chainIconBlackT1;
extern CColorS10 chainIconWhiteT1;
extern CColorS10 chainIconBlackT2;
extern CColorS10 chainIconWhiteT2;
extern CColorS10 chainIconBlackT4;
extern CColorS10 chainIconWhiteT4;
extern CColorS10 chainIconBlackT5;
extern CColorS10 chainIconWhiteT5;
extern CColorS10 chainIconBlackT7;
extern CColorS10 chainIconWhiteT7;
extern CColorS10 chainIconBlackT6;
extern CColorS10 chainIconWhiteT6;
extern CColorS10 chainIconBlackT3;
extern CColorS10 chainIconWhiteT3;
extern CColorS10 chainIconBlackT8;
extern CColorS10 chainIconWhiteT8;
extern CColorS10 chainIconGlossBlackT1;
extern CColorS10 chainIconGlossWhiteT1;
extern CColorS10 chainIconGlossBlackT2;
extern CColorS10 chainIconGlossWhiteT2;
extern CColorS10 chainIconGlossBlackT4;
extern CColorS10 chainIconGlossWhiteT4;
extern CColorS10 chainIconGlossBlackT5;
extern CColorS10 chainIconGlossWhiteT5;
extern CColorS10 chainIconGlossBlackT7;
extern CColorS10 chainIconGlossWhiteT7;
extern CColorS10 chainIconGlossBlackT6;
extern CColorS10 chainIconGlossWhiteT6;
extern CColorS10 chainIconGlossBlackT3;
extern CColorS10 chainIconGlossWhiteT3;
extern CColorS10 chainIconGlossBlackT8;
extern CColorS10 chainIconGlossWhiteT8;
extern CColorS10 chainBarBlackT1;
extern CColorS10 chainBarWhiteT1;
extern CColorS10 chainBarBlackT2;
extern CColorS10 chainBarWhiteT2;
extern CColorS10 chainBarBlackT4;
extern CColorS10 chainBarWhiteT4;
extern CColorS10 chainBarBlackT5;
extern CColorS10 chainBarWhiteT5;
extern CColorS10 chainBarBlackT7;
extern CColorS10 chainBarWhiteT7;
extern CColorS10 chainBarBlackT6;
extern CColorS10 chainBarWhiteT6;
extern CColorS10 chainBarBlackT3;
extern CColorS10 chainBarWhiteT3;
extern CColorS10 chainBarBlackT8;
extern CColorS10 chainBarWhiteT8;

// Colours of the chain types.
extern u32 chainVtxColorT1;
extern u32 chainVtxColorT2;
extern u32 chainVtxColorT4;
extern u32 chainVtxColorT5;
extern u32 chainVtxColorT7;
extern u32 chainVtxColorT6;
extern u32 chainVtxColorT3;
extern u32 chainVtxColorT8;
extern u32 chainTextWhiteT1;
extern u32 chainTextColorT1;
extern u32 chainTextWhiteT2;
extern u32 chainTextColorT2;
extern u32 chainTextWhiteT4;
extern u32 chainTextColorT4;
extern u32 chainTextWhiteT5;
extern u32 chainTextColorT5;
extern u32 chainTextWhiteT7;
extern u32 chainTextColorT7;
extern u32 chainTextWhiteT6;
extern u32 chainTextColorT6;
extern u32 chainTextWhiteT3;
extern u32 chainTextColorT3;
extern u32 chainTextWhiteT8;
extern u32 chainTextColorT8;

