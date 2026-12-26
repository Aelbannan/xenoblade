
#include "nw4r_g3d.mch"
#include "monolib/scn/CScn.hpp"
#include <types.h>
#include <string.h>
#include "monolib/scn/CMdlMaterial.hpp"
#include "libs/monolib/src/scn/CScnItemModelNw4r.hpp"
#include <nw4r/g3d/res/g3d_resmdl.h>
#include <nw4r/g3d/res/g3d_resmat.h>
#include <nw4r/g3d/g3d_scnmdl.h>
#include <nw4r/db/db_assert.h>
#include <revolution/GX.h>
#include <monolib/util/MemManager.hpp>

// Groups of a material or a part; the "Hide" entries of the file are number * MAT_GROUP_NUM + group. (name-guess)
enum { MAT_GROUP_NUM = 10 };

// User data keys: groups hidden with a part, and the number of the part.
const char* sHidePartsKey = "Hide";
const char* sPartIdKey = "PID";

CMdlMaterial::CMdlMaterial() {
    mModel = nullptr;
    mAmbColors = nullptr;
    mAmbColorCount = 0;
    mInModelPool = 0;
    mPartId = -1;
    mHidePartCount = 0;
    mHideMatCount = 0;
}

CMdlMaterial::~CMdlMaterial() {}

void CMdlMaterial::bindModel(CScnItemModelNw4r* model) {
    mModel = model;

    nw4r::g3d::ResMdl resMdl(model->mResMdl);

    if (model->hasPoolSpace(resMdl.GetResMatNumEntries() * sizeof(GXColor[4]))) {
        mAmbColors = static_cast<GXColor*>(model->allocPool(resMdl.GetResMatNumEntries() * sizeof(GXColor[4])));
        mInModelPool = 1;
    } else {
        u32 handle = model->mParent->getGroupHandle();
        mAmbColors = (GXColor*)::operator new[](resMdl.GetResMatNumEntries() * sizeof(GXColor[4]), handle);
    }

    u32 matEntry; // material * MAT_GROUP_NUM
    u32 matIdx;
    for (matIdx = 0, matEntry = 0; matIdx < resMdl.GetResMatNumEntries(); matIdx++) {
        nw4r::g3d::ResMat resMat = resMdl.GetResMat(matIdx);
        nw4r::g3d::ScnMdl::CopiedMatAccess access(model->mScnMdl, resMat.GetID());
        nw4r::g3d::ResMatChan chan = access.GetResMatChan(false);

        chan.GXGetChanAmbColor(GX_COLOR0, &mAmbColors[mAmbColorCount++]);
        chan.GXGetChanAmbColor(GX_ALPHA0, &mAmbColors[mAmbColorCount++]);
        chan.GXGetChanAmbColor(GX_COLOR1, &mAmbColors[mAmbColorCount++]);
        chan.GXGetChanAmbColor(GX_ALPHA1, &mAmbColors[mAmbColorCount++]);

        nw4r::g3d::ResUserData userData = resMat.GetResUserData();
        if (userData.IsValid()) {
            for (u32 i = 0; i < userData.GetNumData(); i++) {
                nw4r::g3d::ResUserDataItem item = userData.GetResUserDataItem(i);
                if (strcmp(item.GetName(), sHidePartsKey) == 0) {
                    mHideMats[mHideMatCount++] = matEntry + item.GetValueS32Array()[0];
                    break;
                }
            }
        }

        matEntry += MAT_GROUP_NUM;
    }
}

void CMdlMaterial::readNodeUserData(nw4r::g3d::ResNode node, nw4r::math::MTX34* /*mtx*/) {

    nw4r::g3d::ResUserData userData = node.GetResUserData();
    if (!userData.IsValid()) {
        return;
    }

    for (u32 i = 0; i < userData.GetNumData(); i++) {
        nw4r::g3d::ResUserDataItem item = userData.GetResUserDataItem(i);
        if (strcmp(item.GetName(), sPartIdKey) == 0) {
            // The part's number is the last digit of an eight-letter name.
            if (strlen(mModel->getName()) == 8 && mModel->getName()[7] >= '0' && mModel->getName()[7] <= '9') {
                mPartId = mModel->getName()[7] - '0';
            }
        } else if (strcmp(item.GetName(), sHidePartsKey) == 0) {
            for (u32 j = 0; j < item.GetNumData(); j++) {
                mHideParts[mHidePartCount++] = item.GetValueS32Array()[j];
            }
        }
    }
}

void CMdlMaterial::releaseBuffer() {
    if (mInModelPool == 0) {
        if (mAmbColors != nullptr) {
            operator delete[](mAmbColors);
            mAmbColors = nullptr;
        }
    } else {
        mAmbColors = nullptr;
    }
}

