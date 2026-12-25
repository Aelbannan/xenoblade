#pragma once

#include <stdlib.h>
#include <types.h>
#include <revolution/mtx/mtxtypes.h>
#include "kyoshin/action/CActParamData.hpp"

class CActParamAnim;
struct CActParamRec;
struct CfMoveParam;
struct CfMoveCd460Arg;
struct CfMoveSndParam;

// Request record passed to IActParamEvent::dispatchRequest.
struct CfMoveReqParam {
    ActParamRecHead mHead;
    u16 mFrame;                   // 0x08 frame it fires at, 0 = the end of the animation
    u8 mMode;
    u8 mEffectFlags; // 0x0B flags of the effect (CCharEffect::registerSlot)
    f32 mValue;                   // 0x0C name-guess: weapon effects (modes 6, 7): 0 none, 2 also ends or restarts effects 0xA, 0xB
    Vec mPos;                     // 0x10 contact point of a ground probe, local to the node below
    char mName[8];                // 0x1c node name (empty = the model's own matrix), number or command word

    // name-guess: the number mName stands for, or `none` when it is not one.
    int getNumber(int none) const {
        int number = none;
        if ((u8)(mName[0] - '0') <= 9) {
            number = atoi(mName);
        }
        return number;
    }

    enum Mode {
        CF_MOVE_REQUEST_MODE_GROUND_PROBE_A = 0,
        CF_MOVE_REQUEST_MODE_GROUND_PROBE_B = 1,
        CF_MOVE_REQUEST_MODE_ATTACH_EFFECT_A = 2,
        CF_MOVE_REQUEST_MODE_TRANSFER_SLOTS_A = 3,
        CF_MOVE_REQUEST_MODE_ATTACH_EFFECT_B = 4,
        CF_MOVE_REQUEST_MODE_TRANSFER_SLOTS_B = 5,
        CF_MOVE_REQUEST_MODE_ATTACH_EFFECT_C = 6,
        CF_MOVE_REQUEST_MODE_TRANSFER_AND_ATTACH = 7,
        CF_MOVE_REQUEST_MODE_ATTACH_EFFECT_15 = 8,
        CF_MOVE_REQUEST_MODE_ATTACH_EFFECT_16 = 9,
        CF_MOVE_REQUEST_MODE_ATTACH_EFFECT_17 = 10,
        CF_MOVE_REQUEST_MODE_ATTACH_EFFECT_18 = 11,
        CF_MOVE_REQUEST_MODE_ATTACH_EFFECT_19 = 12,
        CF_MOVE_REQUEST_MODE_ATTACH_EFFECT_1A = 13,
        CF_MOVE_REQUEST_MODE_ATTACH_EFFECT_1B = 14,
        CF_MOVE_REQUEST_MODE_SET_EFFECT_BIT = 15,
        CF_MOVE_REQUEST_MODE_OBJ_ATTACH_23_A = 16,
        CF_MOVE_REQUEST_MODE_OBJ_ATTACH_23_B = 17,
        CF_MOVE_REQUEST_MODE_PC_DISPATCH_COMMAND = 18,
        CF_MOVE_REQUEST_MODE_GROUND_PROBE_A_ALT = 19,
        CF_MOVE_REQUEST_MODE_ATTACH_EFFECT_26 = 21,
        CF_MOVE_REQUEST_MODE_ATTACH_EFFECT_27 = 22,
        CF_MOVE_REQUEST_MODE_PLAY_JINGLE = 23,
        CF_MOVE_REQUEST_MODE_ATTACH_EFFECT_2B = 24
    };
};

// Receiver of the events of a running action: the base of CModelDisp and its descendants
// and of the cf::CfObjectImpl classes. All events do nothing here; the defaults are in
// CActParamData.cpp. `src` is the animation that raised the event.
class __declspec(novtable) IActParamEvent {
public:
    virtual ~IActParamEvent() {}
    // name-guess: the names follow what the overriders do.
    // An item (`kind`, `index`) is mounted or put away (ACT_REC_ITEM_MOUNT).
    virtual void onItemMount(CActParamAnim* src, int kind, int index);
    virtual void onBattleEntry(CActParamAnim* src);                               // +0x10
    virtual void driveRequest(CActParamAnim* src, const CfMoveParam* param);            // +0x14
    virtual void dispatchRequest(CActParamAnim* src, const CfMoveReqParam* param);      // +0x18
    virtual void driveMoveSounds(CActParamAnim* src, const CfMoveSndParam* param);      // +0x1C
    virtual void triggerCamShake(CActParamAnim* src, CfMoveCd460Arg* param);      // +0x20
    virtual void matchIdSetRegion(CActParamAnim* src, u32 region);                // +0x24
    // Another action starts.
    virtual void driveTransition(CActParamAnim* src, u32 actionId, const CActParamRec* rec, u32 prevActionId, u32 tick); // +0x28
};
