// Matrix helpers of the effect objects: rotation by a quarter turn and camera-facing axes.

#include <harness_catalog.h>
#include <revolution/MTX.h>
#include <nw4r/math.h>
#include <monolib/math.hpp>
#include "libs/monolib/src/scn/CScnCameraMan.hpp"

extern "C" {
// Rotate `mtx` about the X axis by `angle` (code_804DB938.cpp).
void CERotXMatrix(Mtx mtx, f32 angle);

// cerandRotateX90Wrapper: load pi/2 and tail-call the X-axis rotation helper.
void cerandRotateX90Wrapper(Mtx mtx) {
    CERotXMatrix(mtx, 1.5707964f);
}

// cerandTransposeObjCC: transpose the camera item's view matrix into mtx.
void cerandTransposeObjCC(Mtx mtx, const CScnItemCamera* camera) {
    PSMTXTranspose(camera->mTransform.mLocalMatInv.mtx, mtx);
}

// cerandAimMatrix: build an orientation matrix whose Z axis is the third row
// of the camera item's view matrix, then transpose it.
void cerandAimMatrix(Mtx mtx, CScnItemCamera* camera) {
    *(ml::CMat34*)mtx = ml::CMat34::identity;
    mtx[2][0] = camera->mTransform.mLocalMatInv.mtx[2][0];
    mtx[2][1] = 0.0f;
    mtx[2][2] = camera->mTransform.mLocalMatInv.mtx[2][2];
    mtx[2][3] = 0.0f;
    PSVECNormalize((Vec*)&mtx[2], (Vec*)&mtx[2]);
    PSVECCrossProduct((Vec*)&mtx[1], (Vec*)&mtx[2], (Vec*)&mtx[0]);
    mtx[0][3] = 0.0f;
    PSMTXTranspose(mtx, mtx);
}
} // extern "C"
