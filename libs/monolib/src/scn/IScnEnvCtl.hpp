#pragma once

#include <types.h>

// Abstract environment-light controller interface (the items of the
// CScnEnvLgtCtrlResList light ring, CScn::mLgtCtrl). Split out of
// CScnEnvLgtCtrl.hpp so game-side owners of a controller handle (CfObjectMap,
// CREvtLight, CREvtModelMap, CTaskREvtSequence) can dispatch through the real
// interface without pulling in the whole light-controller header.

class CLightEnv;
class CScnEnvLgtData;
struct CScnEnvLgtCtrlLgtVec3;
struct CScnEnvLgtCtrlLgtData;
struct CScnEnvLgtCtrlLgtEnv484;
struct CScnEnvLgtCtrlLgtTarget;
namespace nw4r { namespace g3d { class ScnRoot; } }

// Real abstract base interface for environment light controllers (40-slot
// vtable: 2 RTTI slots + virtual dtor + 37 pure virtual methods). No vtable
// is emitted for IScnEnvCtl itself; its RTTI (__RTTI__10IScnEnvCtl) and weak
// deleting destructor (__dt__10IScnEnvCtlFv) are emitted via CScnEnvLgtCtrl.
class IScnEnvCtl {
public:
    virtual ~IScnEnvCtl() {}                                                                                              // slot  2 (+0x08)
    virtual void scnLgtFrameStep(float f1) = 0;                                                                           // slot  3 (+0x0C)
    virtual void scnLgtBlendCurveSlots(const CScnEnvLgtCtrlLgtVec3* src) = 0;                                             // slot  4 (+0x10)
    virtual void scnLgtSetDelta(float val) = 0;                                                                           // slot  5 (+0x14)
    virtual float scnLgtGetDelta() = 0;                                                                                   // slot  6 (+0x18)
    virtual float scnLgtGetTime() = 0;                                                                                    // slot  7 (+0x1C)
    virtual void scnLgtSetTime(float val) = 0;                                                                            // slot  8 (+0x20)
    virtual float scnLgtGetLimit() = 0;                                                                                   // slot  9 (+0x24)
    virtual void scnLgtSetBound(u32 val) = 0;                                                                             // slot 10 (+0x28)
    virtual void scnLgtRebuildSlots(CLightEnv* env) = 0;                                                                  // slot 11 (+0x2C)
    virtual void scnLgtApplyAmbColor(CLightEnv* env, const u32* data) = 0;                                                // slot 12 (+0x30)
    virtual void scnLgtRefreshFogList(nw4r::g3d::ScnRoot* root, u32 flag) = 0;                                            // slot 13 (+0x34)
    virtual bool scnLgtReadLightDataWords(CScnEnvLgtCtrlLgtData* out) const = 0;                                          // slot 14 (+0x38)
    virtual bool scnLgtReadLightDataRaw(void* out) const = 0;                                                             // slot 15 (+0x3C)
    virtual void scnLgtCopyAmbBase(CScnEnvLgtData* data) = 0;                                                             // slot 16 (+0x40)
    virtual u32 scnLgtRefreshSlot(CScnEnvLgtCtrlLgtEnv484* env, const u32* color, u32 index, float f1) = 0;               // slot 17 (+0x44)
    virtual void scnLgtPushFogView0(nw4r::g3d::ScnRoot* root) = 0;                                                        // slot 18 (+0x48)
    virtual void scnLgtPushFogView1(nw4r::g3d::ScnRoot* root) = 0;                                                        // slot 19 (+0x4C)
    virtual void scnLgtPushFogSlot0(nw4r::g3d::ScnRoot* root, float f) = 0;                                               // slot 20 (+0x50)
    virtual int scnLgtBindType1Entry(CScnEnvLgtCtrlLgtTarget* arg, int row) = 0;                                          // slot 21 (+0x54)
    virtual int scnLgtBindType2Entry(CScnEnvLgtCtrlLgtTarget* arg, int row) = 0;                                          // slot 22 (+0x58)
    virtual int scnLgtBindType3Entry(CScnEnvLgtCtrlLgtTarget* arg, int row) = 0;                                          // slot 23 (+0x5C)
    virtual void scnLgtSetFlashSlot(int enable, int slot, float f1) = 0;                                                  // slot 24 (+0x60)
    virtual u32 scnLgtIsStepping() = 0;                                                                                   // slot 25 (+0x64)
    virtual void scnLgtSetFlag31(int flag) = 0;                                                                           // slot 26 (+0x68)
    virtual void scnLgtSetFlag30(int flag) = 0;                                                                           // slot 27 (+0x6C)
    virtual void scnLgtSetLightBit(int bit, int clear) = 0;                                                               // slot 28 (+0x70)
    virtual void scnLgtStartFlash(int slot, int dir, float f1) = 0;                                                       // slot 29 (+0x74)
    virtual void scnLgtGetFogCount(u32* out, int flag) = 0;                                                               // slot 30 (+0x78)
    virtual int scnLgtGetFlag28() = 0;                                                                                    // slot 31 (+0x7C)
    virtual u32 scnLgtGetFlag29() = 0;                                                                                    // slot 32 (+0x80)
    virtual void scnLgtSetSlotBits(int set, int bit) = 0;                                                                 // slot 33 (+0x84)
    virtual void scnLgtWriteSlotVecs(int unit, int sub, const CScnEnvLgtCtrlLgtVec3* pos, const CScnEnvLgtCtrlLgtVec3* base) = 0; // slot 34 (+0x88)
    virtual void scnLgtWriteSlotScale(int unit, int sub, const CScnEnvLgtCtrlLgtVec3* base, float f1) = 0;                // slot 35 (+0x8C)
    virtual void scnLgtClearSlotEn(int unit, int sub) = 0;                                                                // slot 36 (+0x90)
    virtual void scnLgtSetSlotCurve(int unit, int sub, int base0, int idx0, int base1, int idx1, int raw) = 0;            // slot 37 (+0x94)
    virtual void scnLgtClrSlotCurve(int unit, int sub) = 0;                                                               // slot 38 (+0x98)
    virtual void scnLgtToggleItemBit(int set) = 0;                                                                        // slot 39 (+0x9C)
};
