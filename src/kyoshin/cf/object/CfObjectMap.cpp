// Auto-scaffolded catalog TU for kyoshin/cf/object/CfObjectMap
// Replace stubs with high-level C/C++ during decomp.

#include "kyoshin/cf/CfBdat.hpp"
#include "monolib/scn/CScn.hpp"
#include "kyoshin/code_800AA008_Tok.hpp"
#include "kyoshin/cf/object/CfObjectMap.hpp"
#include "kyoshin/cf/CfMapEffectManager.hpp"
#include "monolib/device/CDeviceVI.hpp"
#include "monolib/lod/CTaskLOD.hpp"
#include "monolib/math/CVec3.hpp"
#include "monolib/math/CVec4.hpp"
#include "kyoshin/cf/CfGameManagerData.hpp"  // H3 label-owner decl (gmScene; gmGameFlags)
#include "kyoshin/cf/CfGameManager.hpp"
#include "kyoshin/cf/IResInfo.hpp"  // real cf::IResInfo owner (getResourceBase/isInUse/cmpField4Eq)
#include "libs/monolib/src/scn/CScnEnvLgtCtrl.hpp"  // IScnEnvCtl map controller + CScnEnvLgtCtrlResList (CScn::mLgtCtrl)
#include "kyoshin/cf/CTaskCulling.hpp"
#include "libs/monolib/src/scn/CScnItemModel.hpp"
#include "libs/monolib/src/scn/CScnItemModelNw4r.hpp"
#include "monolib/scn/CScnItemCamera.hpp"  // Scn_HasCamItem result (mTransform.mLocalMat)

// (Local CResLookup deleted: uses real cf::IResInfo in kyoshin/cf/IResInfo.hpp.)

extern const float lbl_eu_80666A84;

// Fake table removed: retail slots at 0xC4/0xD0 are CfObject 29/32.
// Wrappers below now call the real CfObject virtuals directly.

// Slot 0x58: load the map named by the packed id at +0x70 through slot 0x18C;
// 1 when no id is bound.
#pragma scheduling off
int cf::CfObjectMap::CfObject_initialize(CfObjectImpl* impl) {
    void* ret = (void*)1;
    if (this->mTarget70) {
        ret = this->CfObjectModel_checkTargetNode((void*)this->mTarget70);
    }
    return (int)ret;
}
#pragma scheduling on

void cf::CfObjectMap::CfObject_releaseMoveTargets() {
    this->CfObjectModel_releaseModelSub();
    if (this->field_0xEC != 0) {
        Scn_ReleaseItem((CScnItem*)this->field_0xEC);
        this->field_0xEC = 0;
    }
    this->field_0x2F2C.resetPoolState();
    if (this->field_0xE0 != 0) {
        this->field_0xE0 = 0;
        CDeviceVI::waitForDrawDone();
        this->field_0xF0.resetMpfInstance();
        this->field_0x6C &= ~0x8000;
    }
    if (this->field_0x2F40 != 0) {
        CTaskLOD::resetActiveLOD(0);
        this->field_0x2F40 = 0;
    }
    IScnEnvCtl* resource = this->mEnvLgtCtrl;
    if (resource != 0) {
        gmScene->mLgtCtrl->scnLgtRemoveLgtItem(resource);
        this->mEnvLgtCtrl = nullptr;
    }
    cf::CTaskCulling::clearOccFrustums();
}

// Slot 0x158: show/hide the map model and its effect object.
void cf::CfObjectMap::setPointEnabled(int flag) {
    if (mSubObj98) {
        simSetFlag2OnTree((CScnItemModel*)mSubObj98, flag);
        if (field_0x6C & 0x8000) {
            if (flag) {
                field_0xF0.field_0x10 |= 4;
            } else {
                field_0xF0.field_0x10 &= ~4;
            }
        }
        if (mEnvLgtCtrl) {
            mEnvLgtCtrl->scnLgtSetFlag30(flag == 0);
        }
    }
}

