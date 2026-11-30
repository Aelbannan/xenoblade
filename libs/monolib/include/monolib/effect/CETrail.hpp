#pragma once

#include <types.h>

// Effect-system singleton head (lbl_eu_8065FC18): the allocation handle
// sits at +0x4.
struct MemManGlob {
    u32 field_0x00;
    const void* field_0x04;
};

// Forward declarations needed for the C-linkage import signatures
struct CETrail;
struct CETrailNode;

namespace ml {
struct CVec3;
struct CVec4;
}

// C-linkage imports (retail symbol names - keep linkage/signatures verbatim)
void TrailNode_Init(CETrailNode* node);
void Trail_AppendPoint(CETrail* t, const ml::CVec3* posA, const ml::CVec3* posB,
                              const ml::CVec4* color, const ml::CVec4* scale);
