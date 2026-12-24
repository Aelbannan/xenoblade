#pragma once

#include <revolution/MTX.h>
#include "monolib/math/CMat34.hpp"

class CScnItemCamera;

// Matrix helpers of the effect objects (code_804D9274.cpp).
void cerandIdentity(ml::CMat34* out);   // name-guess
void cerandRotateX90Wrapper(Mtx mtx);
void cerandTransposeObjCC(Mtx mtx, const CScnItemCamera* camera);
void cerandAimMatrix(Mtx mtx, CScnItemCamera* camera);
