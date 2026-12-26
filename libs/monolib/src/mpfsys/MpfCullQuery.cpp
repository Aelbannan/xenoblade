#include "monolib/mpfsys/MpfCullQuery.hpp"
#include "monolib/mpfsys/MpfLayerDrawer.hpp"
#include <nw4r/math.h>
#include <monolib/math/CVec3.hpp>

MpfCullQuery* MpfCullQuery::getInstance() {
    static MpfCullQuery instance;
    return &instance;
}

void MpfCullQuery::mpfQueryRadiusNodes(MpfCullNode* node) {
    // Point of the view axis nearest to the node, between its two ends.
    ml::CVec3 offset;
    nw4r::math::VEC3Sub(offset, node->pos, getOrigin());
    f32 t = mInvAxisSq * ml::CVec3::dot(mAxis, offset);
    if (0.0f > t) t = 0.0f;
    if (1.0f < t) t = 1.0f;
    nw4r::math::VEC3Scale(offset, mAxis, t);
    nw4r::math::VEC3Add(offset, *mOrigin, offset);

    // The cone widens with the distance from the camera.
    f32 radius = mLength * (t * sMpfViewHeightScale) + node->radius;
    nw4r::math::VEC3Sub(offset, node->pos, offset);
    if (ml::CVec3::dot(offset, offset) < radius * radius) {
        if (node->type != 0) {
            const u16* child = &mChildren[node->index];
            int count = node->count;
            for (int i = 0; i < count; i++) {
                mpfQueryRadiusNodes(&mNodes[child[i]]);
            }
        } else {
            MpfLayerDrawer::getInstance()->mpfCullMarkLayers(&mRuns[node->index], node->count);
        }
    }
}

void MpfCullQuery::mpfRunDescQuery(MpfFileHeader* desc, ml::CVec3* origin, ml::CVec3* dir, f32 length) {
    MpfElementTables* tables = desc->getData<MpfElementTables>(desc->ofsElementTables);
    mOrigin = origin;

    mAxis = *dir * length;
    mInvAxisSq = 1.0f / ml::CVec3::dot(mAxis, mAxis);

    mRuns = desc->getData<MpfLayerRun>(tables->ofsRuns);
    mChildren = desc->getData<u16>(tables->ofsChildren);
    mLength = length;
    mNodes = tables->nodes;

    mpfQueryRadiusNodes(tables->nodes);
}
