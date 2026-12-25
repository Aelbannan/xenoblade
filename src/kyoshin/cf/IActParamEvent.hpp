#pragma once

#include <stdlib.h>
#include <types.h>
#include <revolution/mtx/mtxtypes.h>

class CActParamAnim;
struct CfMoveParam;
struct CfMoveCd460Arg;
struct CfMoveSndParam;

// Request record passed to IActParamEvent::dispatchRequest.
struct CfMoveReqParam {
    u8 _00_09[0xa];
    u8 mMode;
    u8 field_B;
    f32 field_C_f;                // 0x0c (float-loaded)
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
// and of
// the cf::CfObjectImpl classes. All events do nothing here; the defaults are in
// CActParamData.cpp.
class __declspec(novtable) IActParamEvent {
public:
    virtual ~IActParamEvent() {}
    // name-guess: slot names/params are inferred from the overriders.
    // Slot 0 is overridden by CModelDisp (scan/rebind) and CModelDispEquip
    // (swap party equip), both taking (parent, kind, sub-index).
    virtual void actParamNop0(CActParamAnim* parent, int kind, int index);
    // Slots 1-7 (name-guess from the cf::CfObjectImplMove overriders). The
    // first argument is the object that raised the event; the receivers
    // compare it with the anim target they are bound to (CfObjectMove's +0xC4
    // mTarget, a void*), so it is kept as void*.
    virtual void onBattleEntry(CActParamAnim* src);                               // +0x10
    virtual void driveRequest(CActParamAnim* src, const CfMoveParam* param);            // +0x14
    virtual void dispatchRequest(CActParamAnim* src, const CfMoveReqParam* param);      // +0x18
    virtual void driveMoveSounds(CActParamAnim* src, const CfMoveSndParam* param);      // +0x1C
    virtual void triggerCamShake(CActParamAnim* src, CfMoveCd460Arg* param);      // +0x20
    virtual void matchIdSetRegion(CActParamAnim* src, u32 region);                // +0x24
    // Last slot is overridden by CModelDisp (dispatch chain) and
    // CModelDispEquip (replay slot anims) as well.
    virtual void driveTransition(CActParamAnim* src, u32 kind, u32 arg2, u32 chainId, u32 extra); // +0x28
};
