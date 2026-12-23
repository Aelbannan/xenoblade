#pragma once

#include "monolib/math/CMat33.hpp"
#include "monolib/math/CQuat.hpp"
#include "monolib/math/CVec3.hpp"

/* The ml math inlines, declared by symbol name. Retail calls these out of line in functions
where MWCC expands the real member for us (CfCam, CMdlDynamics and a few single functions).
The original surely used the member there; what kept it out of line is still open. Use the
member everywhere else, and drop a declaration when its last caller is solved. */
extern "C" {
    void __ct__Q22ml5CVec3Fv(void* self);
    ml::CVec3* __ct__Q22ml5CVec3Ffff(void* self, float x, float y, float z);
    ml::CVec3* __ct__Q22ml5CVec3FRCQ22ml5CVec3(void* self, const void* vec);
    ml::CVec3* __as__Q22ml5CVec3FRCQ22ml5CVec3(void* self, const void* vec);
    void __apl__Q22ml5CVec3FRCQ22ml5CVec3(void* self, const void* rhs);
    ml::CVec3* __mi__Q22ml5CVec3CFRCQ22ml5CVec3(void* out, const void* self, const void* rhs);
    ml::CVec3* __ml__Q22ml5CVec3CFf(void* out, const void* self, float x);
    ml::CVec3* normalizeSub__Q22ml5CVec3Fv(void* self);
    float dot__Q22ml5CVec3FRCQ22ml5CVec3RCQ22ml5CVec3(const void* lhs, const void* rhs);
    void __ct__Q22ml5CQuatFv(void* self);
    void setFromTo__Q22ml5CQuatFRCQ22ml5CVec3RCQ22ml5CVec3(void* self, const void* from, const void* to);
    void __ct__Q22ml6CMat33Fv(void* self);
    ml::CMat33* setRotY__Q22ml6CMat33Ff(void* self, float y);
    void __ml__Q22ml6CMat33CFRCQ22ml5CVec3(void* out, const void* self, const void* vec);
    float degToRad__Q22ml4mathFf(float deg);
    float sin__Q22ml4mathFf(float x);
    float cos__Q22ml4mathFf(float x);
    float atan2Rad__Q22ml4mathFff(float y, float x);
    float sqrt__Q22ml4mathFf(float x);
}
