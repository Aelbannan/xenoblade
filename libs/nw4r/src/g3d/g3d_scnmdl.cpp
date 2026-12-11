// Auto-scaffolded catalog TU for nw4r/src/g3d/g3d_scnmdl
// Replace stubs with high-level C/C++ during decomp.

#include <harness_catalog.h>
#include <nw4r/g3d.h>

namespace nw4r {
namespace g3d {

ResTexSrt ScnMdl::CopiedMatAccess::GetResTexSrt(bool markDirty) {
    if (mpScnMdl != NULL && mTexSrt.IsValid()) {
        if (markDirty) {
            u32* dirtyFlags = mpScnMdl->mpMatBufferDirtyFlag;
            dirtyFlags[mMatID] |= 0x4;
        }
        return mTexSrt;
    }
    return ResTexSrt(NULL);
}

ResGenMode ScnMdl::CopiedMatAccess::GetResGenMode(bool markDirty) {
    if (mpScnMdl != NULL && mGenMode.IsValid()) {
        if (markDirty) {
            u32* dirtyFlags = mpScnMdl->mpMatBufferDirtyFlag;
            dirtyFlags[mMatID] |= 0x10;
        }
        return mGenMode;
    }
    return ResGenMode(NULL);
}

ResMatChan ScnMdl::CopiedMatAccess::GetResMatChan(bool markDirty) {
    if (mpScnMdl != NULL && mChan.IsValid()) {
        if (markDirty) {
            u32* dirtyFlags = mpScnMdl->mpMatBufferDirtyFlag;
            dirtyFlags[mMatID] |= 0x8;
        }
        return mChan;
    }
    return ResMatChan(NULL);
}

// The retail "Ex" accessors are shifted one field against the header's
// declaration order: GetResMatIndMtxAndScaleEx reads/writes mPix and
// GetResMatTexCoordGenEx reads/writes mTevColor; only GetResTevEx uses its own
// member. Offsets verified against the retail bodies (0x20 / 0x24 / 0x30).
ResMatPix ScnMdl::CopiedMatAccess::GetResMatIndMtxAndScaleEx() {
    if (mpScnMdl != NULL) {
        if (mPix.IsValid()) {
            return mPix;
        }
        ResMat mat = ResMdl(mpScnMdl->GetResMdl()).GetResMat(mMatID);
        return mat.GetResMatPix();
    }
    return ResMatPix(NULL);
}

ResMatTevColor ScnMdl::CopiedMatAccess::GetResMatTexCoordGenEx() {
    if (mpScnMdl != NULL) {
        if (mTevColor.IsValid()) {
            return mTevColor;
        }
        ResMat mat = ResMdl(mpScnMdl->GetResMdl()).GetResMat(mMatID);
        return mat.GetResMatTevColor();
    }
    return ResMatTevColor(NULL);
}

ResTev ScnMdl::CopiedMatAccess::GetResTevEx() {
    if (mpScnMdl != NULL) {
        if (mTev.IsValid()) {
            return mTev;
        }
        ResMat mat = ResMdl(mpScnMdl->GetResMdl()).GetResMat(mMatID);
        return mat.GetResTev();
    }
    return ResTev(NULL);
}

} // namespace g3d
} // namespace nw4r

// MonolithSoft extension bit in the buffer option: when set, vertex data is
// restored from the model resource when a shape animation object is removed
// (the request is kept in mFlagRestoreVtx and mirrored inverted in
// mReplacement.flag).
static const u32 BUFFER_RESTORE_VTX = (1 << 24);

