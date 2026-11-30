#define IWORK_EVENT_INLINE_DTOR
// kyoshin/CTaskGamePic.cpp
// CTaskGamePic task wrapper: CProcess-derived task that hosts a scene render
// callback (IScnRender subobject), an async file load, and a GX texture bound
// from the loaded palette. Size 0xC8.

#include "kyoshin/CTaskGamePic.hpp"

#include "monolib/core/CDrawGX.hpp"
#include "monolib/core/CView.hpp"
#include "monolib/core/CViewRoot.hpp"
#include "monolib/device/CDeviceFile.hpp"
#include "monolib/device/CDeviceGX.hpp"
#include "monolib/device/CDeviceVI.hpp"
#include "monolib/work/CWorkThreadSystem.hpp"
#include "monolib/util/MemManager.hpp"

#include <revolution/tpl/TPL.h>


CTaskGamePic::CTaskGamePic(CScn* scene)
    : mScene(scene), mFileHandle(nullptr), field_64(nullptr), field_68(nullptr), field_8C(0),
      mColCur(0.0f, 0.0f, 0.0f, 0.0f),
      mColFrom(0.0f, 0.0f, 0.0f, 0.0f),
      mColTo(0.0f, 0.0f, 0.0f, 0.0f),
      param_C0(0), param_C4(0) {}

// CTTask<CTaskGamePic> out-of-line Move/Draw/dtors (retail emits these as
// standalone functions; the inline CTTask header copy would mark them inline).
template <>
CTTask<CTaskGamePic>::~CTTask() {}

CTaskGamePic::~CTaskGamePic() {}

// ---------------------------------------------------------------------------
// GamePicShiftTexParams - shifts the 8-word texture/palette parameter block
// (0x90..0xC4). If the 3rd source word is non-zero the source block also
// overwrites the "current" block at 0x90.
// ---------------------------------------------------------------------------
extern "C" void GamePicShiftTexParams(CTaskGamePic* ths, u32 index, const ml::CCol4& src) {
    u32 sh = index << 8;
    ths->mColFrom = ths->mColCur;
    ths->mColTo = src;
    ths->param_C0 = sh;
    ths->param_C4 = sh;
    if (index == 0) {
        ths->mColCur = src;
    }
}

// ---------------------------------------------------------------------------
// GamePicStartFileLoad - kicks off an async file load for the scene's
// resource, using the embedded file-event object at +0x54 as the callback.
// Retail saves r29-r31 with stmw/lmw (size-opt frame shape).
// ---------------------------------------------------------------------------
void GamePicStartFileLoad(CTaskGamePic* ths, const char* path) {
    IWorkEvent* ev = ths;
    u32 handle = ths->mScene->getAllocHandle();
    CFileHandle* fh = CDeviceFile::readFile(handle, path, ev, 0, 0);
    ths->mFileHandle = fh;
    CDeviceFile::tryUpdateJobPriority(fh, 0);
}

// ---------------------------------------------------------------------------
// Init - registers the render callback subobject with the scene,
// using priority 0xb (HUD layer).
// ---------------------------------------------------------------------------
void CTaskGamePic::Init() {
    IScnRender* rp = this;
    mScene->addRenderCB(rp, 0xb, 0);
}

// ---------------------------------------------------------------------------
// Term - unregisters the render callback, cancels the async load,
// waits for drawing to drain, and frees palette/texture memory.
// ---------------------------------------------------------------------------
void CTaskGamePic::Term() {
    IScnRender* rp = this;
    mScene->removeRenderCB(rp);
    if (mFileHandle) {
        CDeviceFile::cancel(mFileHandle);
        mFileHandle = nullptr;
    }
    CDeviceVI::waitForDrawDone();
    if (field_64) {
        mtl::MemManager::deallocate(field_64);
        field_64 = nullptr;
    }
}

