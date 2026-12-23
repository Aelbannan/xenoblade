#pragma once

#include <types.h>
#include "monolib/monolib_types.hpp"

//Unofficial name
class ICulling {
public:
    virtual ~ICulling(){}
    virtual bool update(CScnItemCamera* camera);
    virtual bool isOccluded(const ml::CVec3& intersectPoint, float distance);
    virtual bool isRayOccluded(const ml::CVec3& rayStartPos, const ml::CVec3& rayEndPos, int flags);
};