// When the +0x6C bit-15 flag is set, refresh the region pairing through the
// shared scene-view globals and re-bind the +0xF0 sub-object's +0x9C offset.
void CfObjectMap_refreshRegion(void* mapObj) {
    cf::CfObjectMap* map = (cf::CfObjectMap*)mapObj;
    if (map->field_0x6C & 0x8000) {
        CScnItemCamera* camera = (CScnItemCamera*)gmScene->findViewCamera(gmCurrentView);
        map->field_0xF0.checkMpfFlags(&camera->mTransform.mLocalMat);
    }
}

void cf::CfObjectMap::CfObject_UnkVirtualFunc3() {
    field_0x8E = 0;
}

void noopMapStub() {}

int cf::CfObjectMap::resolveResource(u32 a, u32 b) {
    this->CfObjectModel_releaseModelSub();
    if (this->field_0xEC != 0) {
        Scn_ReleaseItem((CScnItem*)this->field_0xEC);
        this->field_0xEC = 0;
    }
    void* handle = CfRes_tryResolveLink(a, b, 3);
    if (handle != 0) {
        this->field_0x2F38 = Tok_Pack08(a, b);
        this->mFlags68 &= 0x40000000;
        this->field_0x8E = 1;
        this->mTarget70 = (u32)handle;
    }
    u32 packed = this->field_0x2F38;
    if (packed != 0) {
        ml::FixStr<64> buf;
        int field1 = (packed >> 20) & 0x7F;
        int field2 = (packed >> 10) & 0x3FF;
        Tok_FormatStr(buf, packed, 1, 0);
        buf += ".lod";
        int size = CDeviceFile::getFileSize(buf.c_str(), 1);
        if (size > 0) {
            u32 rounded = (size + 0x7FF) & ~0x7FF;
            ResInfoEntry* res = CfRes_getInstPtr134();
            if (res->field_0x2C->cmpField4Eq((ResInfoEntry*)res, Tok_Pack08(field1, field2)) != 0 && KyoshinHeap_GetField18() != 0) {
                this->field_0xE4 = KyoshinHeap_GetField18();
                this->field_0x2F40 = 1;
            } else {
                res->field_0x2C->cancelPendingRead(res);
                res->field_0x04 = 0;
                res->data = 0;
                res->field_0x28 = 0;
                res->field_0x00 = 0;
                res->field_0x24 = 0;
                res->field_0x20 = 0;
                this->field_0xE4 = KyoshinHeap_AllocFld18(rounded);
                if (CfRes_tryResolveSlot130((u32)this->field_0xE4, field1, field2, 4) != 0) {
                    this->field_0x2F40 = 1;
                }
            }
        }
    }
    return handle != 0;
}

// Slot 0x18C: load the map for a packed id (bits 20..26 / 10..19).
void* cf::CfObjectMap::CfObjectModel_checkTargetNode(void* packedId) {
    u32 v = (u32)packedId;
    return (void*)resolveResource((v >> 20) & 0x7F, (v >> 10) & 0x3FF);
}

