#include "monolib/math.hpp"
#include <revolution/MTX.h>

namespace ml{
    CQuat CQuat::zero = CQuat(0,0,0,0);
    CQuat CQuat::identity = CQuat(0,0,0,1);

    void CQuat::slerp(CQuat& outQuat, const CQuat& a, const CQuat& b, float t){
        C_QUATSlerp(a, b, outQuat, t);
    }

    // Builds R = Ry * Rx * Rz from the euler angles (radians) and converts to
    // a quaternion.
    void CQuat::setRotZXY(const CVec3* vec) {
        Mtx rotZ, rotY, rotX;
        CQuat quat;

        f32 zAng = vec->z;
        f32 sinZ = nw4r::math::SinRad(zAng);
        f32 cosZ = nw4r::math::CosRad(zAng);

        rotZ[0][0] = cosZ;  rotZ[0][1] = -sinZ; rotZ[0][2] = 0.0f;   rotZ[0][3] = 0.0f;
        rotZ[1][0] = sinZ;  rotZ[1][1] = cosZ;  rotZ[1][2] = 0.0f;   rotZ[1][3] = 0.0f;
        rotZ[2][0] = 0.0f;   rotZ[2][1] = 0.0f;   rotZ[2][2] = 1.0f; rotZ[2][3] = 0.0f;

        f32 xAng = vec->x;
        f32 sinX = nw4r::math::SinRad(xAng);
        f32 cosX = nw4r::math::CosRad(xAng);

        rotX[0][0] = 1.0f;    rotX[0][1] = 0.0f;   rotX[0][2] = 0.0f;   rotX[0][3] = 0.0f;
        rotX[1][0] = 0.0f;   rotX[1][1] = cosX;  rotX[1][2] = -sinX; rotX[1][3] = 0.0f;
        rotX[2][0] = 0.0f;   rotX[2][1] = sinX;  rotX[2][2] = cosX;  rotX[2][3] = 0.0f;

        PSMTXConcat(rotX, rotZ, rotZ);

        f32 yAng = vec->y;
        f32 sinY = nw4r::math::SinRad(yAng);
        f32 cosY = nw4r::math::CosRad(yAng);

        rotY[0][0] = cosY;  rotY[0][1] = 0.0f;   rotY[0][2] = sinY;  rotY[0][3] = 0.0f;
        rotY[1][0] = 0.0f;   rotY[1][1] = 1.0f;    rotY[1][2] = 0.0f;   rotY[1][3] = 0.0f;
        rotY[2][0] = -sinY; rotY[2][1] = 0.0f;   rotY[2][2] = cosY;  rotY[2][3] = 0.0f;

        PSMTXConcat(rotY, rotZ, rotZ);

        C_QUATMtx(quat, rotZ);
        *this = quat;
    }
    
    void CQuat::getRotZXY(CVec3* outVec) const {
        CMat34 mat;
        mat.setRotQuat(*this);
        mat.getRotZXY(*outVec);
    }
} //namespace ml
