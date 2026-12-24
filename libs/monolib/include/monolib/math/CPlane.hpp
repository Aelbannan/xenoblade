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
            return CVec3::dot(pos, mNormal) + mDist;
        }
        
        bool isWithinDistance(const CVec3& vec, float distance) const {
            if(getPointDistance(vec) < distance) return true;
            else return false;
        }

        bool isOnNegativeSide(const CVec3& vec) const {
            if(getPointDistance(vec) < 0) return true;
            else return false;
        }

        bool isOnPositiveSide(const CVec3& vec) const {
            if(getPointDistance(vec) >= 0) return true;
            else return false;
        }

        //Determines if the points are on different sides of the plane.
        bool isDifferentSide(const CVec3& vec1, const CVec3& vec2) const {
            float f0 = getPointDistance(vec2);
            float f1 = getPointDistance(vec1);
            
            bool r3 = f1 >= 0;
            bool r0 = f0 >= 0;
            //TODO: is this some weird inline for calculating if only one of two conditions are true?
            return r3 ^ r0;
        }

        CVec3 mNormal; //0x0
        float mDist; //0x4
    };

} //namespace ml
