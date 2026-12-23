#pragma once

class CScnItemModelNw4r;

// Object registered in a model's callback list (CScnItemModel::addCallback), called once per frame
// while the model calculates its world matrices. cf::CfObjectImplMove is the only one. No vtable of
// its own survives in retail, so it is novtable. Names are guesses.
class __declspec(novtable) IScnItemModelCallback {
public:
    virtual ~IScnItemModelCallback() {}
    virtual void execCallback(CScnItemModelNw4r* model) = 0; // 0x0C
};
