#include <nw4r/g3d.h>
#include <nw4r/ut.h>

namespace nw4r {
namespace g3d {

// NOTE: the retail split for g3d_anmvis.cpp keeps only the two free
// ApplyVisAnmResult functions (0x803E3E04-0x803E3F4C, 0x148 bytes) and
// AnmObjVis::TYPE_NAME (.rodata). The AnmObjVis / AnmObjVisNode /
// AnmObjVisOR / AnmObjVisRes class methods are not referenced by the game,
// so the retail linker garbage-collected them; reconstructing them here
// would overshoot the split budget. The class declarations (with the inline
// TestExistence/TestDefined) live in g3d_anmvis.h.

NW4R_G3D_RTTI_DEF(AnmObjVis);

/******************************************************************************
 *
 * ApplyVisAnmResult
 *
 ******************************************************************************/
void ApplyVisAnmResult(ResMdl mdl, AnmObjVis* pObj) {
    u32 numNode = mdl.GetResNodeNumEntries();

    for (u32 i = 0; i < numNode; i++) {
        if (!pObj->TestExistence(i)) {
            continue;
        }

        ResNode node = mdl.GetResNode(i);
        node.SetVisibility(pObj->GetResult(i));
    }
}

void ApplyVisAnmResult(u8* byteVec, ResMdl mdl, AnmObjVis* pObj) {
    u32 numNode = mdl.GetResNodeNumEntries();

    for (u32 i = 0; i < numNode; i++) {
        if (!pObj->TestExistence(i)) {
            continue;
        }

        byteVec[i] = pObj->GetResult(i);
    }
}

} // namespace g3d
} // namespace nw4r
