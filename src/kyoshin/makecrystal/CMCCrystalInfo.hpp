#pragma once

#include <types.h>
#include "monolib/lib/UnkClass_8045F564.hpp"
#include "monolib/work/IWorkEvent.hpp"
#include "monolib/device/CDeviceFile.hpp"
#include "kyoshin/code_80135FDC_Lyt.hpp"
#include "kyoshin/CItemBoxGrid_Color.hpp"
#include "kyoshin/code_80135FDC_State.hpp"
#include "kyoshin/CUICfManager_Res.hpp"
#include "kyoshin/makecrystal/CMCCrystalData.hpp"





// Crystal result buffer written by MCCrystal_BuildItemBuf and consumed by
// CMCCrystalInfo::ShowSlots. Sized 0x24; the caller copies it wholesale.
struct CrystalItemBuf {
    u8 count;          // 0x00 number of matching crystal items
    u8 pad00[3];       // 0x01
    char* str;         // 0x04 description string
    char* names[4];    // 0x08 item name pointers (valid up to count)
    u32 pad18;         // 0x18
    u8 flags[4];       // 0x1c per-item flags
    u8 field20;        // 0x20
    u8 storedEntryCount;   // 0x21 running count of stored entries
    u8 pad22[2];       // 0x22 (size 0x24)
};

// Item-impl virtual interface returned by CItem_initItemImplInstances (owner).
#include "kyoshin/cf/CItemImpl.hpp"

/* Crystal info for the makecrystal UI. Manages crystal information display
   state. Inherits from IWorkEvent for file-load callbacks. */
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
    void ShowItem(u16 arg4, CItemData* item);
    void FillSlot(u8 idxBase, u16 skillId, u16 value, u8 dimmed);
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
    void ShowSlots(u16 arg2, CItemData* item);
    void ClearTexts();
    void BindInAnim();
    void BindInfoAnim();
    void BindBoxAnim();
    void BindOutAnim();

    /* 0x00 */ // IWorkEvent base (vptr)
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
    /* 0x50 */ u8 mReady;
    /* 0x51 */ u8 mIdle; // no animation runs
    int isReady() const;
    /* 0x52 */ s16 mUnk52[4];              // not touched by this class's code (copied by
    /* 0x5A */ s16 mUnk5A[4];              // CMCCrystalBox's implicit assignment)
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


// ---------------------------------------------------------------------------
// Imports. All retail names here are unmangled, so plain global C++ (MWCC


// GXColorS10-style shared slot colours (4 s16 channels each); the alpha
// channel is refreshed from the layout panes during file load.
extern CColorS10 sPane1Color0;
extern CColorS10 sPane1Color1;
extern CColorS10 sPane1Alpha0;
extern CColorS10 sPane1Alpha1;
extern CColorS10 sPane2Color0;
extern CColorS10 sPane2Color1;
extern CColorS10 sPane2Alpha0;
extern CColorS10 sPane2Alpha1;

// Cross-TU imports with unmangled retail symbols (C linkage required so call
// relocs bind to the retail names, not MWCC-mangled C++ forms).
// CItem_initItemImplInstances: owner declaration in kyoshin/cf/CItem.hpp.
