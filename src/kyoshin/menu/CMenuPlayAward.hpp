#pragma once

#include <types.h>
#include "kyoshin/code_80135FDC_Bdat.hpp"

#include <nw4r/lyt.h>

#include <monolib/scn/IScnRender.hpp>
#include <monolib/work/CProcess.hpp>
#include "kyoshin/IUICf.hpp"

#include "kyoshin/CPlayAwardList.hpp"

#include "kyoshin/CBgTex.hpp"
#include "kyoshin/CTitleAHelp.hpp"
#include "kyoshin/code_80135FDC_Lyt.hpp"

class CScn;

#include "kyoshin/CTaskGame.hpp"
#include "kyoshin/code_80135FDC_State.hpp"
#include "kyoshin/CUICfManager_Res.hpp"
#include "kyoshin/plugin/ocBdat.hpp"

// Award menu: background, title bar and the list of awards.
class CMenuPlayAward : public IUICf, public IScnRender {
public:
    CMenuPlayAward(CScn* scene);
    virtual ~CMenuPlayAward();

    virtual void Init();
    virtual void Term();
    virtual void Move();
    virtual void cbRenderBefore(CScn* scene);

    void PlayAward_Phase0_ShowHelp();
    void PlayAward_Phase1_Advance();
    void PlayAward_Phase2_HandleInput();
    void PlayAward_Phase3_RequestClose();

    static CMenuPlayAward* create(CProcess* parent, CScn* scene);
    static u32 isCreated();
    static CMenuPlayAward* sInstance;

    CScn* mScene;
    CBgTex mBgTex;
    CTitleAHelp mTitleAHelp;
    CPlayAwardList mPlayAwardList;
    f32 mPhaseTimer; // 0x115C frames in the input phase, up to 10
    u8 mPhaseState; // 0x1160 0 wait for the files, 1 opening, 2 input, 3 closing, 4 leaving the main menu
};

#include "kyoshin/cf/CfGameManagerData.hpp"
#include "kyoshin/KyoshinHeap.hpp"
#include "kyoshin/cf/CtrlRemoteApi.hpp"