void cf::CfObjectMap::updateEvents() {
    ResInfoEntry* resA = CfRes_getInstPtrBC();
    ResInfoEntry* resB = CfRes_getInstPtr80();
    ResInfoEntry* resC = CfRes_getInstPtrF8();
    u32 packed = this->field_0x2F38;
    u32 field1 = (packed >> 20) & 0x7F;
    u32 field2 = (packed >> 10) & 0x3FF;

    if ((resB->field_0x00 & 0x10) != 0) {
        // Per-frame map event processing (model-space delegate list).
        if (resA->field_0x2C->isInUse(resA) != 0) {
            void* iter = resA->field_0x2C->getResourceBase((ResInfoEntry*)resA, 0);
            u32 count = CfRes_getNameRecCount();
            for (s32 i = 0; i < (s32)count; i++) {
                u32 type;
                u32 out10;
                u32 outC;
                void* delegate = CfRes_extType(iter, (s16)i, &type, &out10, &outC);
                void* obj = 0;
                u32 flag = 0;
                if (type == 1) {
                    KyoshinHeap_AllocFld10(outC);
                    obj = resB->field_0x2C->getResourceBase((ResInfoEntry*)resB, 0);
                } else if (type == 2) {
                    obj = KyoshinHeap_AllocFld14(outC);
                    this->field_0xE0 = obj;
                } else if (type == 3) {
                    obj = resC->field_0x2C->getLazyField20(resC);
                    this->field_0xDC = obj;
                } else if (type == 4) {
                    obj = KyoshinHeap_GetField1C();
                    this->field_0xE8 = obj;
                } else if (type == 6) {
                    obj = KyoshinHeap_AllocFld34(outC);
                    CfRes_tryUpdateSlot16C((void*)outC);
                } else if (type == 5) {
                    obj = cf::CTaskCulling::getOccBuffer();
                } else if (type == 7) {
                    obj = KyoshinHeap_GetField40();
                    flag = 1;
                }
                if (obj != 0) {
                    CfRes_delegateOp2(obj, delegate, (void*)out10);
                    if (flag != 0) {
                        CBdat::setBdatEntry(1, obj);
                    }
                }
            }
            resB->field_0x00 &= ~0x10;
            if (this->field_0xDC == 0) {
                CfRes_tryResolveSlotF4(field1, field2, 3);
            }
        }
        goto done;
    }

    // Map re-entry / setup path.
    if (resB->field_0x2C->isInUse(resB) == 0) {
        goto done;
    }
    if (this->field_0xDC == 0 && resC->field_0x2C->isInUse(resC) == 0) {
        goto done;
    }
    int loadedFlag;
    if (this->field_0x2F40 != 0) {
        ResInfoEntry* res = CfRes_getInstPtr134();
        loadedFlag = res->field_0x2C->isInUse(res);
    } else {
        loadedFlag = 1;
    }
    if (loadedFlag == 0) {
        goto done;
    }
    {
        char buf[0x40];
        u32 len = 0;
        this->field_0x8E += 1;
        buf[0] = 0;
        Tok_FormatStr(reinterpret_cast<ml::FixStr<64>&>(buf), resB->field_0x04, 1, 0);
        this->field_0x90 = (u8*)resB->field_0x2C->getLazyField10(resB);
        this->field_0xDC = resC->field_0x2C->getLazyField20(resC);
        void* sub = scnImN4BuildByIdx(gmScene, (nw4r::g3d::ResFileData*)this->field_0x90, 5, 1, 0, 0x30);
        this->installSub((CScnItemModelNw4r*)sub);
        this->field_0x2F2C.clearPoolData();
        if (this->field_0xDC != 0) {
            this->field_0xEC = gmScene->createItemId(this->field_0xDC, buf);
            this->field_0x2F2C.initNodePool(mtl::MemManager::getHandleMEM1(), 0xB0000, 0x32);
            this->field_0x2F2C.initFromConfig((u8*)this->field_0xDC);
        }
        if (this->field_0xE0 != 0) {
            if (this->field_0xF0.initMpfSystem((UnkDesc8047BB54*)this->field_0xE0,
                                               gmScene, gmCurrentView) != 0) {
                this->field_0x6C |= 0x8000;
            }
        }
        if (this->field_0xE4 != 0) {
            CTaskLOD::acquireLODResource(this->field_0xE4, 0);
            CTaskLOD::bindTaskToLOD(this->mSubObj98);
            CTaskLOD::notifyLODTick(0.0f);
        }
        if (this->field_0xE8 != 0) {
            IScnEnvCtl* fx = gmScene->mLgtCtrl->scnLgtCreateEnvController(this->field_0xE8, 7);
            this->mEnvLgtCtrl = fx;
            if (fx != 0) {
                fx->scnLgtSetSlotBits(1, 1);

                ml::CVec3 dir1(0.0f, 1.0f, 1.0f);
                f32 len1 = dir1.y * dir1.y + dir1.x * dir1.x + dir1.z * dir1.z;
                if (dir1.x == len1) {
                    dir1 = ml::CVec3::zero;
                } else {
                    PSVECNormalize(dir1, dir1);
                }
                ml::CVec3 scale1(0.5f, 0.5f, 0.5f);
                fx->scnLgtWriteSlotVecs(1, 0, reinterpret_cast<const CScnEnvLgtCtrlLgtVec3*>(&dir1),
                                        reinterpret_cast<const CScnEnvLgtCtrlLgtVec3*>(&scale1));

                ml::CVec3 dir2(0.0f, 1.0f, -1.0f);
                f32 len2 = dir2.y * dir2.y + dir2.x * dir2.x + dir2.z * dir2.z;
                if (dir2.x == len2) {
                    dir2 = ml::CVec3::zero;
                } else {
                    PSVECNormalize(dir2, dir2);
                }
                ml::CVec3 scale2(0.5f, 0.5f, 0.5f);
                fx->scnLgtWriteSlotVecs(1, 1, reinterpret_cast<const CScnEnvLgtCtrlLgtVec3*>(&dir2),
                                        reinterpret_cast<const CScnEnvLgtCtrlLgtVec3*>(&scale2));

                u32 bdat = getBdatStringColumnValue(::cf::CfBdat::spFldMapListFileData, "mapATR", gCurFldMapRow);
                if ((bdat & 1) == 0) {
                    fx->scnLgtSetSlotBits(1, 0);
                    ml::CVec3 dir3(0.15f, 0.15f, 0.15f);
                    fx->scnLgtWriteSlotScale(0, 0, reinterpret_cast<const CScnEnvLgtCtrlLgtVec3*>(&dir3), 46.0f);
                    fx->scnLgtSetSlotCurve(0, 0, 0x12, 0x1E, 5, 0x1E, 0x1E);
                }
                this->field_0x2F41 = 0;
            }
        }
    }
    this->field_0x2F44 = 10;
    cf::CTaskCulling::reloadOccFrustums();
    if (gmScene->getFrameDelta() > 0.05f) {
        gmScene->setTimeScale(1.0f);
    }
    CfSoundMan_ClearFxEffect(0, 0);
    CfSoundMan_ClearFxEffect(1, 0);
done:
    ;
}

