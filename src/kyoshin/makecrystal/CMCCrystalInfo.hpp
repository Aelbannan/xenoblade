#pragma once

#include <types.h>
#include "monolib/lib/CLayoutRegion.hpp"
#include "monolib/work/IWorkEvent.hpp"
#include "monolib/device/CDeviceFile.hpp"
#include "kyoshin/code_80135FDC_Lyt.hpp"
#include "kyoshin/CItemBoxGrid_Color.hpp"
#include "kyoshin/code_80135FDC_State.hpp"
#include "kyoshin/makecrystal/CMCCrystalData.hpp"

// Texts of one crystal: BuildItemBuf fills it, ShowSlots shows it.
struct CrystalItemBuf {
    u8 count;          // 0x00 rank
    u8 pad00[3];       // 0x01
    char* str;         // 0x04 rank name
    char* names[4];    // 0x08 skill names
    u32 pad18;         // 0x18
    u8 flags[4];       // 0x1c skill values
    u8 pad_20;         // 0x20
    u8 storedEntryCount;   // 0x21 number of skills
    u8 pad22[2];       // 0x22 (size 0x24)
};

#include "kyoshin/cf/CItemImpl.hpp"

// Shows what the crystal under the cursor is and which skills it holds.
class CMCCrystalInfo : public IWorkEvent {
public:
    CMCCrystalInfo();
    virtual ~CMCCrystalInfo();
    virtual bool OnFileEvent(CEventFile* pEventFile);

    void LoadLayouts();
    void StepState();
    void DrawLayout(nw4r::lyt::DrawInfo* drawInfo);
    void Teardown();
    void Open();
    void Close();
    void PlayOut();
    void PlayBox();
    void PlayBoxBack();
    void ShowItem(u16 itemNo, CItemData* item);
    void FillSlot(u8 idxBase, u16 skillId, u16 value, u8 fromCursor);
    void ClearSlots();
    nw4r::math::VEC3 GetListPanePos(u32 paneIdx);
    void StepIn();
    void StepInfoIn();
    void StepInfoOut();
    void StepInBack();
    void StepOut();
    void StepBox();
    void StepBoxBack();
    CrystalItemBuf BuildItemBuf(u16 data, CItemData* item);
    void ShowSlots(u16 itemId, CItemData* item);
    void ClearTexts();
    void BindInAnim();
    void BindInfoAnim();
    void BindBoxAnim();
    void BindOutAnim();

    /* 0x00 */
    /* 0x04 */ CLayoutRegion mMemRegion1;
    /* 0x14 */ CLayoutRegion mMemRegion2; // icon archive
    /* 0x24 */ CFileHandle* mFileHandle1; // menu/jp/McCrystalInfo.arc
    /* 0x28 */ CFileHandle* mFileHandle2; // menu/jp/tpl/CrystalIcon.arc
    /* 0x2C */ nw4r::lyt::ArcResourceAccessor* mArcResAccessor;
    /* 0x30 */ nw4r::lyt::ArcResourceAccessor* mIconArcResAccessor;
    /* 0x34 */ nw4r::lyt::Layout* mLayout;
    /* 0x38 */ nw4r::lyt::AnimTransform* mAnimIn; // "_in"
    /* 0x3C */ nw4r::lyt::AnimTransform* mAnimInfoIn; // "_info_in"
    /* 0x40 */ nw4r::lyt::AnimTransform* mAnimBox; // "_box"
    /* 0x44 */ nw4r::lyt::AnimTransform* mAnimOut; // "_out"
    /* 0x48 */ u8 mLoaded;
    /* 0x4C */ s32 mState; // a State
    /* 0x50 */ bool mReady;
    /* 0x51 */ bool mIdle; // no animation runs
    bool isReady() const;

    void activateIfReady();
    /* 0x52 */ s16 pad_52[4];              // not touched by this class
    /* 0x5A */ s16 pad_5A[4];              // not touched by this class
    // Named after the animation that runs (name-guess).
    enum State {
        CRYSTAL_INFO_CLOSED = 0,
        CRYSTAL_INFO_IN = 1,
        CRYSTAL_INFO_INFO_IN = 2,
        CRYSTAL_INFO_OPEN = 3,
        CRYSTAL_INFO_INFO_OUT = 4,
        CRYSTAL_INFO_IN_BACK = 5,
        CRYSTAL_INFO_OUT = 6,
        CRYSTAL_INFO_BOX = 7,
        CRYSTAL_INFO_BOX_BACK = 8
    };
};

namespace nw4r { namespace lyt { class DrawInfo; } }

// TEV colours of name and value in a row of the list: the layout's own, and for the crystal under the cursor. name-guess
extern CColorS10 sSkillNameBlack;
extern CColorS10 sSkillNameWhite;
extern CColorS10 sCursorSkillNameBlack;
extern CColorS10 sCursorSkillNameWhite;
extern CColorS10 sSkillValueBlack;
extern CColorS10 sSkillValueWhite;
extern CColorS10 sCursorSkillValueBlack;
extern CColorS10 sCursorSkillValueWhite;

