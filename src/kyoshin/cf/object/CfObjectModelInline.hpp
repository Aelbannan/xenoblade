#pragma once

// CfObjectModel inlines that need the nw4r model class. Kept out of CfObjectModel.hpp
// because the class order of a unit decides the order of its RTTI data.
#include "kyoshin/cf/object/CfObjectModel.hpp"
#include "libs/monolib/src/scn/CScnItemModelNw4r.hpp"

// name-guess: colour the model's ambient light multiplies with.
inline void cf::CfObjectModel::getAmbientColor(ml::CCol4& color) const {
    CScnItemModelNw4r* model = mSubObj98;
    color.r = model->mEnvLight.mAmbMul.x;
    color.g = model->mEnvLight.mAmbMul.y;
    color.b = model->mEnvLight.mAmbMul.z;
    color.a = 1.0f;
}
