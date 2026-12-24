#include "monolib/mpfsys/code_8047CA88.hpp"
#include "monolib/mpfsys/code_8047C034.hpp"
#include <nw4r/math.h>
#include <monolib/math/CVec3.hpp>

UnkClass_8047CA88* UnkClass_8047CA88::getInstance() {
    static UnkClass_8047CA88 instance;
    return &instance;
}

void UnkClass_8047CA88::mpfQueryRadiusNodes(MpfCullNode* node) {
    // Point of the view axis nearest to the node, between its two ends.
    ml::CVec3 tmp;
    nw4r::math::VEC3Sub(tmp, node->pos, getOrigin());
    f32 t = mInvAxisSq * ml::CVec3::dot(mAxis, tmp);
    if (0.0f > t) t = 0.0f;
    if (1.0f < t) t = 1.0f;
    nw4r::math::VEC3Scale(tmp, mAxis, t);
    nw4r::math::VEC3Add(tmp, *mOrigin, tmp);

    // The cone widens with the distance from the camera.
    f32 radius = mLength * (t * sBillboardProbeScaleB) + node->radius;
    nw4r::math::VEC3Sub(tmp, node->pos, tmp);
    if (ml::CVec3::dot(tmp, tmp) < radius * radius) {
        if (node->type != 0) {
            const u16* child = &mChildren[node->index];
            int count = node->count;
            for (int i = 0; i < count; i++) {
                mpfQueryRadiusNodes(&mNodes[child[i]]);
            }
        } else {
            UnkDrawObj::getInstance()->mpfCullMarkLayers(&mRuns[node->index], node->count);
        }
    }
}

void UnkClass_8047CA88::mpfRunDescQuery(UnkDesc8047BB54* desc, ml::CVec3* origin, ml::CVec3* dir, f32 length) {
    MpfsysVtxTables* tables = desc->getData<MpfsysVtxTables>(desc->field_0x24);
    mOrigin = origin;

    mAxis = *dir * length;
    mInvAxisSq = 1.0f / ml::CVec3::dot(mAxis, mAxis);

    mRuns = desc->getData<UnkLayerRun>(tables->ofsRuns);
    mChildren = desc->getData<u16>(tables->ofsChildren);
    mLength = length;
    mNodes = tables->nodes;

    mpfQueryRadiusNodes(tables->nodes);
}
