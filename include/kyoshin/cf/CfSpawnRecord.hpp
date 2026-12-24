#pragma once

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

    // Builders used by CfGameManager::fillPcSpawnRecord and the
    // code_800B06A4 spawners (out of line, emitted in the CfGameManager TU).
    void clear();
    void setW04(u32 value);
    u32 getW04() const { return w04; }
    void setW08(u32 value);
    void setW10(u32 value);
    void setW0C(u32 value);
    void setW14(u32 value);
    void setH24(u16 value);
    void setW00(u32 value);
    void setW18(u32 value);
    void setH20(u16 value);
    void setH22(u16 value);
    void setH1C(u16 value);
    void setH1E(u16 value);
};

