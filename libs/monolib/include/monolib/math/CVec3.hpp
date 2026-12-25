#pragma once

#include "monolib/math/Utility.hpp"
#include "monolib/math/MathConstants.hpp"
#include <revolution/MTX.h>

namespace ml {
    /* Not derived from nw4r::math::VEC3: retail has both copy assignments out of line, VEC3's
    with floats (CTagProcessor) and this one with words (CActParamAnim). A derived class would
    copy its base with floats too. */
    struct CVec3 {
        static CVec3 zero;
        static CVec3 unitX;
        static CVec3 unitY;
        static CVec3 unitZ;
        static CVec3 unit;

        CVec3(){}

        CVec3(float x, float y, float z){
            this->x = x;
            this->y = y;
            this->z = z;
        }

        CVec3(const CVec3& vec){
            x = vec.x;
            y = vec.y;
            z = vec.z;
        }

        CVec3(const nw4r::math::_VEC3& vec){
            x = vec.x;
            y = vec.y;
            z = vec.z;
        }

        /* Conversion functions for converting to the SDK/NW4R vector types.
        The members below (except add and sub) cast their operands for nw4r functions instead: each
        conversion is one more inline call, and the depth decides the register numbers of
        the paired-single inlines (scale: CtrlAct::approachTarget; dot: updateElementsByDesc;
        lenSq: CMdlDynamics::pushSphere). */
        operator Vec*(){
            return reinterpret_cast<Vec*>(this);
        }

        operator const Vec*() const {
            return reinterpret_cast<const Vec*>(this);
        }

        operator nw4r::math::VEC3*(){
            return reinterpret_cast<nw4r::math::VEC3*>(this);
        }

        operator const nw4r::math::VEC3*() const {
            return reinterpret_cast<const nw4r::math::VEC3*>(this);
        }

        void set(float x, float y, float z){
            this->x = x;
            this->y = y;
            this->z = z;
        }

        void set(const CVec3& vec){
            x = vec.x;
            y = vec.y;
            z = vec.z;
        }

        // name-guess: limits each component to [-limit, limit].
        void clamp(float limit){
            if(x > limit) x = limit;
            if(y > limit) y = limit;
            if(z > limit) z = limit;
            if(x < -limit) x = -limit;
            if(y < -limit) y = -limit;
            if(z < -limit) z = -limit;
        }

        void setZero(){
            *this = zero;
        }
        
        CVec3 operator-() const {
            CVec3 out;
            *(nw4r::math::VEC3*)&out = *(const nw4r::math::VEC3*)this * -1.0f;
            return out;
        }

        CVec3 operator+(const CVec3& rhs) const {
            CVec3 out;
            add(out, *this, rhs);
            return out;
        }
        CVec3 operator-(const CVec3& rhs) const {
            CVec3 out;
            sub(out, *this, rhs);
            //nw4r::math::VEC3Sub(out, *this, rhs);
            return out;
        }
        CVec3 operator*(float x) const {
            CVec3 out;
            scale(out, *this, x);
            return out;
        }
        // name-guess: the scalar on the left, as in the weighted sums of catmullRom. Retail's registers
        // there show another body than the one of operator*(float).
        friend CVec3 operator*(float x, const CVec3& vec) {
            CVec3 out;
            scale(out, x, vec);
            return out;
        }
        CVec3 operator/(float x) const {
            CVec3 out;
            scale(out, *this, 1/x);
            return out;
        }

        CVec3& operator+=(const CVec3& rhs) {
            *(nw4r::math::VEC3*)this += *(const nw4r::math::VEC3*)&rhs;
            return *this;
        }
        CVec3& operator-=(const CVec3& rhs) {
            nw4r::math::VEC3Sub((nw4r::math::VEC3*)this, (const nw4r::math::VEC3*)this, (const nw4r::math::VEC3*)&rhs);
            return *this;
        }
        CVec3& operator*=(float x) {
            *(nw4r::math::VEC3*)this *= x;
            return *this;
        }
        CVec3& operator/=(float x) {
            return *this *= (1/x);
        }

        bool operator==(const CVec3& vec) const {
            return x == vec.x && y == vec.y && z == vec.z;
        }

        bool operator!=(const CVec3& vec) const {
            return x != vec.x || y != vec.y || z != vec.z;
        }

        void normalize(){
            if(!isZero()) {
                normalizeSub();
            }else{
                set(0,0,1);
            }
        }

        //Unofficial
        CVec3& normalizeSub(){
            if(x*x + y*y + z*z == 0.0f){
                setZero();
            }else {
                PSVECNormalize(*this,*this);
            }
            return *this;
        }
        
        //Unofficial
        float magnitude() const {
            return x*x + y*y + z*z;
        }

        float getLength() const {
            return math::sqrt(magnitude());
        }

        float length() const {
            return PSVECMag(*this);
        }

        bool isZero() const {
            return math::abs(x) <= epsilon && math::abs(y) <= epsilon &&
                   math::abs(z) <= epsilon;
        }

        bool isErr() const;

