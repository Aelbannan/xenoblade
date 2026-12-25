// A picture over the whole screen, and over it a colour that can fade.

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
    : mScene(scene), mFileHandle(nullptr), mFileData(nullptr), mTexData(nullptr), mRenderActive(0),
      mColCur(0.0f, 0.0f, 0.0f, 0.0f),
      mColFrom(0.0f, 0.0f, 0.0f, 0.0f),
      mColTo(0.0f, 0.0f, 0.0f, 0.0f),
      param_C0(0), param_C4(0) {}

CTaskGamePic::~CTaskGamePic() {}

// Fades to a colour in `index` frames, or sets it at once.
void CTaskGamePic::shiftTexParams(u32 index, const ml::CCol4& src) {
    u32 sh = index << 8;
    mColFrom = mColCur;
    mColTo = src;
    param_C0 = sh;
    param_C4 = sh;
    if (index == 0) {
        mColCur = src;
    }
}

void CTaskGamePic::startFileLoad(const char* path) {
    IWorkEvent* ev = this;
    u32 handle = mScene->getBaseHandle();
    CFileHandle* fh = CDeviceFile::readFile(handle, path, ev, 0, 0);
    mFileHandle = fh;
    CDeviceFile::tryUpdateJobPriority(fh, 0);
}

void CTaskGamePic::Init() {
    mScene->addRenderCB(this, 0xb, 0);
}

void CTaskGamePic::Term() {
    mScene->removeRenderCB(this);
    if (mFileHandle) {
        CDeviceFile::cancel(mFileHandle);
        mFileHandle = nullptr;
    }
    CDeviceVI::waitForDrawDone();
    if (mFileData) {
        mtl::MemManager::deallocate(mFileData);
        mFileData = nullptr;
    }
}

void CTaskGamePic::Move() {
    if (param_C0 == 0) return;
    s32 c1 = (s32)param_C0 - 0x100;
    param_C0 = (u32)c1;
    if (c1 <= 0) {
        mColCur = mColTo;
        param_C0 = 0;
        return;
    }
    s32 c4 = (s32)param_C4;
    f32 t = ((f32)(c1 % 256) / 256.0f + (f32)(c1 / 256)) /
            ((f32)(c4 % 256) / 256.0f + (f32)(c4 / 256));
    f32 inv = 1.0f - t;
    mColCur.r = mColFrom.r * t + mColTo.r * inv;
    mColCur.g = mColFrom.g * t + mColTo.g * inv;
    mColCur.b = mColFrom.b * t + mColTo.b * inv;
    mColCur.a = mColFrom.a * t + mColTo.a * inv;
}
void CTaskGamePic::cbRenderBefore(CScn*) {
    const CTaskGamePicTexData* tex;
    if (mRenderActive == 0) return;
    CView* view = CView::getCurrentView();
    if (mTexData == 0) return;
    CDeviceGX::getCacheInstance()->resetGXStateA();
    tex = mTexData;

    // Three quarters of the width on a wide screen.
    ml::CRect16 rectA = view->getClientRect();
    if (CDeviceVI::isWideAspectRatio()) {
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
        ml::CRect16 rectB = view->getClientRect();
        dgx0.renderRect(rectB);
        dgx0.setTex(&mTexObj, tex->mTextureHeader.width, tex->mTextureHeader.height);
        dgx0.begin(6, 4);
        dgx0.add(rectA.mPos.x, rectA.mPos.y, 0, 0);
        dgx0.add((s16)(rectA.mPos.x + rectA.mSize.x), rectA.mPos.y,
                 tex->mTextureHeader.width, 0);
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
        s16 h = (s16)CDeviceVI::getRenderModeObj()->efbHeight;
        s16 w = (s16)CDeviceVI::getRenderModeObj()->fbWidth;
        ml::CRect16 rectC;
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

s16 GamePicRectBottom(const ml::CRect16* r) {
    return (s16)(r->mPos.y + r->mSize.y);
}
bool CTaskGamePic::OnFileEvent(CEventFile* pEvent) {
    if (pEvent->mFileHandle == mFileHandle) {
        if (pEvent->mResult == CBM_DONE) {
            u8* data = static_cast<u8*>(mFileHandle->getData());
            mFileData = data;
            mTexData = reinterpret_cast<CTaskGamePicTexData*>(data);
            TPLBind((TPLPalette*)data);
            TPLGetGXTexObjFromPalette((TPLPalette*)mTexData, &mTexObj, 0);
            f32 bias = 0.0f;
            GXInitTexObjLOD(&mTexObj, GX_LINEAR, GX_LINEAR,
                            bias, bias, bias, GX_FALSE, GX_FALSE, GX_ANISO_1);
        }
        mFileHandle = nullptr;
        return true;
    }
    return false;
}

CTaskGamePic* CTaskGamePic::create(CProcess* pParent, CScn* scene) {
    CTaskGamePic* task = new (CWorkThreadSystem::getWorkMem()) CTaskGamePic(scene);
    task->Regist(pParent, false);
    return task;
}

void CTaskGamePic::Draw() {}
