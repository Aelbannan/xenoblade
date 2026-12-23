#pragma once

#include <types.h>
#include <cstring>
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

        virtual void CObjectParam_setObjectName(const char* name) {
            field_30 = strlen(name);
            strcpy(mObjName, name);
        } //0x3C
        virtual void* CObjectParam_getParamPtr() { return mObjName; } //0x40
        virtual int CObjectParam_hasObjectName() { return field_30 != 0 ? 1 : 0; } //0x44
        // CfObjectPoint and the actors load their BDAT row here.
        virtual void CObjectParam_UnkVirtualFunc4() { unk34 = 0; } //0x48
        virtual BOOL CObjectParam_getSelfObjectId() { return unk34; } //0x4C
        virtual void CObjectParam_signalActionEnd(int flag) { unk34 = flag; } //0x50

        //0x0: vtable
        //0x0-10: CObjectState
        char mObjName[0x20];   // 0x10-0x2F object name (setObjectName strcpy; getParamPtr returns it)
        u32 field_30;          // 0x30  - name length (setObjectName strlen); checked by hasObjectName
        u32 unk34;             // 0x34  - cleared by the slot-0x48 base body
    };
}