// ---------------------------------------------------------------------------
// Move - animates the colour fade between the "from" (0xA0) and "to"
// (0xB0) RGBA vectors into the current colour (0x90). param_C0 is an 8.8
// fixed-point countdown, param_C4 the fixed total. Each call steps 0x100 and
// lerps current by t = param_C0/param_C4; when the countdown ends the target
// colour is snapped in and the counter cleared. The counters are split into
// high/low bytes (/256 and %256) before the int->f32 casts so the ratio is
// computed from exact byte values.
// ---------------------------------------------------------------------------
// Size-opt: retail keeps both /256 computations per counter (no CSE) and
// interleaves the sdata2 float loads, matching the -Os scheduler.
void CTaskGamePic::Move() {
    if (param_C0 == 0) return;
    s32 c1 = (s32)param_C0 - 0x100;
    param_C0 = (u32)c1;
    if (c1 <= 0) {
        // Countdown finished: snap the target colour in and clear the counter.
        mColCur = mColTo;
        param_C0 = 0;
        return;
    }
    s32 c4 = (s32)param_C4;
    // Size-opt (-O4,s) lowers signed % to the div-based srawi/addze/slwi/subf
    // form seen in retail (the -O4,p default gives an rlwinm pair instead).
    // The low byte is divided by 256.0f and the high byte cast directly;
    // MWCC folds the division into the retail 1/256 sdata2 slot and emits
    // the int->f32 magic from the casts. Writing the scale as a named
    // constant or as a multiply changes the fmadds operand order, so keep
    // this arithmetic shape.
    f32 t = ((f32)(c1 % 256) / 256.0f + (f32)(c1 / 256)) /
            ((f32)(c4 % 256) / 256.0f + (f32)(c4 / 256));
    f32 inv = 1.0f - t;
    mColCur.r = mColFrom.r * t + mColTo.r * inv;
    mColCur.g = mColFrom.g * t + mColTo.g * inv;
    mColCur.b = mColFrom.b * t + mColTo.b * inv;
    mColCur.a = mColFrom.a * t + mColTo.a * inv;
}
// ---------------------------------------------------------------------------
// cbRenderBefore - pre-render hook: draws the loaded picture texture
// (mTexObj) as a 4-vertex quad centered on the current view, then a full-
// screen colour wash from the current 0x90 RGBA block. Both passes go through
// stack CDrawGX helpers; the whole thing is gated on the 0x8C ready flag and
// the palette data pointer.
//
// Retail prologue is the size-opt _savegpr_28 form (addi r11 + bl _savegpr),
// so the function sits under the same optimize_for_size wrap as the ctor/
// create (r28-r31 live across the many CDrawGX calls).
// ---------------------------------------------------------------------------
void CTaskGamePic::cbRenderBefore(CScn*) {
    const CTaskGamePicTexData* tex;
    if (field_8C == 0) return;
    CView* view = CView::getCurrentView();
    if (field_68 == 0) return;
    CDeviceGX::getCacheInstance()->resetGXStateA();
    tex = reinterpret_cast<const CTaskGamePicTexData*>(field_68);

    // View-sized rect: narrow it to 3/4 width (centred) on 16:9.
    // (s16) casts on the u16 render-mode fields fold the sign extension
    // into lha loads, matching retail.
    ml::CRect rectA;
    CView::fitRectToView(rectA, view);
    if (CDeviceVI::isWideAspectRatio()) {
        // Signed /2 (round toward zero): MWCC lowers to srawi+addze.
        rectA.mPos.x = (rectA.mSize.x - (s32)(tex->mTextureHeader.width * 75 / 100)) / 2;
        rectA.mSize.x = tex->mTextureHeader.width * 75 / 100;
    } else {
        s16 h = (s16)CDeviceVI::getRenderModeObj()->efbHeight;
        s16 w = (s16)CDeviceVI::getRenderModeObj()->fbWidth;
        rectA.mSize.x = w;
        rectA.mPos.x = 0;
        rectA.mPos.y = 0;
        rectA.mSize.y = h;
    }

    // Texture quad: white, texture-cache flag cleared, view-rect based.
    // Inner scope so the automatic destructor fires where retail's does.
    {
        CDrawGX dgx0;
        dgx0.setZCompare(0);
        dgx0.setZWriteEnable(0);
        ml::CCol3 col;
        col.r = 1.0f;
        col.g = 1.0f;
        col.b = 1.0f;
        dgx0.setCol(col);
        reinterpret_cast<CDrawGXFlagWord*>(&dgx0)->mFlags &= ~0x10u;
        ml::CRect16 rectB;
        CView::fitRectToView(*(ml::CRect*)&rectB, view);
        dgx0.renderRect(rectB);
        dgx0.setTex(&mTexObj, tex->mTextureHeader.width, tex->mTextureHeader.height);
        dgx0.begin(6, 4);
        dgx0.add(rectA.mPos.x, rectA.mPos.y, 0, 0);
        dgx0.add((s16)(rectA.mPos.x + rectA.mSize.x), rectA.mPos.y,
                 tex->mTextureHeader.width, 0);
        // x computed into a local first so MWCC stages it in a callee-saved
        // register across the nested helper call (retail shape).
        s16 vx3 = rectA.mPos.x;
        dgx0.add(vx3, GamePicRectBottom(&rectA), 0,
                 tex->mTextureHeader.height);
        s16 vx4 = rectA.mPos.x + rectA.mSize.x;
        dgx0.add(vx4, GamePicRectBottom(&rectA),
                 tex->mTextureHeader.width, tex->mTextureHeader.height);
        dgx0.end();
    }

    // Full-screen colour wash from the animated 0x90 RGBA block.
    CDeviceGX::getCacheInstance()->resetGXStateA();
    {
        CDrawGX dgx1;
        dgx1.setZCompare(0);
        dgx1.setZWriteEnable(0);
        dgx1.setCol(mColCur);
        dgx1.begin(9, 1);
        ml::CRect rectC;
        s16 h = (s16)CDeviceVI::getRenderModeObj()->efbHeight;
        s16 w = (s16)CDeviceVI::getRenderModeObj()->fbWidth;
        rectC.mSize.x = w;
        rectC.mPos.x = 0;
        rectC.mPos.y = 0;
        rectC.mSize.y = h;
        dgx1.add(*(ml::CRect16*)&rectC);
        dgx1.end();
    }
    CDeviceGX::getCacheInstance()->resetGXStateA();
    CViewRoot::updateViewRoot();
}

