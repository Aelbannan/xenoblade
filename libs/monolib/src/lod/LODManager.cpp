// Map LOD manager: which elements of a map are drawn, how they are animated, and
// the models that are placed as elements.

#include "nw4r_g3d.mch"
#include <types.h>
#include "monolib/lod/LODManager.hpp"
#include "libs/monolib/src/lod/CLODCacheManagerS.hpp"
#include "libs/monolib/src/lod/LODObjectDraw.hpp"
#include "monolib/lod/LODGXState.hpp"
#include "monolib/coli/ColiQueryState.hpp"   // OSSetGQR5, Coli_GetWorkArea
#include "monolib/scn/ScnColi.hpp"
#include "monolib/core/CView.hpp"           // CView::getCurrentView
#include "nw4r/g3d/g3d_obj.h"               // nw4r::g3d::G3dObj::Destroy
#include <string.h>                         // strlen / strcpy
#include <math.h>                           // tan
#include "monolib/util/MemManager.hpp"      // mtl::MemManager::deallocate
#include "monolib/math/Random.hpp"          // ml::math::mtRand
#include "monolib/math/Utility.hpp"         // ml::degToRad / ml::sin
#include "monolib/device/CDeviceFile.hpp"   // CDeviceFile::cancel
#include <nw4r/g3d/g3d_scnobj.h>            // nw4r::g3d::ScnGroup (Remove at vtable+0x3C)
#include "monolib/work/CEventFile.hpp"   // CEventFile (global) - file-event record
#include <nw4r/g3d/res/g3d_resfile.h>       // nw4r::g3d::ResFile::Init
#include <nw4r/g3d/res/g3d_resmdl.h>        // nw4r::g3d::ResMdl texture-palette queries
#include <nw4r/g3d/g3d_scnmdl.h>           // nw4r::g3d::ScnMdl::Construct
#include <nw4r/math/math_types.h>           // nw4r::math::MTX34
#include <nw4r/math/math_triangular.h>      // SinFIdx / CosFIdx
#include <nw4r/g3d/g3d_scnproc.h>           // nw4r::g3d::ScnProc::Construct
#include <revolution/mtx.h>                 // PSMTXConcat
#include <revolution/GX.h>                  // GXInitLightColor / GXLoadLightObjImm
#include <nw4r/db/db_assert.h>              // nw4r::db::Panic
#include "monolib/scn/CScnColiHandle.hpp"
#include "monolib/scn/CScnNw4r.hpp"
#include "monolib/scn/CScnRootNw4r.hpp"
#include "monolib/scn/CScnItemCamera.hpp"
#include "monolib/scn/CScn.hpp"           // CScn::mItemPool (scene pool walk)
#include "libs/monolib/src/scn/CScnItemModelNw4r.hpp"
#include "monolib/scn/CScnItemPool.hpp"
#include "libs/monolib/src/scn/CScnLightMan.hpp"
#include "libs/monolib/src/scn/CScnItemLight.hpp"

using LOD::LODBlockSlot;
using LOD::LODLightGroup;
using LOD::LODG3dMgr;
using LOD::LODModelSlot;

// name-guess: ends a list of linked elements
u32 sLodLinkSentinel[2] = {0x0000FFFF, 0x00000000};
// name-guess: frames an LODAnimDesc element takes to fade in and out
f32 sLodAnimFadeFrames = 90.0f;

// name-guess: longest fade between two groups (LODElem::mGroupFrame)
enum { GROUP_FADE_FRAMES = 90 };

LOD::LODManager::LODManager() : mResFile(nullptr) {
    clear();
}

LOD::LODManager::~LODManager() {
    nw4r::g3d::ScnGroup* group;
    if (mOpaProc != nullptr) {
        group = getScnGroupChild(mScene, 7);
        if (!group->Empty()) {
            group->Remove(mOpaProc);
        }
        mOpaProc->Destroy();
        mOpaProc = nullptr;
    }
    if (mXluProc != nullptr) {
        group = getScnGroupChild(mScene, 8);
        if (!group->Empty()) {
            group->Remove(mXluProc);
        }
        mXluProc->Destroy();
        mXluProc = nullptr;
    }
    mScene = nullptr;
    mFile = nullptr;
    mG3dMgr.removeFromScene(nullptr);
    mG3dMgr.destroyAllG3dObjects();
    mMemMan.releaseAll();
    mFlags &= FLAG_PALETTE_MODEL;
}

// Sets up everything that is made from the file.
void LOD::LODManager::setupFile(LODFileHeader* file) {
    if (mOpaProc != nullptr) {
        nw4r::g3d::ScnGroup* group = getScnGroupChild(mScene, 7);
        if (group->Size() != 0) {
            group->Remove(mOpaProc);
        }
        mOpaProc->Destroy();
        mOpaProc = nullptr;
    }
    if (mXluProc != nullptr) {
        nw4r::g3d::ScnGroup* group = getScnGroupChild(mScene, 8);
        if (group->Size() != 0) {
            group->Remove(mXluProc);
        }
        mXluProc->Destroy();
        mXluProc = nullptr;
    }

    mOpaProc = nullptr;
    mXluProc = nullptr;
    mTexPlttInfos = nullptr;
    mActiveHead = nullptr;
    mActiveTail = nullptr;
    mFileChains[2] = nullptr;
    mFileChains[1] = nullptr;
    mFileChains[0] = nullptr;
    mBlockChains[2] = nullptr;
    mBlockChains[1] = nullptr;
    mBlockChains[0] = nullptr;
    mFile = file;

    mElemDescs = file->getData<LODElemDesc>(file->mElemOffset);
    mTypes = file->getData<LODTypeDesc>(file->mTypeOffset);
    mColiRecords = file->getData<LODColiRecord>(file->mColiOffset);

    if (file->mMdlFileOffset != 0) {
        mG3dMgr.setup(file->getData<nw4r::g3d::ResFileData>(file->mMdlFileOffset), mScene);
    } else {
        mG3dMgr.setup(nullptr, mScene);
    }

    u32 animCount = 0;
    if (file->mAnimDescCount != 0) {
        mAnimIndices = mFile->getData<u16>(file->mAnimOffset);
        // The descriptors follow the indices, 4-aligned.
        u32 indexCount = file->mElemCount;
        if (indexCount & 1) {
            indexCount++;
        }
        mAnimDescs = (LODAnimDesc*)(mAnimIndices + indexCount);
        mAnimDescCount = file->mAnimDescCount;

        LODAnimDesc* d = mAnimDescs;
        for (int i = 0; i < file->mAnimDescCount; i++, d++) {
            animCount += d->mElemCount;
        }
    } else {
        mAnimDescs = nullptr;
        mAnimIndices = nullptr;
        mAnimDescCount = 0;
    }

    u32 texNameCount = 0;
    if (file->mFlags & LODFileHeader::FLAG_TEX_NAMES) {
        texNameCount = mFile->getData<LODTexNameGroup>(file->mTexNameOffset)->mCount;
        mFlags = (mFlags | FLAG_TEX_NAMES) & ~FLAG_TEX_NAMES_FOUND;
    } else {
        mFlags &= ~(FLAG_TEX_NAMES_FOUND | FLAG_TEX_NAMES);
    }

    mMemMan.allocTables(
        file->mElemCount, file->mTypeCount, animCount, texNameCount,
        &mElems, &mTypeChains, &mAnims, &mTexPlttInfos);
    mMemMan.setupPool(file->mElemCount, file->mTypeCount, file->mSize);

    LODElemDesc* e = mElemDescs;
    LODElem* rec = mElems;
    for (int i = 0; i < file->mElemCount; i++, rec++, e++) {
        rec->mIndex = i;
        rec->mFrame = 0.0f;
        rec->mFlags = 0;
        rec->mNearAlpha = 0xFF;
        rec->mAlpha = 0xFF;
        rec->mGroup = 0;
        rec->mPrevGroup = 0;
        rec->mEndFrame = e->mFrameCount;
        if (e->mFlags & LODElemDesc::FLAG_NO_LOOP) {
            rec->mFlags |= LODElem::FLAG_NO_LOOP;
        }
        if (e->mFlags & LODElemDesc::FLAG_HAS_GROUPS) {
            rec->mFlags |= LODElem::FLAG_HAS_GROUPS;
        }
        if (e->mFlags & LODElemDesc::FLAG_HAS_COLI) {
            if (mColiRecords[e->mColiIndex].mFlags & (LODColiRecord::FLAG_MOVES | LODColiRecord::FLAG_VISIBILITY)) {
                CScnColiHandle* p = getScnHandle();
                rec->mMoverEntry = p->findMover(e->mId);
            }
        }
        rec->mNextActive = (u16)sLodLinkSentinel[0];
        if (e->mFrameCount == 0) {
            rec->mFlags |= LODElem::FLAG_STOPPED;
        } else {
            if (mActiveHead == nullptr) {
                mActiveHead = rec;
            } else {
                mActiveTail->mNextActive = i;
            }
            mActiveTail = rec;
            rec->mFlags |= LODElem::FLAG_ACTIVE;
        }
    }

    // Start the moving elements at a random place of their cycle.
    if (mAnimDescCount != 0) {
        LODAnimDesc* d = mAnimDescs;
        LODAnimElem* o = mAnims;
        for (int di = 0; di < mAnimDescCount; di++, d++) {
            int n1000 = (int)d->mPeriod * 1000;
            for (int j = 0; j < d->mElemCount; j++, o++) {
                if (d->mFlags & LODAnimDesc::FLAG_RANDOM_START) {
                    o->mTime = 0.001f * ml::math::mtRand(n1000);
                    o->mSpeed = 1.2f - 0.004 * ml::math::mtRand(100);
                } else {
                    o->mTime = 0.0f;
                    o->mSpeed = 1.0f;
                }
            }
        }
    }

    mElemCount = file->mElemCount;

    if (file->mHasTexFile != 0) {
        mResFile = nw4r::g3d::ResFile(mFile->getData<void>(file->mTexFileOffset));
        mResFile.Init();
    }

    u32 size;
    mOpaProc = nw4r::g3d::ScnProc::Construct(
        getScnAllocP(mScene), &size,
        &LOD::LODManager::drawOpaqueProc,
        true, false, 0);
    mXluProc = nw4r::g3d::ScnProc::Construct(
        getScnAllocP(mScene), &size,
        &LOD::LODMemMan::drawTranslucentProc,
        false, true, 0);
    mOpaProc->SetUserData(this);
    mXluProc->SetUserData(this);

    getScnGroupChild(mScene, 6)->PushBack(mOpaProc);
    getScnGroupChild(mScene, 8)->PushBack(mXluProc);

    mSwing.reset();

    mPlaySpeed = 1.0f;
    mTypeFlags = 0;
    mWeatherAlphas[2] = 0.0f;
    mWeatherAlphas[1] = 0.0f;
    mWeatherAlphas[0] = 0.0f;
    mWeather = 0;
    mFlags |= FLAG_DRAW | FLAG_READY;
}

