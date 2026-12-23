#pragma once

#include "monolib/math/CVec3.hpp"

/* ml::CVec3 constructors declared by symbol name, for CPartsChangeMan::DispatchChangeRecord only.
Retail calls them out of line there and MWCC expands the real member for us; the original surely
used the member. Delete this header when that function is solved. */
extern "C" {
    void __ct__Q22ml5CVec3Fv(void* self);
    ml::CVec3* __ct__Q22ml5CVec3FRCQ22ml5CVec3(void* self, const void* vec);
}
