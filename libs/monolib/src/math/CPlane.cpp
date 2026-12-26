#include "monolib/math.hpp"

namespace ml {

    //Sets this plane from the given position, and two given points on the plane.
    CPlane* CPlane::set(const CVec3& pos, const CVec3& p1, const CVec3& p2){
        CVec3 edge1, edge2, cross;
        CVec3::sub(edge1, p1, pos);
        CVec3::sub(edge2, p2, pos);
        CVec3::cross(cross, edge1, edge2);

        mNormal = cross;
        mNormal.normalizeSub();
        mDist = -CVec3::dot(pos, mNormal);

        return this;
    }

    //Calculates the intersection point of the given ray with this plane.
    /* BUG: No check is done to see if the second dot product is near 0 (the ray runs along the plane).
    In that specific case, the function will return a nonsense value. Behind the origin counts too. */
    CVec3 CPlane::getCross(const CVec3& rayOrigin, const CVec3& rayDir){
        //Calculate the time t at which the ray will intersect the plane
        //Distance is flipped, so + distance is used
        float t = -(mDist + CVec3::dot(mNormal, rayOrigin)) / CVec3::dot(mNormal, rayDir);

        //Calculate the intersection point
        return rayOrigin + rayDir * t;
    }

}