// Shows another file.
bool LOD::LODManager::openFile(LODFileHeader* file, CScn* scene) {
    if (mFlags & FLAG_READY) {
        if (mOpaProc != nullptr) {
            nw4r::g3d::ScnGroup* group = getScnGroupChild(mScene, 7);
            if (!group->Empty()) {
                group->Remove(mOpaProc);
            }
            mOpaProc->Destroy();
            mOpaProc = nullptr;
        }
        if (mXluProc != nullptr) {
            nw4r::g3d::ScnGroup* group = getScnGroupChild(mScene, 8);
            if (!group->Empty()) {
                group->Remove(mXluProc);
            }
            mXluProc->Destroy();
            mXluProc = nullptr;
        }
        mG3dMgr.removeFromScene(mScene);
        mMemMan.closeFile();
        mScene = nullptr;
        mFile = nullptr;
        mFlags = (mFlags & ~(FLAG_DRAW | FLAG_READY | FLAG_UPDATED | FLAG_TEX_NAMES_FOUND | FLAG_TEX_NAMES)) | FLAG_CLOSED;
    }
    mFile = nullptr;
    mOpaProc = nullptr;
    mXluProc = nullptr;
    mTexPlttInfos = nullptr;
    mWeatherFadeSpeed = 1.0f;
    mFileChains[2] = nullptr;
    mFileChains[1] = nullptr;
    mFileChains[0] = nullptr;
    mBlockChains[2] = nullptr;
    mBlockChains[1] = nullptr;
    mBlockChains[0] = nullptr;
    u32 flags = mFlags | FLAG_ENABLED;
    mScene = scene;
    mFlags = flags;
    mMemMan.setFileGiven();
    setupFile(file);
    return true;
}

void LOD::LODManager::clear() {
    f32 one, zero;
    zero = 0.0f;
    one = 1.0f;
    mElems = nullptr;
    mAnims = nullptr;
    mElemCount = 0;
    mFile = nullptr;
    mOpaProc = nullptr;
    mXluProc = nullptr;
    mPaletteModel = nullptr;
    mFlags = 0;
    mHour = 9;
    mMinute = 0;
    mSecond = 0;
    mWeatherAlphas[2] = zero;
    mWeatherAlphas[1] = zero;
    mWeatherAlphas[0] = zero;
    mWeather = 0;
    mPlaySpeed = one;
    mColiLeadFrames = one;
    mAnimDescCount = 0;
    mWeatherFadeSpeed = one;
}
void LOD::LODManager::releaseAll() {
    mScene = nullptr;
    mFile = nullptr;
    mG3dMgr.removeFromScene(nullptr);
    mG3dMgr.destroyAllG3dObjects();
    mMemMan.releaseAll();
    mFlags &= FLAG_PALETTE_MODEL;
}

// Stops drawing. With `forgetFile` the path of the file is forgotten too.
void LOD::LODManager::closeFile(int forgetFile) {
    if (mOpaProc) {
        nw4r::g3d::ScnGroup* group = getScnGroupChild(mScene, 7);
        if (group->Size() != 0) {
            group->Remove(mOpaProc);
        }
        mOpaProc->Destroy();
        mOpaProc = nullptr;
    }
    if (mXluProc) {
        nw4r::g3d::ScnGroup* group = getScnGroupChild(mScene, 8);
        if (group->Size() != 0) {
            group->Remove(mXluProc);
        }
        mXluProc->Destroy();
        mXluProc = nullptr;
    }
    mG3dMgr.removeFromScene(mScene);
    mMemMan.closeFile();
    if (forgetFile) {
        mMemMan.forgetFile();
    }
    mScene = nullptr;
    mFile = nullptr;
    mFlags = (mFlags & ~(FLAG_DRAW | FLAG_READY | FLAG_UPDATED | FLAG_TEX_NAMES_FOUND | FLAG_TEX_NAMES)) | FLAG_CLOSED;
}

// Per frame: loads, animates the elements and moves the swinging points. After a
// change of the file one frame passes before the old models are destroyed.
void LOD::LODManager::update() {
    u32 flags = mFlags;
    if (!(flags & FLAG_ENABLED)) return;
    mFlags = flags & ~FLAG_UPDATED;
    mDrawFlags = 0;
    u32 newFlags = flags & ~FLAG_UPDATED;
    if (flags & (FLAG_CLOSED | FLAG_DESTROY_MODELS)) {
        if (newFlags & FLAG_DESTROY_MODELS) {
            mFlags = newFlags & ~FLAG_DESTROY_MODELS;
            mG3dMgr.destroyAllG3dObjects();
        }
        u32 g = mFlags;
        if (!(g & FLAG_CLOSED)) return;
        mFlags = (g & ~FLAG_CLOSED) | FLAG_DESTROY_MODELS;
        return;
    }
    mMemMan.updateLoading();
    if (!(mFlags & FLAG_READY)) {
        if (mMemMan.getFlags() & LODMemMan::FLAG_LOADED) {
            setupFile(mMemMan.getData());
        } else {
            return;
        }
    }
    mFrameStep = mPlaySpeed * mScene->getFrameDelta();
    if (!(mFlags & FLAG_PAUSED)) {
        mFlags |= FLAG_UPDATED;
        LODFileHeader* file = mFile;
        LOD::LODCurve::setTables(mFile->getData<LOD::LODCacheHeader>(file->mCurveOffset));
        LodTypeDescs = mTypes;
        LodFile = mFile;
        if (mActiveHead != nullptr) {
            int idx = mActiveHead->mIndex;
            while ((u32)idx != sLodLinkSentinel[0]) {
                LODElem* e = &mElems[idx];
                updateElementAnim(e);
                idx = e->mNextActive;
            }
        }
        updateAnimElements();
        u32 flags2 = mFlags;
        if (flags2 & (FLAG_FADE_IN | FLAG_FADE_OUT)) {
            mFadeFrame += mFrameStep;
            if (mFadeFrame >= mFadeFrames) {
                if (flags2 & FLAG_FADE_OUT) {
                    if (mFadeElems[0] != nullptr) mFadeElems[0]->mFlags |= LODElem::FLAG_SKIP_BLOOM;
                    if (mFadeElems[1] != nullptr) mFadeElems[1]->mFlags |= LODElem::FLAG_SKIP_BLOOM;
                }
                mFlags &= ~(FLAG_FADE_IN | FLAG_FADE_OUT);
            }
        }
        if ((mFlags & FLAG_NO_SWING) == 0) {
            mSwing.update(mTypeFlags, mFrameStep);
        }
    }
}

