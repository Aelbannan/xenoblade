#pragma once

#include <types.h>
#include "monolib/math/CVec3.hpp"
#include "monolib/math/CMat34.hpp"
#include "monolib/math/CQuat.hpp"

namespace ml{
    struct CAttrTransform{
        enum Flags{
            FLAG_USE_MTX = 1 << 0, // takes position and rotation from mMtx
            FLAG_ADD_QUAT = 1 << 1, // turns by mQuat at every update
            FLAG_USE_QUAT = 1 << 2, // mQuat is the rotation
            FLAG_USE_ZXY = 1 << 3
        };

        CAttrTransform() : mFlags(0) {}

        void setRot(const CVec3& rot) { mRot = rot; }
        void setRotQuat(const CQuat& quat) {
            mQuat = quat;
            mFlags |= FLAG_USE_QUAT;
        }

        // Position of the last update.
        CVec3* getPrevPos() { return &mPrevPos; }

        void clear();
        void update();

        CVec3 mPos; //0x0
        CVec3 mRot; //0xC
        CMat34 mMtx; //0x18
        CMat34 mLocalMat; //0x48
        CMat34 mLocalMatInv; //0x78
        CQuat mQuat; //0xA8
        CVec3 mPrevPos; //0xB8
        CVec3 mPrevRot; //0xC4
        CQuat mLocalQuat; //0xD0
        u32 mFlags; //0xE0
    };
} //namespace ml
