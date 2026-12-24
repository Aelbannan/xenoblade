#pragma once

#include <types.h>
#include <monolib/math/CVec3.hpp>

struct UnkLayerRun;
struct MpfCullNode;
struct UnkDesc8047BB54;

// Finds the leaves of a map's sphere tree that lie in the view cone and marks their elements.
class UnkClass_8047CA88 {
public:
    UnkClass_8047CA88() {}

    static UnkClass_8047CA88* getInstance();
    void mpfQueryRadiusNodes(MpfCullNode* node);
    void mpfRunDescQuery(UnkDesc8047BB54* desc, ml::CVec3* origin, ml::CVec3* dir, f32 length);

    // name-guess
    const ml::CVec3& getOrigin() const { return *mOrigin; }

    u8 _00[4];
    const ml::CVec3* mOrigin;   // 0x04 camera position
    ml::CVec3 mAxis;            // 0x08 view direction times mLength
    f32 mInvAxisSq;             // 0x14
    f32 mLength;                // 0x18
    MpfCullNode* mNodes;        // 0x1C
    const UnkLayerRun* mRuns;   // 0x20
    const u16* mChildren;       // 0x24
};