void cf::CfObjectMap::updateFrame() {
    float scale = gmScene->getFrameDelta();
    float value = this->field_0x2F48 * scale;
    if (gmGameFlags & 0x04000000) {
        value = 0.0f;
    }
    if (&this->field_0xF0 != 0) {
        this->field_0xF0.setMpfFloatParam(value);
    }
    CTaskLOD::updateLODFrame(value);
    u32 v = getReloadParam2();
    if (getUnk80664658()->mFlags & 0x80) {
        v = getUnk80664658()->field_0x210 & 0xFFFF;
    }
    value = 60.0f;
    this->field_0x2F44--;
    if ((s32)this->field_0x2F44 < 0) {
        this->field_0x2F44 = 0;
    } else {
        value = 0.0f;
    }
    // v passed uncast so MWCC emits a separate clrlwi per u16 site: the
    // updateLODRange u16 parameter and the (u16) narrowing into the int
    // scnLgtPushLgtValue flag (its body keeps flag live and subtracts per call).
    CTaskLOD::updateLODRange(v, value);
    gmScene->mLgtCtrl->scnLgtPushLgtValue((u16)v, value);
    if (gmPauseFlags & 0x01000000) {
        v = 2;
    } else {
        v = getReloadParam1() & 0xFFFF;
    }
    CTaskLOD::syncLODTask(v);
    if (&this->field_0xF0 != 0) {
        this->field_0xF0.forwardMpfCallA(v);
    }
    IScnEnvCtl* fx = this->mEnvLgtCtrl;
    if (fx != 0) {
        if (gmGameFlags & 0x02000000) {
            if (this->field_0x2F41 == 0) {
                ml::CVec3 vec(0.085f, 0.111f, 0.19f);
                fx->scnLgtWriteSlotScale(0, 0, reinterpret_cast<const CScnEnvLgtCtrlLgtVec3*>(&vec), 10000.0f);
                this->field_0x2F41 = !this->field_0x2F41;
            }
        } else if (this->field_0x2F41 != 0) {
            ml::CVec3 vec(0.15f, 0.15f, 0.15f);
            fx->scnLgtWriteSlotScale(0, 0, reinterpret_cast<const CScnEnvLgtCtrlLgtVec3*>(&vec), 46.0f);
            this->field_0x2F41 = !this->field_0x2F41;
        }
    }
}