// Per view: finds the elements to draw and links them into the draw chains.
void LOD::LODManager::updateView(const nw4r::math::MTX34* viewMtx, f32 fovy) {
    if ((mFlags & FLAG_ENABLED) == 0) return;
    if ((mFlags & FLAG_UPDATED) == 0) return;

    f32 step = mFrameStep * mWeatherFadeSpeed;
    if (mFlags & FLAG_WEATHER) {
        // Fade in the current weather and what both weathers show, and the other one out.
        for (int i = 0; i < 2; i++) {
            if (i == mWeather) {
                mWeatherAlphas[i] += step;
                if (mWeatherAlphas[i] > 1.0f) mWeatherAlphas[i] = 1.0f;
            } else {
                mWeatherAlphas[i] -= step;
                if (mWeatherAlphas[i] < 0.0f) mWeatherAlphas[i] = 0.0f;
            }
        }
        mWeatherAlphas[2] += step;
        if (mWeatherAlphas[2] > 1.0f) mWeatherAlphas[2] = 1.0f;
    } else {
        for (int i = 0; i < 3; i++) {
            mWeatherAlphas[i] -= step;
            if (mWeatherAlphas[i] < 0.0f) mWeatherAlphas[i] = 0.0f;
        }
    }

    LODFileHeader* file = mFile;
    mTypeFlags = 0;
    mViewPos.x = viewMtx->_03;
    mViewPos.y = viewMtx->_13;
    mViewPos.z = viewMtx->_23;
    nw4r::math::MTX34 rot = *viewMtx;
    rot._03 = 0.0f;
    rot._13 = 0.0f;
    rot._23 = 0.0f;
    mViewDir.set(0.0f, 0.0f, -1.0f);
    PSMTXMultVec(rot, mViewDir, mViewDir);
    mViewDirInvLenSq = 1.0f / ml::CVec3::dot(mViewDir, mViewDir);

    // Slopes of the view cone that linkBoxElements culls against.
    mConeSlope = 2.0f * ml::math::sin(0.5f * ml::math::degToRad(fovy));
    f32 rest = 90.0f - fovy;
    if (rest > 0.0f) {
        f32 cot = 1.0f / nw4r::math::TanRad(ml::math::degToRad(rest));
        mConeRadiusScale = ml::math::sqrt(cot * cot + 1.0f);
    } else {
        mConeRadiusScale = 100.0f;
    }

    mBoxes = mFile->getData<LODBoxElem>(file->mBoxOffset);
    mSeenBits = Coli_GetWorkArea();
    memset(mSeenBits, 0, ((mElemCount >> 5) + 1) * sizeof(u32));
    memset(mTypeChains, 0, file->mTypeCount * (6 * sizeof(LODElem*)));
    mFileChains[0] = mFileChains[1] = mFileChains[2] = nullptr;
    mBlockChains[0] = mBlockChains[1] = mBlockChains[2] = nullptr;
    if ((mFlags & FLAG_PAUSED) == 0) {
        linkVisibleElements(mBoxes);
    }
    joinTypeChains(file->mTypeCount);
    mG3dMgr.removeUnused(&mMemMan);

    // Tell the scene when an element of the third chain needs the bloom pass.
    if (mDrawFlags & DRAW_BLOOM) {
        LodTimeOfDay = ((mHour * 60) + mMinute) * 60 + mSecond;
        LodFile = mFile;
        LodDrawChain = 2;
        if (mFileChains[2] != nullptr) {
            int link = mFileChains[2]->mIndex;
            while (link != sLodLinkSentinel[0]) {
                LODElem* elem = &mElems[link];
                if (LOD::LODElemDraw::isTypeShown(&mTypes[elem->mSlot])) {
                    CScnRootNw4r* root = getScnRootPtr(mScene);
                    root->mRedrawReq = 1;
                    break;
                }
                link = (u16)elem->mLinks[2];
            }
        }
    }
    findNamedTextures();
}

// Draws one chain. During the bloom pass that is chain 2 (opaque pass only), with
// the elements of fadeElements at their fade alpha; otherwise the opaque pass draws
// chain 0 and the other one chain 1.
void LOD::LODManager::draw(const nw4r::math::MTX34* viewMtx, int opaque) {
    if (!(mFlags & FLAG_ENABLED)) return;
    if (!(mFlags & FLAG_DRAW)) return;
    if (!(mDrawFlags & DRAW_ANY)) return;

    LODFileHeader* file = mFile;
    int chain;
    s16 savedAlphas[2];
    if (getScnRootPtr(mScene)->mInBloomPass != 0) {
        if (opaque == 0) return;
        if (mDrawFlags & DRAW_BLOOM) {
            chain = 2;
            if (mFlags & (FLAG_FADE_IN | FLAG_FADE_OUT)) {
                s32 value;
                if (mFlags & FLAG_FADE_IN) {
                    value = 255.0f * (mFadeFrame / mFadeFrames);
                } else {
                    value = 255.0f * ((mFadeFrames - mFadeFrame) / mFadeFrames);
                }
                u16 alpha = value;
                for (int i = 0; i < 2; i++) {
                    if (mFadeElems[i] == nullptr) break;
                    savedAlphas[i] = mFadeElems[i]->mAlpha;
                    mFadeElems[i]->mAlpha = alpha;
                }
            }
        } else {
            return;
        }
    } else if (opaque != 0) {
        collectLights(viewMtx);
        if (!(mDrawFlags & DRAW_OPAQUE)) return;
        chain = 0;
    } else {
        if (!(mDrawFlags & DRAW_TRANSLUCENT)) return;
        chain = 1;
    }

    OSSetGQR5(OS_GQR_TYPE_S16, 14);
    mG3dMgr.initLightScales();
    LodFile = mFile;
    LOD::LODElemDraw::beginDraw(
        &viewMtx->m, mTypes, &mG3dMgr, mFile->getData<u8>(file->mTexCoordOffset),
        mFile->getData<u8>(file->mColorOffset), &mSwing, mElemDescs, mAnims, mAnimIndices);
    LOD::LODBillboard::beginDraw(mScene, &mG3dMgr);

    LodTimeOfDay = ((mHour * 60) + mMinute) * 60 + mSecond;
    LodCurrentResFile = &mResFile;
    LodIndTexMtxEntry* indTexMtx = mFile->getData<LodIndTexMtxEntry>(file->mIndTexMtxOffset);
    LodTexSel* texSel = mFile->getData<LodTexSel>(file->mTexSelOffset);
    LodStateRec* state = mFile->getData<LodStateRec>(file->mStateOffset);
    LodStateRecords = state;
    LodTexSelRecords = texSel;
    LodIndTexMtxRecords = indTexMtx;
    if ((mFlags & FLAG_TEX_NAMES) && (mFlags & FLAG_TEX_NAMES_FOUND)) {
        sLodTexPlttInfo = mTexPlttInfos;
    }
    LOD::LODCurve::setTables(mFile->getData<LOD::LODCacheHeader>(file->mCurveOffset));
    if (mFlags & FLAG_RED_ONLY) {
        LOD::LODGXState::setTevSwapRedAlpha();
    } else {
        LOD::LODGXState::setTevSwapIdentity();
    }
    setLodWeatherAlphas(mWeather, mWeatherAlphas[0], mWeatherAlphas[1], mWeatherAlphas[2]);

    if (mFileChains[chain] != nullptr) {
        if (mFileChains[chain] != nullptr) {
            LodDrawChain = chain;
            int idx = mFileChains[chain]->mIndex;
            while (idx != sLodLinkSentinel[0]) {
                LODElem* elem = &mElems[idx];
                if (!(elem->mFlags & (LODElem::FLAG_SKIP_OPAQUE << chain))) {
                    f32 frame = elem->mFrame;
                    sLodFrame = frame;
                    sLodFrameInt = (s16)frame;
                    if (elem->mFlags & (0x200 << chain)) {
                        LodDrawChain = chain - 1;
                        LOD::LODElemDraw::drawElement(elem);
                        LodDrawChain = chain;
                        if (elem->mFlags & LODElem::FLAG_DRAW_BOTH) {
                            LOD::LODElemDraw::drawElement(elem);
                        }
                    } else {
                        LOD::LODElemDraw::drawElement(elem);
                    }
                }
                idx = (u16)elem->mLinks[chain];
            }
        }
    }
    if (mBlockChains[chain] != nullptr) {
        LodDrawChain = chain;
        int idx = mBlockChains[chain]->mIndex;
        while (idx != sLodLinkSentinel[0]) {
            LODElem* elem = &mElems[idx];
            f32 frame = elem->mFrame;
            sLodFrame = frame;
            sLodFrameInt = (s16)frame;
            LOD::LODElemDraw::drawBlockElement(elem->mSlot, elem->mIndex, 1.0f);
            idx = (u16)elem->mLinks[chain];
        }
    }
    LOD::LODBillboard::resetTevSwap();
    OSSetGQR5(OS_GQR_TYPE_S16, 0);

    if (chain == 2 && (mFlags & (FLAG_FADE_IN | FLAG_FADE_OUT))) {
        for (int i = 0; i < 2; i++) {
            if (mFadeElems[i] == nullptr) break;
            mFadeElems[i]->mAlpha = savedAlphas[i];
        }
    }
}

void LOD::LODManager::setRunning(int running) {
    if (running != 0) {
        mFlags &= ~FLAG_PAUSED;
    } else {
        mFlags |= FLAG_PAUSED;
    }
}

// The model item whose textures replace the named textures of the file; 0 for none.
void LOD::LODManager::setPaletteModel(CScnItem* item) {
    if (item) {
        if (mOpaProc) {
            nw4r::g3d::ScnGroup* group = getScnGroupChild(mScene, 7);
            if (!group->Empty()) {
                group->Remove(mOpaProc);
            }
            group->PushBack(mOpaProc);
        }
        if (mXluProc) {
            nw4r::g3d::ScnGroup* group = getScnGroupChild(mScene, 8);
            if (!group->Empty()) {
                group->Remove(mXluProc);
            }
            group->PushBack(mXluProc);
        }
        mPaletteModel = item;
        mFlags = (mFlags | FLAG_PALETTE_MODEL) & ~FLAG_TEX_NAMES_FOUND;
    } else {
        mPaletteModel = nullptr;
        mFlags &= ~(FLAG_PALETTE_MODEL | FLAG_TEX_NAMES_FOUND);
    }
}

// Also looks the moving elements up in the scene collision again.
void LOD::LODManager::setColiLeadFrames(float frames) {
    mColiLeadFrames = frames;
    if (mFile == nullptr) return;
    LODElemDesc* desc = mElemDescs;
    LODElem* elem = mElems;
    LODFileHeader* file = mFile;
    u32 i = 0;
    while (i < file->mElemCount) {
        if ((desc->mFlags & LODElemDesc::FLAG_HAS_COLI) &&
            (mColiRecords[desc->mColiIndex].mFlags &
             (LODColiRecord::FLAG_MOVES | LODColiRecord::FLAG_VISIBILITY)) != 0) {
            elem->mMoverEntry = getScnHandle()->findMover(desc->mId);
        }
        i++;
        elem++;
        desc++;
    }
}

