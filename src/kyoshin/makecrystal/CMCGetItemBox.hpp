#pragma once

#include "kyoshin/cf/CfBdat.hpp"

#include <types.h>
#include "kyoshin/CBaseCur.hpp"
#include "kyoshin/CSysWin.hpp"
#include "kyoshin/CItemBoxInfo.hpp"
#include <cstring>
#include "monolib/lib/UnkClass_8045F564.hpp"
#include "monolib/util/FixStr.hpp"
#include "monolib/work/IWorkEvent.hpp"
#include "kyoshin/code_80135FDC_Bdat.hpp"
#include "kyoshin/code_80135FDC_Lyt.hpp"
#include "kyoshin/code_80135FDC_State.hpp"
#include "kyoshin/CUICfManager_Res.hpp"

struct CTagProcessor;

class CFileHandle;

namespace nw4r { namespace math { struct VEC3; } }
namespace nw4r { namespace lyt {
class AnimTransform;
class ArcResourceAccessor;
class Layout;
class Pane;
} }

// The items shown by CMCGetItemBox: those of one type in the caller's list, on pages of thirty.
// (name-guess)
struct CMCGetItemList {
    // Position in the item list; -1 marks an unused place.
    struct Index {
        s16 value;

        Index() : value(-1) {}
    };

    CMCGetItemList();
    ~CMCGetItemList();

    void set(u16 itemType, CItemData* items, u8 itemCount);
    void nextPage();
    void prevPage();
    // The index counts the places of the current page.
    u16 getItemId(u32 index);
    CItemData* getItem(u32 index);
    s8 getRank(u32 index);
    char* getName(u16 index);
    char* getComment(u16 index);

    Index mIndices[0x80];           // 0x000
    u16 mCount;                     // 0x100
    u8 mItemType;                   // 0x102 3 is a gem, 9 a crystal
    u8 mPageCount;                  // 0x103
    s8 mPage;                       // 0x104
    ml::FixStr<64> mName;           // 0x108
    ml::FixStr<128> mComment;       // 0x14C
    CItemData* mItems;              // 0x1D0
    u8 mItemCount;                  // 0x1D4
};

// Item-impl virtual interface returned by CItem_initItemImplInstances (owner).
#include "kyoshin/cf/CItemImpl.hpp"
#include "kyoshin/plugin/ocBdat.hpp"

// The list of the gems or crystals gained in the crystal menu, with the details of the item under
// the cursor and a button that takes them all.
class CMCGetItemBox : public IWorkEvent {
public:
    enum State {
        ITEM_BOX_STATE_CLOSED = 0,
        ITEM_BOX_STATE_OPEN = 1,
        ITEM_BOX_STATE_OPEN_INFO = 2,
        ITEM_BOX_STATE_OPENED = 3,
        ITEM_BOX_STATE_CLOSE_INFO = 4,
        ITEM_BOX_STATE_CLOSE = 5
    };

    CMCGetItemBox();
    virtual ~CMCGetItemBox();
    virtual bool OnFileEvent(CEventFile* pEventFile);

    int isSettled();
    int isInInfo();
    void loadFiles();
    void update();
    void draw(nw4r::lyt::DrawInfo* di);
    void term();
    int isLoaded();
    void open(u16 itemType, CItemData* entries, u8 count);
    void close();
    void moveLeft();
    void moveRight();
    void moveUp();
    void moveDown();
    void nextPage();
    void prevPage();
    void cancel();
    void closeSysWin();
    u32 checkTakeAll();
    void takeAll();
    void setButtonCursorVisible(u8 visible);
    void inspect();
    u32 getKeyHelpId();
    void stepInfoOpenAnim();
    void stepOpenAnim();
    void stepInfoCloseAnim();
    void stepCloseAnim();
    void checkLoaded();
    void setIconBase(u32 idx, CItemData* entry, u8 n);
    void setIcon(u32 idx, CItemData* entry, u8 n);
    void setRankText(int rank, u32 idx);
    void setItems(u16 itemType, CItemData* entries, u8 count);
    void showPage();
    void showItem();
    void moveCursor();

    UnkClass_8045F564 mMemRegion;                       // 0x04
    UnkClass_8045F564 mIconMemRegion;                   // 0x14
    CFileHandle* mLayoutFile;                           // 0x24
    CFileHandle* mIconFile;                             // 0x28
    CFileHandle* mItemBdatFile;                         // 0x2C
    CFileHandle* mMesBdatFile;                          // 0x30
    u8* mMesBdatData;                                   // 0x34 from the memory manager
    nw4r::lyt::ArcResourceAccessor* mArcAccessor;       // 0x38
    nw4r::lyt::ArcResourceAccessor* mIconArcAccessor;   // 0x3C
    nw4r::lyt::Layout* mLayout;                         // 0x40
    nw4r::lyt::AnimTransform* mAnimIn;                  // 0x44
    nw4r::lyt::AnimTransform* mAnimInfoIn;              // 0x48
    u8 mIsActive;                                       // 0x4C
    u8 mState;                                          // 0x4D
    CTagProcessor* mTagProc;                            // 0x50
    u8 mIsLoaded;                                       // 0x54
    u8 mIsSettled;                                      // 0x55 no animation is running
    CCur07 mCursor;                                     // 0x58
    CCur09 mPageArrows;                                 // 0x70 drawn when there is more than one page
    CCur16 mButtonCursor;                               // 0x88
    CCur18 mInfoCursor;                                 // 0xA0
    CSysWin mSysWin;                                    // 0xB8 help text of a detail
    CItemBoxInfo mItemInfo;                             // 0xF4
    s8 mRow;                                            // 0x300 0 to 9
    s8 mColumn;                                         // 0x301 0 to 2, -1 on the button
    u8 field_302;                                       // 0x302
    u8 mInInfo;                                         // 0x303 the cursor is in the details
    s8 mInfoRow;                                        // 0x304 0 to 2
    s8 mInfoColumn;                                     // 0x305 0 to 3
    nw4r::math::VEC3 mPageCursorPos;                    // 0x308 where the page mark stands for page 1
    CMCGetItemList mList;                               // 0x314
};

// Item-impl virtual interface returned by CItem_initItemImplInstances (owner).
#include "kyoshin/cf/CItemImpl.hpp"
#include "kyoshin/plugin/ocBdat.hpp"

// CItem_initItemImplInstances: canonical decl from CfGameManager.hpp.
#include "kyoshin/CItemBoxGridApi.hpp"
#include "kyoshin/cf/CItemBlockApi.hpp"
// Message/item BDAT handles cached by CMCGetItemBox::OnFileEvent (defined in CMCGetItemBox.cpp).
extern BdatHeader* sCrystalItemTable;
extern BdatHeader* sCrystalMesTable;
extern BdatHeader* sItemMesTable;
