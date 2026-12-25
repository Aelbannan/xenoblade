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
      mFadeLeft(0), mFadeTotal(0) {}

CTaskGamePic::~CTaskGamePic() {}

// Fades to a colour in `index` frames, or sets it at once.
void CTaskGamePic::shiftTexParams(u32 frames, const ml::CCol4& src) {
    u32 sh = frames << 8;
    mColFrom = mColCur;
    mColTo = src;
    mFadeLeft = sh;
    mFadeTotal = sh;
    if (frames == 0) {
        mColCur = src;
    }
}

void CTaskGamePic::startFileLoad(const char* path) {
    mFileHandle = CDeviceFile::readFile(mScene->getBaseHandle(), path, this, 0, 0);
    CDeviceFile::tryUpdateJobPriority(mFileHandle, 0);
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
    if (mFadeLeft == 0) return;
    mFadeLeft -= 0x100;
    if ((s32)mFadeLeft <= 0) {
        mColCur = mColTo;
        mFadeLeft = 0;
        return;
    }
    f32 t = ((s32)mFadeLeft % 256 / 256.0f + (s32)mFadeLeft / 256) / ((s32)mFadeTotal % 256 / 256.0f + (s32)mFadeTotal / 256);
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
    if (mTexData == nullptr) return;
    CDeviceGX::getCacheInstance()->resetGXStateA();
    tex = mTexData;

    // Three quarters of the width on a wide screen.
    ml::CRect16 rectA = view->getClientRect();
    if (CDeviceVI::isWideAspectRatio()) {
        rectA.mPos.x = (rectA.mSize.x - (tex->mTextureHeader.width * 75 / 100)) / 2;
        rectA.mSize.x = tex->mTextureHeader.width * 75 / 100;
    } else {
        s16 h = CDeviceVI::getRenderModeObj()->efbHeight;
        s16 w = CDeviceVI::getRenderModeObj()->fbWidth;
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
        dgx0.setBlend(false);
        ml::CRect16 rectB = view->getClientRect();
        dgx0.renderRect(rectB);
        dgx0.setTex(&mTexObj, tex->mTextureHeader.width, tex->mTextureHeader.height);
        dgx0.begin(6, 4);
        dgx0.add(rectA.mPos.x, rectA.mPos.y, 0, 0);
        dgx0.add(rectA.mPos.x + rectA.mSize.x, rectA.mPos.y,
                 tex->mTextureHeader.width, 0);
        s16 left = rectA.mPos.x;
        dgx0.add(left, GamePicRectBottom(&rectA), 0,
                 tex->mTextureHeader.height);
        s16 right = rectA.mPos.x + rectA.mSize.x;
        dgx0.add(right, GamePicRectBottom(&rectA),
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
        s16 h = CDeviceVI::getRenderModeObj()->efbHeight;
        s16 w = CDeviceVI::getRenderModeObj()->fbWidth;
        ml::CRect16 rectC;
        rectC.mSize.x = w;
        rectC.mPos.x = 0;
        rectC.mPos.y = 0;
        rectC.mSize.y = h;
        dgx1.add(rectC);
        dgx1.end();
    }
    CDeviceGX::getCacheInstance()->resetGXStateA();
    CViewRoot::updateViewRoot();
}

s16 GamePicRectBottom(const ml::CRect16* r) {
    return r->mPos.y + r->mSize.y;
}
bool CTaskGamePic::OnFileEvent(CEventFile* pEvent) {
    if (pEvent->mFileHandle == mFileHandle) {
        if (pEvent->mResult == CBM_DONE) {
            u8* data = mFileHandle->getData();
            mFileData = data;
            mTexData = reinterpret_cast<CTaskGamePicTexData*>(data);
            TPLBind(&mTexData->mPalette);
            TPLGetGXTexObjFromPalette(&mTexData->mPalette, &mTexObj, 0);
            GXInitTexObjLOD(&mTexObj, GX_LINEAR, GX_LINEAR, 0.0f, 0.0f, 0.0f, GX_FALSE, GX_FALSE, GX_ANISO_1);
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