void LOD::LODManager::setTime(u32 hour, u32 minute, u32 second) {
    mHour = hour;
    mMinute = minute;
    mSecond = second;
}

// Moves the frame of an element on in its direction, within lo and hi. Returns the step made.
static inline f32 stepFrame(LODElem* elem, f32 step, f32 lo, f32 hi) { // name-guess
    if (elem->mFlags & LODElem::FLAG_REVERSE) {
        step = -step;
        elem->mFrame += step;
        if (lo > elem->mFrame) {
            if (elem->mFlags & LODElem::FLAG_NO_LOOP) {
                elem->mFrame = lo;
            } else {
                elem->mFrame = hi - (lo - elem->mFrame);
            }
        }
    } else {
        elem->mFrame += step;
        if (hi <= elem->mFrame) {
            if (elem->mFlags & LODElem::FLAG_NO_LOOP) {
                elem->mFrame = hi;
            } else {
                elem->mFrame = lo + (elem->mFrame - hi);
            }
        }
    }
    return step;
}

void LOD::LODManager::showElements(int id) {
    if (!(mFlags & FLAG_ENABLED)) return;
    LODElemDesc* desc = mElemDescs;
    LODElem* elem = mElems;
    int i = 0;
    while (i < mElemCount) {
        if (desc->mId == id) elem->mFlags &= ~LODElem::FLAG_HIDDEN;
        i++;
        desc++;
        elem++;
    }
}

void LOD::LODManager::hideElements(int id) {
    if (!(mFlags & FLAG_ENABLED)) return;
    LODElemDesc* desc = mElemDescs;
    LODElem* elem = mElems;
    int i = 0;
    while (i < mElemCount) {
        if (desc->mId == id) elem->mFlags |= LODElem::FLAG_HIDDEN;
        i++;
        desc++;
        elem++;
    }
}

void LOD::LODManager::setElementsVisible(int id, int visible) {
    if (visible) {
        if (!(mFlags & FLAG_ENABLED)) return;
        int i = 0;
        LODElem* elem;
        LODElemDesc* desc;
        desc = mElemDescs;
        elem = mElems;
        while (i < mElemCount) {
            if (desc->mId == id) elem->mFlags &= ~LODElem::FLAG_HIDDEN;
            i++;
            desc++;
            elem++;
        }
    } else {
        if (!(mFlags & FLAG_ENABLED)) return;
        int i = 0;
        LODElem* elem;
        LODElemDesc* desc;
        desc = mElemDescs;
        elem = mElems;
        while (i < mElemCount) {
            if (desc->mId == id) elem->mFlags |= LODElem::FLAG_HIDDEN;
            i++;
            desc++;
            elem++;
        }
    }
}

bool LOD::LODManager::isElementVisible(int id) {
    if (mFlags & FLAG_ENABLED) {
        int i = 0;
        LODElemDesc* desc = mElemDescs;
        LODElem* elem = mElems;
        while (i < mElemCount) {
            if (desc->mId == id) {
                return !(elem->mFlags & LODElem::FLAG_HIDDEN);
            }
            i++;
            desc++;
            elem++;
        }
    }
    return false;
}

void LOD::LODManager::setElementAlpha(int id, f32 value) {
    if (!(mFlags & FLAG_ENABLED)) return;
    u16 alpha = (u16)(s32)(255.0f * value);
    LODElemDesc* desc = mElemDescs;
    LODElem* elem = mElems;
    int i = 0;
    while (i < mElemCount) {
        if (desc->mId == id) {
            elem->mAlpha = (s16)alpha;
        }
        i++;
        desc++;
        elem++;
    }
}

// Fades the bloom part of up to two elements in or out over `frames`, or switches at
// once when that is 0. A fade that is still running is finished first.
void LOD::LODManager::fadeElements(f32 frames, int id, int show) {
    u32 flags = mFlags;
    if (!(flags & FLAG_ENABLED)) return;
    if (flags & FLAG_FADE_OUT) {
        if (mFadeElems[0] != nullptr) mFadeElems[0]->mFlags |= LODElem::FLAG_SKIP_BLOOM;
        if (mFadeElems[1] != nullptr) mFadeElems[1]->mFlags |= LODElem::FLAG_SKIP_BLOOM;
    }
    f32 zero = 0.0f;
    flags = mFlags & ~(FLAG_FADE_IN | FLAG_FADE_OUT);
    mFlags = flags;
    if (frames <= zero) {
        if (!(flags & FLAG_ENABLED)) return;
        int i;
        LODElem* elem;
        LODElemDesc* desc = mElemDescs;
        elem = mElems;
        i = 0;
        while (i < mElemCount) {
            if (desc->mId == id) {
                if (show != 0) {
                    elem->mFlags &= ~LODElem::FLAG_SKIP_BLOOM;
                } else {
                    elem->mFlags |= LODElem::FLAG_SKIP_BLOOM;
                }
            }
            i++;
            desc++;
            elem++;
        }
    } else {
        int found = 0;
        LODElemDesc* desc = mElemDescs;
        LODElem* elem = mElems;
        int i = 0;
        mFadeFrame = zero;
        mFadeFrames = frames;
        mFadeElems[0] = nullptr;
        mFadeElems[1] = nullptr;
        while (i < mElemCount) {
            if (desc->mId == id) {
                mFadeElems[found] = elem;
                found++;
                elem->mFlags &= ~LODElem::FLAG_SKIP_BLOOM;
                if (found >= 2) break;
            }
            i++;
            desc++;
            elem++;
        }
        if (found != 0) {
            if (show != 0) {
                mFlags |= FLAG_FADE_IN;
            } else {
                mFlags |= FLAG_FADE_OUT;
            }
        }
    }
}

void LOD::LODManager::setElementLoop(int id, int loop) {
    if (!(mFlags & FLAG_ENABLED)) return;
    LODElemDesc* desc = mElemDescs;
    LODElem* elem = mElems;
    int i = 0;
    while (i < mElemCount) {
        if (desc->mId == id) {
            if (loop != 0) {
                elem->mFlags &= ~LODElem::FLAG_NO_LOOP;
            } else {
                elem->mFlags |= LODElem::FLAG_NO_LOOP;
            }
        }
        i++;
        desc++;
        elem++;
    }
}

void LOD::LODManager::setElementFrame(int id, f32 frame) {
    if (mFlags & FLAG_ENABLED) {
        LODElemDesc* desc = mElemDescs;
        LODElem* elem = mElems;
        int i = 0;
        while (i < mElemCount) {
            if (desc->mId == id) {
                elem->mFrame = frame;
                if (desc->mFlags & LODElemDesc::FLAG_HAS_COLI) {
                    if (desc->mFrameCount != 0) {
                        elem->onFrameSet();
                    }
                }
            }
            i++;
            desc++;
            elem++;
        }
    }
}

void LOD::LODManager::setElementLastFrame(int id) {
    if (mFlags & FLAG_ENABLED) {
        LODElemDesc* desc = mElemDescs;
        LODElem* elem = mElems;
        int i = 0;
        while (i < mElemCount) {
            if (desc->mId == id) {
                elem->mFrame = elem->mEndFrame;
                if (desc->mFlags & LODElemDesc::FLAG_HAS_COLI) {
                    if (desc->mFrameCount != 0) {
                        elem->onFrameSet();
                    }
                }
            }
            i++;
            desc++;
            elem++;
        }
    }
}

f32 LOD::LODManager::getElementFrame(int id) {
    if (mFlags & FLAG_ENABLED) {
        LODElemDesc* desc = mElemDescs;
        LODElem* elem = mElems;
        int i = 0;
        while (i < mElemCount) {
            if (desc->mId == id) {
                return elem->mFrame;
            }
            i++;
            desc++;
            elem++;
        }
    }
    return 0.0f;
}

// Lets an element play or stop. A moving one stops one frame later, so that its
// collision is told.
void LOD::LODManager::setElementPlaying(int id, int playing) {
    if (!(mFlags & FLAG_ENABLED)) return;
    LODElemDesc* desc = mElemDescs;
    LODElem* elem = mElems;
    int i = 0;
    while (i < mElemCount) {
        if (desc->mId == id) {
            if (playing != 0 && desc->mFrameCount != 0) {
                elem->mFlags &= ~LODElem::FLAG_STOPPED;
                elem->mFlags &= ~LODElem::FLAG_STOP_NEXT;
            } else {
                if (desc->mFlags & LODElemDesc::FLAG_HAS_COLI) {
                    elem->mFlags |= LODElem::FLAG_STOP_NEXT;
                } else {
                    elem->mFlags |= LODElem::FLAG_STOPPED;
                }
            }
        }
        i++;
        desc++;
        elem++;
    }
}

void LOD::LODManager::setElementReverse(int id, int reverse) {
    if (!(mFlags & FLAG_ENABLED)) return;
    LODElemDesc* desc = mElemDescs;
    LODElem* elem = mElems;
    int i = 0;
    while (i < mElemCount) {
        if (desc->mId == id) {
            if (reverse != 0) {
                elem->mFlags |= LODElem::FLAG_REVERSE;
            } else {
                elem->mFlags &= ~LODElem::FLAG_REVERSE;
            }
        }
        i++;
        desc++;
        elem++;
    }
}

