#pragma once

#include <types.h>
#include "kyoshin/cf/object/CfObject.hpp"
#include "monolib/math/CVec3.hpp"

namespace cf {

// A named place on the map. Size 0x94.
class CfObjectPoint : public CfObject {
public:
    // The object is not ready yet: the flag that CfObject sets is cleared again.
    CfObjectPoint() : mIsGimmick(0) {
        mObjectFlags &= ~0x00100000;
    }

    virtual ~CfObjectPoint();
    virtual void loadRow();                 //0x48 load name/icon from bdat
    virtual int initialize(CfObjectImpl* impl);         //0x58
    virtual void resetState();                     //0x5C
    virtual void update();                     //0x60
    virtual void release();                  //0x68
    virtual void vfunc6C(const ml::CVec3* vec); //0x6C
    virtual void setImpl(CfObjectImpl* impl);           //0x70
    virtual void setPos(const ml::CVec3* vec); //0x9C (defined in pluginCfs.cpp)
    virtual void setPosXZ(float x, float z);            //0xA0
    virtual void setVisible(int flag);                      //0x158
    virtual int isVisible() { return (mObjectFlags >> 20) & 1; } //0x160

    // Object kind (0x91), widened to int for comparisons.
    int getKind() const { return mFlag91; }

    void setName(const char* name, int val);

    u8 mIsGimmick; // 0x90 made by a gimmick, which also handles the touch
    u8 mFlag91; // 0x91 object kind (CMenuKeyAssign / CHelp_Target / CfObjEnumList)

    enum Kind {
        CF_OBJECT_POINT_KIND_NONE = 0,
        CF_OBJECT_POINT_KIND_MAP_ICON = 6,
        CF_OBJECT_POINT_KIND_9 = 9,
        CF_OBJECT_POINT_KIND_10 = 10,
        CF_OBJECT_POINT_KIND_11 = 11,
        CF_OBJECT_POINT_KIND_TARGET = 12,
        CF_OBJECT_POINT_KIND_SYMBOL_MARK = 14,
        CF_OBJECT_POINT_KIND_15 = 15
    };
};

} // namespace cf

// The object as a place, or null.
cf::CfObjectPoint* getObjectPoint(cf::CfObject* object);

