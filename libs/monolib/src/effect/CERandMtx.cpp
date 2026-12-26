// Matrix helpers of the effect objects: rotation by a quarter turn, camera-facing axes and identity.

#include <types.h>
#include <revolution/MTX.h>
#include <nw4r/math.h>
#include <monolib/math.hpp>
#include "monolib/effect/CERandMtx.hpp"
#include "monolib/effect/CERot.hpp"
#include "libs/monolib/src/scn/CScnCameraMan.hpp"

void cerandIdentity(ml::CMat34* out) {
    *out = ml::CMat34::identity;
}

// A quarter turn about x.
void cerandRotateX90(Mtx mtx) {
    CERotXMatrix(mtx, 1.5707964f);
}

// The axes of the camera: what is turned by them is parallel to the screen.
void cerandFaceView(Mtx mtx, const CScnItemCamera* camera) {
    PSMTXTranspose(camera->mTransform.mLocalMatInv.mtx, mtx);
}

// Upright, and turned about y towards the camera.
void cerandFaceCamera(Mtx mtx, CScnItemCamera* camera) {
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
