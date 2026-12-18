#pragma once

#include <types.h>
#include "monolib/lib/UnkClass_8045F564.hpp"
#include "monolib/work/CEventFile.hpp"
#include "monolib/device/CFileHandle.hpp"
#include "monolib/work/IWorkEvent.hpp"
#include "kyoshin/CSysWin.hpp"

#include <nw4r/lyt.h>

/*
  Skip-timer widget backing data. Used by CMenuSkipTimer for cutscene skip UI.

  Two layout-compatible (non-polymorphic) classes, matching the CBgTex/CBattery
  pattern: 0x0 holds a manually-set vtable pointer; retail dtors do not reset it
  (so the classes must NOT be virtual here, or MWCC would emit a vtable store).

  CSkipTimer owns a memory region, nw4r layout/animation handles, state flags,
  a CSysWin panel blob (0x3C bytes at +0x34), and a nested CSkipTimer2 sub-
  controller (0x28 bytes at +0x70). Total size 0x98 bytes.
*/

// Abstract class matching vtable slot 2 (offset 0x8) of the object that
// CSkipTimer2::mField18 points to. Pure virtual so MWCC emits no vtable.
class UnkObjField18 {
public:
    virtual void vf2(int) = 0;  // slot 2 (0x08) - release-style virtual
};

class CSkipTimer2 {
public:
    CSkipTimer2(void* parent = nullptr);
    virtual ~CSkipTimer2();

    /* 0x04 */ UnkClass_8045F564 mMemRegion;  // scratch region for layout build
    /* 0x14 */ void* mParent;            // parent handle, set at construction
    /* 0x18 */ UnkObjField18* mField18;  // object released via vtable[2]
    /* 0x1C */ nw4r::lyt::AnimTransform* mAnimTransform;
    /* 0x20 */ u8 mField20;              // init 0
    /* 0x21 */ u8 mField21;              // init 0
    /* 0x22 */ u8 mField22;              // init 0
    /* 0x23 */ u8 mField23;              // init 1
    /* 0x24 */ u8 mField24;              // init 0
};
// Total size: 0x28 bytes

class CSkipTimer : public IWorkEvent {
public:
    CSkipTimer();
    virtual ~CSkipTimer();

    virtual bool OnFileEvent(CEventFile* pEventFile);

    // Returns the skip-timer active flag at +0x30.
    u8 getActive() const { return mActive; }

    // --- member fields ---
    /* 0x04 */ UnkClass_8045F564 mMemRegion;      // scratch region for layout build
    /* 0x14 */ CFileHandle* mFileHandle;          // file handle, freed in CSkipTimerTeardown
    /* 0x18 */ nw4r::lyt::Layout* mLayout;        // layout 1 (pane stamping / accessor release)
    /* 0x1C */ nw4r::lyt::Layout* mLayout2;       // layout 2 (draw + animation binding)
    /* 0x20 */ nw4r::lyt::AnimTransform* mAnimTransform20;
    /* 0x24 */ nw4r::lyt::AnimTransform* mAnimTransform24;
    /* 0x28 */ u8 mField28;                       // init 0
    /* 0x29 */ u8 mField29;                       // init 0
    /* 0x2A */ u8 mField2A;                       // init 0
    /* 0x2B */ u8 mField2B;                       // init 1
    /* 0x2C */ s16 mField2C;                      // init 0 (switch key)
    /* 0x2E */ s16 mField2E;                      // init 0
    /* 0x30 */ u8 mActive;                        // active flag; init 0, read by getActive
    /* 0x34 */ CSysWin mSysWin;
    /* 0x70 */ CSkipTimer2 mSkipTimer2;
    void OnFwdGate();
    void ReengageInput();
    void EndSkip();
    void OnReverseDone();
    void ActivateSkipUI();
    void LockSkipButton();
    void UpdateSlotFrame();

    enum SkipState {
        SKIP_STATE_IDLE = 0,
        SKIP_STATE_FWD_GATE = 1,
        SKIP_STATE_REENGAGE = 2,
        SKIP_STATE_HOLD = 3,
        SKIP_STATE_LEAVE_SKIP = 4,
        SKIP_STATE_REVERSE_DONE = 5,
        SKIP_STATE_ACTIVATE_UI = 6,
        SKIP_STATE_LOCK_SKIP = 7
    };
};
// Total size: 0x98 bytes (verified via CMenuSkipTimer mTimerData[0x98])

// Free functions owned by this TU. Retail emits these with bare C names, so
// each has one C-linkage declaration here rather than a per-caller copy.
void CSkipTimer2RebuildLayout(CSkipTimer2* timer);
void CSkipTimer2DriveState(CSkipTimer2* timer);
void CSkipTimer2Reset(CSkipTimer2* timer);
void CSkipTimer2Start(CSkipTimer2* timer, u8 arg);
void CSkipTimer2HoldRelease(CSkipTimer2* timer, u8 arg);
void CSkipTimerStampSlotText(CSkipTimer2* timer, int arg1, int arg2);
void CSkipTimer2OnFwdDone(CSkipTimer2* timer);
void CSkipTimer2OnRewindDone(CSkipTimer2* timer);
void CSkipTimer2OnSlotChangeRewindDone(CSkipTimer2* timer); // name-guess: state 4, rewinds then selects the new slot pane
void CSkipTimer2OnAdvanceEnd(CSkipTimer2* timer);
void CSkipTimer2MarkActive(CSkipTimer2* timer);
void CSkipTimer2RebindAnim(CSkipTimer2* timer);
void CSkipTimer2SelectSlotPane(CSkipTimer2* timer, u8 arg);

void CSkipTimer_BeginLoad(CSkipTimer* timer);
void CSkipTimerTick(CSkipTimer* timer);
void CSkipTimerDraw(CSkipTimer* timer, nw4r::lyt::DrawInfo* drawInfo);
void CSkipTimerTeardown(CSkipTimer* timer);
int CSkipTimerIsReady(CSkipTimer* timer);
int CSkipTimerGetSkipButton(CSkipTimer* timer);
int isSkipActive(CSkipTimer* timer);
void CSkipTimerNextKey(CSkipTimer* timer);
void CSkipTimerPrevKey(CSkipTimer* timer);
void CSkipTimerFlagButton(CSkipTimer* timer);
void CSkipTimerLeaveSkip(CSkipTimer* timer);
void CSkipTimerConfirmSkip(CSkipTimer* timer);
void CSkipTimerEngageSkip(CSkipTimer* timer);
int CSkipTimerIsEngaged(CSkipTimer* timer);
void CSkipTimerActivateTimer(CSkipTimer* timer);
int CSkipTimerMapKeyToAction(CSkipTimer* timer);
void CSkipTimerBindAnim20(CSkipTimer* timer);
void CSkipTimerBindAnim24(CSkipTimer* timer);
