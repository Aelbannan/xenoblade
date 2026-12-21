#pragma once

// Declarations for the free functions defined in code_8025FB10.cpp.

#include <types.h>
#include "kyoshin/cf/object/CActorParamStatusTable.hpp"

class CView;

// The IdTable_* / Counter_* accessors are members of
// cf::CActorParamStatusTable (cf/object/CActorParamStatusTable.hpp).
void TextState_Init(CView* arg);
void TextState_Reset(const u8* messages);
