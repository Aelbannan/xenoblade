#pragma once

#include "monolib/math/CVec3.hpp"
#include "monolib/math/CQuat.hpp"
#include "monolib/math/Utility.hpp"
#include <revolution/MTX.h>

namespace ml {
    struct CMat33{
        CMat33(){}

        CMat33(float m00, float m01, float m02,
        float m10, float m11, float m12,
        float m20, float m21, float m22){
            set(m00, m01, m02, m10, m11, m12, m20, m21, m22);
        }

        void set(float m00, float m01, float m02,
        float m10, float m11, float m12,
        float m20, float m21, float m22){
            m[0][0] = m00;
            m[0][1] = m01;
            m[0][2] = m02;
            m[1][0] = m10;
            m[1][1] = m11;
            m[1][2] = m12;
            m[2][0] = m20;
            m[2][1] = m21;
            m[2][2] = m22;
        }

        static void mul(CMat33& outMat, const CMat33& mat1, const CMat33& mat2){
            CMat33 mat;
            mat.set(
            mat2.m[0][0]*mat1.m[0][0] + mat2.m[0][1]*mat1.m[1][0] + mat2.m[0][2]*mat1.m[2][0],
            mat2.m[0][0]*mat1.m[0][1] + mat2.m[0][1]*mat1.m[1][1] + mat2.m[0][2]*mat1.m[2][1],
            mat2.m[0][0]*mat1.m[0][2] + mat2.m[0][1]*mat1.m[1][2] + mat2.m[0][2]*mat1.m[2][2],
            mat2.m[1][0]*mat1.m[0][0] + mat2.m[1][1]*mat1.m[1][0] + mat2.m[1][2]*mat1.m[2][0],
            mat2.m[1][0]*mat1.m[0][1] + mat2.m[1][1]*mat1.m[1][1] + mat2.m[1][2]*mat1.m[2][1],
            mat2.m[1][0]*mat1.m[0][2] + mat2.m[1][1]*mat1.m[1][2] + mat2.m[1][2]*mat1.m[2][2],
            mat2.m[2][0]*mat1.m[0][0] + mat2.m[2][1]*mat1.m[1][0] + mat2.m[2][2]*mat1.m[2][0],
            mat2.m[2][0]*mat1.m[0][1] + mat2.m[2][1]*mat1.m[1][1] + mat2.m[2][2]*mat1.m[2][1],
            mat2.m[2][0]*mat1.m[0][2] + mat2.m[2][1]*mat1.m[1][2] + mat2.m[2][2]*mat1.m[2][2]
            );
            outMat = mat;
        }

        void setRotX(float x){
            float sinX = math::sin(x);
            float cosX = math::cos(x);

            set(
            1, 0,    0,
            0, cosX, -sinX,
            0, sinX, cosX
            );
        }

        void setRotZ(float z){
            float sinZ = math::sin(z);
            float cosZ = math::cos(z);

            set(
            cosZ, -sinZ, 0,
            sinZ, cosZ,  0,
            0,    0,     1
            );
        }

        void addRotX(float x){
            CMat33 mat;
            mat.setRotX(x);
            mul(*this, *this, mat);
        }

        void addRotY(float y){
            CMat33 mat;
            mat.setRotY(y);
            mul(*this, *this, mat);
        }

        CMat33& setRotY(float y){
            float sinY = math::sin(y);
            float cosY = math::cos(y);

            set(
            cosY,  0, sinY,
            0,     1, 0,
            -sinY, 0, cosY
            );
            return *this;
        }

        CVec3 operator*(const CVec3& vec) const {
            CVec3 out;
            mul(out, vec);
            return out;
        }

        //Unofficial. The counterpart of CMat34::rotate.
        CVec3 rotate(const CVec3& vec) const {
            return *this * vec;
        }

        void mul(CVec3& outVec, const CVec3& vec) const {
            outVec.set(
                vec.x*m[0][0] + vec.y*m[0][1] + vec.z*m[0][2],
                vec.x*m[1][0] + vec.y*m[1][1] + vec.z*m[1][2],
                vec.x*m[2][0] + vec.y*m[2][1] + vec.z*m[2][2]);
        }

        void setRotXYZ(const CVec3& angle){
            float sinX = math::sin(angle.x);
            float cosX = math::cos(angle.x);
            float sinY = math::sin(angle.y);
            float cosY = math::cos(angle.y);
            float sinZ = math::sin(angle.z);
            float cosZ = math::cos(angle.z);

            set(
            cosY*cosZ, sinX*sinY*cosZ - cosX*sinZ, cosX*sinY*cosZ + sinX*sinZ,
            cosY*sinZ, sinX*sinY*sinZ + cosX*cosZ, cosX*sinY*sinZ - sinX*cosZ,
            -sinY,     sinX*cosY,                  cosX*cosY
            );
        }

        //Roll, then pitch, then yaw.
        CMat33& setRotZXY(const CVec3& angle){
            setRotZ(angle.z);
            addRotX(angle.x);
            addRotY(angle.y);
            return *this;
        }

        void setRotQuat(const CQuat& q){
            float x2 = q.x + q.x;
            float y2 = q.y + q.y;
            float z2 = q.z + q.z;
            float xx = q.x * x2;
            float xy = q.x * y2;
            float xz = q.x * z2;
            float yy = q.y * y2;
            float yz = q.y * z2;
            float zz = q.z * z2;
            float wx = q.w * x2;
            float wy = q.w * y2;
            float wz = q.w * z2;
            m[0][0] = 1.0f - (yy + zz);
            m[0][1] = xy - wz;
            m[0][2] = xz + wy;
            m[1][0] = xy + wz;
            m[1][1] = 1.0f - (xx + zz);
            m[1][2] = yz - wx;
            m[2][0] = xz - wy;
            m[2][1] = yz + wx;
            m[2][2] = 1.0f - (xx + yy);
        }

        void getRotZXY(CVec3& outVec){
            float angle = math::asin(-m[1][2]);
            outVec.x = angle;

            if(angle < halfpi){
                if(angle > -halfpi){
                    //-pi/2 < angle < pi/2
                    outVec.z = math::atan2Rad(m[1][0], m[1][1]);
                    outVec.y = math::atan2Rad(m[0][2], m[2][2]);
                }else{
                    //angle < -pi/2
                    outVec.z = -math::atan2Rad(m[2][0], m[0][0]);
                    outVec.y = 0;
                }
            }else{
                //angle > pi/2
                outVec.z = math::atan2Rad(m[2][0], m[0][0]);
                outVec.y = 0;
            }
        }

        float m[3][3];
    };
} //namespace ml
