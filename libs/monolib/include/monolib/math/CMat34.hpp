#pragma once

#include "monolib/math/CVec3.hpp"
#include "monolib/math/CQuat.hpp"
#include <revolution/MTX.h>

namespace ml {
    struct CMat34{
        CMat34(){}

        CMat34(float m00, float m01, float m02, float m03, float m10, float m11, float m12, float m13,
        float m20, float m21, float m22, float m23){
            set(
                m00,m01,m02,m03,
                m10,m11,m12,m13,
                m20,m21,m22,m23
            );
        }

        CMat34(const nw4r::math::MTX34& mat){
            *static_cast<nw4r::math::MTX34*>(*this) = mat;
        }

        void set(float m00, float m01, float m02, float m03, float m10, float m11, float m12, float m13,
        float m20, float m21, float m22, float m23){
            m[0][0] = m00;
            m[0][1] = m01;
            m[0][2] = m02;
            m[0][3] = m03;
            m[1][0] = m10;
            m[1][1] = m11;
            m[1][2] = m12;
            m[1][3] = m13;
            m[2][0] = m20;
            m[2][1] = m21;
            m[2][2] = m22;
            m[2][3] = m23;
        }

        operator nw4r::math::MTX34*(){
            return reinterpret_cast<nw4r::math::MTX34*>(this);
        }

        operator const nw4r::math::MTX34*() const {
            return reinterpret_cast<const nw4r::math::MTX34*>(this);
        }

        //TODO: can this be included without interfering with the above operators?
        /*
        operator Mtx*(){
            return &m;
        }

        operator const Mtx*() const {
            return &m;
        }
        */

        CMat34 operator*(const CMat34& rhs) const {
            nw4r::math::MTX34 out;
            return *nw4r::math::MTX34Mult(&out, *this, rhs);
        }

        CMat34 operator*(float scale) const {
            nw4r::math::MTX34 out;
            return *nw4r::math::MTX34Mult(&out, *this, scale);
        }

        CMat34 operator+(const CMat34& rhs) const {
            nw4r::math::MTX34 out;
            return *nw4r::math::MTX34Add(&out, *this, rhs);
        }

        CMat34& operator*=(const CMat34& rhs){
            CMat34 out;
            PSMTXConcat(mtx, rhs.mtx, out.mtx);
            *this = out;
            return *this;
        }

        CVec3 operator*(const CVec3& vec) const {
            nw4r::math::VEC3 out;
            return CVec3(*nw4r::math::VEC3TransformCoord(&out, (const nw4r::math::MTX34*)this, (const nw4r::math::VEC3*)&vec));
        }

        //Unofficial. Applies only the rotation part.
        CVec3 rotate(const CVec3& vec) const {
            nw4r::math::VEC3 out;
            return CVec3(*nw4r::math::VEC3TransformNormal(&out, (const nw4r::math::MTX34*)this, (const nw4r::math::VEC3*)&vec));
        }

        void mul(CVec3& outVec, const CVec3& vec) const {
            PSMTXMultVec(mtx, vec, outVec);
        }


        static void mul(CMat34& outMat, const CMat34& mat1, const CMat34& mat2){
            PSMTXConcat(mat2.mtx, mat1.mtx, outMat.mtx);
        }

        void setUnit(){
            PSMTXIdentity(mtx);
        }

        void setScale(float x, float y, float z){
            set(
                x, 0, 0, 0,
                0, y, 0, 0,
                0, 0, z, 0
            );
        }

        void setScale(const CVec3& scale){
            setScale(scale.x, scale.y, scale.z);
        }

        //Unofficial
        void setTranslation(float x, float y, float z){
            set(
                1, 0, 0, x,
                0, 1, 0, y,
                0, 0, 1, z
            );
        }

        //Unofficial
        void setTranslation(const CVec3& vec){
            setTranslation(vec.x, vec.y, vec.z);
        }

        void setRotX(float x){
            float sinX, cosX;
            math::sincos(x, sinX, cosX);

            m[0][0] = 1;
            m[0][1] = 0;
            m[0][2] = 0;
            m[0][3] = 0;
            m[1][0] = 0;
            m[1][1] = cosX;
            m[1][2] = -sinX;
            m[1][3] = 0;
            m[2][0] = 0;
            m[2][1] = sinX;
            m[2][2] = cosX;
            m[2][3] = 0;
        }

        CMat34& setRotY(float y){
            float sinY, cosY;
            math::sincos(y, sinY, cosY);

            m[0][0] = cosY;
            m[0][1] = 0;
            m[0][2] = sinY;
            m[0][3] = 0;
            m[1][0] = 0;
            m[1][1] = 1;
            m[1][2] = 0;
            m[1][3] = 0;
            m[2][0] = -sinY;
            m[2][1] = 0;
            m[2][2] = cosY;
            m[2][3] = 0;
            return *this;
        }

