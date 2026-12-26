#pragma once

#include <types.h>

#include "kyoshin/IUICf.hpp"
#include "monolib/work/IWorkEvent.hpp"
#include "monolib/scn/IScnRender.hpp"
#include "monolib/lib/CLayoutRegion.hpp"

namespace nw4r {
namespace lyt {
class Layout;
class Pane;
class AnimTransform;
} // namespace lyt
} // namespace nw4r

class CScn;

// Entry kinds (name-guesses, after the table each kind's text comes from).
enum GetItemType {
    kGetItemNone,
    kGetItemItem,   // item name or given text
    kGetItemBattle, // MNU_battle row
    kGetItemAward,  // JNL_playaward row
};

// One message that waits.
struct GetItemEntry {
    u8 type;         // 0x00 GetItemType
    char name[0x40]; // 0x01 the text
    u8 rowId;        // 0x41 row for the name, 0 for kGetItemItem
}; // 0x42 bytes

// The message that tells what was received.
class CMenuGetItem : public IUICf, public IWorkEvent, public IScnRender {
public:
    CMenuGetItem(CScn* parent, u32 itemId); // an item
    CMenuGetItem(CScn* parent, const char* text); // a text
    CMenuGetItem(CScn* parent, u32 rowId, u32 isAward); // a play award or a battle message
    virtual ~CMenuGetItem();

    virtual void Init();
    virtual void Term();
    virtual void Move();
    virtual void cbRenderBefore(CScn* scene);

    static CMenuGetItem* createItem(CProcess* registParent, CScn* parent, u32 itemId);
    static CMenuGetItem* createText(CProcess* registParent, CScn* parent, const char* text);
    static CMenuGetItem* createRow(CProcess* registParent, CScn* parent, u32 rowId, u32 isAward);
    static bool isCreated();
    static CMenuGetItem* sInstance;

    void addItem(u32 itemId);
    void addText(const char* text);
    void addRow(int rowId, int isAward);
    void stepOut();

    static bool isWaiting();
    static void requestRemove();

    /* 0x60 */ CScn* mScn;
    /* 0x64 */ CLayoutRegion mMemRegion;
    /* 0x74 */ nw4r::lyt::Layout* mLayout;
    /* 0x78 */ nw4r::lyt::AnimTransform* mAnimIn; // "_in"
    /* 0x7C */ nw4r::lyt::Pane* mTitlePanes[3]; // pic_title, pic_title01, pic_title02: one per GetItemType
    /* 0x88 */ u8 mState; // a State
    /* 0x8C */ f32 mTimer;
    /* 0x90 */ bool mWaitSideInfo; // name-guess
    /* 0x94 */ u32 mItemId; // given to createItem
    /* 0x98 */ const char* mText; // given to createText
    /* 0x9C */ u8 mRowId; // row for the name, given to createRow
    /* 0x9D */ u8 mIsAward; // the row is one of JNL_playaward instead of MNU_battle
    /* 0x9E */ GetItemEntry mItems[8];
    /* 0x2AE */ u8 mItemCount;
    /* 0x2AF */ u8 mType; // GetItemType shown
    /* 0x2B0 */ u16 mExp;
    // Named after the animation that runs (name-guess).
    enum State {
        GET_ITEM_WAIT = 0, // for the side info window (CMenuGetItem::isWaiting)
        GET_ITEM_IN = 1,
        GET_ITEM_SHOW = 2,
        GET_ITEM_OUT = 3
    };
}; // size: 0x2B4
