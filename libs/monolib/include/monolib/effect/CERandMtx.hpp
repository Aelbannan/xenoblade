#pragma once

#include <revolution/MTX.h>
#include "monolib/math/CMat34.hpp"

class CScnItemCamera;

// Matrix helpers of the effect objects (CERandMtx.cpp).
void cerandIdentity(ml::CMat34* out);   // name-guess
void cerandRotateX90(Mtx mtx);
void cerandFaceView(Mtx mtx, const CScnItemCamera* camera);
void cerandFaceCamera(Mtx mtx, CScnItemCamera* camera);