// Hidden materials are culled on both sides.
void CMdlMaterial::showGroup(int show, u32 group) {
    for (s32 i = 0; i < mHideMatCount; i++) {
        s32 entry = mHideMats[i];

        if (group != (u32)(entry % MAT_GROUP_NUM)) {
            continue;
        }

        nw4r::g3d::ResMat mat = nw4r::g3d::ResMdl(mModel->mResMdl).GetResMat((int)(entry / MAT_GROUP_NUM));
        nw4r::g3d::ScnMdl::CopiedMatAccess access(mModel->mScnMdl, mat.GetID());
        nw4r::g3d::ResGenMode genMode = access.GetResGenMode(false);
        nw4r::g3d::ResGenMode matGenMode = mat.GetResGenMode();
        genMode.GXSetCullMode(show ? matGenMode.GXGetCullMode() : GX_CULL_ALL);
    }
}

static inline GXColor packAmbientColor(const f32* rgb) {
    GXColor color;
    color.a = 0xFF;
    color.r = (u8)(255.0f * rgb[0]);
    color.g = (u8)(255.0f * rgb[1]);
    color.b = (u8)(255.0f * rgb[2]);
    return color;
}

int CMdlMaterial::setAmbient(const f32* rgb) {
    if (mAmbColors == nullptr) {
        return false;
    }

    GXColor color = packAmbientColor(rgb);

    for (u32 i = 0; i < nw4r::g3d::ResMdl(mModel->mResMdl).GetResMatNumEntries(); i++) {
        nw4r::g3d::ResMat mat = nw4r::g3d::ResMdl(mModel->mResMdl).GetResMat(i);
        nw4r::g3d::ScnMdl::CopiedMatAccess access(mModel->mScnMdl, mat.GetID());
        nw4r::g3d::ResMatChan chan = access.GetResMatChan(false);

        chan.GXSetChanAmbColor(GX_COLOR0, color);
        chan.GXSetChanAmbColor(GX_ALPHA0, color);
        chan.GXSetChanAmbColor(GX_COLOR1, color);
        chan.GXSetChanAmbColor(GX_ALPHA1, color);
    }

    return true;
}

// Only the materials with that light set (-1 = all). Returns whether there was one.
int CMdlMaterial::setLightSetAmbient(const f32* rgb, s32 lightSet) {
    bool applied = false;

    if (mAmbColors == nullptr) {
        return false;
    }

    GXColor color = packAmbientColor(rgb);

    for (u32 i = 0; i < nw4r::g3d::ResMdl(mModel->mResMdl).GetResMatNumEntries(); i++) {
        nw4r::g3d::ResMat mat = nw4r::g3d::ResMdl(mModel->mResMdl).GetResMat(i);

        if (lightSet != -1) {
            nw4r::g3d::ResMatMisc misc = mat.GetResMatMisc();
            if (misc.GetLightSetIdx() != lightSet) {
                continue;
            }
        }
        nw4r::g3d::ScnMdl::CopiedMatAccess access(mModel->mScnMdl, mat.GetID());
        nw4r::g3d::ResMatChan chan = access.GetResMatChan(false);

        chan.GXSetChanAmbColor(GX_COLOR0, color);
        chan.GXSetChanAmbColor(GX_ALPHA0, color);
        chan.GXSetChanAmbColor(GX_COLOR1, color);
        chan.GXSetChanAmbColor(GX_ALPHA1, color);

        applied = true;
    }

    return applied;
}

int CMdlMaterial::restoreAmbient() {
    if (mAmbColors == nullptr) {
        return false;
    }

    u32 colorIdx = 0;

    for (u32 i = 0; i < nw4r::g3d::ResMdl(mModel->mResMdl).GetResMatNumEntries(); i++) {
        nw4r::g3d::ResMat mat = nw4r::g3d::ResMdl(mModel->mResMdl).GetResMat(i);
        nw4r::g3d::ScnMdl::CopiedMatAccess access(mModel->mScnMdl, mat.GetID());
        nw4r::g3d::ResMatChan chan = access.GetResMatChan(false);

        chan.GXSetChanAmbColor(GX_COLOR0, mAmbColors[colorIdx++]);
        chan.GXSetChanAmbColor(GX_ALPHA0, mAmbColors[colorIdx++]);
        chan.GXSetChanAmbColor(GX_COLOR1, mAmbColors[colorIdx++]);
        chan.GXSetChanAmbColor(GX_ALPHA1, mAmbColors[colorIdx++]);
    }

    return true;
}

// Shows or hides the groups of another part that this one covers.
void CMdlMaterial::showCoveredGroups(u32 show, CScnItemModelNw4r* part) {
    for (u32 i = 0; i < mHidePartCount; i++) {
        s32 entry = mHideParts[i];
        s32 group = entry % MAT_GROUP_NUM;

        if ((u32)(entry / MAT_GROUP_NUM) == part->mMaterial.mPartId) {
            part->showMatGroup(show, group);
        }
    }
}
