#pragma once

#include "kyoshin/cf/CfBdat.hpp"
#include "kyoshin/cf/CtrlObjectParamSymbols.hpp"
#include "kyoshin/CUIWindowManager.hpp"
#include "monolib/work/IWorkEvent.hpp"

#include <types.h>
#include "kyoshin/menu/MenuSndApi.hpp"

#include "kyoshin/CBaseCur.hpp"
#include "kyoshin/code_80135FDC_Bdat.hpp"
#include "kyoshin/code_80135FDC_Lyt.hpp"
#include "kyoshin/code_80135FDC_State.hpp"
#include "kyoshin/CUICfManager_Res.hpp"
#include "kyoshin/CSysWin.hpp"
#include "monolib/lib/UnkClass_8045F564.hpp"
#include "kyoshin/plugin/ocBdat.hpp"

struct CTagProcessor;

namespace nw4r {
namespace lyt {
    class Layout;
    class Pane;
    class AnimTransform;
    class ArcResourceAccessor;
    class DrawInfo;
}
}

// One cell of a page row: an item and its row in the collection list.
struct CLPCell {
    /* 0x00 */ u16 mItemId;
    /* 0x02 */ u16 mKind;
    /* 0x04 */ u16 mSortKey;
    /* 0x06 */ u16 mNameId;
    /* 0x08 */ u8 mState; // State
    /* 0x09 */ u8 _09;

    // mState. name-guess
    enum State {
        CLP_CELL_STATE_NONE = 0, // no item
        CLP_CELL_STATE_MISSING = 1, // neither held nor collected
        CLP_CELL_STATE_HELD = 2, // held, can be put in
        CLP_CELL_STATE_COLLECTED = 3
    };
}; // sizeof == 0xA

// A row holds five cells; the first two bytes select the row's sub-category
// and record whether all of its cells have been collected.
struct CLPRow {
    /* 0x00 */ u8 mSubCategory;
    /* 0x01 */ bool mDone;
    /* 0x02 */ CLPCell mCells[5];
}; // sizeof == 0x34

// One category page. Retail strides these at 0x140. The trailing bytes are
// padding; the sixth-row bounds check in the retail helpers addresses the
// start of this padding rather than a separately allocated row.
struct CLPPage {
    /* 0x00 */ u8 mCategory;
    /* 0x01 */ u8 mRowCount;
    /* 0x02 */ bool mDone;
    /* 0x03 */ u8 _03;
    /* 0x04 */ f32 mProgress;
    /* 0x08 */ CLPRow mRows[5];
    /* 0x10C */ u8 _10C[0x34];
}; // sizeof == 0x140

// The 0x2800-byte page table, copied member-wise in startLoads.
struct CLPPageTable {
    CLPPage mPages[32];
}; // sizeof == 0x2800

// Catalog at CCollepedia+0xE8: count, selected page, then the page table.
// Retail emits CCollepedia's assignment member-wise through this struct (count,
// page index, then the page-table block), so it is not a trivial aggregate.
struct CLPCatalog {
    ~CLPCatalog();
    /* 0x00 */ u8 mCount;
    /* 0x01 */ s8 mCurrentPage;
    /* 0x04 */ CLPPageTable mPageTable;
    void prevPageIx();
    u8 getPageCat();
    // name-guess. Number of the selected page, counted from 1.
    u8 getPageNo() const { return mCurrentPage + 1; }
    u8 getPageRowCnt();
    u16 getCelSortKey(u8, u8);
    u8 getCellCnt(u8, u8);
    void updateProg();
    void fillEntry(u8 page, u8 row, u8 col, u16 itemId);
    bool getRowDone(u8 index);
    u8 getRowSubc(u8 index);
    CLPCatalog* initEStore();
    void buildPages();
    bool isClaimable(u8 arg1, u8 arg2);
    void selectItem(u8 row, u8 col);
    void nextPageIx();
    char* getPageNam();
    char* getRowName(u8 index);
    u8 getCelStat(u8 arg2, u8 arg3);
    u16 getCelIcon(u8 arg2, u8 arg3);
    float getPagePrg();
    char* getEntryStr(u8 arg1, u8 arg2);
    char* getItemName(u8 arg2, u8 arg3);
    bool isPageDone();
}; // sizeof == 0x2804