// Returns int (not s16) so callers re-sign-extend the result like retail.
// Bottom edge of an ml::CRect (mPos.y + mSize.y).
s16 GamePicRectBottom(const ml::CRect* r) {
    return (s16)(r->mPos.y + r->mSize.y);
}
// ---------------------------------------------------------------------------
// OnFileEvent - the file-event handler for the loaded texture.
// Binds the palette, builds a GX texture object from it, then clears the load.
// ---------------------------------------------------------------------------
bool CTaskGamePic::OnFileEvent(CEventFile* pEvent) {
    // Retail loads pEvent->mFileHandle first and compares it against
    // this->mFileHandle (cmplw r0, r5), so the event side is the left operand.
    if (pEvent->mFileHandle == this->mFileHandle) {
        if (pEvent->unk0 == 1) {
            u8* data = static_cast<u8*>(this->mFileHandle->getData());
            this->field_64 = data;
            this->field_68 = data;
            TPLBind((TPLPalette*)data);
            TPLGetGXTexObjFromPalette((TPLPalette*)this->field_68, &this->mTexObj, 0);
            f32 bias = 0.0f;
            GXInitTexObjLOD(&this->mTexObj, GX_LINEAR, GX_LINEAR,
                            bias, bias, bias, GX_FALSE, GX_FALSE, GX_ANISO_1);
        }
        this->mFileHandle = nullptr;
        return true;
    }
    return false;
}

// ---------------------------------------------------------------------------
// create - factory. Retail symbol keeps the C-linkage Fv name although
// the source takes a parent and a scene arg (cf. CTaskGameCf). Size-opt frame:
// stmw r29/lmw r29, ctor NOT inlined (noinline on __ct__CTaskGamePic).
// ---------------------------------------------------------------------------
extern "C" CTaskGamePic* create__12CTaskGamePicFv(CProcess* pParent, int arg) {
    CTaskGamePic* ths = new (CWorkThreadSystem::getWorkMem()) CTaskGamePic(reinterpret_cast<CScn*>(arg));
    ths->Regist(pParent, false);
    return ths;
}


// Preserve empty Draw member (retail 4-byte body).
void CTaskGamePic::Draw() {}

template <>
void CTTask<CTaskGamePic>::Move() {
    if (mMoveFunc) {
        (static_cast<CTaskGamePic*>(this)->*mMoveFunc)();
    }
}

template <>
void CTTask<CTaskGamePic>::Draw() {
    if (mDrawFunc) {
        (static_cast<CTaskGamePic*>(this)->*mDrawFunc)();
    }
}
