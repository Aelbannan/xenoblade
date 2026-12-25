#pragma once

#include <types.h>

namespace cf {
    //min size: 0x10
    class CObjectState {
    public:
        CObjectState() : mFlags(0), mState(0), mPrevState(0) {}

        virtual void setObjFlags(u32 bits) { mFlags |= bits; }  //0x8
        virtual int checkObjFlags(int mask) { return (mFlags & (u32)mask) != 0 ? 1 : 0; }  //0xC
        virtual void clearObjFlags(u32 mask) { mFlags &= ~mask; }  //0x10
        virtual void resetObjFlags() { mFlags = 0; }  //0x14
        virtual void setObjState(int arg) {
            if ((u32)arg < 0x3f)
                clearObjState(0x3f);
            mState |= (u32)arg;
        }  //0x18
        virtual void resetObjState() { mState = 0; }  //0x1C
        virtual void clearObjState(int mask) { mState &= ~mask; }  //0x20
        virtual int checkObjState(int mask) {
            if ((u32)mask < 0x3F) {
                u32 f = mState & 0x3F;
                return (u32)mask == f;
            }
            return (mState & (u32)mask) != 0;
        }  //0x24
        virtual int checkPrevObjState(int mask) {
            if ((u32)mask < 0x3F) {
                u32 f = mPrevState & 0x3F;
                return (u32)mask == f;
            }
            return (mPrevState & (u32)mask) != 0;
        }  //0x28
        // The callers disagree on the second parameter: pluginEve, CtrlNpc, ocUnit and CArtsInfo set it, those that go
        // through a scene item interface do not (see docs/MWCC_CASES.md "cf::CfObject slots whose retail callers and
        // callee disagree").
        virtual int isObjStateChanged(int mask, int flag) {
            // flag != 0: mask is new in mState; 0: mask has gone from it.
            int realArg = mask;
            s32 result;
            if (flag != 0) {
                result = 0;
                if (checkPrevObjState(realArg) == 0 && checkObjState(realArg) != 0) {
                    result = 1;
                }
            } else {
                result = 0;
                if (checkPrevObjState(realArg) != 0 && checkObjState(realArg) == 0) {
                    result = 1;
                }
            }
            return result;
        } //0x2C
        virtual u32* getObjState() { return &mState; } //0x30
        virtual u32* getPrevObjState() { return &mPrevState; } //0x34
        virtual void savePrevObjState() { mPrevState = mState; } //0x38

        //0x0: vtable
        u32 mFlags; // 0x04
        u32 mState; // 0x08 low six bits: number of the state, above them flags
        u32 mPrevState; // 0x0C mState at the last savePrevObjState
    };
}
