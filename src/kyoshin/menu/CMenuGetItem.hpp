#pragma once

#include <types.h>

#include "kyoshin/IUICf.hpp"
#include "monolib/work/IWorkEvent.hpp"
#include "monolib/scn/IScnRender.hpp"
#include "monolib/lib/UnkClass_8045F564.hpp"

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

// One get-item entry (stride 0x42 bytes). The item type byte gates whether
// the entry is shown, the name is a sprintf'd string, and the tail byte
// holds the BDAT row id given to AppendEntry (reused as the exp-lookup key
// for type-3 entries when the entry is displayed).
struct GetItemEntry {
    u8 type;         // 0x00 GetItemType
    char name[0x40]; // 0x01 sprintf target
    u8 bdatId;       // 0x41 BDAT row id (AppendEntry arg0; 0 for type-1)
}; // 0x42 bytes

/*
 * Get-item screen controller (IUICf task with IWorkEvent and IScnRender bases).
 *
 * Constructed through the three factories CMenuGetItem::createSingle/Variant/Multi.
 * Layout is 0x2B4 bytes (retail allocation size).
 */
class CMenuGetItem : public IUICf, public IWorkEvent, public IScnRender {
public:
    CMenuGetItem(CScn* parent, u32 arg);                    // single: arg -> mItemId, mType = 1
    CMenuGetItem(CScn* parent, const char* text);           // variant: text -> mText, mType = 1
    CMenuGetItem(CScn* parent, u32 arg0, u32 arg1);         // multi: args -> mRowId/9D, mType = 0
    virtual ~CMenuGetItem();

    virtual void Init();
    virtual void Term();
    virtual void Move();
    virtual void cbRenderBefore(CScn* scene);

    static CMenuGetItem* createSingle(CProcess* registParent, CScn* parent, u32 arg);
    static CMenuGetItem* createText(CProcess* registParent, CScn* parent, const char* text);
    static CMenuGetItem* createMulti(CProcess* registParent, CScn* parent, u32 arg0, u32 arg1);
    static u32 isCreated();
    static CMenuGetItem* sInstance;

    void RefreshSingle(u32 arg);
    void RefreshVariant(const char* text);
    void AppendEntry(int arg0, int arg1);
    void TickDisplay();

    /* 0x60 */ CScn* mScn;
    /* 0x64 */ CLayoutRegion mMemRegion;
    /* 0x74 */ nw4r::lyt::Layout* mLayout;
    /* 0x78 */ nw4r::lyt::AnimTransform* mAnimIn; // "_in"
    /* 0x7C */ nw4r::lyt::Pane* mTitlePanes[3]; // pic_title, pic_title01, pic_title02: one per GetItemType
    /* 0x88 */ u8 mState; // a State
    /* 0x8C */ f32 mTimer;
    /* 0x90 */ u8 mWaitSideInfo; // name-guess
    /* 0x94 */ u32 mItemId; // given to createSingle
    /* 0x98 */ const char* mText; // given to createText
    /* 0x9C */ u8 mRowId; // row for the name, given to createMulti
    /* 0x9D */ u8 mIsAward; // the row is one of JNL_playaward instead of MNU_battle
    /* 0x9E */ GetItemEntry mItems[8];
    /* 0x2AE */ u8 mItemCount;
    /* 0x2AF */ u8 mType; // GetItemType shown
    /* 0x2B0 */ u16 mExp;
    // Named after the animation that runs (name-guess).
    enum State {
        GET_ITEM_WAIT = 0, // for the side info window (CMenuGetItem_isWaiting)
        GET_ITEM_IN = 1,
        GET_ITEM_SHOW = 2,
        GET_ITEM_OUT = 3
    };
}; // size: 0x2B4

// Get-item menu factories (us-8014aa68 / us-8014ab20 / us-8014abd8).
int CMenuGetItem_isWaiting();
void CMenuGetItem_requestRemove();
