#pragma once

#include <types.h>
#include <math.h>
#include "monolib/math/CCol3.hpp"
#include "kyoshin/cf/object/CfObjectMove.hpp"

namespace cf {
    //size: 0xC
    template <typename T>
    class Flusher {
    public:

        T* mObject;     // 0x0
        s16 mCounter;   // 0x4 (retail lha/sth)
        //0x8: vtable

        // Retail ctor zeroes only the object pointer (CChainState ctor 0x8027F56C).
        Flusher() : mObject(0) {
        }
        virtual ~Flusher(){}

        // The member names below are guesses.
        void set(T* object) {
            mObject = object;
            mCounter = 0;
        }

        void clear() {
            mObject = 0;
            mCounter = 0;
        }

        // Fade the object between white and red, one round every 35 frames.
        void update() {
            if (mObject != 0) {
                mCounter++;
                if (mCounter >= 35) mCounter = 0;
                f32 rate = sin(3.14f * (f32)mCounter / 35.0f);
                ml::CCol3 col = ml::CCol3::lerp(ml::CCol3::red, ml::CCol3::white, rate);
                CfModel_GetSpeedRate(&static_cast<CfObjectMove&>(*mObject), &col.r);
            }
        }
    };
}
