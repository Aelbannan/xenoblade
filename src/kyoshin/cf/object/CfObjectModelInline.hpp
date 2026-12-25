#pragma once

// Functions of CfObjectModel that need the model class of nw4r. Apart from CfObjectModel.hpp, as the order of the
// classes gives the order of the type information.
#include "kyoshin/cf/object/CfObjectModel.hpp"
#include "libs/monolib/src/scn/CScnItemModelNw4r.hpp"

// name-guess: colour the model's ambient light multiplies with.
inline void cf::CfObjectModel::getAmbientColor(ml::CCol4& color) const {
    CScnItemModelNw4r* model = mModel;
    color.r = model->mEnvLight.mTint.x;
    color.g = model->mEnvLight.mTint.y;
    color.b = model->mEnvLight.mTint.z;
    color.a = 1.0f;
}
