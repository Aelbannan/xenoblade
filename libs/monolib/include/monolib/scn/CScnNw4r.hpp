#pragma once

#include "monolib/scn/CScn.hpp"
#include "monolib/math/CCol4.hpp"

class CScnNw4r : public CScn{
public:
    CScnNw4r();
    virtual ~CScnNw4r();
    static CScnNw4r* create(CProcess* parent, const char* name, u32 arg, u32 handle, void* param);
    void func_8007DAE0(int arg1, f32* arg2);

private:
    //0x000-0x3EC CScn
}; // size = 0x3EC