// Stack temporary used to initialize the entry storage (matches retail frame layout)
struct CLPInitTemp {
    u8 _00;
    s8 _01;
    u8 pad[2];
    CLPPageTable data;
};

// Stand-alone cursor embedded at CCollepedia+0x6C. Not a CBaseCur: its
// vtable (one slot, initLayout) and RTTI ("CCLPCur", no bases) are emitted by
// the compiler, and retail copies its members inline in CCollepedia's
// implicit assignment.
class CCLPCur {
public:
    CCLPCur(nw4r::lyt::ArcResourceAccessor* pAccessor);
    ~CCLPCur();
    virtual void initLayout();
    nw4r::lyt::ArcResourceAccessor* mArcResAcc; // +0x04
    nw4r::lyt::Layout* mpLayout;                // +0x08
    nw4r::lyt::AnimTransform* mpAnimTrans0;     // +0x0C
    nw4r::lyt::AnimTransform* mpAnimTrans1;     // +0x10
    u8 mActive;                                 // +0x14
    u8 mVisible;                                // +0x15
    void rebindAnim();
    void animate();
    void drawLyt(nw4r::lyt::DrawInfo* drawInfo);
    void cleanup();
};

// Texture size header reachable from a lyt texture resource's +0x08 pointer.
struct CLPTexSize {
    u16 field_00;
    u16 field_02;
};

// POD mirror of nw4r::lyt::Size (two f32): using the real type would emit
// the default-constructor zeroing, which retail does not have.
struct CLPSize {
    f32 width;
    f32 height;
};

// The detail page: shows an item and asks whether to put it in.
struct CLPPageInfo {
    ~CLPPageInfo();
    nw4r::lyt::ArcResourceAccessor* mpAccessor; // +0x00
    nw4r::lyt::Layout* mpLayout;                // +0x04
    nw4r::lyt::AnimTransform* mpAnimTrans;      // +0x08
    u8 mState;                                  // +0x0C 0 closed, 1 opening, 2 open, 3 closing
    u8 mAnimDone;                               // +0x0D open/close animation finished
    u8 mDetailShown;                            // +0x0E detail view shown

    enum PageState {
        CLP_PAGE_STATE_CLOSED = 0,
        CLP_PAGE_STATE_OPENING = 1,
        CLP_PAGE_STATE_OPEN = 2,
        CLP_PAGE_STATE_CLOSING = 3
    };
    void pgOpenDone();
    void pgCloseEnd();
    void initPgInfo(nw4r::lyt::ArcResourceAccessor* pAccessor);
    void setupDetPg();
    void delPageLyt();
    void updPgState();
    void openDetail();
    void closeDetPg();
    void setPageNum(unsigned char arg);
    void setSysMessage01Pane();
    void setPageTex(char* arg2, char* arg3);
    nw4r::math::VEC3 calcCurPos(u8 arg3);
};

