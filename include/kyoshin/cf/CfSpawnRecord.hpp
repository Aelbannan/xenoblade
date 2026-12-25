#pragma once

#include <string.h>
#include <types.h>

// What createObject needs for a new object: resource tokens (the slots of CfResPcImpl::mResIds) and weapons.
struct CfSpawnRecord {
    u32 mMotionRes;   // +0x00
    u32 mHeadRes;     // +0x04 head of a character; the model itself for a map, an object or a treasure box
    u32 mBodyRes;     // +0x08
    u32 mWaistRes;    // +0x0C
    u32 mArmRes;      // +0x10
    u32 mLegRes;      // +0x14
    u32 mWeaponRes;   // +0x18
    u16 mRightMount;  // +0x1C
    u16 mLeftMount;   // +0x1E
    u16 mRightWeapon; // +0x20
    u16 mLeftWeapon;  // +0x22
    u16 mIsNpc;       // +0x24 a party member that is made as an npc

    // Retail's copies stand after CfGameManager::fillPcSpawnRecord, in its order of use.
    void clear() { memset(this, 0, sizeof(*this)); }
    void setHeadRes(u32 value) { mHeadRes = value; }
    u32 getHeadRes() const { return mHeadRes; }
    void setBodyRes(u32 value) { mBodyRes = value; }
    void setArmRes(u32 value) { mArmRes = value; }
    void setWaistRes(u32 value) { mWaistRes = value; }
    void setLegRes(u32 value) { mLegRes = value; }
    void setIsNpc(u16 value) { mIsNpc = value; }
    void setMotionRes(u32 value) { mMotionRes = value; }
    void setWeaponRes(u32 value) { mWeaponRes = value; }
    void setRightWeapon(u16 value) { mRightWeapon = value; }
    void setLeftWeapon(u16 value) { mLeftWeapon = value; }
    void setRightMount(u16 value) { mRightMount = value; }
    void setLeftMount(u16 value) { mLeftMount = value; }
};

