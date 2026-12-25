#include "nw4r_g3d.mch"

// Names (or prefixes, with a two-digit number) of the nodes and materials.
const char* sViewNodeName = "JUview";
const char* sIrisMatName = "mtIris";

#include <harness_catalog.h>
#include "monolib/math/MathConstants.hpp"
#include <nw4r/g3d/g3d_scnmdl.h>
#include <nw4r/g3d/res/g3d_resmat.h>
#include <nw4r/g3d/res/g3d_resanmchr.h>
#include <nw4r/g3d/res/g3d_resmdl.h>
#include <nw4r/g3d/res/g3d_resnode.h>
#include <nw4r/db/db_assert.h>
#include <string.h>
#include <monolib/util/FixStr.hpp>
#include "libs/monolib/src/scn/CMdlAnmUV.hpp"
#include "libs/monolib/src/scn/CScnItemModelNw4r.hpp"
#include "monolib/math/FloatUtils.hpp"

CMdlAnmUV::CMdlAnmUV() {
    mModel = nullptr;
    mPairCount = 0;
    mHasBasePair = 0;
    mTurnedAxes = 0;
}

CMdlAnmUV::~CMdlAnmUV() {}

const char* getIrisMatName() { return sIrisMatName; }

void CMdlAnmUV::bindModel(CScnItemModelNw4r* model) {
    mModel = model;
    // The view nodes of "pc06xxxx" and "np705011" have other axes.
    if (strlen(model->getName()) == 8) {
        if (model->getName()[0] == 'p' && model->getName()[1] == 'c' && model->getName()[2] == '0' &&
            model->getName()[3] == '6') {
            mTurnedAxes = 1;
        } else if (model->getName()[0] == 'n' && model->getName()[1] == 'p' && model->getName()[2] == '7' &&
                   model->getName()[3] == '5' && model->getName()[4] == '0' && model->getName()[5] == '1' &&
                   model->getName()[6] == '0' && model->getName()[7] == '1') {
            mTurnedAxes = 1;
        }
    }

    // The pair without a number.
    nw4r::g3d::ResNode baseNode = nw4r::g3d::ResMdl(model->mResMdl).GetResNode(sViewNodeName);
    if (baseNode.IsValid()) {
        nw4r::g3d::ResMat baseMat = nw4r::g3d::ResMdl(model->mResMdl).GetResMat(sIrisMatName);
        if (baseMat.IsValid()) {
            mNodeIds[mPairCount] = baseNode.GetID();
            mMatIds[mPairCount] = baseMat.GetID();
            mPairNo[mPairCount] = -1;
            mHasBasePair = 1;
            mPairCount++;
            model->addCallbackNode(baseNode.GetID());
        }
    }

    // Every node "JUviewNN" goes with the material "mtIrisNN".
    const u32 sfxOfs = strlen(sViewNodeName) + 2;
    const u32 matLen = strlen(sIrisMatName) + 2;
    ml::FixStr<16> expect;
    const u32 nNodes = nw4r::g3d::ResMdl(model->mResMdl).GetResNodeNumEntries();
    for (u32 i = 0; i < nNodes; i++) {
        nw4r::g3d::ResNode node = nw4r::g3d::ResMdl(model->mResMdl).GetResNode(i);
        const char* nodeName = node.GetName();
        if (nodeName != strstr(nodeName, sViewNodeName)) {
            continue;
        }
        if (strlen(nodeName) < sfxOfs) {
            continue;
        }
        if (nodeName[sfxOfs - 2] < '0' || nodeName[sfxOfs - 2] > '9') {
            continue;
        }
        if (nodeName[sfxOfs - 1] < '0' || nodeName[sfxOfs - 1] > '9') {
            continue;
        }
        expect.format("%s%d%d", sIrisMatName, nodeName[sfxOfs - 2] - '0', nodeName[sfxOfs - 1] - '0');

        const u32 nMats = nw4r::g3d::ResMdl(model->mResMdl).GetResMatNumEntries();
        for (u32 j = 0; j < nMats; j++) {
            const nw4r::g3d::ResMat mat = nw4r::g3d::ResMdl(model->mResMdl).GetResMat(j);
            const char* matName = mat.ofs_to_ptr<char>(mat.ref().name);
            if (matName != strstr(matName, sIrisMatName)) {
                continue;
            }
            if (strlen(matName) < matLen) {
                continue;
            }
            // Both prefixes have the same length, so the node's offset serves for the material too.
            if (matName[sfxOfs - 2] < '0' || matName[sfxOfs - 2] > '9') {
                continue;
            }
            if (matName[sfxOfs - 1] < '0' || matName[sfxOfs - 1] > '9') {
                continue;
            }
            if (nodeName[sfxOfs - 2] != matName[sfxOfs - 2] || nodeName[sfxOfs - 1] != matName[sfxOfs - 1]) {
                continue;
            }
            mNodeIds[mPairCount] = node.GetID();
            mMatIds[mPairCount] = mat.GetID();
            mPairNo[mPairCount] = (nodeName[sfxOfs - 2] - '0') * 10 + (nodeName[sfxOfs - 1] - '0');
            mPairCount++;
            model->addCallbackNode(node.GetID());
            break;
        }
    }

    if (mTurnedAxes != 0 && (s32)mPairCount >= 3) {
        u16 firstMatId = mMatIds[0];
        mMatIds[0] = mMatIds[1];
        mMatIds[1] = firstMatId;
    }
}

int CMdlAnmUV::applyNode(u32 nodeId, const nw4r::g3d::ChrAnmResult* result) {
    s32 count = 0;
    nw4r::g3d::ResTexSrt texSrt(nullptr);
    for (u32 i = 0; i < mPairCount; i++) {
        if (mNodeIds[i] != nodeId) {
            continue;
        }
        if (i == 2 && mModel->isTalking() != 0) {
            continue;
        }
        ml::CVec3 t;
        count++;
        result->GetTranslate(t);
        if (i < 2) {
            bool allSmall = false;
            bool smallXY = false;
            if (ml::math::abs(t.x) <= ml::epsilon && ml::math::abs(t.y) <= ml::epsilon) {
                smallXY = true;
            }
            if (smallXY && ml::math::abs(t.z) <= ml::epsilon) {
                allSmall = true;
            }
            if (allSmall && mModel->getEyeState() != CMdlAnmEye::EYE_OPEN) {
                continue;
            }
        }
        nw4r::g3d::ScnMdl::CopiedMatAccess cma(mModel->mScnMdl, mMatIds[i]);
        texSrt = cma.GetResTexSrt(false);
        if (!texSrt.IsValid()) {
            continue;
        }
        ml::CMat34 mtx;
        if ((mHasBasePair != 0 && i == 0) || mTurnedAxes != 0) {
            mtx.set(1.0f, 0.0f, 0.0f, -t.z, 0.0f, 1.0f, 0.0f, -t.y, 0.0f, 0.0f, 1.0f, 0.0f);
        } else {
            mtx.set(1.0f, 0.0f, 0.0f, -t.x, 0.0f, 1.0f, 0.0f, -t.z, 0.0f, 0.0f, 1.0f, 0.0f);
        }
        texSrt.SetEffectMtx(0, mtx);
        texSrt.SetEffectMtx(1, mtx);
        texSrt.SetEffectMtx(2, mtx);
    }
    return count != 0;
}
