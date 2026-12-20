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
    void OpenFromClosed();
    void PlayOutro();
    void PlayAnim4();
    void PlayAnim3A();
    void PlayAnim3B();
    void ShowItem(u16 arg4, CItemData* item);
    void FillSlot(u8 idxBase, u16 skillId, u16 value, u8 dimmed);
    void ClearSlots();
    nw4r::math::VEC3 GetListPanePos(u32 paneIdx);
    void StepIntro();
    void StepMain();
    void RewindMain();
    void RewindIntro();
    void StepAnim4();
    void StepAnim3();
    void RewindAnim3();
    CrystalItemBuf BuildItemBuf(u32 data, CItemData* item);
    void ShowSlots(u16 arg2, CItemData* item);
    void ClearTexts();
    void BindIntro();
    void BindMain();
    void BindAnim3();
    void BindAnim4();

    /* 0x00 */ // IWorkEvent base (vptr)
    /* 0x04 */ UnkClass_8045F564 mMemRegion1;
    /* 0x14 */ UnkClass_8045F564 mMemRegion2;
    /* 0x24 */ CFileHandle* mFileHandle1;
    /* 0x28 */ CFileHandle* mFileHandle2;
    /* 0x2C */ nw4r::lyt::ArcResourceAccessor* mArcResAccessor;
    /* 0x30 */ nw4r::lyt::ArcResourceAccessor* mIconArcResAccessor; // CrystalIcon.arc
    /* 0x34 */ nw4r::lyt::Layout* mLayout;
    /* 0x38 */ nw4r::lyt::AnimTransform* mAnimTransform1;
    /* 0x3C */ nw4r::lyt::AnimTransform* mAnimTransform2;
    /* 0x40 */ nw4r::lyt::AnimTransform* mAnimTransform3;
    /* 0x44 */ nw4r::lyt::AnimTransform* mAnimTransform4;
    /* 0x48 */ u8 mEnabled;                // Set when layout is ready; gates proc/draw
    /* 0x4C */ s32 mState;                 // State (0=inactive, 1/2/4-8=active steps)
    /* 0x50 */ u8 mIsActive;               // Active flag; set when layout initialised
    int isActive() const;
    /* 0x51 */ u8 mField51;                // Cleared when state transitions from 0->1
    /* 0x52 */ s16 mUnk52[4];              // not touched by this class's code (copied by
    /* 0x5A */ s16 mUnk5A[4];              // CMCCrystalBox's implicit assignment)
};

// Canonical declarations for the free helpers defined by CMCCrystalInfo.cpp.
// MWCC mangles these C++ names; callers must include this header rather than
// declaring flat extern "C" copies.
namespace nw4r { namespace lyt { class DrawInfo; } }


// ---------------------------------------------------------------------------
// Imports. All retail names here are unmangled, so plain global C++ (MWCC

// MWCC ctor/dtor/delete helpers below keep extern "C".
// ---------------------------------------------------------------------------
// Same-TU helpers; retail symbols are unmangled, so C linkage keeps both the
// definitions and the call relocs bound to the retail names.

// Imports whose retail symbols are unmangled (plain global C++ would be
// mangled by MWCC, e.g. CUICfManager_getPackedFont9C__Fv) -- C linkage keeps the call relocs
// bound to the retail names.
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
