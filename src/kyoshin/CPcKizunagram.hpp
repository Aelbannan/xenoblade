#pragma once

#include <types.h>
#include "monolib/device/CDeviceFont.hpp"
#include "kyoshin/code_80135FDC_Bdat.hpp"

#include "monolib/lib/CLayoutRegion.hpp"
#include "monolib/device/CFileHandle.hpp"
#include "monolib/work/CEventFile.hpp"
#include "monolib/work/IWorkEvent.hpp"

#include <nw4r/lyt.h>
#include "kyoshin/plugin/ocBdat.hpp"
#include "kyoshin/code_80135FDC_Lyt.hpp"
#include "kyoshin/code_80135FDC_State.hpp"
#include "kyoshin/cf/object/CActorParamStatusTable.hpp"

// The cursor on a character.
class CPcKizunaCur {
public:
    CPcKizunaCur(nw4r::lyt::ArcResourceAccessor* accessor);
    virtual ~CPcKizunaCur();

    void initLayout();
    void update();
    void destroyLayout();
    void advanceSwapAnim();
    void setPos(nw4r::math::VEC3 pos);

    nw4r::lyt::ArcResourceAccessor* mAccessor; // 0x04
    nw4r::lyt::Layout* mpLayout;              // 0x08
    nw4r::lyt::AnimTransform* mpAnim0;        // 0x0C
    nw4r::lyt::AnimTransform* mpAnim1;        // 0x10
    u8 mState;                                // 0x14 0 loop, 1 swap animation
    u8 mIdle;                                 // 0x15 no swap animation runs
    u8 mField16;                              // 0x16
};

// The affinity chart of the party.
class CPcKizunagram : public IWorkEvent {
public:
    CPcKizunagram();
    virtual ~CPcKizunagram();
    virtual bool OnFileEvent(CEventFile* event);

    CLayoutRegion mMemRegion;             // 0x04
    CFileHandle* mFileHandle;                 // 0x14
    nw4r::lyt::ArcResourceAccessor* mArcRes;  // 0x18
    nw4r::lyt::Layout* mLayout;               // 0x1C
    nw4r::lyt::AnimTransform* mAnimTransform; // 0x20
    u8 mActive;                               // 0x24 - active flag
    u8 mState;                                // 0x25 - sub-state (0=hidden, 1=opening, 2=open, 3=closing)
    u8 mIsHidden;                             // 0x26 - set externally to hide/show
    u8 mIsOpen;                               // 0x27 - 1 when in stable visible state (state 2)
    s8 mCursorRow; // 0x28 row of JNL_PCrelatelist under the cursor, from 0
    CPcKizunaCur mKizunaCur;                  // 0x2C
    u8 mPulseState;                           // 0x44 0 rise, 1 fall
    f32 mPulseFrame;                          // 0x48 frames in that state
    int isHidden();
    void updateMainState();
    void term();
    int isOpen();
    void beginFileRead();
    void refreshRows();
    void stepRow(u32 isBack);
    void placeCursor();
    void finishOpening();
    void tickPulse();
    void finishClosing();
    void pulseRise();
    void pulseFall();
    void updateMoodIcons(u32 value);
    int checkMappedRowValid(BdatHeader* table, int val);
    int checkRowHighlight(BdatHeader* table, int id);
    int checkRowAvailable(BdatHeader* table, int id);
    void draw(nw4r::lyt::DrawInfo* drawInfo);
    void open();
    void close();
    void cursorUp();
    void cursorDown();
    void cursorPageUp();
    void cursorPageDown();

    void buildRowLookup();
};

// One slot, packed by CPcKizunaCompact::pack.
struct CPcKizunaCompactSlot {         // 0xD bytes
    u8 bytes[0xD];
};

// All slots, packed.
struct CPcKizunaCompact {             // 0xAD bytes

    void pack(cf::CActorParamStatusTable* src);
    void unpack(cf::CActorParamStatusTable* dst);
    CPcKizunaCompactSlot slots[0xb];  // 0x00 .. 0x8E
    u8 _pad8F;                        // 0x8F
    u32 mLinkPoints;                   // 0x90 (from mLinkPoints)
    u8 mRowSp[0x14];                  // 0x94 .. 0xA7 (from mRowSp)
    u32 mActiveSlot;                   // 0xA8
};

#include "kyoshin/cf/CtrlRemoteApi.hpp"
#include <stdio.h>

