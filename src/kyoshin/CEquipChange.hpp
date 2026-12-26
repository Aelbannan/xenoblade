#pragma once

#include "kyoshin/cf/CfBdat.hpp"

#include <types.h>
#include "monolib/work/IWorkEvent.hpp"
#include "kyoshin/CEquipItemBox.hpp"
#include "kyoshin/plugin/ocBdat.hpp"
#include "kyoshin/MenuUtil.hpp"
#include "kyoshin/CBaseCur.hpp"
#include "monolib/lib/CLayoutRegion.hpp"
#include "kyoshin/CItemBoxInfo.hpp"
#include "kyoshin/cf/object/CfObjectObj.hpp"

namespace nw4r {
namespace lyt {
    class AnimTransform;
    class DrawInfo;
}
}

// The page for changing equipment, a part of CPartyStateWin.
class CEquipChange : public IWorkEvent {
public:
    CEquipChange();
    virtual ~CEquipChange();
    virtual bool OnFileEvent(CEventFile*);

    void LoadFiles();
    void Update();
    void Draw(nw4r::lyt::DrawInfo* drawInfo);
    void UnloadFiles();
    bool IsReady();
    bool IsIdle();
    bool IsItemBoxOpen();
    bool IsMenuOrSlotSelectOpen();
    bool IsGemBoxOpen();
    bool IsMenuBusy();
    bool IsBusy();
    void Open();
    void Close();
    void CursorUp();
    void CursorDown();
    void CursorLeft();
    void CursorRight();
    void ToggleSortMenu();
    void Cancel();
    void ConfirmSelect();
    void ShowMember(u8 member);
    int GetCursorKind();
    int GetCursorGemSlot();
    int TakeOff();
    int TakeEquipChanged();
    void ShowMemberCursor(bool visible);
    void ShowDescription();
    void CursorToTabs();
    int GetCursorGemMark();
    int GetHelpRow();
    int GetEquippedItemNo(u32 ignoreCategory);
    bool IsEquipKept();
    void StepIn();
    void StepInfoIn();
    void StepInfoOut();
    void StepOut();
    void StepBoxIn();
    void StepBoxOpening();
    void StepBoxClosing();
    void StepBoxOut();
    void OnFileLoaded();
    void RefreshCursorPos();
    void RefreshEquipment();
    CItemData* GetCursorItem();

    CLayoutRegion mMemRegion;                           // 0x04 layout objects
    CLayoutRegion mIconMemRegion;                       // 0x14 objects of the icon archive
    CFileHandle* mArcFile;                              // 0x24 menu/jp/EquipChange.arc
    CFileHandle* mIconFile;                             // 0x28 menu/jp/tpl/CrystalIcon.arc
    nw4r::lyt::ArcResourceAccessor* mArcResAcc;         // 0x2C
    nw4r::lyt::ArcResourceAccessor* mIconArcResAcc;     // 0x30
    nw4r::lyt::Layout* mpLayout;                        // 0x34
    nw4r::lyt::AnimTransform* mAnimIn;                  // 0x38 "_in"
    nw4r::lyt::AnimTransform* mAnimInfoIn;              // 0x3C "_info_in"
    nw4r::lyt::AnimTransform* mAnimBoxIn;               // 0x40 "_box_in"
    u8 mLoaded;                                         // 0x44
    u32 mState;                                         // 0x48 a State
    bool mReady;                                        // 0x4C
    bool mIdle;                                         // 0x4D no opening or closing animation runs
    CCur14 mCur14;                            // 0x50
    CCur15 mCur15;                            // 0x68
    CSubCur mSubCur;                          // 0x80
    // The places of the panel: the equipment and the gem slots of each. name-guess
    enum CursorPlace {
        CURSOR_WEAPON = 0,
        CURSOR_WEAPON_GEM_1 = 1,
        CURSOR_WEAPON_GEM_2 = 2,
        CURSOR_WEAPON_GEM_3 = 3,
        CURSOR_HEAD = 4,
        CURSOR_HEAD_GEM = 5,
        CURSOR_BODY = 6,
        CURSOR_BODY_GEM = 7,
        CURSOR_ARM = 8,
        CURSOR_ARM_GEM = 9,
        CURSOR_WAIST = 10,
        CURSOR_WAIST_GEM = 11,
        CURSOR_LEGG = 12,
        CURSOR_LEGG_GEM = 13
    };

    s8 mCursor;                                         // 0x98 a CursorPlace
    u8 mPartyIndex;                                     // 0x99
    u8 mSlotMarks[8];                         // 0x9A a GemMark for each GemSlot from 1 on
    CItemBoxInfo mItemBoxInfo;                // 0xA4
    CEquipItemBox mEquipItemBox;              // 0x2B0

    // What is in a crystal slot. name-guess
    enum GemMark {
        GEM_MARK_NONE = 0, // the equipment does not have the slot
        GEM_MARK_EMPTY = 1,
        GEM_MARK_FIXED = 2, // the crystal belongs to the equipment
        GEM_MARK_SET = 3
    };

    // Result of TakeOff. name-guess
    enum TakeOffResult {
        TAKE_OFF_NONE = 0,
        TAKE_OFF_EQUIPMENT = 1,
        TAKE_OFF_FIXED_GEM = 2, // not possible
        TAKE_OFF_GEM = 3
    };

    enum State {
        EQUIP_CHANGE_STATE_CLOSED = 0,
        EQUIP_CHANGE_STATE_IN = 1,
        EQUIP_CHANGE_STATE_INFO_IN = 2,
        EQUIP_CHANGE_STATE_OPEN = 3,
        EQUIP_CHANGE_STATE_INFO_OUT = 4,
        EQUIP_CHANGE_STATE_OUT = 5,
        EQUIP_CHANGE_STATE_BOX_IN = 6,
        EQUIP_CHANGE_STATE_BOX_OPENING = 7,
        EQUIP_CHANGE_STATE_BOX_OPEN = 8,
        EQUIP_CHANGE_STATE_BOX_CLOSING = 9,
        EQUIP_CHANGE_STATE_BOX_OUT = 10
    };
};

// Skill of one equipped gem.
struct CEqChCursorRec {
    CEqChCursorRec() : mSkillId(0), mValue(0) {}
    CEqChCursorRec(u16 skillId, int value) : mSkillId(skillId), mValue(value) {}
    void set(const CEqChCursorRec& other);

    u16 mSkillId;
    int mValue;
};

// TEV colours of txt_numNN: its own, a gem slot, a slot with a fixed gem.
extern CColorS10 sEquipNumberBlack;
extern CColorS10 sEquipNumberWhite;
extern CColorS10 sEquipGemSlotMarkBlack;
extern CColorS10 sEquipGemSlotMarkWhite;
extern CColorS10 sEquipFixedGemMarkBlack;
extern CColorS10 sEquipFixedGemMarkWhite;

extern nw4r::lyt::ArcResourceAccessor* sEquipChangeAccessor;

