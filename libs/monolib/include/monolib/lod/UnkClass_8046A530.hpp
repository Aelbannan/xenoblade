#pragma once

#include <types.h>

// Forward declaration: LODMemMan is defined in LODMemMan.hpp, which includes
// this header.  Only pointer/reference access is needed here.
namespace LOD { class LODMemMan; }

namespace LOD {

/**
 * Unknown LOD sub-object.  This class and LODMemMan form an overlapping pair
 * in the owning container: LODMemMan contains an embedded UnkClass_8046A530
 * at offset 0xabc, and UnkClass_8046A530 has a LODMemMan sub-object embedded
 * at offset 0xa44 (i.e. the two share the same backing memory, viewed from
 * different base offsets).
 *
 * Methods are listed in symbol order.  Everything before offset 0xa44 is
 * opaque padding until those fields are recovered.
 */
class UnkClass_8046A530 {
public:
    /* 8046E500 */ UnkClass_8046A530();
    /* 8046E554 */ ~UnkClass_8046A530();
    // (8046CFB4: no member here; checkLodFlagState lives at 80470F84)
    /* 8046E594 */ void initLodState();
    /* 8046EAA8 */ void isLodActive(int flags, f32 scale);
    /* 8046EAAC */ void setVariation(int type);
    /* 8046EB24 */ void advanceLodAnim(int flags, f32 scale);
    /* 8046ECFC */ void updateLodWalk(u8* elem);
    /* 8046F07C */ void updateLodBatch0(u8* elem, f32 c);
    /* 8046FAB0 */ void updateLodBatch1(u8* elem, f32 c);
    /* 80470550 */ void updateLodBatch2(u8* elem, f32 c);
    /* 80470F84 */ void checkLodFlagState();
    /* 80470FA8 */ void getLodVisState();

    /** Access the LODMemMan sub-object embedded at offset 0xa44. */
    LODMemMan& GetMemMan();

private:
    // Opaque padding up to offset 0xa44 where the LODMemMan sub-object starts.
    u8 mPad_00[0xa44];
    u8 mTail[0x1220 - 0xa44];
    // LOD::LODMemMan sub-object lives here at offset 0xa44.
};

} // namespace LOD