// Switches to another group of the element's draw commands, with a fade.
void LOD::LODManager::setElementGroup(int id, int group) {
    if (!(mFlags & FLAG_ENABLED)) return;
    LODElemDesc* desc = mElemDescs;
    LODElem* elem = mElems;
    int i = 0;
    while (i < mElemCount) {
        if (desc->mId == id) {
            int changed;
            if (elem->mGroup != group && (elem->mFlags & LODElem::FLAG_HAS_GROUPS)) {
                elem->mFlags |= LODElem::FLAG_GROUP_FADE;
                changed = 1;
                elem->mPrevGroup = elem->mGroup;
                elem->mGroup = group;
                elem->mGroupFrame = 0;
            } else {
                changed = 0;
            }
            if (changed) {
                if (!(elem->mFlags & LODElem::FLAG_ACTIVE)) {
                    LODElem* tail = mActiveTail;
                    if (tail == nullptr) {
                        mActiveHead = elem;
                    } else {
                        int own = elem->mIndex;
                        tail->mNextActive = own;
                    }
                    mActiveTail = elem;
                    elem->mNextActive = sLodLinkSentinel[0];
                    elem->mFlags |= LODElem::FLAG_ACTIVE;
                }
            }
        }
        i++;
        desc++;
        elem++;
    }
}

u16 LOD::LODManager::getElementGroup(int id) {
    if (mFlags & FLAG_ENABLED) {
        LODElemDesc* desc = mElemDescs;
        LODElem* elem = mElems;
        int i = 0;
        while (i < mElemCount) {
            if (desc->mId == id) {
                return elem->mGroup;
            }
            i++;
            desc++;
            elem++;
        }
    }
    return 0;
}

void LOD::LODManager::setElementEndFrame(int id, f32 frame) {
    if (!(mFlags & FLAG_ENABLED)) return;
    LODElemDesc* desc = mElemDescs;
    LODElem* elem = mElems;
    int i = 0;
    while (i < mElemCount) {
        if (desc->mId == id) {
            elem->mEndFrame = frame;
        }
        i++;
        desc++;
        elem++;
    }
}

f32 LOD::LODManager::getElementEndFrame(int id) {
    if (mFlags & FLAG_ENABLED) {
        LODElemDesc* desc = mElemDescs;
        LODElem* elem = mElems;
        int i = 0;
        while (i < mElemCount) {
            if (desc->mId == id) {
                return elem->mEndFrame;
            }
            i++;
            desc++;
            elem++;
        }
    }
    return 0.0f;
}

void LOD::LODManager::updateElement(int id) {
    if (mFlags & FLAG_ENABLED) {
        f32 dt = mScene->getFrameDelta();
        mFrameStep = mPlaySpeed * dt;
        LODElemDesc* desc = mElemDescs;
        LODElem* elem = mElems;
        int i = 0;
        while (i < mElemCount) {
            if (desc->mId == id) {
                updateElementAnim(elem);
            }
            i++;
            desc++;
            elem++;
        }
    }
}

void LOD::LODManager::setPlaySpeed(float speed) { mSwing.mPlaySpeed = speed; mPlaySpeed = speed; }

float LOD::LODManager::getPlaySpeed() {
    return mPlaySpeed;
}

// Shows the map in weather A or B (`weather` 0 or 1), or in the normal one without
// `enable`. A fadeFrames of 0 fades in one frame.
void LOD::LODManager::setWeather(int enable, int weather, f32 fadeFrames) {
    if (enable) {
        mWeather = weather;
        mFlags |= FLAG_WEATHER;
        if ((s16)weather >= 2) {
            mWeather = 1;
        }
    } else {
        mFlags &= ~FLAG_WEATHER;
    }
    if (fadeFrames) {
        mWeatherFadeSpeed = 1.0f / fadeFrames;
    } else {
        mWeatherFadeSpeed = 1.0f;
    }
}

void LOD::LODManager::setWind(int wind) {
    mSwing.setWind(wind);
}

// Walks the visibility tree from its root box.
void LOD::LODManager::linkVisibleElements(LODBoxElem* root) {
    if (ScnColi_HasRayTables() && (mFlags & FLAG_NO_HIDDEN_TEST) == 0) {
        mDrawFlags |= DRAW_HIDDEN_TEST;
    } else {
        mDrawFlags &= ~DRAW_HIDDEN_TEST;
    }
    if (root->mBoxListOffset != 0) {
        u8* data = (u8*)mFile;
        data += root->mBoxListOffset;
        LODIndexList* list = (LODIndexList*)data;
        u16* entries = list->mEntries;
        u16 count = list->mCount;
        int i = 0;
        while (i < count) {
            linkBox(&mBoxes[*entries]);
            i++;
            entries++;
        }
    }
    if (root->mElemListOffset != 0) {
        LODTypedElemList* list = mFile->getData<LODTypedElemList>(root->mElemListOffset);
        linkBoxElements(list->mCount, list->mEntries);
    }
    linkAnimElements();
}

// Handles the elements of a box, and the boxes inside, while the camera is in it.
void LOD::LODManager::linkBox(LODBoxElem* box) {
    if (box->mMax.x < mViewPos.x) return;
    if (box->mMax.y < mViewPos.y) return;
    if (box->mMax.z < mViewPos.z) return;
    if (box->mMin.x > mViewPos.x) return;
    if (box->mMin.y > mViewPos.y) return;
    if (box->mMin.z > mViewPos.z) return;
    if (box->mBoxListOffset != 0) {
        u8* data = (u8*)mFile;
        data += box->mBoxListOffset;
        LODIndexList* list = (LODIndexList*)data;
        u16* entries = list->mEntries;
        u16 count = list->mCount;
        int i = 0;
        while (i < count) {
            linkBox(&mBoxes[*entries]);
            i++;
            entries++;
        }
    }
    if (box->mElemListOffset != 0) {
        LODTypedElemList* list = mFile->getData<LODTypedElemList>(box->mElemListOffset);
        linkBoxElements(list->mCount, list->mEntries);
    }
}

// Links every element of a list that is near enough and inside the view cone into
// the draw chains. mSeenBits keeps an element that several boxes list from being
// handled twice.
void LOD::LODManager::linkBoxElements(u16 count, const LODTypedElem* list) {
    ml::CVec3 delta;
    ml::CVec3 side;
    for (int i = 0; i < count; i++, list++) {
        u16 idx = list->mElem;
        if (mSeenBits[idx >> 5] & (1 << (idx & 0x1F))) {
            continue;
        }
        if (mElems[idx].mFlags & LODElem::FLAG_HIDDEN) {
            mSeenBits[idx >> 5] |= 1 << (idx & 0x1F);
            continue;
        }
        LODElemDesc* desc = &mElemDescs[idx];
        LODTypeDesc* type = &mTypes[list->mType];
        nw4r::math::VEC3Sub(delta, desc->mPos, mViewPos);
        f32 distSq = ml::CVec3::dot(delta, delta);
        if (!(type->mDrawDistance * type->mDrawDistance > distSq)) {
            continue;
        }
        if (type->mKind == 1) {
            mSeenBits[list->mElem >> 5] |= 1 << (list->mElem & 0x1F);
            mG3dMgr.showModel(mScene, type->mData, idx, desc);
            continue;
        }
        LODElem* elem = &mElems[list->mElem];
        s32 slot;
        if (type->mFlags & LODTypeDesc::FLAG_IN_BLOCK) {
            if (!mG3dMgr.acquireBlock(&mMemMan, type->mData, &slot)) {
                continue;
            }
            elem->mFlags |= LODElem::FLAG_IN_BLOCK;
        } else {
            slot = list->mType;
            elem->mFlags &= ~LODElem::FLAG_IN_BLOCK;
        }
        mSeenBits[list->mElem >> 5] |= 1 << (list->mElem & 0x1F);
        f32 radiusSq = desc->mRadius * desc->mRadius;
        if (radiusSq < distSq) {
            f32 depth = mViewDir.dot(delta);
            if (depth <= 0.0f) {
                f32 along = depth * mViewDirInvLenSq;
                if (radiusSq < along * along) {
                    continue;
                }
                nw4r::math::VEC3Scale(side, mViewDir, along);
                nw4r::math::VEC3Sub(side, delta, side);
                f32 limit = along * mConeSlope + desc->mRadius * mConeRadiusScale;
                if (ml::CVec3::dot(side, side) > limit * limit) {
                    continue;
                }
            } else {
                f32 along = depth * mViewDirInvLenSq;
                nw4r::math::VEC3Scale(side, mViewDir, along);
                nw4r::math::VEC3Sub(side, delta, side);
                f32 limit = along * mConeSlope + desc->mRadius * mConeRadiusScale;
                if (ml::CVec3::dot(side, side) > limit * limit) {
                    continue;
                }
            }
            if ((mDrawFlags & DRAW_HIDDEN_TEST) && (desc->mFlags & LODElemDesc::FLAG_CAN_BE_HIDDEN)) {
                if (ScnColi_IsHidden(&mViewPos, &desc->mPos)) {
                    continue;
                }
            }
        }
        if (elem->mAlpha != 0) {
            elem->mSlot = slot;
            linkElementToChains(elem, list->mType, &delta);
        }
    }
}

