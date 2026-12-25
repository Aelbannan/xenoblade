#pragma once

#include <types.h>
#include "kyoshin/cf/CfGameManagerData.hpp"
#include "kyoshin/cf/object/CfObject.hpp"
#include "kyoshin/cf/object/CfObjectModel.hpp"

#include "kyoshin/cf/CfResObjImpl.hpp"

namespace cf {

// cf::CfResTboxImpl: the treasure-box resource impl. Derives from
// cf::CfResObjImpl.
class CfResTboxImpl : public CfResObjImpl {
public:
    CfResTboxImpl(CfObjectMove* parent);
    virtual ~CfResTboxImpl();
    virtual void update();
    virtual int getObjectTypeMask();
    virtual int getSoundRecord() const;
    void load();
    void idle();
};

} // namespace cf

u8* CfRes_lookupStrTable(u8* archive, int index, u32* out);
