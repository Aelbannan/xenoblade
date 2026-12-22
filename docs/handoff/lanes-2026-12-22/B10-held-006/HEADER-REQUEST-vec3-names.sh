#!/bin/bash
# Run from a repo root. Gives four out-of-line ml::CVec3 / ml::CCol4 members their real (compiler) names, everywhere.
set -e
A=(writeVec3f=__ct__Q22ml5CVec3Ffff scaleVec3f=__ml__Q22ml5CVec3CFf noopAnimVec3=__ct__Q22ml5CVec3Fv copyCol4=__as__Q22ml5CCol4FRCQ22ml5CCol4)
for p in "${A[@]}"; do
  o=${p%%=*}; n=${p#*=}
  grep -rlw "$o" src libs --include='*.cpp' --include='*.hpp' --include='*.h' | while read -r f; do LC_ALL=C sed -i.b10 -E "s/(^|[^A-Za-z0-9_])$o([^A-Za-z0-9_]|\$)/\1$n\2/g" "$f"; rm "$f.b10"; done || true
done
LC_ALL=C sed -i.b10 's/^ml::CCol4\* __as__Q22ml5CCol4F/extern "C" &/' libs/monolib/include/monolib/math/CCol4.hpp; rm libs/monolib/include/monolib/math/CCol4.hpp.b10
.venv/bin/python3 tools/coop/faithful/rename_syms.py writeVec3f=__ct__Q22ml5CVec3Ffff scaleVec3f=__ml__Q22ml5CVec3CFf noopAnimVec3=__ct__Q22ml5CVec3Fv \
  copyCol4__FPQ22ml5CCol4PCQ22ml5CCol4=__as__Q22ml5CCol4FRCQ22ml5CCol4
.venv/bin/python3 tools/coop/faithful/rename_syms.py func_800586E8=__as__Q22ml5CCol4FRCQ22ml5CCol4   # eu
