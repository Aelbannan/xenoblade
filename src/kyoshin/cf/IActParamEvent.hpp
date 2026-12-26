#pragma once

#include <stdlib.h>
#include <types.h>
#include <revolution/mtx/mtxtypes.h>
#include "kyoshin/action/CActParamData.hpp"

class CActParamAnim;
struct CActParamRec;
struct ActParamEffectRec;
struct ActParamCamShakeRec;
struct ActParamSoundRec;

// ACT_REC_REQUEST: something the receiver does at a frame of the action, by mMode.
struct ActParamRequestRec {
    ActParamRecHead mHead;
    u16 mFrame;                   // 0x08 frame it fires at, 0 = the end of the animation
    u8 mMode;
    u8 mEffectFlags; // 0x0B flags of the effect (CCharEffect::startEffect)
    f32 mValue;                   // 0x0C name-guess: REQUEST_WEAPON_EFFECT_3: 0 none, 2 also stops or restarts the first effects
    Vec mPos;                     // 0x10 point that touches the ground, local to the node below
    char mName[8];                // 0x1c node name (empty = the model's own matrix), number or command word

    // name-guess: the number mName stands for, or `none` when it is not one.
    int getNumber(int none) const {
        int number = none;
        if ((u8)(mName[0] - '0') <= 9) {
            number = atoi(mName);
        }
        return number;
    }

    // name-guess: the REQUEST_EFFECTs are named after the slots of CCharEffect, 2B is the number of one.
    enum Mode {
        REQUEST_FOOTSTEP = 0,
        REQUEST_BODY_IMPACT = 1, // a large body hits the ground
        REQUEST_WEAPON_EFFECT_START = 2, // SLOT_WEAPON_A and SLOT_WEAPON_B, one for each weapon
        REQUEST_WEAPON_EFFECT_STOP = 3, // stops all weapon effects
        REQUEST_WEAPON_EFFECT_2_START = 4, // the second slots of the weapons
        REQUEST_WEAPON_EFFECT_2_STOP = 5,
        REQUEST_WEAPON_EFFECT_3_START = 6, // the third ones
        REQUEST_WEAPON_EFFECT_3_STOP = 7,
        REQUEST_EFFECT_DUEL = 8,
        REQUEST_EFFECT_STATUS = 9,
        REQUEST_EFFECT_HIT_AND_EVADE_UP = 10,
        REQUEST_EFFECT_DUEL_DOUBLE_ATTACK = 11,
        REQUEST_EFFECT_STANCE = 12,
        REQUEST_EFFECT_STEAL_TP = 13,
        REQUEST_EFFECT_REFLECT = 14,
        REQUEST_EFFECT_STANCE_STOP = 15,
        REQUEST_OBJ_EFFECT_A = 16,
        REQUEST_OBJ_EFFECT_B = 17,
        REQUEST_PC_COMMAND = 18, // the command is the text in mName
        REQUEST_LANDING = 19,
        REQUEST_EFFECT_ENEMY_AURA = 21,
        REQUEST_EFFECT_MONADO_ARTS = 22,
        REQUEST_PLAYER_SOUND = 23, // for the first player only
        REQUEST_EFFECT_2B = 24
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
    // The move of the running action hits.
    virtual void onHit(CActParamAnim* src);                                       // +0x10
    virtual void onEffect(CActParamAnim* src, const ActParamEffectRec* rec);            // +0x14
    virtual void onRequest(CActParamAnim* src, const ActParamRequestRec* rec);      // +0x18
    virtual void onSound(CActParamAnim* src, const ActParamSoundRec* rec);      // +0x1C
    virtual void onCamShake(CActParamAnim* src, ActParamCamShakeRec* rec);        // +0x20
    // Switches the collision of the object off and on (ACT_REC_COLI_OFF).
    virtual void onSetColi(CActParamAnim* src, u32 enabled);                      // +0x24
    // Action `kind` starts after `prevKind`. `actionNo` is the number of the move that the action was started with.
    virtual void onTransition(CActParamAnim* src, u32 kind, const CActParamRec* rec, u32 prevKind, u32 actionNo); // +0x28
};