// The same for the elements that move, which can be anywhere and are not in a box.
// Each takes the first type that is near enough, and gets the matrix it is drawn with.
void LOD::LODManager::linkAnimElements() {
    if (mAnimDescCount == 0) {
        return;
    }
    LODAnimElem* out = mAnims;
    LODAnimDesc* d = mAnimDescs;
    ml::CVec3 delta;
    ml::CVec3 side;
    for (int i = 0; i < mAnimDescCount; i++, d++) {
        int typeCount = d->mTypeCount;
        u16* elems = mFile->getData<u16>(d->mElemOffset);
        for (int j = 0; j < d->mElemCount; j++, out++) {
            LODElem* elem = &mElems[elems[j]];
            if (elem->mFlags & LODElem::FLAG_HIDDEN) {
                continue;
            }
            LODElemDesc* desc = &mElemDescs[elems[j]];
            nw4r::math::VEC3Sub(delta, out->mPos, mViewPos);
            f32 distSq = ml::CVec3::dot(delta, delta);
            for (int k = 0; k < typeCount; k++) {
                LODTypeDesc* type = &mTypes[d->mTypes[k]];
                if (!(type->mDrawDistance * type->mDrawDistance > distSq)) {
                    continue;
                }
                s32 slot;
                if (type->mKind == 1) {
                    mG3dMgr.showModel(mScene, type->mData, elems[j], desc);
                    break;
                }
                if (type->mFlags & LODTypeDesc::FLAG_IN_BLOCK) {
                    if (!mG3dMgr.acquireBlock(&mMemMan, type->mData, &slot)) {
                        continue;
                    }
                    elem->mFlags |= LODElem::FLAG_IN_BLOCK;
                } else {
                    slot = d->mTypes[k];
                    elem->mFlags &= ~LODElem::FLAG_IN_BLOCK;
                }
                f32 radiusSq = desc->mRadius * desc->mRadius;
                if (radiusSq < distSq) {
                    f32 depth = mViewDir.dot(delta);
                    if (depth <= 0.0f) {
                        f32 along = depth * mViewDirInvLenSq;
                        if (radiusSq < along * along) {
                            continue;
                        }
                        nw4r::math::VEC3Scale(side, mViewDir, along);
                        nw4r::math::VEC3Sub(side, delta, side);
                        f32 limit = along * mConeSlope + desc->mRadius * mConeRadiusScale;
                        if (ml::CVec3::dot(side, side) > limit * limit) {
                            continue;
                        }
                    } else {
                        f32 along = depth * mViewDirInvLenSq;
                        nw4r::math::VEC3Scale(side, mViewDir, along);
                        nw4r::math::VEC3Sub(side, delta, side);
                        f32 limit = along * mConeSlope + desc->mRadius * mConeRadiusScale;
                        if (ml::CVec3::dot(side, side) > limit * limit) {
                            continue;
                        }
                    }
                }
                if (elem->mAlpha == 0) {
                    continue;
                }
                elem->mSlot = slot;
                linkElementToChains(elem, d->mTypes[k], &delta);
                if (d->mFlags & LODAnimDesc::FLAG_TURN) {
                    f32 angle = out->mAngle;
                    bool rotated = false;
                    ml::CMat34 rot;
                    out->mMtx.set(
                        desc->mMtx[0], desc->mMtx[1], desc->mMtx[2], 0.0f,
                        desc->mMtx[3], desc->mMtx[4], desc->mMtx[5], 0.0f,
                        desc->mMtx[6], desc->mMtx[7], desc->mMtx[8], 0.0f);
                    if (d->mFlags & LODAnimDesc::FLAG_TURN_X) {
                        rot.setRotX(ml::math::degToRad(angle * d->mTurnX));
                        rotated = true;
                    }
                    if (d->mFlags & LODAnimDesc::FLAG_TURN_Y) {
                        if (rotated) {
                            rot.addRotY(ml::math::degToRad(angle * d->mTurnY));
                        } else {
                            rot.setRotY(ml::math::degToRad(angle * d->mTurnY));
                            rotated = true;
                        }
                    }
                    if (d->mFlags & LODAnimDesc::FLAG_TURN_Z) {
                        if (rotated) {
                            rot.addRotZ(ml::math::degToRad(angle * d->mTurnZ));
                        } else {
                            rot.setRotZ(ml::math::degToRad(angle * d->mTurnZ));
                        }
                    }
                    ml::CMat34::mul(out->mMtx, rot, out->mMtx);
                    out->mMtx.m[0][3] = out->mPos.x;
                    out->mMtx.m[1][3] = out->mPos.y;
                    out->mMtx.m[2][3] = out->mPos.z;
                } else {
                    out->mMtx.set(
                        desc->mMtx[0], desc->mMtx[1], desc->mMtx[2], out->mPos.x,
                        desc->mMtx[3], desc->mMtx[4], desc->mMtx[5], out->mPos.y,
                        desc->mMtx[6], desc->mMtx[7], desc->mMtx[8], out->mPos.z);
                }
                break;
            }
        }
    }
}

// Looks the named textures up in the model of setPaletteModel, once.
void LOD::LODManager::findNamedTextures() {
    u32 flags = mFlags;
    if (!(flags & FLAG_PALETTE_MODEL)) return;
    if (!(flags & FLAG_TEX_NAMES)) return;
    bool notFound = true;
    CScnItemList* items = mScene->mItemPool->lookupSubPool(CScnItem::ITEM_MODEL);
    CScnItemList::iterator end = items->end();
    for (CScnItemList::iterator it = items->begin(); it != end; ++it) {
        if (*it != mPaletteModel) continue;
        notFound = false;
        if (mFlags & FLAG_TEX_NAMES_FOUND) break;
        mFlags |= FLAG_TEX_NAMES_FOUND;
        LODTexNameGroup* group = (LODTexNameGroup*)((u8*)mFile + mFile->mTexNameOffset);
        u32* names = group->mNameOffsets;
        CScnItemModelNw4r* model = dynamic_cast<CScnItemModelNw4r*>(*it);
        if (model == nullptr) break;
        nw4r::g3d::ResMdl mdl(model->mResMdl);
        int numEntries = mdl.GetResTexPlttInfoOffsetFromTexNameNumEntries();
        int count = group->mCount;
        for (int i = 0; i < count; i++) {
            const char* name = (const char*)group + names[i];
            for (int j = 0; j < numEntries; j++) {
                nw4r::g3d::ResTexPlttInfoOffset offset = mdl.GetResTexPlttInfoOffsetFromTexName((u32)j);
                mTexPlttInfos[i] = offset.GetResTexPlttInfo(0);
                if (strcmp(mTexPlttInfos[i].GetName(), name) == 0) break;
            }
        }
        break;
    }
    if (notFound) {
        mFlags &= ~(FLAG_PALETTE_MODEL | FLAG_TEX_NAMES_FOUND);
        mPaletteModel = nullptr;
    }
}

// Takes an element out of the active list.
void LOD::LODManager::unlinkElement(LODElem* elem) {
    if (!(elem->mFlags & LODElem::FLAG_ACTIVE)) return;
    elem->mFlags &= ~LODElem::FLAG_ACTIVE;
    if (mActiveTail == nullptr || mActiveHead == nullptr) {
        elem->mNextActive = sLodLinkSentinel[0];
        return;
    }
    if (mActiveHead == elem) {
        int next = elem->mNextActive;
        if (next != sLodLinkSentinel[0]) {
            mActiveHead = &mElems[next];
        } else {
            mActiveHead = nullptr;
            mActiveTail = nullptr;
        }
    } else {
        // Find the element before it.
        u32 sentinel;
        s16 elemIdx = elem->mIndex;
        int idx = mActiveHead->mIndex;
        sentinel = sLodLinkSentinel[0];
        while ((u32)idx != sentinel) {
            LODElem* p = &mElems[idx];
            if (p->mNextActive == elemIdx) {
                p->mNextActive = elem->mNextActive;
                if (mActiveTail == elem) mActiveTail = p;
                break;
            }
            idx = p->mNextActive;
        }
    }
    elem->mNextActive = sLodLinkSentinel[0];
}

// Links an element into the draw chains of its type. `delta` is the way from the camera
// to it: some types fade out close to the camera.
void LOD::LODManager::linkElementToChains(
    LODElem* elem, u16 typeIndex, const ml::CVec3* delta) {
    LODTypeDesc* desc = &mTypes[typeIndex];
    int base = typeIndex * 6;
    s32 translucent = 0;
    s32 faded = 0;
    mTypeFlags |= desc->mFlags;
    mDrawFlags |= DRAW_ANY;
    if (elem->mAlpha != 0xff) {
        translucent = 1;
        faded = 1;
    } else if (elem->mFlags & LODElem::FLAG_FADED) {
        translucent = 1;
    }
    if (desc->mFlags & LODTypeDesc::FLAG_NEAR_FADE) {
        f32 dist2 = delta->x * delta->x + delta->z * delta->z;
        s32 t = elem->mNearAlpha;
        if (dist2 < desc->mFadeDistanceSq) {
            t -= 26;
            if (t < 0) {
                t = 0;
            } else {
                translucent = 1;
                faded = 1;
            }
        } else {
            t += 51;
            if (t > 0xff) {
                t = 0xff;
            } else {
                translucent = 1;
                faded = 1;
            }
        }
        elem->mNearAlpha = (s16)t;
    }
    if (translucent) {
        if (faded && (desc->mFlags & LODTypeDesc::FLAG_OPAQUE)) {
            elem->mFlags |= LODElem::FLAG_SKIP_OPAQUE | LODElem::FLAG_OPAQUE_LATE | LODElem::FLAG_FADED;
            if (desc->mFlags & LODTypeDesc::FLAG_TRANSLUCENT) {
                elem->mFlags |= LODElem::FLAG_DRAW_BOTH;
            } else {
                elem->mFlags &= ~LODElem::FLAG_DRAW_BOTH;
                mDrawFlags |= DRAW_TRANSLUCENT;
                if (mTypeChains[base + 2] != nullptr) {
                    mTypeChains[base + 3]->mLinks[1] = elem->mIndex;
                } else {
                    mTypeChains[base + 2] = elem;
                }
                mTypeChains[base + 3] = elem;
                return;
            }
        } else {
            elem->mFlags &= ~LODElem::FLAG_FADED;
            elem->mFlags &= ~LODElem::FLAG_SKIP_OPAQUE;
            elem->mFlags &= ~LODElem::FLAG_OPAQUE_LATE;
            elem->mFlags &= ~LODElem::FLAG_DRAW_BOTH;
        }
    }
    for (int i = 0, w = base; i < 3; i++, w += 2) {
        if (desc->mFlags & (LODTypeDesc::FLAG_OPAQUE << i)) {
            mDrawFlags |= (DRAW_OPAQUE << i);
            if (mTypeChains[w] != nullptr) {
                mTypeChains[w + 1]->mLinks[i] = elem->mIndex;
            } else {
                mTypeChains[w] = elem;
            }
            mTypeChains[w + 1] = elem;
        }
    }
}

