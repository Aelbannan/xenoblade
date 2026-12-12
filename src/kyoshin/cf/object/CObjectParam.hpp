#pragma once

#include <types.h>
#include "kyoshin/cf/object/CObjectState.hpp"

namespace cf {
    //min size: 0x38
    class CObjectParam : public CObjectState {
    public:
        // Inline base ctor (retail: stb 0 at +0x10 - empty name string -,
        // then stw 0 at +0x30/+0x34, all before the CfObject vptr store).
        CObjectParam() {
            mObjName[0] = 0;
            field_30 = 0;
            unk34 = 0;
        }

        // Slot 0x3C/0x40: Unk Fv bodies stay in ocUnit for hand-built tables;
        // virtuals spell the real API (Point already mirrors these names).
        virtual void CObjectParam_setObjectName(const char* name); //0x3C (was UnkVirtualFunc1)
        virtual void* CObjectParam_getParamPtr(); //0x40 (was UnkVirtualFunc2)
        virtual int CObjectParam_hasObjectName(); //0x44 (was UnkVirtualFunc3)
        virtual void CObjectParam_UnkVirtualFunc4(); //0x48 (base clears +0x34; Point overrides as loadPointData)
        virtual BOOL CObjectParam_getSelfObjectId(); //0x4C
        virtual void CObjectParam_signalActionEnd(int flag); //0x50

        // Legacy Unk spellings (non-virtual, inline): same-arity aliases so
        // other TUs / comments keep compiling; MWCC inlines into the virtual.
        void CObjectParam_UnkVirtualFunc1(const char* name) { CObjectParam_setObjectName(name); } //0x3C
        void* CObjectParam_UnkVirtualFunc2() { return CObjectParam_getParamPtr(); } //0x40

        // Wave-63 mop-up alias (non-virtual, inline): legacy UnkVirtualFunc3
        // spelling for slot 0x44 (name-length word at +0x30). Same arity;
        // MWCC inlines it into the identical virtual dispatch.
        int CObjectParam_UnkVirtualFunc3() { return CObjectParam_hasObjectName(); } //0x44

        // Wave-63 caller alias (non-virtual, inline): slot 0x48 base clears the
        // +0x34 trailing word (CfGameManager Fv thunk). Virtual keeps its Unk
        // linker spelling for hand-built vtables; Point overrides this slot as
        // loadPointData.
        void CObjectParam_clearExtraWord() { CObjectParam_UnkVirtualFunc4(); } //0x48

        //0x0: vtable
        //0x0-10: CObjectState
        char mObjName[0x20];   // 0x10-0x2F object name (setObjectName strcpy; getParamPtr returns it)
        u32 field_30;          // 0x30  - name length (setObjectName strlen); checked by hasObjectName
        u32 unk34;             // 0x34  - cleared by the slot-0x48 base body
    };
}