// CCollepedia is a real IWorkEvent: MWCC emits its vptr and event virtuals.
struct CCollepedia : public IWorkEvent {
    /* 0x04 */ CLayoutRegion mMemRegion;
    /* 0x14 */ CLayoutRegion mIconMemRegion;
    /* 0x24 */ CFileHandle* mArcFile; // Collepedia.arc
    /* 0x28 */ CFileHandle* mIconArcFile; // ItemIcon.arc
    /* 0x2C */ CFileHandle* mBdatFile; // the message tables
    /* 0x30 */ nw4r::lyt::ArcResourceAccessor* mArcResAcc;
    /* 0x34 */ nw4r::lyt::ArcResourceAccessor* mIconArcResAcc;
    /* 0x38 */ nw4r::lyt::Layout* mpLayout;
    /* 0x3C */ nw4r::lyt::AnimTransform* mAnimIn;
    /* 0x40 */ nw4r::lyt::AnimTransform* mAnimInfoIn;
    /* 0x44 */ nw4r::lyt::AnimTransform* mAnimCompAll;
    /* 0x48 */ u8 mLoaded;
    /* 0x49 */ u8 mState; // State
    /* 0x4C */ CTagProcessor* mTagProcessor;
    /* 0x50 */ u8 mReady;
    /* 0x51 */ u8 mIdle; // 0 while an animation runs
    /* 0x54 */ CCur07 mCur07;
    /* 0x6C */ CCLPCur mClpCur;
    /* 0x84 */ CCur18 mCur18;
    /* 0x9C */ CSysWin mSysWin;
    /* 0xD8 */ s8 mCursorCol; // cell of the row, 0-4. name-guess
    /* 0xD9 */ s8 mCursorRow; // row of the page
    /* 0xDA */ s8 mAskCursor; // answer of the detail page: 0 puts the item in, 1 does not. name-guess
    /* 0xDC */ nw4r::math::VEC3 mPageHolePos; // position of the last page mark
    /* 0xE8 */ CLPCatalog mCatalog; // page catalog (ends at 0x28EC)
    /* 0x28EC */ CLPPageInfo mPageInfo;
    // mState. name-guess
    enum State {
        COLLEPEDIA_STATE_CLOSED = 0,
        COLLEPEDIA_STATE_IN = 1,
        COLLEPEDIA_STATE_INFO_IN = 2,
        COLLEPEDIA_STATE_BROWSE = 3,
        COLLEPEDIA_STATE_INFO_OUT = 4,
        COLLEPEDIA_STATE_OUT = 5,
        COLLEPEDIA_STATE_DETAIL_OPENING = 6,
        COLLEPEDIA_STATE_DETAIL = 7,
        COLLEPEDIA_STATE_DETAIL_CLOSING = 8,
        COLLEPEDIA_STATE_ROW_DONE_OPENING = 9,
        COLLEPEDIA_STATE_ROW_DONE = 10,
        COLLEPEDIA_STATE_ROW_DONE_CLOSING = 11,
        COLLEPEDIA_STATE_WAIT_ROW_REWARD = 12,
        COLLEPEDIA_STATE_PAGE_DONE_OPENING = 13,
        COLLEPEDIA_STATE_PAGE_DONE = 14,
        COLLEPEDIA_STATE_PAGE_DONE_CLOSING = 15,
        COLLEPEDIA_STATE_WAIT_PAGE_REWARD = 16
    };

    bool OnFileEvent(CEventFile* pEventFile);

    ~CCollepedia();
    CCollepedia();
    void startLoads();
    void freeAllRes();
    void reqCloseVw();
    void cursorLeft();
    void cursorRight();
    void cursorUp();
    void cursorDown();
    void onCancel();
    int canClaim();
    int winIsReady();
    void beginOpenS();
    void drawWindow(nw4r::lyt::DrawInfo* drawInfo);
    void setPageVis();
    void refreshPage();
    void setSelTxt();
    void refreshCur();
    void nextCatPg();
    void prevCatPg();
    void enterBrows();
    void waitOutro();
    void enterIdle();
    void enabDetCur();
    void enterDetail();
    void openComplete();
    void playTblSe();
    void waitIntro();
    void doFrameUpd();
    int getInputOk();
    void onConfirm();
    int isOverlay();
    u32 isBusy();
    void tryShow();
    void setSlotTex(u8 slot, u8 state);
    void setSlotIcn(u8 slot, u8 state, u16 icon);
};

u32 GetItemMulti_IsActiveFlag();
extern BdatHeader* gpClpCollectMsgTable;
extern BdatHeader* gpClpItemMsgTable;

#include "kyoshin/KyoshinHeap.hpp"

#include "kyoshin/cf/CtrlRemoteApi.hpp"
#include "kyoshin/cf/CItemBlockApi.hpp"
