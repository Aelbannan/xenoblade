#pragma once

#include <types.h>
#include <monolib/math/CVec3.hpp>

struct MpfLayerRun;
struct MpfCullNode;
struct MpfFileHeader;

// Finds the leaves of a map's sphere tree that lie in the view cone and marks their elements.
// (name-guess)
class MpfCullQuery {
public:
    MpfCullQuery() {}

    static MpfCullQuery* getInstance();
    void mpfQueryRadiusNodes(MpfCullNode* node);
    void mpfRunDescQuery(MpfFileHeader* desc, ml::CVec3* origin, ml::CVec3* dir, f32 length);

    // name-guess
    const ml::CVec3& getOrigin() const { return *mOrigin; }

    u8 pad_00[4];
    const ml::CVec3* mOrigin;   // 0x04 camera position
    ml::CVec3 mAxis;            // 0x08 view direction times mLength
    f32 mInvAxisSq;             // 0x14
    f32 mLength;                // 0x18
    MpfCullNode* mNodes;        // 0x1C
    const MpfLayerRun* mRuns;   // 0x20
    const u16* mChildren;       // 0x24
};
