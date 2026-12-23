#pragma once

#include "kyoshin/cf/CfBdat.hpp"

#include <types.h>
#include "monolib/work/IWorkEvent.hpp"
#include "kyoshin/CEquipItemBox.hpp"
#include "kyoshin/plugin/ocBdat.hpp"  // getBdatStringColumnValue
#include "kyoshin/code_80135FDC_Lyt.hpp"
#include "kyoshin/CBaseCur.hpp"
#include "monolib/lib/UnkClass_8045F564.hpp"
#include "kyoshin/code_80135FDC_State.hpp"
#include "kyoshin/CItemBoxInfo.hpp"
#include "kyoshin/cf/CtrlObjectParamSymbols.hpp"  // cf::CtrlObjectParamEntry (owner)

namespace nw4r {
namespace lyt {
    class AnimTransform;
    class DrawInfo;
    class Pane;
}
namespace math {
    struct VEC3;
}
}

/* CEquipChange - equip-change page of the party-state window (embedded in
   CPartyStateWin at +0x4150, retail size 0x2A58). Retail vtable
   lbl_eu_80535688: RTTI "CEquipChange", ~CEquipChange, IWorkEvent slots,
   OnFileEvent at +0x10; base list names IWorkEvent. Member order and types
   from the dtor's member-destructor calls (+0x2B0, +0xA4, +0x80, +0x68,
   +0x50, +0x14, +0x04). */
class CEquipChange : public IWorkEvent {
public:
    CEquipChange();
    virtual ~CEquipChange();
    virtual bool OnFileEvent(CEventFile*);

    void LoadFiles();
    void AdvanceScreen();
    void DrawLayouts(nw4r::lyt::DrawInfo* drawInfo);
    void CleanupFiles();
    int GetSelWhenReady();
    u32 IsActiveFlag();
    int CheckBoxOpen();
    int IsSortOrSubPage();
    int IsWeaponRow();
    int IsMenuBusy();
    int IsSubcurBusy();
    void InitScreen();
    void CloseScreen();
    void CursorPrev();
    void CursorNext();
    void CursorUp();
    void CursorRight();
    void ConfirmSort();
    void OpenSubPage();
    void ConfirmSelect();
    void RefreshCategory(u8 cat);
    int MapCursorToCat();
    int MapCursorToSlot();
    int RunMainFlow();
    int GetBoxCount();
    void ShowSubPanes(bool visible);
    void HandleEIBName();
    void TryCloseEIBRow();
    int GetLockedState();
    int GetMenuId();
    int GetEquippedResId(u32 param);
    u32 GetBoxTailByte();
    void OnAnim38ToSt2();
    void OnAnim3CToSt3();
    void OnAnim3CToSt5();
    void OnAnim38ToIdle();
    void OnAnim40ToSt7();
    void OnSubPageClose();
    void OnApplyToStA();
    void OnAnim40ToSt3();
    void MaybeRebuild();
    void RefreshCursorPos();
    void RebuildCursorList();
    CItemData* ResolveEquipItem();

    UnkClass_8045F564 mRegion04;              // 0x04
    UnkClass_8045F564 mRegion14;              // 0x14
    CFileHandle* field_24;                             // 0x24 - file handle 1
    CFileHandle* field_28;                             // 0x28 - file handle 2
    nw4r::lyt::ArcResourceAccessor* field_2C; // 0x2C - arc resource accessor
    nw4r::lyt::ArcResourceAccessor* field_30;                             // 0x30 - second arc resource accessor
    nw4r::lyt::Layout* field_34;                             // 0x34 - layout
    nw4r::lyt::AnimTransform* field_38;       // 0x38
    nw4r::lyt::AnimTransform* field_3C;       // 0x3C
    nw4r::lyt::AnimTransform* field_40;       // 0x40
    u8 field_44;                              // 0x44 - visible
    u32 field_48;                             // 0x48 - state
    u8 field_4C;                              // 0x4C
    u8 field_4D;                              // 0x4D - active
    CCur14 mCur14;                            // 0x50
    CCur15 mCur15;                            // 0x68
    CSubCur mSubCur;                          // 0x80
    s8 field_98;                              // 0x98 - cursor position
    u8 field_99;                              // 0x99 - party slot
    u8 mSlotMarks[8];                         // 0x9A
    CItemBoxInfo mItemBoxInfo;                // 0xA4
    CEquipItemBox mEquipItemBox;              // 0x2B0

    enum State {
        EQUIP_CHANGE_STATE_IDLE = 0,
        EQUIP_CHANGE_STATE_INIT = 1,
        EQUIP_CHANGE_STATE_OPEN_ANIM = 2,
        EQUIP_CHANGE_STATE_ACTIVE = 3,
        EQUIP_CHANGE_STATE_CLOSE_ANIM_A = 4,
        EQUIP_CHANGE_STATE_CLOSE_ANIM_B = 5,
        EQUIP_CHANGE_STATE_CONFIRM_ANIM = 6,
        EQUIP_CHANGE_STATE_ITEM_BOX = 7,
        EQUIP_CHANGE_STATE_ITEM_BOX_ACTIVE = 8,
        EQUIP_CHANGE_STATE_ITEM_BOX_CLOSING = 9,
        EQUIP_CHANGE_STATE_APPLY_ANIM = 10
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

// Color/sound palette entries initialised by __sinit_\CEquipChange_cpp.
extern CColorS10 sEquipCursorSrcColorA;
extern CColorS10 sEquipCursorSrcColorB;
extern CColorS10 sEquipCursorColorA0;
extern CColorS10 sEquipCursorColorB0;
extern CColorS10 sEquipCursorColorA1;
extern CColorS10 sEquipCursorColorB1;

// Global equip-page flag (sdata), cleared by CEquipChange::CleanupFiles.
extern nw4r::lyt::ArcResourceAccessor* sEquipChangeAccessor;

#include "kyoshin/cf/CtrlRemoteApi.hpp"

extern "C" void* getCfObjectPc__FPQ22cf12CfObjectMove(void* objMove);
