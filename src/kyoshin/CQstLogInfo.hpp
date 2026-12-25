#pragma once

#include <types.h>
#include "kyoshin/cf/CfBdat.hpp"  // gQuestBdatTables
#include "kyoshin/code_80135FDC_Bdat.hpp"
#include <nw4r/lyt.h>

#include "monolib/lib/UnkClass_8045F564.hpp"
#include "monolib/work/IWorkEvent.hpp"
#include "kyoshin/code_80135FDC_Lyt.hpp"
#include "kyoshin/code_80135FDC_State.hpp"
#include "kyoshin/CUICfManager_Res.hpp"
#include "kyoshin/KyoshinHeap.hpp"
#include "kyoshin/cf/CtrlRemoteApi.hpp"
#include "kyoshin/plugin/ocBdat.hpp"

struct CTagProcessor;

class CFileHandle;
class CEventFile;

// Panel of the quest log (CMenuQuestLog) with the details of one quest.
class CQstLogInfo : public IWorkEvent {
public:
    CQstLogInfo();
    virtual ~CQstLogInfo();
    virtual bool OnFileEvent(CEventFile* event);

    void open();
    void close();
    void stepOpen();
    void stepOpenInfo();
    void stepCloseInfo();
    void stepClose();
    void loadLayout();
    void enableFrameAnim();
    void enableInfoAnim();
    void update();
    void release();
    void loadQuestTexts();
    void showQuest();
    void showTitle(BdatHeader* table, u32 questId, u8 state);
    void showClient(BdatHeader* table, u32 questId);
    void showPurpose(BdatHeader* table, u32 questId);
    void showObjectives(BdatHeader* table, u32 questId, u8 state);
    void showRewards(BdatHeader* table, u32 questId, u8 state);
    void clearPanes();
    void draw(nw4r::lyt::DrawInfo* drawInfo);

    int isLoaded();
    int isIdle();
    void setQuestId(u16 questId);

    // name-guess
    void setPaneVisible(const char* name, bool visible) {
        mLayout->GetRootPane()->FindPaneByName(name, true)->SetVisible(visible);
    }

    // name-guess
    enum State {
        STATE_CLOSED,
        STATE_OPENING_FRAME,
        STATE_OPENING_INFO,
        STATE_OPEN,
        STATE_CLOSING_INFO,
        STATE_CLOSING_FRAME
    };

    CLayoutRegion mMemRegion;                  // 0x04
    CFileHandle* mFileHandle;                  // 0x14 the layout's archive while it loads
    CFileHandle* mTextFileHandle;              // 0x18 the text file while it loads
    nw4r::lyt::ArcResourceAccessor* mAccessor; // 0x1C
    nw4r::lyt::Layout* mLayout;                // 0x20
    nw4r::lyt::AnimTransform* mFrameAnim;      // 0x24
    nw4r::lyt::AnimTransform* mInfoAnim;       // 0x28
    CTagProcessor* mTagProcessor;              // 0x2C
    u8 mIsBuilt;                               // 0x30 the layout exists
    s32 mState;                                // 0x34 State
    u8 mIsLoaded;                              // 0x38 the file asked for last is there
    u8 mIsIdle;                                // 0x39 no opening or closing animation runs
    u16 mQuestId;                              // 0x3A
    BdatHeader* mTextTable;                    // 0x3C texts of the quests of the quest's map
};
