#pragma once

#include <nw4r/math.h>
#include <stdlib.h>
#include "monolib/math/MathConstants.hpp"

#define PI 3.14159265f
#define DEG2RAD(x) ((x)*(PI/180.0f))

//Utility math functions
namespace ml{
    namespace math{

    inline double fabs(double x){
        return __fabs(x);
    }

    inline float abs(const float& x){
        return fabs(x);
    }

    inline s8 abs(const s8& x){
        return ::abs(x);
    }

    inline float sqrt(float x){
        return nw4r::math::FSqrt(x);
    }

    // name-guess: x squared. The inline call (not a bare `x * x`) gives retail's
    // register order in CfPopManager::collectNearPoints.
    inline float square(float x){
        return x * x;
    }

    //Smaller of the two; keeps b when they are equal (CBattleManager::carryOutBlow, carryOutEffect).
    inline float min(float a, float b) {
        return a < b ? a : b;
    }

    // name-guess: the point at t between a and b.
    inline float lerp(float a, float b, float t) {
        return t * (b - a) + a;
    }

    inline float clamp(float x, float min, float max) {
        if (x < min) x = min;
        else if(x > max) x = max;
        return x;
    }

    // Round to the nearest integer, halves away from zero.
    inline int round(float x){
        return x + (x > 0.0f ? 0.5 : -0.5);
    }

    // name-guess: degrees -> radians through the shared deg2rad constant. The
    // inline call (not a bare `x * deg2rad`) is what gives retail's register
    // order in CtrlAct's static initializer.
    inline float degToRad(float deg){
        return deg * deg2rad;
    }

    // name-guess: the reverse of degToRad.
    inline float radToDeg(float rad){
        return rad * rad2deg;
    }

    inline float sin(float x){
        return nw4r::math::SinRad(x);
    }

    inline float cos(float x){
        return nw4r::math::CosRad(x);
    }

    inline void sincos(float x, float& sinX, float& cosX){
        sinX = sin(x);
        cosX = cos(x);
    }

    inline float asin(float x){
        x = clamp(x, -1.0f, 1.0f);
        return nw4r::math::AsinRad(x);
    }

    inline float acos(float x){
        return nw4r::math::AcosRad(clamp(x, -1.0f, 1.0f));
    }

    inline float atan2(float y, float x){
        return nw4r::math::Atan2FIdx(y, x);
    }

    inline float atan2Deg(float y, float x){
        return nw4r::math::Atan2Deg(y, x);
    }

    inline float atan2Rad(float y, float x){
        return nw4r::math::Atan2Rad(y, x);
    }

    // Squared length of three floats.
    inline float lenSq(const float* vec){
        return vec[0]*vec[0] + vec[1]*vec[1] + vec[2]*vec[2];
    }

    } //namespace math
} //namespace ml
