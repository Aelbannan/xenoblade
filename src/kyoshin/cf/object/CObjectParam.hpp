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
            mNameLength = 0;
            mTargetId = 0;
        }

        virtual void CObjectParam_setObjectName(const char* name) {
            mNameLength = strlen(name);
            strcpy(mObjName, name);
        } //0x3C
        virtual const char* CObjectParam_getObjectName() { return mObjName; } //0x40
        virtual int CObjectParam_hasObjectName() { return mNameLength != 0 ? 1 : 0; } //0x44
        // CfObjectPoint and the actors load their BDAT row here.
        virtual void CObjectParam_loadRow() { mTargetId = 0; } //0x48
        virtual int CObjectParam_getTargetId() { return mTargetId; } //0x4C
        virtual void CObjectParam_setTargetId(int id) { mTargetId = id; } //0x50

        //0x0: vtable
        //0x0-10: CObjectState
        char mObjName[0x20];   // 0x10-0x2F object name
        u32 mNameLength;          // 0x30  - length of mObjName
        u32 mTargetId;             // 0x34  - id of the object this one targets, 0 = none
    };
}