namespace nw4r {
namespace g3d {

NW4R_G3D_RTTI_DEF(ScnMdl);

bool ScnMdl::SetScnObjOption(u32 option, u32 value) {
    switch (option) {
    case OPTID_VISBUFFER_REFRESH_NEEDED:
        if (value) {
            mFlagVisBuffer &= ~VISBUFFER_NOT_REFRESH_NEEDED;
        } else {
            mFlagVisBuffer |= VISBUFFER_NOT_REFRESH_NEEDED;
        }
        break;

    default:
        return ScnMdlSimple::SetScnObjOption(option, value);
    }
    return true;
}

bool ScnMdl::GetScnObjOption(u32 option, u32* pValue) const {
    if (!pValue) {
        return false;
    }

    switch (option) {
    case OPTID_VISBUFFER_REFRESH_NEEDED:
        *pValue = (mFlagVisBuffer & VISBUFFER_NOT_REFRESH_NEEDED) ? 0 : 1;
        break;

    default:
        return ScnMdlSimple::GetScnObjOption(option, pValue);
    }
    return true;
}

AnmObj* ScnMdl::RemoveAnmObj(AnmObjType type) {
    if (type == ANMOBJTYPE_SHP) {
        AnmObj* pAnmObj = mpAnmObjShp;
        RemoveAnmObj(pAnmObj);
        return pAnmObj;
    }
    return ScnMdlSimple::RemoveAnmObj(type);
}

AnmObj* ScnMdl::GetAnmObj(AnmObjType type) {
    if (type == ANMOBJTYPE_SHP) {
        return mpAnmObjShp;
    }
    return ScnMdlSimple::GetAnmObj(type);
}

const AnmObj* ScnMdl::GetAnmObj(AnmObjType type) const {
    if (type == ANMOBJTYPE_SHP) {
        return mpAnmObjShp;
    }
    return ScnMdlSimple::GetAnmObj(type);
}

// Releases the shape animation object before running the base destructor.
ScnMdl::~ScnMdl() {
    if (mpAnmObjShp != NULL) {
        RemoveAnmObj(mpAnmObjShp);
    }
}

ScnMdl::CopiedVisAccess::CopiedVisAccess(ScnMdl* pScnMdl, u32 id) {
    bool valid = false;
    if (pScnMdl != NULL) {
        ResMdl mdl(pScnMdl->GetResMdl());
        ResNode node = mdl.GetResNode(id);
        if (node.IsValid()) {
            valid = true;
        }
    }
    if (valid) {
        mpScnMdl = pScnMdl;
        mNodeID = id;
        if (pScnMdl->mReplacement.visArray != NULL) {
            mpVis = pScnMdl->mReplacement.visArray + id;
        } else {
            mpVis = NULL;
        }
    } else {
        mNodeID = id;
        mpScnMdl = NULL;
        mpVis = NULL;
    }
}

// AnmObjShp TypeName data lives in the g3d_anmshp unit (US .rodata 0x8051D610,
// JP splits: g3d_anmshp .rodata 0x10); AnmObjShp::GetTypeObjStatic() below
// resolves it through symbols.txt.

bool ScnMdl::CopiedVisAccess::SetVisibilityEx(bool visible) {
    if (mpScnMdl != NULL) {
        if (mpVis != NULL) {
            // Mark the vis buffer dirty only when the stored visibility
            // actually changes; then write the new value into the buffer.
            if ((visible && !*mpVis) || (!visible && *mpVis)) {
                mpScnMdl->mFlagVisBuffer |=
                    VISBUFFER_DIRTY;
            }
            *mpVis = visible;
        } else {
            ResNode node = ResMdl(mpScnMdl->GetResMdl()).GetResNode(mNodeID);
            if (node.IsValid()) {
                if (visible) {
                    node.ref().flags |= ResNodeData::FLAG_VISIBLE;
                } else {
                    node.ref().flags &= ~ResNodeData::FLAG_VISIBLE;
                }
            }
        }
        return true;
    }
    return false;
}

bool ScnMdl::SetAnmObj(AnmObj* pObj, AnmObjType type) {
    if (pObj != NULL && pObj->GetParent() == NULL) {
        // Only SHP (and the NOT_SPECIFIED catch-all) are handled here; every
        // other type falls through to the simple model implementation.
        if ((u32)type - ANMOBJTYPE_SHP <= 1) {
            AnmObj* pAnmObj =
                (pObj != NULL &&
                 pObj->IsDerivedFrom(AnmObjShp::GetTypeObjStatic()))
                    ? pObj
                    : NULL;

            if (pAnmObj != NULL) {
                if (!pAnmObj->TestAnmFlag(AnmObj::FLAG_ANM_BOUND)) {
                    return false;
                }

                if (mpAnmObjShp !=
                    NULL) {
                    RemoveAnmObj(
                        mpAnmObjShp);
                }

                mpAnmObjShp =
                    static_cast<AnmObjShp*>(pAnmObj);
                pAnmObj->G3dProc(G3DPROC_ATTACH_PARENT, 0, this);

                mReplacement.flag &= ~1;
                return true;
            }

            if (type == ANMOBJTYPE_NOT_SPECIFIED) {
                return ScnMdlSimple::SetAnmObj(pObj, type);
            }
            return false;
        } else {
            return ScnMdlSimple::SetAnmObj(pObj, type);
        }
    }
    return false;
}

bool ScnMdl::RemoveAnmObj(AnmObj* pObj) {
    if (pObj == NULL) {
        return false;
    }

    if (pObj == mpAnmObjShp) {
        mpAnmObjShp->G3dProc(G3DPROC_DETACH_PARENT, 0, this);
        mpAnmObjShp = NULL;

        if (!(mFlagRestoreVtx & 1)) {
            mReplacement.flag |= 1;
            return true;
        }

        // Restore the original vertex data from the model resource into the
        // shape-animation vertex buffers before releasing the shape object.
        if (mReplacement.vtxPosTable != NULL) {
            u32 num = ResMdl(GetResMdl()).GetResVtxPosNumEntries();
            for (u32 i = 0; i < num; i++) {
                ResVtxPos vtxPos = ResMdl(GetResMdl()).GetResVtxPos(i);
                if (vtxPos.ptr() != mReplacement.vtxPosTable[i]) {
                    vtxPos.CopyTo(mReplacement.vtxPosTable[i]);
                }
            }
        }
        if (mReplacement.vtxNrmTable != NULL) {
            u32 num = ResMdl(GetResMdl()).GetResVtxNrmNumEntries();
            for (u32 i = 0; i < num; i++) {
                ResVtxNrm vtxNrm = ResMdl(GetResMdl()).GetResVtxNrm(i);
                if (vtxNrm.ptr() != mReplacement.vtxNrmTable[i]) {
                    vtxNrm.CopyTo(mReplacement.vtxNrmTable[i]);
                }
            }
        }
        if (mReplacement.vtxClrTable != NULL) {
            u32 num = ResMdl(GetResMdl()).GetResVtxClrNumEntries();
            for (u32 i = 0; i < num; i++) {
                ResVtxClr vtxClr = ResMdl(GetResMdl()).GetResVtxClr(i);
                if (vtxClr.ptr() != mReplacement.vtxClrTable[i]) {
                    vtxClr.CopyTo(mReplacement.vtxClrTable[i]);
                }
            }
        }
        return true;
    }

    return ScnMdlSimple::RemoveAnmObj(pObj);
}

ScnMdl::CopiedMatAccess::CopiedMatAccess(ScnMdl* pScnMdl, u32 id) {
    mTexObj = ResTexObj(NULL);
    mTlutObj = ResTlutObj(NULL);
    mTexSrt = ResTexSrt(NULL);
    mChan = ResMatChan(NULL);
    mGenMode = ResGenMode(NULL);
    mMatMisc = ResMatMisc(NULL);
    mPix = ResMatPix(NULL);
    mTevColor = ResMatTevColor(NULL);
    mIndMtxAndScale = ResMatIndMtxAndScale(NULL);
    mTexCoordGen = ResMatTexCoordGen(NULL);
    mTev = ResTev(NULL);

    bool valid = false;
    if (pScnMdl != NULL) {
        ResMat mat = ResMdl(pScnMdl->GetResMdl()).GetResMat(id);
        if (mat.IsValid()) {
            valid = true;
        }
    }

    if (valid) {
        mpScnMdl = pScnMdl;
        mMatID = id;

        if (pScnMdl->mReplacement.texObjDataArray != NULL) {
            mTexObj = ResTexObj(&pScnMdl->mReplacement.texObjDataArray[id]);
        } else {
            mTexObj = ResTexObj(NULL);
        }
        if (pScnMdl->mReplacement.tlutObjDataArray != NULL) {
            mTlutObj = ResTlutObj(&pScnMdl->mReplacement.tlutObjDataArray[id]);
        } else {
            mTlutObj = ResTlutObj(NULL);
        }
        if (pScnMdl->mReplacement.texSrtDataArray != NULL) {
            mTexSrt = ResTexSrt(&pScnMdl->mReplacement.texSrtDataArray[id]);
        } else {
            mTexSrt = ResTexSrt(NULL);
        }
        if (pScnMdl->mReplacement.chanDataArray != NULL) {
            mChan = ResMatChan(&pScnMdl->mReplacement.chanDataArray[id]);
        } else {
            mChan = ResMatChan(NULL);
        }
        if (pScnMdl->mReplacement.genModeDataArray != NULL) {
            mGenMode = ResGenMode(&pScnMdl->mReplacement.genModeDataArray[id]);
        } else {
            mGenMode = ResGenMode(NULL);
        }
        if (pScnMdl->mReplacement.matMiscDataArray != NULL) {
            mMatMisc = ResMatMisc(&pScnMdl->mReplacement.matMiscDataArray[id]);
        } else {
            mMatMisc = ResMatMisc(NULL);
        }
        if (pScnMdl->mReplacement.pixDLArray != NULL) {
            mPix = ResMatPix(&pScnMdl->mReplacement.pixDLArray[id]);
        } else {
            mPix = ResMatPix(NULL);
        }
        if (pScnMdl->mReplacement.tevColorDLArray != NULL) {
            mTevColor = ResMatTevColor(&pScnMdl->mReplacement.tevColorDLArray[id]);
        } else {
            mTevColor = ResMatTevColor(NULL);
        }
        if (pScnMdl->mReplacement.indMtxAndScaleDLArray != NULL) {
            mIndMtxAndScale =
                ResMatIndMtxAndScale(&pScnMdl->mReplacement.indMtxAndScaleDLArray[id]);
        } else {
            mIndMtxAndScale = ResMatIndMtxAndScale(NULL);
        }
        if (pScnMdl->mReplacement.texCoordGenDLArray != NULL) {
            mTexCoordGen = ResMatTexCoordGen(&pScnMdl->mReplacement.texCoordGenDLArray[id]);
        } else {
            mTexCoordGen = ResMatTexCoordGen(NULL);
        }
        if (pScnMdl->mReplacement.tevDataArray != NULL) {
            mTev = ResTev(&pScnMdl->mReplacement.tevDataArray[id]);
        } else {
            mTev = ResTev(NULL);
        }
    } else {
        mMatID = id;
        mpScnMdl = NULL;
        mTexObj = ResTexObj(NULL);
        mTlutObj = ResTlutObj(NULL);
        mTexSrt = ResTexSrt(NULL);
        mChan = ResMatChan(NULL);
        mGenMode = ResGenMode(NULL);
        mMatMisc = ResMatMisc(NULL);
        mPix = ResMatPix(NULL);
        mTevColor = ResMatTevColor(NULL);
        mIndMtxAndScale = ResMatIndMtxAndScale(NULL);
        mTexCoordGen = ResMatTexCoordGen(NULL);
        mTev = ResTev(NULL);
    }
}

void ScnMdl::CleanMatBuffer(u32 idx, u32 option) {
    ResMat mat = ResMdl(GetResMdl()).GetResMat(idx);

    // Restore the original per-material data from the model resource into
    // each replacement buffer selected by the option bits.
    if (option & BUFFER_RESTEXOBJ) {
        if (mReplacement.texObjDataArray != NULL) {
            mat.GetResTexObj().CopyTo(&mReplacement.texObjDataArray[idx]);
        }
    }
    if (option & BUFFER_RESTLUTOBJ) {
        if (mReplacement.tlutObjDataArray != NULL) {
            mat.GetResTlutObj().CopyTo(&mReplacement.tlutObjDataArray[idx]);
        }
    }
    if (option & BUFFER_RESTEXSRT) {
        if (mReplacement.texSrtDataArray != NULL) {
            mat.GetResTexSrt().CopyTo(&mReplacement.texSrtDataArray[idx]);
        }
    }
    if (option & BUFFER_RESCHAN) {
        if (mReplacement.chanDataArray != NULL) {
            mat.GetResMatChan().CopyTo(&mReplacement.chanDataArray[idx]);
        }
    }
    if (option & BUFFER_RESGENMODE) {
        if (mReplacement.genModeDataArray != NULL) {
            mat.GetResGenMode().CopyTo(&mReplacement.genModeDataArray[idx]);
        }
    }
    if (option & BUFFER_RESMATMISC) {
        if (mReplacement.matMiscDataArray != NULL) {
            mat.GetResMatMisc().CopyTo(&mReplacement.matMiscDataArray[idx]);
        }
    }
    if (option & BUFFER_RESMATPIX) {
        if (mReplacement.pixDLArray != NULL) {
            mat.GetResMatPix().CopyTo(&mReplacement.pixDLArray[idx]).DCStore(false);
        }
    }
    if (option & BUFFER_RESTEVCOLOR) {
        if (mReplacement.tevColorDLArray != NULL) {
            mat.GetResMatTevColor()
                .CopyTo(&mReplacement.tevColorDLArray[idx])
                .DCStore(false);
        }
    }
    if (option & BUFFER_RESMATINDMTXSCALE) {
        if (mReplacement.indMtxAndScaleDLArray != NULL) {
            mat.GetResMatIndMtxAndScale()
                .CopyTo(&mReplacement.indMtxAndScaleDLArray[idx])
                .DCStore(false);
        }
    }
    if (option & BUFFER_RESMATTEXCOORDGEN) {
        if (mReplacement.texCoordGenDLArray != NULL) {
            mat.GetResMatTexCoordGen()
                .CopyTo(&mReplacement.texCoordGenDLArray[idx])
                .DCStore(false);
        }
    }
    if (option & BUFFER_RESTEV) {
        if (mReplacement.tevDataArray != NULL) {
            mat.GetResTev().CopyTo(&mReplacement.tevDataArray[idx]).DCStore(false);
        }
    }

    mpMatBufferDirtyFlag[idx] &=
        ~option;
}

inline ScnMdl::ScnMdl(MEMAllocator* pAllocator, ResMdl mdl,
                      math::MTX34* pWorldMtxArray, u32* pWorldMtxAttribArray,
                      math::MTX34* pViewPosMtxArray,
                      math::MTX33* pViewNrmMtxArray,
                      math::MTX34* pViewTexMtxArray, int numView,
                      int numViewMtx, DrawResMdlReplacement* pReplacement,
                      u32* pMatBufferDirtyFlag, u32 replacementFlag)
    : ScnMdlSimple(pAllocator, mdl, pWorldMtxArray, pWorldMtxAttribArray,
                   pViewPosMtxArray, pViewNrmMtxArray, pViewTexMtxArray,
                   numView, numViewMtx),
      mpAnmObjShp(NULL),
      mFlagVisBuffer(NULL),
      mpMatBufferDirtyFlag(pMatBufferDirtyFlag),
      mReplacement(*pReplacement),
      mFlagRestoreVtx(replacementFlag) {}

ScnMdl* ScnMdl::Construct(MEMAllocator* pAllocator, u32* pSize, ResMdl mdl,
                          u32 bufferOption, int numView) {
    if (!mdl.IsValid()) {
        return NULL;
    }

    if (numView == 0) {
        numView = 1;
    } else if (numView > VIEW_MAX) {
        numView = VIEW_MAX;
    }

    ScnMdl* pScnMdl = NULL;

    u32 worldMtxNum = mdl.GetResMdlInfo().GetNumPosNrmMtx();
    u32 viewMtxNum = mdl.GetResMdlInfo().GetNumViewMtx();
    u32 matNum = mdl.GetResMatNumEntries();
    u32 nodeNum = mdl.GetResNodeNumEntries();

    u32 scnMdlSize = sizeof(ScnMdl);
    u32 worldMtxArraySize = worldMtxNum * sizeof(math::MTX34);
    u32 worldMtxAttribArraySize = worldMtxNum * sizeof(u32);

    u32 viewPosMtxArrayUnitSize = viewMtxNum * sizeof(math::MTX34);
    u32 viewPosMtxArraySize = numView * align32(viewPosMtxArrayUnitSize);

    u32 viewNrmMtxArrayUnitSize = viewMtxNum * sizeof(math::MTX33);
    u32 viewNrmMtxArraySize = mdl.GetResMdlInfo().ref().need_nrm_mtx_array
                                  ? numView * align32(viewNrmMtxArrayUnitSize)
                                  : 0;

    u32 viewTexMtxArrayUnitSize = viewPosMtxArrayUnitSize;
    u32 viewTexMtxArraySize = mdl.ref().info.need_tex_mtx_array
                                  ? numView * align32(viewTexMtxArrayUnitSize)
                                  : 0;

    u32 matBufferDirtyFlagSize = matNum * sizeof(u32);

    // clang-format off
    u32 resTexObjSize         = (bufferOption & BUFFER_RESTEXOBJ)         ? matNum  * sizeof(ResTexObjData)       : 0;
    u32 resTlutObjSize        = (bufferOption & BUFFER_RESTLUTOBJ)        ? matNum  * sizeof(ResTlutObjData)      : 0;
    u32 resTexSrtSize         = (bufferOption & BUFFER_RESTEXSRT)         ? matNum  * sizeof(ResTexSrtData)       : 0;
    u32 resChanSize           = (bufferOption & BUFFER_RESCHAN)           ? matNum  * sizeof(ResChanData)         : 0;
    u32 resGenModeSize        = (bufferOption & BUFFER_RESGENMODE)        ? matNum  * sizeof(ResGenModeData)      : 0;
    u32 resMatMiscSize        = (bufferOption & BUFFER_RESMATMISC)        ? matNum  * sizeof(ResMatMiscData)      : 0;
    u32 visSize               = (bufferOption & BUFFER_RESANMVIS)         ? nodeNum * sizeof(u8)                  : 0;
    u32 resPixSize            = (bufferOption & BUFFER_RESMATPIX)         ? matNum  * sizeof(ResPixDL)            : 0;
    u32 resTevColorSize       = (bufferOption & BUFFER_RESTEVCOLOR)       ? matNum  * sizeof(ResTevColorDL)       : 0;
    u32 resIndMtxAndScaleSize = (bufferOption & BUFFER_RESMATINDMTXSCALE) ? matNum  * sizeof(ResIndMtxAndScaleDL) : 0;
    u32 resTexCoordGenSize    = (bufferOption & BUFFER_RESMATTEXCOORDGEN) ? matNum  * sizeof(ResTexCoordGenDL)    : 0;
    u32 resTevSize            = (bufferOption & BUFFER_RESTEV)            ? matNum  * sizeof(ResTevData)          : 0;
    // clang-format on

    u32 vtxPosTableSize = 0;
    u32 vtxPosBufferSize = 0;

    if (bufferOption & BUFFER_RESVTXPOS) {
        u32 vtxPosNum = mdl.GetResVtxPosNumEntries();
        u32 shpNum = mdl.GetResShpNumEntries();

        vtxPosTableSize = vtxPosNum * sizeof(ResVtxPosData*);

        for (u32 i = 0; i < vtxPosNum; i++) {
            u32 j;
            ResVtxPos pos = mdl.GetResVtxPos(i);

            for (j = 0; j < shpNum; j++) {
                ResShp shp = mdl.GetResShp(j);

                if (pos.ptr() == shp.GetResVtxPos().ptr()) {
                    break;
                }
            }

            if (j != shpNum) {
                vtxPosBufferSize += align32(pos.GetSize());
            }
        }
    }

    u32 vtxNrmTableSize = 0;
    u32 vtxNrmBufferSize = 0;

    if (bufferOption & BUFFER_RESVTXNRM) {
        u32 vtxNrmNum = mdl.GetResVtxNrmNumEntries();
        u32 shpNum = mdl.GetResShpNumEntries();

        vtxNrmTableSize = vtxNrmNum * sizeof(ResVtxNrmData*);

        for (u32 i = 0; i < vtxNrmNum; i++) {
            u32 j;
            ResVtxNrm nrm = mdl.GetResVtxNrm(i);

            for (j = 0; j < shpNum; j++) {
                ResShp shp = mdl.GetResShp(j);

                if (nrm.ptr() == shp.GetResVtxNrm().ptr()) {
                    break;
                }
            }

            if (j != shpNum) {
                vtxNrmBufferSize += align32(nrm.GetSize());
            }
        }
    }

    u32 vtxClrTableSize = 0;
    u32 vtxClrBufferSize = 0;

    if (bufferOption & BUFFER_RESVTXCLR) {
        u32 vtxClrNum = mdl.GetResVtxClrNumEntries();
        u32 shpNum = mdl.GetResShpNumEntries();

        vtxClrTableSize = vtxClrNum * sizeof(ResVtxClrData*);

        for (u32 i = 0; i < vtxClrNum; i++) {
            u32 j;
            ResVtxClr clr = mdl.GetResVtxClr(i);

            for (j = 0; j < shpNum; j++) {
                ResShp shp = mdl.GetResShp(j);

                if (clr.ptr() == shp.GetResVtxClr(0).ptr() ||
                    clr.ptr() == shp.GetResVtxClr(1).ptr()) {
                    break;
                }
            }

            if (j != shpNum) {
                vtxClrBufferSize += align32(clr.GetSize());
            }
        }
    }

    // clang-format off
    u32 worldMtxArrayOfs       = align32(scnMdlSize);
    u32 worldMtxAttribArrayOfs = align32(worldMtxArrayOfs + worldMtxArraySize);
    u32 viewPosMtxArrayOfs     = align32(worldMtxAttribArrayOfs + worldMtxAttribArraySize);
    u32 viewNrmMtxArrayOfs     = align32(viewPosMtxArrayOfs + viewPosMtxArraySize);
    u32 viewTexMtxArrayOfs     = align32(viewNrmMtxArrayOfs + viewNrmMtxArraySize);
    u32 matBufferDirtyFlagOfs  = align4(viewTexMtxArrayOfs + viewTexMtxArraySize);
    u32 resTexObjOfs           = align32(matBufferDirtyFlagOfs + matBufferDirtyFlagSize);
    u32 resTlutObjOfs          = align4(resTexObjOfs + resTexObjSize);
    u32 resTexSrtOfs           = align4(resTlutObjOfs + resTlutObjSize);
    u32 resChanOfs             = align4(resTexSrtOfs + resTexSrtSize);
    u32 resGenModeOfs          = align4(resChanOfs + resChanSize);
    u32 resMatMiscOfs          = align4(resGenModeOfs + resGenModeSize);
    u32 visOfs                 = align4(resMatMiscOfs + resMatMiscSize);
    u32 resPixOfs              = align32(visOfs + visSize);
    u32 resTevColorOfs         = align32(resPixOfs + resPixSize);
    u32 resIndMtxAndScaleOfs   = align32(resTevColorOfs + resTevColorSize);
    u32 resTexCoordGenOfs      = align32(resIndMtxAndScaleOfs + resIndMtxAndScaleSize);
    u32 resTevOfs              = align32(resTexCoordGenOfs + resTexCoordGenSize);
    // clang-format on

    u32 vtxPosTableOfs = align32(resTevOfs + resTevSize);
    u32 vtxNrmTableOfs = vtxPosTableOfs + vtxPosTableSize;
    u32 vtxClrTableOfs = vtxNrmTableOfs + vtxNrmTableSize;

    u32 vtxPosBufferOfs = align32(vtxClrTableOfs + vtxClrTableSize);
    u32 vtxNrmBufferOfs = align32(vtxPosBufferOfs + vtxPosBufferSize);
    u32 vtxClrBufferOfs = align32(vtxNrmBufferOfs + vtxNrmBufferSize);

    u32 size = align32(vtxClrBufferOfs + vtxClrBufferSize);
    if (pSize != NULL) {
        *pSize = size;
    }

    if (pAllocator != NULL) {
        u8* pBuffer = reinterpret_cast<u8*>(Alloc(pAllocator, size));
        if (pBuffer == NULL) {
            return NULL;
        }

        DrawResMdlReplacement replacement;
        replacement.flag = 0;
        if (!(bufferOption & BUFFER_RESTORE_VTX)) {
            replacement.flag |= 1;
        }

        // clang-format off
        replacement.visArray              = visSize               != 0 ? reinterpret_cast<u8*>(pBuffer + visOfs)                                : NULL;
        replacement.texObjDataArray       = resTexObjSize         != 0 ? reinterpret_cast<ResTexObjData*>(pBuffer + resTexObjOfs)               : NULL;
        replacement.tlutObjDataArray      = resTlutObjSize        != 0 ? reinterpret_cast<ResTlutObjData*>(pBuffer + resTlutObjOfs)             : NULL;
        replacement.texSrtDataArray       = resTexSrtSize         != 0 ? reinterpret_cast<ResTexSrtData*>(pBuffer + resTexSrtOfs)               : NULL;
        replacement.chanDataArray         = resChanSize           != 0 ? reinterpret_cast<ResChanData*>(pBuffer + resChanOfs)                   : NULL;
        replacement.genModeDataArray      = resGenModeSize        != 0 ? reinterpret_cast<ResGenModeData*>(pBuffer + resGenModeOfs)             : NULL;
        replacement.matMiscDataArray      = resMatMiscSize        != 0 ? reinterpret_cast<ResMatMiscData*>(pBuffer + resMatMiscOfs)             : NULL;
        replacement.pixDLArray            = resPixSize            != 0 ? reinterpret_cast<ResPixDL*>(pBuffer + resPixOfs)                       : NULL;
        replacement.tevColorDLArray       = resTevColorSize       != 0 ? reinterpret_cast<ResTevColorDL*>(pBuffer + resTevColorOfs)             : NULL;
        replacement.indMtxAndScaleDLArray = resIndMtxAndScaleSize != 0 ? reinterpret_cast<ResIndMtxAndScaleDL*>(pBuffer + resIndMtxAndScaleOfs) : NULL;
        replacement.texCoordGenDLArray    = resTexCoordGenSize    != 0 ? reinterpret_cast<ResTexCoordGenDL*>(pBuffer + resTexCoordGenOfs)       : NULL;
        replacement.tevDataArray          = resTevSize            != 0 ? reinterpret_cast<ResTevData*>(pBuffer + resTevOfs)                     : NULL;

        replacement.vtxPosTable = vtxPosTableSize != 0 ? reinterpret_cast<ResVtxPosData**>(pBuffer + vtxPosTableOfs) : NULL;
        replacement.vtxNrmTable = vtxNrmTableSize != 0 ? reinterpret_cast<ResVtxNrmData**>(pBuffer + vtxNrmTableOfs) : NULL;
        replacement.vtxClrTable = vtxClrTableSize != 0 ? reinterpret_cast<ResVtxClrData**>(pBuffer + vtxClrTableOfs) : NULL;
        // clang-format on

        if (replacement.vtxPosTable != NULL) {
            u32 vtxPosNum = mdl.GetResVtxPosNumEntries();
            u32 shpNum = mdl.GetResShpNumEntries();

            u32 ofs = vtxPosBufferOfs;

            for (u32 i = 0; i < vtxPosNum; i++) {
                u32 j;
                ResVtxPos pos = mdl.GetResVtxPos(i);

                for (j = 0; j < shpNum; j++) {
                    ResShp shp = mdl.GetResShp(j);

                    if (pos.ptr() == shp.GetResVtxPos().ptr()) {
                        break;
                    }
                }

                if (j != shpNum) {
                    replacement.vtxPosTable[i] =
                        reinterpret_cast<ResVtxPosData*>(pBuffer + ofs);

                    ofs += align32(pos.GetSize());
                    pos.CopyTo(replacement.vtxPosTable[i]);
                } else {
                    replacement.vtxPosTable[i] = pos.ptr();
                }
            }
        }

        if (replacement.vtxNrmTable != NULL) {
            u32 vtxNrmNum = mdl.GetResVtxNrmNumEntries();
            u32 shpNum = mdl.GetResShpNumEntries();

            u32 ofs = vtxNrmBufferOfs;

            for (u32 i = 0; i < vtxNrmNum; i++) {
                u32 j;
                ResVtxNrm nrm = mdl.GetResVtxNrm(i);

                for (j = 0; j < shpNum; j++) {
                    ResShp shp = mdl.GetResShp(j);

                    if (nrm.ptr() == shp.GetResVtxNrm().ptr()) {
                        break;
                    }
                }

                if (j != shpNum) {
                    replacement.vtxNrmTable[i] =
                        reinterpret_cast<ResVtxNrmData*>(pBuffer + ofs);

                    ofs += align32(nrm.GetSize());
                    nrm.CopyTo(replacement.vtxNrmTable[i]);
                } else {
                    replacement.vtxNrmTable[i] = nrm.ptr();
                }
            }
        }

        if (replacement.vtxClrTable != NULL) {
            u32 vtxClrNum = mdl.GetResVtxClrNumEntries();
            u32 shpNum = mdl.GetResShpNumEntries();

            u32 ofs = vtxClrBufferOfs;

            for (u32 i = 0; i < vtxClrNum; i++) {
                u32 j;
                ResVtxClr clr = mdl.GetResVtxClr(i);

                for (j = 0; j < shpNum; j++) {
                    ResShp shp = mdl.GetResShp(j);

                    if (clr.ptr() == shp.GetResVtxClr(0).ptr() ||
                        clr.ptr() == shp.GetResVtxClr(1).ptr()) {
                        break;
                    }
                }

                if (j != shpNum) {
                    replacement.vtxClrTable[i] =
                        reinterpret_cast<ResVtxClrData*>(pBuffer + ofs);

                    ofs += align32(clr.GetSize());
                    clr.CopyTo(replacement.vtxClrTable[i]);
                } else {
                    replacement.vtxClrTable[i] = clr.ptr();
                }
            }
        }

        u32 replacementFlag = 0;
        if (bufferOption & BUFFER_RESTORE_VTX) {
            replacementFlag |= 1;
        }

        pScnMdl = new (pBuffer) ScnMdl(
            pAllocator, mdl,
            reinterpret_cast<math::MTX34*>(pBuffer + worldMtxArrayOfs),
            reinterpret_cast<u32*>(pBuffer + worldMtxAttribArrayOfs),
            reinterpret_cast<math::MTX34*>(pBuffer + viewPosMtxArrayOfs),
            viewNrmMtxArraySize != 0
                ? reinterpret_cast<math::MTX33*>(pBuffer + viewNrmMtxArrayOfs)
                : NULL,
            viewTexMtxArraySize != 0
                ? reinterpret_cast<math::MTX34*>(pBuffer + viewTexMtxArrayOfs)
                : NULL,
            numView, viewMtxNum, &replacement,
            reinterpret_cast<u32*>(pBuffer + matBufferDirtyFlagOfs),
            replacementFlag);

        pScnMdl->InitBuffer();
    }

    return pScnMdl;
}

// ---------------------------------------------------------------------------
// ScnMdl::InitBuffer
//
// Rebuilds the visibility buffer from the model's node visibility flags and
// copies every per-material replacement buffer back from the model resource,
// clearing the dirty flags.
// ---------------------------------------------------------------------------
void ScnMdl::InitBuffer() {
    ResMdl mdl = GetResMdl();

    u32 numMat = mdl.GetResMatNumEntries();
    u32 numNode = mdl.GetResNodeNumEntries();

    if (mReplacement.visArray != NULL) {
        u32 i = 0;
        if (numNode > 0) {
            for (; i < numNode; i++) {
                ResNode node = mdl.GetResNode(i);
                bool visible;
                if (node.IsValid()) {
                    visible =
                        (node.ref().flags & ResNodeData::FLAG_VISIBLE) != 0;
                } else {
                    visible = false;
                }
                if (visible) {
                    mReplacement.visArray[i] = 1;
                } else {
                    mReplacement.visArray[i] = 0;
                }
            }
        }
    }

    for (u32 i = 0; i < numMat; i++) {
        ResMat mat = mdl.GetResMat(i);
        mpMatBufferDirtyFlag[i] = 0;

        if (mReplacement.texObjDataArray != NULL) {
            mat.GetResTexObj().CopyTo(&mReplacement.texObjDataArray[i]);
        }
        if (mReplacement.tlutObjDataArray != NULL) {
            mat.GetResTlutObj().CopyTo(&mReplacement.tlutObjDataArray[i]);
        }
        if (mReplacement.texSrtDataArray != NULL) {
            mat.GetResTexSrt().CopyTo(&mReplacement.texSrtDataArray[i]);
        }
        if (mReplacement.chanDataArray != NULL) {
            mat.GetResMatChan().CopyTo(&mReplacement.chanDataArray[i]);
        }
        if (mReplacement.genModeDataArray != NULL) {
            mat.GetResGenMode().CopyTo(&mReplacement.genModeDataArray[i]);
        }
        if (mReplacement.matMiscDataArray != NULL) {
            mat.GetResMatMisc().CopyTo(&mReplacement.matMiscDataArray[i]);
        }
        if (mReplacement.pixDLArray != NULL) {
            mat.GetResMatPix().CopyTo(&mReplacement.pixDLArray[i]).DCStore(false);
        }
        if (mReplacement.tevColorDLArray != NULL) {
            mat.GetResMatTevColor()
                .CopyTo(&mReplacement.tevColorDLArray[i])
                .DCStore(false);
        }
        if (mReplacement.indMtxAndScaleDLArray != NULL) {
            mat.GetResMatIndMtxAndScale()
                .CopyTo(&mReplacement.indMtxAndScaleDLArray[i])
                .DCStore(false);
        }
        if (mReplacement.texCoordGenDLArray != NULL) {
            mat.GetResMatTexCoordGen()
                .CopyTo(&mReplacement.texCoordGenDLArray[i])
                .DCStore(false);
        }
        if (mReplacement.tevDataArray != NULL) {
            mat.GetResTev().CopyTo(&mReplacement.tevDataArray[i]).DCStore(false);
        }
    }
}


void ScnMdl::ScnMdl_G3DPROC_CALC_WORLD(u32 param, const math::MTX34* pParent) {
    ScnMdlSmpl_CalcPosture(param, pParent);

    if (IsVisBufferRefreshNeeded() && IsVisBufferDirty()) {
        CleanVisBuffer();
    }

    if (GetAnmObjVis() != NULL) {
        if (mReplacement.visArray != NULL) {
            ApplyVisAnmResult(mReplacement.visArray, GetResMdl(),
                              GetAnmObjVis());
            VisBufferDirty();
        } else {
            ApplyVisAnmResult(GetResMdl(), GetAnmObjVis());
        }
    }

    CheckCallback_CALC_WORLD(CALLBACK_TIMING_C, param,
                             const_cast<math::MTX34*>(pParent));
}

// ---------------------------------------------------------------------------
// ScnMdl::ScnMdl_G3DPROC_CALC_MAT
//
// Restores the dirty per-material replacement buffers, then re-applies the
// texture-pattern / texture-SRT / material-color animation results for this
// material and marks the affected buffers dirty again.
// ---------------------------------------------------------------------------
void ScnMdl::ScnMdl_G3DPROC_CALC_MAT(u32 param, void* pInfo) {
    CheckCallback_CALC_MAT(CALLBACK_TIMING_A, param, pInfo);

    ResMdl mdl = GetResMdl();
    u32 matNum = mdl.GetResMatNumEntries();

    for (u32 i = 0; i < matNum; i++) {
        ResMat mat = mdl.GetResMat(i);

        if (IsMatBufferDirty(i, BUFFER_RESTEXOBJ)) {
            CleanMatBuffer(i, BUFFER_RESTEXOBJ);
        }

        if (IsMatBufferDirty(i, BUFFER_RESTLUTOBJ)) {
            CleanMatBuffer(i, BUFFER_RESTLUTOBJ);
        }

        if (IsMatBufferDirty(i, BUFFER_RESMATINDMTXSCALE)) {
            CleanMatBuffer(i, BUFFER_RESMATINDMTXSCALE);
        }

        if (IsMatBufferDirty(i, BUFFER_RESTEXSRT)) {
            CleanMatBuffer(i, BUFFER_RESTEXSRT);
        }

        if (IsMatBufferDirty(i, BUFFER_RESCHAN)) {
            CleanMatBuffer(i, BUFFER_RESCHAN);
        }

        if (IsMatBufferDirty(i, BUFFER_RESTEVCOLOR)) {
            CleanMatBuffer(i, BUFFER_RESTEVCOLOR);
        }

        if (IsMatBufferDirty(i, BUFFER_RESGENMODE)) {
            CleanMatBuffer(i, BUFFER_RESGENMODE);
        }

        if (IsMatBufferDirty(i, BUFFER_RESMATMISC)) {
            CleanMatBuffer(i, BUFFER_RESMATMISC);
        }

        if (IsMatBufferDirty(i, BUFFER_RESMATPIX)) {
            CleanMatBuffer(i, BUFFER_RESMATPIX);
        }

        if (IsMatBufferDirty(i, BUFFER_RESMATTEXCOORDGEN)) {
            CleanMatBuffer(i, BUFFER_RESMATTEXCOORDGEN);
        }

        if (IsMatBufferDirty(i, BUFFER_RESTEV)) {
            CleanMatBuffer(i, BUFFER_RESTEV);
        }

        if (GetAnmObjTexPat() != NULL && GetAnmObjTexPat()->TestExistence(i)) {
            TexPatAnmResult resultBuf;

            const TexPatAnmResult* pResult =
                GetAnmObjTexPat()->GetResult(&resultBuf, i);

            ResTexObj texObj = mReplacement.texObjDataArray != NULL
                                   ? ResTexObj(&mReplacement.texObjDataArray[i])
                                   : mat.GetResTexObj();

            ResTlutObj tlutObj =
                mReplacement.tlutObjDataArray != NULL
                    ? ResTlutObj(&mReplacement.tlutObjDataArray[i])
                    : mat.GetResTlutObj();

            ApplyTexPatAnmResult(texObj, tlutObj, pResult);

            texObj.EndEdit();
            tlutObj.EndEdit();

            MatBufferDirty(i, BUFFER_RESTEXOBJ | BUFFER_RESTLUTOBJ);
        }

        if (GetAnmObjTexSrt() != NULL && GetAnmObjTexSrt()->TestExistence(i)) {
            TexSrtAnmResult resultBuf;

            const TexSrtAnmResult* pResult =
                GetAnmObjTexSrt()->GetResult(&resultBuf, i);

            ResTexSrt srt = mReplacement.texSrtDataArray != NULL
                                ? ResTexSrt(&mReplacement.texSrtDataArray[i])
                                : mat.GetResTexSrt();

            ResMatIndMtxAndScale ind =
                mReplacement.indMtxAndScaleDLArray != NULL
                    ? ResMatIndMtxAndScale(
                          &mReplacement.indMtxAndScaleDLArray[i])
                    : mat.GetResMatIndMtxAndScale();

            ApplyTexSrtAnmResult(srt, ind, pResult);

            ind.EndEdit();
            srt.EndEdit();

            MatBufferDirty(i, BUFFER_RESTEXSRT | BUFFER_RESMATINDMTXSCALE);
        }

        if (GetAnmObjMatClr() != NULL && GetAnmObjMatClr()->TestExistence(i)) {
            ClrAnmResult resultBuf;

            ResMatTevColor tevColor =
                mReplacement.tevColorDLArray != NULL
                    ? ResMatTevColor(&mReplacement.tevColorDLArray[i])
                    : mat.GetResMatTevColor();

            ResMatChan chan = mReplacement.chanDataArray != NULL
                                  ? ResMatChan(&mReplacement.chanDataArray[i])
                                  : mat.GetResMatChan();

            const ClrAnmResult* pResult =
                GetAnmObjMatClr()->GetResult(&resultBuf, i);

            ApplyClrAnmResult(chan, tevColor, pResult);

            chan.EndEdit();
            tevColor.EndEdit();

            MatBufferDirty(i, BUFFER_RESTEVCOLOR | BUFFER_RESCHAN);
        }
    }

    CheckCallback_CALC_MAT(CALLBACK_TIMING_C, param, pInfo);
}


void ScnMdl::ScnMdl_G3DPROC_DRAW_OPA(u32 param, void* pInfo) {
    CheckCallback_DRAW_OPA(CALLBACK_TIMING_A, param, pInfo);

    u32 drawMode = pInfo != NULL ? *static_cast<u32*>(pInfo) : GetDrawMode();

    DrawResMdlDirectly(GetResMdl(), GetViewPosMtxArray(), GetViewNrmMtxArray(),
                       GetViewTexMtxArray(), GetByteCodeDrawOpa(), NULL,
                       &mReplacement, drawMode);

    CheckCallback_DRAW_OPA(CALLBACK_TIMING_C, param, pInfo);
}

void ScnMdl::ScnMdl_G3DPROC_DRAW_XLU(u32 param, void* pInfo) {
    CheckCallback_DRAW_XLU(CALLBACK_TIMING_A, param, pInfo);

    u32 drawMode = pInfo != NULL ? *static_cast<u32*>(pInfo) : GetDrawMode();

    DrawResMdlDirectly(GetResMdl(), GetViewPosMtxArray(), GetViewNrmMtxArray(),
                       GetViewTexMtxArray(), NULL, GetByteCodeDrawXlu(),
                       &mReplacement, drawMode);

    CheckCallback_DRAW_XLU(CALLBACK_TIMING_C, param, pInfo);
}

void ScnMdl::ScnMdl_G3DPROC_CALC_VTX(u32 param, void* pInfo) {

    if (GetAnmObjShp() == NULL) {
        return;
    }

    CalcVtx(GetResMdl(), GetAnmObjShp(), mReplacement.vtxPosTable,
            mReplacement.vtxNrmTable, mReplacement.vtxClrTable);
}

void ScnMdl::G3dProc(u32 task, u32 param, void* pInfo) {
    if (IsG3dProcDisabled(task)) {
        return;
    }

    switch (task) {
    case G3DPROC_GATHER_SCNOBJ: {
        ScnMdlSmpl_G3DPROC_GATHER_SCNOBJ(param,
                                         static_cast<IScnObjGather*>(pInfo));
        break;
    }

    case G3DPROC_CALC_WORLD: {
        ScnMdl_G3DPROC_CALC_WORLD(param, static_cast<math::MTX34*>(pInfo));
        break;
    }

    case G3DPROC_CALC_MAT: {
        ScnMdl_G3DPROC_CALC_MAT(param, pInfo);
        break;
    }

    case G3DPROC_CALC_VIEW: {
        ScnMdlSmpl_G3DPROC_CALC_VIEW(param, static_cast<math::MTX34*>(pInfo));
        break;
    }

    case G3DPROC_DRAW_OPA: {
        ScnMdl_G3DPROC_DRAW_OPA(param, pInfo);
        break;
    }

    case G3DPROC_DRAW_XLU: {
        ScnMdl_G3DPROC_DRAW_XLU(param, pInfo);
        break;
    }

    case G3DPROC_UPDATEFRAME: {
        ScnMdlSmpl_G3DPROC_UPDATEFRAME(param, pInfo);

        if (mpAnmObjShp != NULL) {
            mpAnmObjShp->UpdateFrame();
        }
        break;
    }

    case G3DPROC_CHILD_DETACHED: {
        RemoveAnmObj(static_cast<AnmObj*>(pInfo));
        break;
    }

    case G3DPROC_CALC_VTX: {
        ScnMdl_G3DPROC_CALC_VTX(param, pInfo);
        break;
    }

    default: {
        DefG3dProcScnLeaf(task, param, pInfo);
        break;
    }
    }
}

void ScnMdl::CleanVisBuffer() {
    ResMdl mdl = GetResMdl();
    u32 nodeNum = mdl.GetResNodeNumEntries();

    if (mReplacement.visArray != NULL) {
        for (u32 i = 0; i < nodeNum; i++) {
            if (mdl.GetResNode(i).IsVisible()) {
                mReplacement.visArray[i] = true;
            } else {
                mReplacement.visArray[i] = false;
            }
        }
    }

    mFlagVisBuffer &= ~VISBUFFER_DIRTY;
}

} // namespace g3d
} // namespace nw4r