        void setRotZ(float z){
            float sinZ, cosZ;
            math::sincos(z, sinZ, cosZ);

            m[0][0] = cosZ;
            m[0][1] = -sinZ;
            m[0][2] = 0;
            m[0][3] = 0;
            m[1][0] = sinZ;
            m[1][1] = cosZ;
            m[1][2] = 0;
            m[1][3] = 0;
            m[2][0] = 0;
            m[2][1] = 0;
            m[2][2] = 1;
            m[2][3] = 0;
        }

        void addRotX(float x){
            CMat34 mat;
            mat.setRotX(x);
            mul(*this, *this, mat);
        }

        void addRotY(float y){
            CMat34 mat;
            mat.setRotY(y);
            mul(*this, *this, mat);
        }

        void addRotZ(float z){
            CMat34 mat;
            mat.setRotZ(z);
            mul(*this, *this, mat);
        }

        void getRotQuat(CQuat& quat) const{
            CQuat rotation;
            C_QUATMtx(rotation, mtx);
            quat = rotation;
        }

        void setRotQuat(const CQuat& quat){
            PSMTXQuat(mtx, quat);
        }

        void setRotXYZ(const CVec3& angle){
            nw4r::math::MTX34RotXYZRad((nw4r::math::MTX34*)this, angle.x, angle.y, angle.z);
        }

        void setRotZXY(const CVec3& angle){
            setRotZ(angle.z);
            addRotX(angle.x);
            addRotY(angle.y);
        }

        void invert(CMat34* outMat){
            nw4r::math::MTX34Inv((nw4r::math::MTX34*)outMat, (const nw4r::math::MTX34*)this);
        }

        //Unofficial. Inverts a rotation plus translation: transposes the rotation and turns the translation back.
        void invertRigid(){
            float swap;
            swap = m[0][1]; m[0][1] = m[1][0]; m[1][0] = swap;
            swap = m[0][2]; m[0][2] = m[2][0]; m[2][0] = swap;
            swap = m[1][2]; m[1][2] = m[2][1]; m[2][1] = swap;
            CVec3 t(-m[0][3], -m[1][3], -m[2][3]);
            m[0][3] = m[0][0] * t.x + m[0][1] * t.y + m[0][2] * t.z;
            m[1][3] = m[1][0] * t.x + m[1][1] * t.y + m[1][2] * t.z;
            m[2][3] = m[2][0] * t.x + m[2][1] * t.y + m[2][2] * t.z;
        }

        //Unofficial. The rotation part of a row.
        const CVec3& getRow(int row) const {
            return *reinterpret_cast<const CVec3*>(m[row]);
        }

        CVec3 getTranslation() const {
            return CVec3(m[0][3], m[1][3], m[2][3]);
        }

        void addTranslation(float x, float y, float z){
            m[0][3] += x;
            m[1][3] += y;
            m[2][3] += z;
        }

        void getTranslation(CVec3& vec) const {
            vec.set(m[0][3], m[1][3], m[2][3]);
        }

        //Scales every basis column to unit length; zero columns are left alone.
        void normalizeAxes(){
            for(int i = 0; i < 3; i++){
                CVec3 axis(m[0][i], m[1][i], m[2][i]);
                float lenSq = axis.lenSq();
                if(lenSq){
                    nw4r::math::VEC3Scale(axis, axis, 1.0f / nw4r::math::FSqrt(lenSq));
                    m[0][i] = axis.x;
                    m[1][i] = axis.y;
                    m[2][i] = axis.z;
                }
            }
        }

        void addTranslation(const CVec3& vec){
            m[0][3] += vec.x;
            m[1][3] += vec.y;
            m[2][3] += vec.z;
        }


        void replaceTranslation(const CVec3& vec){
            m[0][3] = vec.x;
            m[1][3] = vec.y;
            m[2][3] = vec.z;
        }

        //Unofficial. Same test as CVec3::isZero, element by element.
        bool isIdentity() const {
            return math::abs(m[0][0] - identity.m[0][0]) <= epsilon &&
                   math::abs(m[0][1] - identity.m[0][1]) <= epsilon &&
                   math::abs(m[0][2] - identity.m[0][2]) <= epsilon &&
                   math::abs(m[0][3] - identity.m[0][3]) <= epsilon &&
                   math::abs(m[1][0] - identity.m[1][0]) <= epsilon &&
                   math::abs(m[1][1] - identity.m[1][1]) <= epsilon &&
                   math::abs(m[1][2] - identity.m[1][2]) <= epsilon &&
                   math::abs(m[1][3] - identity.m[1][3]) <= epsilon &&
                   math::abs(m[2][0] - identity.m[2][0]) <= epsilon &&
                   math::abs(m[2][1] - identity.m[2][1]) <= epsilon &&
                   math::abs(m[2][2] - identity.m[2][2]) <= epsilon &&
                   math::abs(m[2][3] - identity.m[2][3]) <= epsilon;
        }

        void getRotAxis(CVec3& vec, float* outAngle) const;
        bool getRotXYZ(CVec3& vec) const;
        bool getRotZXY(CVec3& vec) const;
        bool getRotZYX(CVec3& vec) const;

        union {
            float m[3][4];
            Mtx mtx;
        };

        static CMat34 zero;
        static CMat34 identity;
    };
} //namespace ml
