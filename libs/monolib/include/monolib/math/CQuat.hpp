#pragma once

#include "monolib/math/CVec3.hpp"
#include "monolib/math/MathConstants.hpp"
#include "monolib/math/Utility.hpp"
#include <revolution/MTX.h>

namespace ml {
    struct CQuat{
        CQuat(){}

        CQuat(float x, float y, float z, float w){
            set(x,y,z,w);
        }

        CQuat(Quaternion quat){
            x = quat.x;
            y = quat.y;
            z = quat.z;
            w = quat.w;
        }

        CQuat operator-() const {
            return CQuat(-x, -y, -z, -w);
        }

        CQuat operator*(float s) const {
            return scale(*this, s);
        }

        CQuat operator+(const CQuat& other) const {
            return add(*this, other);
        }

        operator Quaternion*(){
            return reinterpret_cast<Quaternion*>(this);
        }

        operator const Quaternion*() const{
            return reinterpret_cast<const Quaternion*>(this);
        }

        /* Unofficial names. The operators go through one more inline function, like CVec3's: the stack order of
        the temporaries in slerp shows it. They return by value like slerp. */
        static CQuat scale(const CQuat& quat, float scale){
            Quaternion out;
            PSQUATScale(quat, &out, scale);
            return out;
        }

        static CQuat add(const CQuat& lhs, const CQuat& rhs){
            Quaternion out;
            PSQUATAdd(lhs, rhs, &out);
            return out;
        }

        CQuat& operator*=(const CQuat& other){
            PSQUATMultiply(*this, other, *this);
            return *this;
        }

        inline void set(float x, float y, float z, float w){
            this->x = x;
            this->y = y;
            this->z = z;
            this->w = w;
        }

        //Shortest rotation that takes from onto to; half a turn around Y when they are opposite.
        void setFromTo(const CVec3& from, const CVec3& to){
            float d = CVec3::dot(from, to);
            if(d < -0.9999f){
                set(0, 1, 0, 0);
            }else{
                CVec3 axis;
                PSVECCrossProduct(from, to, axis);
                float root = math::sqrt(2.0f * (1.0f + d));
                float inv = 1.0f / root;
                x = axis.x * inv;
                y = axis.y * inv;
                z = axis.z * inv;
                w = 0.5f * root;
            }
        }

        void setAxisAngle(const CVec3& axis, float angle){
            float half = 0.5f * angle;
            float s = math::sin(half);
            x = axis.x * s;
            y = axis.y * s;
            z = axis.z * s;
            w = math::cos(half);
        }

        inline void setIdentity(){
            set(0,0,0,1);
        }
  
        //Sets the quaternion from the given euler angle, following the 3-2-1 conversion.
        inline void setRotXYZ(const CVec3* angle){
            float x = angle->x * 0.5f;
            float y = angle->y * 0.5f;
            float z = angle->z * 0.5f;
            float sinX = math::sin(x);
            float cosX = math::cos(x);
            float sinY = math::sin(y);
            float cosY = math::cos(y);
            float sinZ = math::sin(z);
            float cosZ = math::cos(z);

            this->x = cosZ*(sinX*cosY) - sinZ*(cosX*sinY);
            this->y = cosZ*(cosX*sinY) + sinZ*(sinX*cosY);
            this->z = sinZ*(cosX*cosY) - cosZ*(sinX*sinY);
            this->w = cosZ*(cosX*cosY) + sinZ*(sinX*sinY);
        }

        //Converts this quaternion to euler angles, storing the result in the given vector.
        //Returns false at the pitch singularity, where only x is resolved.
        inline bool getRotXYZ(CVec3* result) const {
            //So many variables :p
            float twoX = x + x;
            float twoY = y + y;
            float twoZ = z + z;

            float twoXZ = x * twoZ;
            float twoYW = w * twoY;

            //NOTE: Unnecessary clamp
            float input = -(twoXZ - twoYW);
            if(input >= 1) input = 1;
            else if(input <= -1) input = -1;
            //y = asin(-(2xz - 2yw))
            float angle = math::asin(input);
            result->y = angle;

            float twoX2 = x * twoX;
            float twoXY = x * twoY;
            float twoZ2 = z * twoZ;
            float twoZW = w * twoZ;
                    
            if (angle < halfpi) {
                if (angle > -halfpi) {
                    //-pi/2 < angle < pi/2
                    float twoY2 = y * twoY;
                    float twoYZ = y * twoZ;
                    float twoXW = w * twoX;
                    //x = atan2(2yz + 2xw, 1 - (2x^2 + 2y^2))
                    result->x = math::atan2Rad(twoYZ + twoXW, 1.0f - (twoX2 + twoY2));
                    //z = atan2(2xy + 2zw, 1 - (2y^2 + 2z^2))
                    result->z = math::atan2Rad(twoXY + twoZW, 1.0f - (twoY2 + twoZ2));
                    return true;
                }else{
                    //angle > pi/2
                    //x = -atan2(2xy - 2zw, 1 - (2x^2 + 2z^2))
                    result->x = -math::atan2Rad(twoXY - twoZW, 1.0f - (twoX2 + twoZ2));
                    result->z = 0;
                    return false;
                }
            }else{
                //angle < -pi/2
                //x = atan2(2xy - 2zw, 1 - (2x^2 + 2z^2))
                result->x = math::atan2Rad(twoXY - twoZW, 1.0f - (twoX2 + twoZ2));
                result->z = 0;
                return false;
            }
        }

        //Unofficial
        CQuat& normalize(){
            PSQUATNormalize(*this, *this);
            return *this;
        }

        //Spherical interpolation from a (t = 0) to b (t = 1) along the shorter arc.
        static CQuat slerp(const CQuat& a, const CQuat& b, float t){
            float dot = PSQUATDotProduct(a, b);
            CQuat target;
            if(dot < 0.0f){
                dot = -dot;
                target = -b;
            }else{
                target = b;
            }
            if(dot >= 1.0f) dot = 1.0f;
            float angle = math::acos(dot);
            if(math::abs(angle) < epsilon) return target;
            float invSin = 1.0f / math::sin(angle);
            float weightA = invSin * math::sin((1.0f - t) * angle);
            float weightB = invSin * math::sin(t * angle);
            return a * weightA + target * weightB;
        }

        static void slerp(CQuat& outQuat, const CQuat& a, const CQuat& b, float t);
        //Unofficial name. This rotation moved towards another one (t = 1 reaches it).
        CQuat slerpTo(const CQuat& to, float t) const {
            CQuat out;
            slerp(out, *this, to, t);
            return out;
        }
        void setRotZXY(const CVec3* angle);
        void getRotZXY(CVec3* result) const;


        struct{
        float x;
        float y;
        float z;
        float w;
        };

        static CQuat zero;
        static CQuat identity;

    };

} //namespace ml