        //Unofficial. The largest component.
        float getMax() const {
            float max = x;
            if(y > max) max = y;
            if(z > max) max = z;
            return max;
        }

        //TODO: properly figure out these asm inlines

        float dot(const CVec3& rhs) const {
            return nw4r::math::VEC3Dot((const nw4r::math::VEC3*)this, (const nw4r::math::VEC3*)&rhs);
        }
        static float dot(const CVec3& lhs, const CVec3& rhs) {
            return nw4r::math::VEC3Dot((const nw4r::math::VEC3*)&lhs, (const nw4r::math::VEC3*)&rhs);
        }
        CVec3& cross(CVec3& out, const CVec3& rhs) const {
            PSVECCrossProduct(*this, rhs, out);
            return out;
        }
        float lenSq() const { return nw4r::math::VEC3LenSq((const nw4r::math::VEC3*)this); }

        //Unofficial. Length on the ground plane.
        float getLengthXZ() const {
            return math::sqrt(x*x + z*z);
        }

        //Unofficial. Angles of the direction: up/down against the ground plane, and around the y axis.
        float getPitch() const {
            return math::atan2Rad(y, ::sqrt(x*x + z*z));
        }
        float getYaw() const {
            return math::atan2Rad(x, z);
        }

        /* Unofficial. The difference by value; retail measures distances with the length of its result
        (CBattleManager's actor distances, CAIAction::tagDispatch). operator- gives other code there. */
        static CVec3 difference(const CVec3& lhs, const CVec3& rhs){
            CVec3 out;
            return out.sub(lhs, rhs);
        }

        //Unofficial
        static float distSq(const CVec3& lhs, const CVec3& rhs) {
            return (lhs - rhs).lenSq();
        }

        //Writes straight into this vector (no copy through a temporary as in the static sub).
        CVec3& sub(const CVec3& lhs, const CVec3& rhs){
            nw4r::math::VEC3Sub(*this, lhs, rhs);
            return *this;
        }
        // name-guess: used by CScnVirtualLight only
        void getDifference(CVec3* out, const CVec3* rhs) const {
            nw4r::math::VEC3Sub((nw4r::math::VEC3*)out, (const nw4r::math::VEC3*)this, (const nw4r::math::VEC3*)rhs);
        }
        void add(const CVec3& rhs){
            add(*this, rhs);
        }
        void add(const CVec3& lhs, const CVec3& rhs){
            nw4r::math::VEC3Add(*this, lhs, rhs);
        }
        static void add(CVec3& outVec, const CVec3& lhs, const CVec3& rhs){
            Vec* out = (Vec*)&outVec;
            CVec3 temp;
            nw4r::math::VEC3Add(temp, (const nw4r::math::VEC3*)&lhs, (const nw4r::math::VEC3*)&rhs);
            out->x = temp.x;
            out->y = temp.y;
            out->z = temp.z;
        }

        /* The result is copied through a Vec* local: retail keeps that pointer alive
        (addi rX,r1,N; mr r3,rX into the next call taking the result, e.g. PSVECMag in
        ~20 functions and PSVECCrossProduct in CPlane::set), which only a cast-initialised
        pointer local with several uses reproduces (IRO won't propagate it). A plain cast, not
        the conversion operator: IRO-off callers (updateLightColor) match only without
        the extra inline call. */
        static void sub(CVec3& outVec, const CVec3& lhs, const CVec3& rhs){
            Vec* out = (Vec*)&outVec;
            CVec3 temp;
            nw4r::math::VEC3Sub(temp, (const nw4r::math::VEC3*)&lhs, (const nw4r::math::VEC3*)&rhs);
            out->x = temp.x;
            out->y = temp.y;
            out->z = temp.z;
        }

        //Copies through a Vec* local like add/sub (CPlane::getCross, lerpVec, CETrail::updateGeom).
        static void scale(CVec3& outVec, const CVec3& vec, float scale){
            Vec* out = (Vec*)&outVec;
            CVec3 temp;
            nw4r::math::VEC3Scale(temp, (const nw4r::math::VEC3*)&vec, scale);
            out->x = temp.x;
            out->y = temp.y;
            out->z = temp.z;
        }

        static void scale(CVec3& outVec, float scale, const CVec3& vec){
            Vec* out = outVec;
            CVec3 temp;
            nw4r::math::VEC3Scale(temp, vec, scale);
            out->x = temp.x;
            out->y = temp.y;
            out->z = temp.z;
        }

        static void cross(CVec3& outVec, const CVec3& lhs, const CVec3& rhs){
            CVec3 temp;
            nw4r::math::VEC3Cross(temp, (const nw4r::math::VEC3*)&lhs, (const nw4r::math::VEC3*)&rhs);
            outVec.set(temp);
        }
        
        /* Nesting the variables in a nameless makes mwcc use lwz/stw for struct copies,
        which is more efficient than lfs/stfd. */
        //The array view is indexed by component (see ColiExpandCapsule).
        union{
            struct{
                float x;
                float y;
                float z;
            };
            float v[3];
        };

    };

} //namespace ml
