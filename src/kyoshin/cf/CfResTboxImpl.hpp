#pragma once

#include <types.h>
#include "kyoshin/cf/CfGameManagerData.hpp"
#include "kyoshin/cf/object/CfObject.hpp"
#include "kyoshin/cf/object/CfObjectModel.hpp"

#include "kyoshin/cf/CfResObjImpl.hpp"

namespace cf {

// cf::CfResTboxImpl: the treasure-box resource impl. Derives from
// cf::CfResObjImpl (same 0x1C layout); overrides the state dispatch (0x0C),
// the default param (0x20) and the active poll (0x60).
class CfResTboxImpl : public CfResObjImpl {
public:
    CfResTboxImpl(CfObjectMove* parent);
    virtual ~CfResTboxImpl();
    virtual void ResObj_DispatchState_CCE0();
    virtual int ResObj_DefaultParam_C880();
    virtual int ResObj_PollActive_C950();
    void ResTbox_OpenResource();
    void ResTbox_EmptyStub91B0();
};

} // namespace cf

extern "C" void ResTbox_SetCellBit40(u8* base, int idx1, int idx2, int idx3);
extern "C" bool isSceneActive__Q22cf13CfGameManagerFv();
char* CfRes_getInstPtr29C();
void* CfRes_lookupStrTable(char* self, int index, void** out);
extern "C" void CfObjectMove_setMoveSpeedGated(cf::CfObjectMove* player, float value);