// PTMF dispatch: field_0x8E (u16 index) selects a CfObjectMap method from
// the 3-entry point-to-member-function table lbl_eu_80529100 (0x28 bytes).
// MWCC lowers (this->*table[idx])() to mulli/lis/addi + `bl __ptmf_scall`.
// The table is declared at file scope with C linkage: a block-scope extern
// inside the member function lands in ns cf and mangles to
// lbl_eu_80529100__2cf, drifting from retail's plain name.
typedef void (cf::CfObjectMap::*CfObjectMapDispatchPMF)();
extern "C" { extern CfObjectMapDispatchPMF lbl_eu_80529100[3]; }
void cf::CfObjectMap::CfObject_UnkVirtualFunc4() {
    u16 idx = this->field_0x8E;
    if (idx < 3) {
        (this->*lbl_eu_80529100[idx])();
    }
}

void cf::CfObjectMap::CfObject_pushRefreshValue(float f) {
    void* unk = this->mSubObj98;
    this->field_0x2F48 = f;
    if (unk != 0) {
        simSetLeafDist7B0((CScnItemModel*)unk, f);
    }
}

// Slot 0x190: forward the red-mono flag to the sub model, then mirror it
// into the map effect flag, the LOD filter and the map-effect slots.
void cf::CfObjectMap::CfObjectModel_setMono(u32 enable) {
    if (mSubObj98 != 0) {
        mSubObj98->vfuncB4(enable);
    }
    UnkClass_8047BB54* sub = &field_0xF0;
    if (sub != 0) {
        if (enable != 0) {
            sub->field_0x10 |= 8;
        } else {
            sub->field_0x10 &= ~8;
        }
    }
    CTaskLOD::setLODFilterFlag(enable);
    if (cf::CfGameManager::getMapEffectManager() != 0) {
        cf::CfGameManager::getMapEffectManager()->setSlotFlag(enable);
    }
}

// Weak copies of CfObjectModel inline-virtual bodies (retail places them in
// this TU's .text).
void cf::CfObjectModel::CfObjectModel_setModelVisible(int arg) {
    if (arg != 0)
        mFlags68 |= 0x200000;
    else
        mFlags68 &= ~0x200000;
}

u32 cf::CfObjectModel::CfObjectModel_getAnimFlags() { return 0; }

void* cf::CfObjectModel::CfObjectModel_getAnimState() { return 0; }



void cf::CfObjectMap::CfObject_UnkVirtualFunc7(const ml::CVec3* vec) {}

cf::CfObjectMap::~CfObjectMap() {
    CfObject_releaseMoveTargets();
}

void cf::CfObjectModel::CfObject_applyMoveYaw(float value) {
    // Retail forwarder at 0xD4 -> slot 0xD0 (virtual CfObject_syncMoveHead).
    this->CfObject_syncMoveHead(value);
}

void cf::CfObjectModel::CfObject_setMoveYaw(float value) {
    // Retail forwarder at 0xC8 -> slot 0xC4 (virtual CfObject_setMoveHeadAngle).
    this->CfObject_setMoveHeadAngle(value);
}
