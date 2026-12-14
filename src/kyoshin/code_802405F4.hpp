#pragma once

#include "kyoshin/cf/CfBdat.hpp"

#include <types.h>
#include <monolib/work/CProcess.hpp>
#include <monolib/scn/IScnRender.hpp>
#include <revolution/GX.h>

#include "kyoshin/CBgTex.hpp"
#include "kyoshin/CTitleAHelp.hpp"
#include "kyoshin/CFade.hpp"

// CFloorMap.hpp and CMapSel.hpp declare overlapping helpers with different
// signatures; rename CFloorMap's versions while its header is processed.
#define Bdat_GetMaxRow_B1EC Bdat_GetMaxRow_B1ECFloorMap
#include "kyoshin/CFloorMap.hpp"
#undef Bdat_GetMaxRow_B1EC

class CScn;

// C-ABI imports shared by the menu map-select FX helpers

class CScn;

CScn* CfRes_getScene();


extern "C" {
// Camera/transform position setters (retail keeps unmangled symbols)
void ScnCamShiftBy(void* obj, ml::CVec3* pos);
void ScnCamTurnAim(void* obj, ml::CVec3* pos);
}

// One easing/pulse channel driven by MapFxStepPulseChannel (0x3C bytes).
struct MapFxChannel {
    MapFxChannel() {
        playbackTime = 0.0f;
        clampEnable = 0;
        duration = 0.0f;
    }
    float playbackTime;       // +0x00 playback time
    float wobbleAccumulator;  // +0x04 wobble accumulator
    float currentAmplitude;   // +0x08 amplitude
    float previousAmplitude;  // +0x0c previous amplitude
    float verticalOffset;     // +0x10 computed vertical offset (output)
    float phaseBase;          // +0x14 phase base
    u8 clampEnable;           // +0x18 clamping enable
    u8 _pad19[3];
    float wobbleLimit;        // +0x1c accumulator limit
    float swingAmplitude;     // +0x20 swing amplitude
    float swingWidth;         // +0x24 swing width
    float holdInTime;         // +0x28 hold-in time
    float duration;           // +0x2c duration
    float leadInFadeLength;   // +0x30 lead-in fade length
    float tailFadeLength;     // +0x34 tail fade length
    float endScale;           // +0x38 end-scale factor
};

// Container updated by MapFxStepMenuChannels: two pairs of channels feeding the
// position vectors at +0x170/+0x17C.
struct MenuFxObj {
    MenuFxObj();
    u8 flag;             // +0x00 active flag
    u8 _01[3];
    u32 id;              // +0x04 entry id (live counter from sMapFxAllocCounter)
    MapFxChannel fx[6];    // +0x08 primary 0-2 (8/0x44/0x80), secondary 3-5 (0xBC/0xF8/0x134)
    ml::CVec3 pos;         // +0x170
    ml::CVec3 pos2;        // +0x17C
};

/* Per-entry FX parameter block passed to MapFxAllocEntry. Only the fields the
   initializer reads are named; the rest is padding. */
struct FxParams {
    float swingAmplitude;    // +0x00 -> channel swingAmplitude
    float swingWidth0;       // +0x04 swing width (channel 0)
    float swingWidth1;       // +0x08 swing width (channel 1)
    float swingWidth2;       // +0x0c swing width (channel 2)
    float swingWidth3;       // +0x10 pi/2-scaled width source (channel 3)
    float swingWidth4;       // +0x14 pi/2-scaled width source (channel 4)
    float swingWidth5;       // +0x18 pi/2-scaled width source (channel 5)
    float holdInTime;        // +0x1c hold-in time (x30 -> channel holdInTime)
    float durationAfterHoldIn; // +0x20 duration after hold-in (x30; gate for init)
    float leadInFadeTime;    // +0x24 lead-in fade time (x30 -> leadInFadeLength)
    float tailFadeTime;      // +0x28 tail fade time (x30 -> tailFadeLength)
    float endScalePrimary;   // +0x2c end-scale (channels 0-2)
    float endScaleSecondary; // +0x30 end-scale (channels 3-5)
};

struct MapPointEntry;

// C++-linkage helpers owned by kyoshin/code_802405F4.
void MenuFx_ClearSlotFlags(u8* base);

// The eight landmark FX entries owned by CfCamEventManager (+0x38), built in
// one 0xC40 allocation.
struct MenuFxList {
    MenuFxList() { MenuFx_ClearSlotFlags(reinterpret_cast<u8*>(entries)); }
    MenuFxObj entries[8];
};
void MapFxClearSlotFlags(MapPointEntry* entries, u32 id);
void MapFxResetEntries(MapPointEntry* entries, u32 id);
