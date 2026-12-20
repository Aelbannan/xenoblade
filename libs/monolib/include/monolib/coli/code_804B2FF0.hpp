#pragma once

#include <types.h>
#include <revolution/MTX.h>
#include "monolib/coli/CTaskColiManager.hpp"

// Partial layouts / forward decls for cross-TU data declared below (retail
// C-linkage pseudo-imports relocated from code_804B2FF0.cpp). Keep
// signatures/linkage identical - the names are the retail symbol names.
struct CColiBounds;
struct CColiHx;
struct CColiQx;
class CColiManCall;
class CColiProc;
class CColiNode;


// C-linkage imports
extern "C" CColiBounds* g_coliBounds;
extern "C" CColiHx* g_coliHalfExtent;
extern "C" CColiQx* g_coliXformPos;
extern "C" s16 g_coliNodeIndex; // master node index (lha)
// .sdata2 0x8066AEB0.. (0, 1, 0.5) and 0x8066AEC0.. (0, 1, 1e6) are the
// TU-local literal pools of code_804B2FF0 / CTaskColiManager.
extern CColiManCall sColiWalkState;
// Coli_WalkQuery still reads the 1e6 slot through its retail label (a
// volatile read that pins the load schedule; open item).
extern const f32 lbl_eu_8066AEC8;