// Joins the chains of all types to one chain per draw pass, for the elements of the
// file and for those of the blocks.
void LOD::LODManager::joinTypeChains(int typeCount) {
    LODElem* fileTails[3] = { nullptr, nullptr, nullptr };
    LODElem* blockTails[3] = { nullptr, nullptr, nullptr };
    int bound = typeCount * 6;
    int w = 0;
    while (w < bound) {
        for (int i = 0; i < 3; i++, w += 2) {
            LODElem* elem = mTypeChains[w];
            if (elem != nullptr) {
                if (elem->mFlags & LODElem::FLAG_IN_BLOCK) {
                    if (blockTails[i] != nullptr) {
                        blockTails[i]->mLinks[i] = elem->mIndex;
                    } else {
                        mBlockChains[i] = elem;
                    }
                    blockTails[i] = mTypeChains[w + 1];
                } else {
                    if (fileTails[i] != nullptr) {
                        fileTails[i]->mLinks[i] = elem->mIndex;
                    } else {
                        mFileChains[i] = elem;
                    }
                    fileTails[i] = mTypeChains[w + 1];
                }
            }
        }
    }
    for (int i = 0; i < 3; i++) {
        if (fileTails[i] != nullptr) {
            fileTails[i]->mLinks[i] = (u16)sLodLinkSentinel[0];
        }
        if (blockTails[i] != nullptr) {
            blockTails[i]->mLinks[i] = (u16)sLodLinkSentinel[0];
        }
    }
}

// Advances the animation of an element, and its collision when it has one.
void LOD::LODManager::updateElementAnim(LODElem* elem) {
    if ((elem->mFlags & LODElem::FLAG_HAS_GROUPS) && (elem->mFlags & LODElem::FLAG_GROUP_FADE)) {
        s32 cnt = elem->mGroupFrame;
        if (cnt + 1 >= GROUP_FADE_FRAMES) {
            elem->mFlags &= ~LODElem::FLAG_GROUP_FADE;
            LODElemDesc* elemDesc = &mElemDescs[elem->mIndex];
            if (elemDesc->mFrameCount == 0) {
                unlinkElement(elem);
            }
        } else {
            elem->mGroupFrame = cnt + 1;
        }
    }
    if ((elem->mFlags & LODElem::FLAG_STOPPED) != 0 || (elem->mFlags & LODElem::FLAG_HIDDEN) != 0) {
        return;
    }
    {
        LODElemDesc* desc = &mElemDescs[elem->mIndex];
        f32 lo;
        f32 hi = elem->mEndFrame; 
        lo = 0.0f;
        f32 orig;
        f32 step;
        if (desc->mFlags & LODElemDesc::FLAG_HAS_SPEED) {
            f32 base = 0.1f * (f32)desc->mSpeed;
            step = base * mFrameStep;
        } else {
            step = mFrameStep;
        }

        if (desc->mFlags & LODElemDesc::FLAG_HAS_COLI) {
            orig = elem->mFrame;
            LODColiRecord* rec = &mColiRecords[desc->mColiIndex];
            if (rec->mFlags & LODColiRecord::FLAG_LOOP_FRAME) {
                f32 th = (f32)rec->mLoopFrame;
                if (orig >= th) {
                    u32 reverse = elem->mFlags & LODElem::FLAG_REVERSE;
                    if (reverse) {
                        hi = th;
                    }
                    if (!reverse) {
                        lo = th;
                    }
                }
            }
            step = stepFrame(elem, step, lo, hi);
            if (orig != elem->mFrame || (elem->mFlags & LODElem::FLAG_FRAME_SET)) {
                int changed = 0;
                u32 oldFlags = elem->mFlags;
                u32 newFlags = oldFlags & ~LODElem::FLAG_FRAME_SET;
                elem->mFlags = newFlags;
                if (oldFlags & LODElem::FLAG_STOP_NEXT) {
                    // Stopped: stay at the last frame.
                    elem->mFrame = orig;
                    newFlags &= ~LODElem::FLAG_STOP_NEXT;
                    newFlags |= LODElem::FLAG_STOPPED;
                    elem->mFlags = newFlags;
                    changed = 1;
                }
                f32 oldFrame = elem->mFrame;
                f32 frame = oldFrame + step * mColiLeadFrames;
                sLodFrame = frame;
                sLodFrameInt = (s16)frame;
                if (rec->mFlags & LODColiRecord::FLAG_VISIBILITY) {
                    if (ColiLodLookupRecordBin(rec) != 0) {
                        CScnColiHandle* p = getScnHandle();
                        p->enableVolume(desc->mId);
                    } else {
                        CScnColiHandle* p = getScnHandle();
                        p->disableVolume(desc->mId);
                    }
                }
                if (rec->mFlags & LODColiRecord::FLAG_MOVES) {
                    LOD::LODObjectDraw::updateColiMatrices(rec->mTypeIndex, desc, elem->mMoverEntry);
                    if (changed) {
                        CScnColiHandle* p = getScnHandle();
                        p->clearMoverMoved(elem->mMoverEntry);
                    }
                }
            } else {
                if (rec->mFlags & LODColiRecord::FLAG_MOVES) {
                    CScnColiHandle* p = getScnHandle();
                    p->clearMoverMoved(elem->mMoverEntry);
                }
            }
        } else {
            step = stepFrame(elem, step, lo, hi);
        }
    }
}

// Moves the elements of the LODAnimDescs along their line; they fade in and out at
// its ends.
void LOD::LODManager::updateAnimElements() {
    int descCount = mAnimDescCount;
    if (descCount == 0) return;
    LODAnimDesc* desc = mAnimDescs;
    LODAnimElem* anim = mAnims;
    nw4r::math::VEC3 travel;
    // The directions of the elements with one of their own follow the descriptors.
    u8* ownDir = (u8*)desc + descCount * sizeof(LODAnimDesc);
    for (int i = 0; i < mAnimDescCount; i++, desc++) {
        f32 invPeriod = 1.0f / desc->mPeriod;
        f32 speed = desc->mDistance * invPeriod;
        u16* elemIndex = mFile->getData<u16>(desc->mElemOffset);
        for (int j = 0; j < desc->mElemCount; j++, elemIndex++, anim++) {
            LODElemDesc* elemDesc = &mElemDescs[*elemIndex];
            if (!(desc->mFlags & LODAnimDesc::FLAG_STILL)) {
                f32 time;
                if (elemDesc->mFlags & LODElemDesc::FLAG_HAS_SPEED) {
                    time = anim->getTime() + elemDesc->mSpeed * 0.1f * mFrameStep;
                } else {
                    time = anim->getTime() + mFrameStep;
                }
                if (desc->mPeriod <= time) time -= desc->mPeriod;
                anim->mTime = time;
                static f32 scale = 1.0f / sLodAnimFadeFrames;
                s32 alpha = 0xff;
                LODElem* elem = &mElems[*elemIndex];
                if (anim->getTime() >= desc->mPeriod - sLodAnimFadeFrames) {
                    alpha = (s32)(scale * (255.0f * (desc->mPeriod - anim->getTime())));
                } else if (anim->getTime() <= sLodAnimFadeFrames) {
                    alpha = (s32)(scale * (255.0f * anim->getTime()));
                }
                elem->mAlpha = (s16)alpha;
            }
            if (elemDesc->mFlags & LODElemDesc::FLAG_OWN_MOVE_DIR) {
                nw4r::math::VEC3Scale(&travel, (const nw4r::math::VEC3*)ownDir, speed * anim->getTime());
                ownDir += sizeof(nw4r::math::VEC3);
            } else {
                nw4r::math::VEC3Scale(&travel, &desc->mMoveDir, speed * anim->getTime());
            }
            anim->mPos = ml::CVec3(elemDesc->mPos.x + travel.x, elemDesc->mPos.y + travel.y,
                                  elemDesc->mPos.z + travel.z);
            anim->mAngle = invPeriod * anim->getTime() * 360.0f * anim->getSpeed();
        }
    }
}

// Collects the lights of the scene that shine on the map.
void LOD::LODManager::collectLights(const nw4r::math::MTX34* viewMtx) {
    Mtx mtx;
    *(nw4r::math::MTX34*)mtx = *viewMtx;
    PSMTXInverse(mtx, mtx);
    mG3dMgr.clearLights();
    mG3dMgr.resetLightColor();

    CLightEnv& env = mScene->mLightMan->mLight->mEnv;
    for (int g = 0; g < 3; g++) {
        sLodAttnFnTable[g] = GX_AF_NONE;
        CLight* d = env.mSlotPtrs[g + 1];
        s32 count = env.mSlotMax[g + 1];
        int seen = 0;
        for (int i = 0; i < count; i++, d++) {
            if (d->isEnabled()) {
                mG3dMgr.addLight(d, mtx, g);
                seen++;
            }
        }
        if (seen != 0) {
            sLodDiffuseFnTable[g] = GX_DF_CLAMP;
        } else {
            sLodDiffuseFnTable[g] = GX_DF_NONE;
        }
    }
}

