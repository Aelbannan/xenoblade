#pragma once

// Owner header for monolib/src/effect/code_804D854C.cpp.  The concrete
// CDrawCtx layout lives in the defining and calling TUs; these
// helpers only pass pointers to them.
struct CDrawCtx;
class CScn;

// Real C++ entry points defined in code_804D854C.cpp (retail mangles them).
void pushEffectFog(int type, int flag);
void releaseEffectDrawTex(CDrawCtx* draw);
int setupEffectDrawCtx(CDrawCtx* draw, CScn* desktop, void* material);
