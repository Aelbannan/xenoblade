#pragma once

#include "monolib/math/CVec3.hpp"

namespace ml {
    struct CPlane {
        CPlane(){
        }
        CPlane(const CVec3& pos, const CVec3& p1, const CVec3& p2){
            set(pos, p1, p2);
        }

        CPlane* set(const CVec3& pos, const CVec3& p1, const CVec3& p2);
        CVec3 getCross(const CVec3& rayOrigin, const CVec3& rayDir);

        void normalize(){
            mNormal.normalizeSub();
        }

        //Sets this plane from a point on it and its unit normal.
        void set(const CVec3& pos, const CVec3& normal){
            mNormal = normal;
            mDist = -nw4r::math::VEC3Dot((const nw4r::math::VEC3*)&pos, (const nw4r::math::VEC3*)&normal);
        }

        void set(float x, float y, float z, float dist){
            mNormal.set(x, y, z);
            mDist = dist;
        }

        float getPointDistance(const CVec3& pos) const {
            return nw4r::math::VEC3Dot((const nw4r::math::VEC3*)&pos, (const nw4r::math::VEC3*)&mNormal) + mDist;
        }

        CVec3 mNormal; //0x0
        float mDist; //0xC
    };

} //namespace ml
