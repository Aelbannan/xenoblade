#pragma once

#include "kyoshin/cf/CtrlRemoteApi.hpp"
#include <types.h>

#include "monolib/lib/UnkClass_8045F564.hpp"

#include "monolib/work/IWorkEvent.hpp"

// Forward declarations for nw4r layout types used by CTutorial members.
namespace nw4r {
namespace lyt {
class Layout;
class DrawInfo;
class AnimTransform;
class ArcResourceAccessor;
class Pane;
}
}

class CEventFile;
class CFileHandle;

// The pages of one tutorial.
class CTutorial : public IWorkEvent {
public:
    CTutorial(u8 param_1, u8 param_2);
    virtual ~CTutorial();
    virtual bool OnFileEvent(CEventFile* pEventFile);

    void draw(nw4r::lyt::DrawInfo* drawInfo);
    void beginOpen();
    // 0 the first page, 1 one in the middle, 2 the only one, 3 the last one. name-guess
    u8 getPageKind();
    void stepInfoIn();
    void stepOut();

    bool isReady();
    bool isIdle();
    bool isFinished(); // name-guess

    void load();
    void teardown();
    void refreshPage();
    void nextPage();
    void stepIn();
    void stepInfoOut();
    void beginClose();
    // Marks every tutorial as shown or not (code_8029DB60.cpp).
    static void setAllShown(bool enable); // name-guess
    void update();
    void prevPage();
    // Shows the first page once every file is there.
    void setReady(); // name-guess

    CLayoutRegion mMemRegion; // 0x04
    CLayoutRegion mTexMemRegion; // 0x14
    CFileHandle* mArcFile; // 0x24 Tutorial.arc
    CFileHandle* mBdatFile; // 0x28 bdat_menu_ttrl.bin
    CFileHandle* mTexArcFile; // 0x2C c_ttrl_NNN.arc or r_ttrl_NNN.arc, the pictures for the controller in use
    nw4r::lyt::ArcResourceAccessor* mArcResAcc; // 0x30
    nw4r::lyt::ArcResourceAccessor* mTexArcResAcc; // 0x34
    nw4r::lyt::Layout* mpLayout; // 0x38
    nw4r::lyt::AnimTransform* mAnimIn; // 0x3C
    nw4r::lyt::AnimTransform* mAnimInfoIn; // 0x40
    u8 mLoaded; // 0x44
    u8 mState; // 0x45 State
    bool mReady; // 0x46 every file has arrived
    bool mIdle; // 0x47 1 while no animation runs
    u8 mTutorialId; // 0x48 row of MNU_ttrl
    u8* mEffectRes; // 0x4C buffer of mBdatFile
    s8 mPage; // 0x50
    s8 mPageCount; // 0x51 name-guess
    bool mFinished; // 0x52 the last page was confirmed. name-guess
    u8 mLoadsBdat; // 0x53 loads MNU_ttrl itself, otherwise the table is there already. name-guess

    // mState. name-guess
    enum State {
        TUTORIAL_STATE_IDLE = 0,
        TUTORIAL_STATE_IN = 1,
        TUTORIAL_STATE_INFO_IN = 2,
        TUTORIAL_STATE_OPEN = 3,
        TUTORIAL_STATE_INFO_OUT = 4,
        TUTORIAL_STATE_OUT = 5
    };
};

#include "kyoshin/code_80135FDC_Bdat.hpp"
#include "kyoshin/code_80135FDC_Lyt.hpp"
#include "kyoshin/code_80135FDC_State.hpp"
#include "kyoshin/CUICfManager_Res.hpp"
#include "kyoshin/plugin/ocBdat.hpp"
#include "kyoshin/cf/CfGameFlag.hpp"