// Draw callback of the opaque pass.
void LOD::LODManager::drawOpaqueProc(nw4r::g3d::ScnProc* proc, bool opa) {
    CView* view = CView::getCurrentView();
    CScnItemCamera* camera = CScn::getCurrentScene()->findViewCamera(view);
    LOD::LODManager* manager = (LOD::LODManager*)proc->GetUserData();
    if (opa) {
        if (getScnRootPtr(CScn::getCurrentScene())->mInBloomPass == 0) {
            manager->updateView(camera->getLocalMtx(), camera->getFovY());
        }
        manager->draw(camera->getLocalMtx(), opa);
    }
}

// Draw callback of the translucent pass.
void LOD::LODMemMan::drawTranslucentProc(nw4r::g3d::ScnProc* proc, bool opa) {
    if (!opa) {
        CScn* scn = CScn::getCurrentScene();
        CScnRootNw4r* root = getScnRootPtr(scn);
        if (root->mInBloomPass != 0) {
            return;
        }
        CView* view = CView::getCurrentView();
        CScnItemCamera* camera = CScn::getCurrentScene()->findViewCamera(view);
        LOD::LODManager* manager = (LOD::LODManager*)proc->GetUserData();
        manager->draw(camera->getLocalMtx(), opa);
    }
}

void LOD::LODG3dMgr::setup(nw4r::g3d::ResFileData* resFile, CScn* scene) {
    MEMAllocator* alloc = getScnAllocP(scene);
    u32 size;
    nw4r::g3d::ScnGroup* grp = nw4r::g3d::ScnGroup::Construct(alloc, &size, 0x10);
    mGroup = grp;
    nw4r::g3d::ScnGroup* group = getScnGroupChild(scene, 7);
    group->PushBack(grp);
    if (resFile != nullptr) {
        mResFile = nw4r::g3d::ResFile(resFile);
        mResFile.Init();
        mResFile.Bind(mResFile);
    }
    for (int i = 0; i < 16; i++) {
        mSlots[i].mObject = nullptr;
        mSlots[i].mId = -1;
        mSlots[i].field_0x08 = 0;
        mSlots[i].mFlags = 0;
    }
    for (int i = 0; i < 16; i++) {
        mBlocks[i].mBlock = nullptr;
        mBlocks[i].mId = -1;
        mBlocks[i].mFlags = 0;
    }
}

// Shows a model of the file as element `elem` for this frame.
int LOD::LODG3dMgr::showModel(CScn* scene, u32 mdlIdx, u32 elem, const LODElemDesc* desc) {
    return showModelInSlot(scene, &mResFile, ((u16)elem << 16) | mdlIdx, mdlIdx, desc);
}

// Finds a loaded block, or starts to load it. False while it is not there yet.
s32 LOD::LODG3dMgr::acquireBlock(LOD::LODMemMan* memMan, s32 id, s32* outSlot) {
    s32 slot = -1;

    for (int i = 0; i < 16; i++) {
        if (mBlocks[i].mId == id) {
            slot = i;
            mBlocks[i].mFlags |= LODBlockSlot::FLAG_USED;
            break;
        }
    }

    if (slot < 0) {
        LODBlockHeader* block = memMan->requestBlock(id);
        if (block != nullptr) {
            for (int j = 0; j < 16; j++) {
                if (mBlocks[j].mId >= 0) {
                    continue;
                }
                slot = j;
                mBlocks[j].mId = (s16)id;
                mBlocks[j].mBlock = block;
                mBlocks[j].mFlags |= LODBlockSlot::FLAG_USED;
                mBlocks[j].mResFile = nw4r::g3d::ResFile(block->getData<void>(block->mTexFileOffset));
                mBlocks[j].mResFile.Init();
                break;
            }
        } else {
            return 0;
        }
    }

    *outSlot = slot;
    return 1;
}

int LOD::LODG3dMgr::showModelInSlot(CScn* scene, nw4r::g3d::ResFile* resFile, u32 id,
                                     int mdlIdx, const LODElemDesc* desc) {
    for (int i = 0; i < 16; i++) {
        if (mSlots[i].mObject != nullptr && mSlots[i].mId == id) {
            mSlots[i].mFlags |= LODModelSlot::FLAG_USED;
            return 1;
        }
    }
    for (int i = 0; i < 16; i++) {
        if (mSlots[i].mObject == nullptr) {
            nw4r::g3d::ResMdl resMdl = resFile->GetResMdl(mdlIdx);
            u32 p;
            nw4r::g3d::ScnMdl* scnMdl = (mSlots[i].mObject =
                nw4r::g3d::ScnMdl::Construct(getScnAlloc(scene), &p, resMdl, 0, 2));
            mGroup->PushBack(scnMdl);
            nw4r::math::MTX34 mtx;
            mtx._03 = desc->mPos.x;
            mtx._13 = desc->mPos.y;
            mtx._23 = desc->mPos.z;
            mtx._00 = desc->mMtx[0];
            mtx._01 = desc->mMtx[1];
            mtx._02 = desc->mMtx[2];
            mtx._10 = desc->mMtx[3];
            mtx._11 = desc->mMtx[4];
            mtx._12 = desc->mMtx[5];
            mtx._20 = desc->mMtx[6];
            mtx._21 = desc->mMtx[7];
            mtx._22 = desc->mMtx[8];
            mSlots[i].mObject->SetMtx(nw4r::g3d::ScnObj::MTX_LOCAL, mtx);
            mSlots[i].mId = id;
            mSlots[i].mFlags |= LODModelSlot::FLAG_USED;
            return 1;
        }
    }
    return 0;
}

// Removes the models and blocks that no element asked for in this frame.
void LOD::LODG3dMgr::removeUnused(LOD::LODMemMan* memMan) {
    int i = 0;
    do {
        if (mSlots[i].mObject != nullptr) {
            u16 flags = mSlots[i].mFlags;
            if (flags & LODModelSlot::FLAG_REMOVED) {
                mSlots[i].mObject->Destroy();
                mSlots[i].mObject = nullptr;
                mSlots[i].mFlags = 0;
            } else {
                if (!(flags & LODModelSlot::FLAG_USED)) {
                    mSlots[i].mFlags = flags | LODModelSlot::FLAG_REMOVED;
                    mGroup->Remove(mSlots[i].mObject);
                } else {
                    mSlots[i].mFlags = flags & 0xFFFD;
                }
                mSlots[i].mFlags &= ~LODModelSlot::FLAG_USED;
            }
        }
        i++;
    } while (i < 16);

    i = 0;
    do {
        if (mBlocks[i].mBlock != nullptr) {
            if (!(mBlocks[i].mFlags & LODBlockSlot::FLAG_USED)) {
                LOD::LODMemMan::freeBlock(memMan, mBlocks[i].mBlock);
                mBlocks[i].mBlock = nullptr;
                mBlocks[i].mId = -1;
            }
            mBlocks[i].mFlags = 0;
        }
        i++;
    } while (i < 16);
}

void LOD::LODG3dMgr::destroyAllG3dObjects() {
    int i = 0;
    while (i < 16) {
        if (mSlots[i].mObject) {
            mGroup->Remove(mSlots[i].mObject);
            mSlots[i].mObject->Destroy();
            mSlots[i].mObject = nullptr;
        }
        i++;
    }
    if (mGroup) {
        mGroup->Destroy();
        mGroup = nullptr;
    }
}

// Takes the models out of the scene without destroying them.
void LOD::LODG3dMgr::removeFromScene(CScn* scene) {
    if (mGroup != nullptr) {
        for (int i = 0; i < 16; i++) {
            if (mSlots[i].mObject != nullptr) {
                mGroup->Remove(mSlots[i].mObject);
            }
        }
    }
    if (scene != nullptr) {
        if (mGroup != nullptr) {
            getScnGroupChild(scene, 7)->Remove(mGroup);
        }
    }
}

void LOD::LODG3dMgr::clearLights() {
    for (int i = 0; i < 3; i++) {
        mLightGroups[i].mLightCount = 0;
        mLightGroups[i].mScaledMask = 0;
        mLightGroups[i].mLightMask = 0;
    }
}

void LOD::LODG3dMgr::resetLightColor() {
    GXColor zero = {0, 0, 0, 0};
    GXInitLightColor(&mLight, zero);
}

// Adds a light to a light group.
void LOD::LODG3dMgr::addLight(CLight* light, const Mtx viewMtx, int group) {
    if (mLightGroups[group].mLightCount >= 8) return;
    LODLightGroup* lights = &mLightGroups[group];
    const int& type = light->mType;
    if (type == CLight::TYPE_POINT || type == CLight::TYPE_SPOT) {
        sLodAttnFnTable[group] = GX_AF_SPOT;
    } else {
        lights->mScaledMask |= 1 << lights->mLightCount;
    }
    f32 intensity = light->mIntensity;
    ml::CCol4 color = light->getScaledColor(intensity);
    lights->mLightColors[lights->mLightCount] = color;
    light->initGXLight(&lights->mLightObjs[lights->mLightCount], viewMtx);
    lights->mLightMask |= 1 << lights->mLightCount;
    lights->mLightCount++;
}
