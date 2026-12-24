#pragma once

#include <string.h>
#include <types.h>

// Spawn record consumed by spawnMaskedObject (func_800B20B4): packed id,
// part resources, model handle and weapon ids.
struct CfSpawnRecord {
    u32 w00;   // +0x00
    u32 w04;   // +0x04
    u32 w08;   // +0x08
    u32 w0C;   // +0x0C
    u32 w10;   // +0x10
    u32 w14;   // +0x14
    u32 w18;   // +0x18
    u16 h1C;   // +0x1C
    u16 h1E;   // +0x1E
    u16 h20;   // +0x20
    u16 h22;   // +0x22
    u16 h24;   // +0x24 npc/pc selector

    // Retail's copies stand after CfGameManager::fillPcSpawnRecord, in its order of use.
    void clear() { memset(this, 0, sizeof(*this)); }
    void setW04(u32 value) { w04 = value; }
    u32 getW04() const { return w04; }
    void setW08(u32 value) { w08 = value; }
    void setW10(u32 value) { w10 = value; }
    void setW0C(u32 value) { w0C = value; }
    void setW14(u32 value) { w14 = value; }
    void setH24(u16 value) { h24 = value; }
    void setW00(u32 value) { w00 = value; }
    void setW18(u32 value) { w18 = value; }
    void setH20(u16 value) { h20 = value; }
    void setH22(u16 value) { h22 = value; }
    void setH1C(u16 value) { h1C = value; }
    void setH1E(u16 value) { h1E = value; }
};

