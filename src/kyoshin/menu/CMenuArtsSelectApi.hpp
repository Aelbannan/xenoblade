#pragma once

#include <types.h>

// Light owner header for CMenuArtsSelect's free-function API and its
// confirmed-selection record. It stays separate from CMenuArtsSelect.hpp,
// which pulls the full monolib CScn; that clashes with the minimal CScn the
// battle controllers see through kyoshin/harness_catalog.hpp.

class CMenuArtsSelect;
class CProcess;
class CScn;

// The confirmed selection (CMenuArtsSelect +0x7C). All three bytes are -1
// while nothing is selected. Written on confirm and read by the controllers
// (CtrlPc, CtrlRemote), the chain timer and the chain menu.
struct CArtsSelectState {
    CArtsSelectState() : mKind(-1), mIndex(-1), mTarget(-1) {}

    void set(s8 kind, s8 index, s8 target) {
        mKind = kind;
        mIndex = index;
        mTarget = target;
    }

    s8 mKind;   // 0x0: 0 = pad action (talent page), 1 = arts slot
    s8 mIndex;  // 0x1: pad-action mode or arts slot; -1 = none
    s8 mTarget; // 0x2: chosen party target, or -1
};

void CMenuArtsSelect_clearArtsRef();
void CMenuArtsSelect_setDisabled();
bool CMenuArtsSelect_isFinished();
CMenuArtsSelect* CMenuArtsSelect_getInstance();
bool CMenuArtsSelect_isCreated();
int CMenuArtsSelect_IsAvailable();
int CMenuArtsSelect_isInteractable();
CArtsSelectState* CMenuArtsSelect_getSelectState();
int CMenuArtsSelect_isNotReady();
CMenuArtsSelect* CMenuArtsSelect_CreateMenu(CProcess* parent, CScn* scn);
void CMenuArtsSelect_CreateArtsRef();
void CMenuArtsSelect_ResetSlotAnims();
