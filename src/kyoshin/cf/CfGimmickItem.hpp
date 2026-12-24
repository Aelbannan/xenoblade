#pragma once

/**
 * @file CfGimmickItem.hpp
 * @brief cf::CfGimmickItem -- item gimmick entity class.
 *
 * CfGimmickItem extends CfGimmick to represent items that can be
 * picked up / collected in the game world (recovery items, key items,
 * etc.). Fields are populated from BDAT columns at construction.
 *
 * Base fields used: field_04 (placement point), field_10 (rotation),
 * mCollider (area collider), mCollider.kind (checker index), field_7C (spawned
 * object registration), field_82 (type id = 6).
 */

#include "kyoshin/cf/CfGimmick.hpp"
#include "types.h"
#include "kyoshin/cf/CItemBlockApi.hpp"
#include "kyoshin/plugin/ocBdat.hpp"

namespace cf {

class CfGimmickItem : public CfGimmick {
public:
    CfGimmickItem(int rowId);
    virtual ~CfGimmickItem();
    virtual void CfGimmick_Update();   // runs the current state, then spawns or cleans up

    // One per state.
    void workFrameUpdate();
    void busyActivate();
    void lodFxUpdate();
    void collectScan();
    void placeDispatch();
    void noop();

    // Posts message `id` once; true while it is on screen. name-guess
    bool showMessage(u16 id);

    typedef void (CfGimmickItem::*StateFunc)();
    static StateFunc sStateFuncs[6];

    /* 0x84 */ u16 field_84[3];          // per-slot item ids
    /* 0x8A */ u16 field_8A;
    /* 0x8C */ u16 field_8C;
    /* 0x8E */ u16 field_8E;             // effect id triggered while working (CfGimmick_PlaySoundAtPos)
    /* 0x90 */ u16 field_90;             // effect id (CfGimmick_PlaySoundAtPos, same as field_8E)
    /* 0x92 */ u16 field_92;
    /* 0x94 */ u16 field_94;             // resource id passed to getResourceFromTable
    /* 0x96 */ u8 field_96;              // lower bound of the respawn-count window
    /* 0x97 */ u8 field_97;              // upper bound of the respawn-count window
    /* 0x98 */ u8 field_98;
    /* 0x99 */ u8 field_99;
    /* 0x9A */ u8 field_9A;
    /* 0x9B */ u8 field_9B;
    /* 0x9C */ u8 field_9C;              // mode byte (2 or 3 => state 5)
    /* 0x9E */ u16 field_9E;             // current state (index into sStateFuncs)
    /* 0xA0 */ u16 field_A0;             // countdown timer vs field_98
};

} // namespace cf

void CamEvtProgramEventCam(int idx);
void CfGimmick_SetGlobalFlagC0042(void);

// Area manager object factory (void* form matches CTaskGameEff.hpp).
