#pragma once

#include <types.h>

namespace cf {
    //min size: 0x10
    class CObjectState {
    public:
        // Inline base ctor: retail inlines it into every CfObject-family
        // ctor (stw 0 at +0x04/+0x08/+0x0C ahead of the derived vptr store;
        // MWCC drops this level's own vptr store as dead).
        CObjectState() : unk4(0), unk8(0), unkC(0) {}

        virtual void setStateBitMask(u32 bits) { unk4 |= bits; }  //0x8
        virtual int checkStateFlags(int mask) { return (unk4 & (u32)mask) != 0 ? 1 : 0; }  //0xC
        virtual void setStateBitFlag(u32 mask) { unk4 &= ~mask; }  //0x10
        virtual void clearStateWord4() { unk4 = 0; }  //0x14
        virtual void applyStateFlags(int arg) {
            if ((u32)arg < 0x3f)
                clearStateFlags8(0x3f);
            unk8 |= (u32)arg;
        }  //0x18
        virtual void clearStateWord8() { unk8 = 0; }  //0x1C
        virtual void clearStateFlags8(int mask) { unk8 &= ~mask; }  //0x20
        virtual int checkStateFlags8(int mask) {
            if ((u32)mask < 0x3F) {
                u32 f = unk8 & 0x3F;
                return (u32)mask == f;
            }
            return (unk8 & (u32)mask) != 0;
        }  //0x24
        virtual int checkStateFlagsC(int mask) {
            if ((u32)mask < 0x3F) {
                u32 f = unkC & 0x3F;
                return (u32)mask == f;
            }
            return (unkC & (u32)mask) != 0;
        }  //0x28
        // Two parameters: the retail body reads r5 and the ordinary callers
        // (pluginEve onTalk/onTalkEnd, CtrlNpc, ocUnit, CArtsInfo) set it. The
        // child-link sites dispatch through a scene-item interface whose 0x2C
        // slot takes one argument (see docs/MWCC_CASES.md "cf::CfObject slots
        // whose retail callers and callee disagree").
        virtual int setStateBitMask0(int mask, int flag) {
            // State query: slot 0x28 (checkStateFlagsC) is a gate check; slot
            // 0x24 (checkStateFlags8) tests the requested state bit. flag
            // selects polarity.
            int realArg = mask;
            s32 result;
            if (flag != 0) {
                result = 0;
                if (checkStateFlagsC(realArg) == 0 && checkStateFlags8(realArg) != 0) {
                    result = 1;
                }
            } else {
                result = 0;
                if (checkStateFlagsC(realArg) != 0 && checkStateFlags8(realArg) == 0) {
                    result = 1;
                }
            }
            return result;
        } //0x2C
        virtual u32* getStateData() { return &unk8; } //0x30 (&unk8)
        virtual void* setStateBitMask2() { return &unkC; } //0x34
        virtual void setStateBitMask3() { unkC = unk8; } //0x38

        // Wave-37 caller alias (non-virtual, inline): legacy UnkVirtualFunc8
        // spelling for the 0x24 state-word query. Same arity; forwards to
        // the renamed virtual so other TUs keep compiling unchanged.
        int CObjectState_UnkVirtualFunc8(int arg) { return checkStateFlags8(arg); }
        // Wave-63 mop-up aliases (non-virtual, inline): legacy UnkVirtualFunc4/6
        // spellings for the +0x14/+0x1C clear-word slots.
        void CObjectState_UnkVirtualFunc4() { clearStateWord4(); }
        void CObjectState_UnkVirtualFunc6() { clearStateWord8(); }
        // Legacy Unk spelling for the 0x28 +0xC-word query; Unk Fv body stays
        // for hand-built vtables. MWCC inlines into the virtual dispatch.


        //0x0: vtable
        u32 unk4;          // 0x04
        u32 unk8;          // 0x08
        u32 unkC;          // 0x0C
    };
}
