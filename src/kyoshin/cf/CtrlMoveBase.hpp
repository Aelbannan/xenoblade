#pragma once

#include "monolib/scn/code_804BD8E8.hpp"
#include <types.h>
#include <revolution/MTX.h>
#include "monolib/math/CVec3.hpp"
#include "monolib/coli/CColiProc.hpp"
#include "monolib/scn/UnkClass_8047CD0C.hpp"
#include "monolib/scn/UnkClass_8047D2AC.hpp"

union CVoicePos;

namespace cf {

    class CfObject; // real owner of position slot at +0xAC (CfObject_getPosVector)
    struct CCtrlMoveData;

    // Collision callback for the enemy/PC wall-steer probes (retail RTTI
    // "cf::CtrlEneAiCall"); one static instance, sEneColiProbeBuffer.
    class CtrlEneAiCall : public CColiProc {
    public:
        virtual void Update(u32 id);
    };

    // CtrlMoveBase layout: 0x48 bytes of data (field_0x00..field_0x46) then
    // the vptr for its single virtual initMove at +0x48 (retail RTTI name
    // "cf::CtrlMoveBase"; vtable {RTTI, 0, initMove}).

    class CtrlMoveBase {
    public:
        CtrlMoveBase(void* dataPtr);

        // Steering helpers shared by the PC/NPC/enemy move controllers. The
        // walk node at +0x30 is created lazily from the game manager's pool.
        int updateMove(ml::CVec3* out, const ml::CVec3* src, int lerp, int probeGround);
        int seekTo(ml::CVec3* out, u8* outFlag, const ml::CVec3* src, int lerp);
        void aimMove(ml::CVec3* dst, const ml::CVec3* src, int lerp);
        void syncPosition();
        void releaseWalkNode();
        void clearMoveFlags();
        void setFacing(const ml::CVec3* vec, f32 speed);
        void chaseTarget(ml::CVec3* dst, const ml::CVec3* src);
        void lerpVelocity(ml::CVec3* dir);
        void clearNodeFlags();
        void setNodeSpeed(f32 speed);
        int requestCachedRoute(ml::CVec3* out, const ::CVoicePos* voicePos, f32 range);
        int swayMove(ml::CVec3* out);
        int followRoute(const ml::CVec3* src, int stepMode);
        int dispatchScnCmd();
        int queryWalkPair(ml::CVec3* out);
        inline bool ensureWalkNode();
        inline bool walkToward(const ml::CVec3* goal, int mode);

        ml::CVec3 field_0x00;    // 0x00
        ml::CVec3 mPosition;     // 0x0C
        ml::CVec3 mVelocity;     // 0x18
        ml::CVec3 field_0x24;    // 0x24
        UnkClass_8047E064* mpSomePtr; // 0x30 move node (UnkClass_8047CD0C pool)
        CCtrlMoveData* mpDataPtr; // 0x34 owner object (ctor param)
        f32 mFloatParam1;        // 0x38
        f32 mFloatParam2;        // 0x3C
        u16 mFlagsU16_1;         // 0x40
        u16 mFlagsU16_2;         // 0x42
        u8 mByte1;               // 0x44
        u8 mByte2;               // 0x45
        u8 field_0x46[2];        // 0x46

        // Declared after the data so MWCC places the vptr at +0x48.
        // Called once by moveBaseSyncVel after the first position sync.
        // Empty in the base; CtrlMoveEne overrides it (battle-move setup).
        virtual void initMove();
    };

    struct CCtrlMoveData {
        u8 field_0x00[0xC];                // 0x00..0x0B
        f32 field_0x0C;                    // facing angle (rad)
        u8 field_0x10[4];                  // 0x10..0x13
        f32 field_0x14;                    // cached x component
        u8 field_0x18[0x10];               // 0x18..0x27
        CfObject* mPosObj;          // 0x28 real type is CfObject (vtable +0xAC is CfObject_getPosVector)
        void commitHeadAngle(f32 f);
    };

    // Sub-object at CfGameManager's instance slot +0x2F2C: its first word
    // decides whether the per-object move instance is created lazily.
} // namespace cf

extern cf::CtrlEneAiCall sEneColiProbeBuffer;

// Float constants in .sdata2 (values recovered from the retail binary).
extern f32 lbl_eu_806665AC;

// Canonical declarations for the free helpers defined in CtrlMoveBase.cpp.
// Forward declarations keep the caller TUs independent of the defining TU's
// private view types.
