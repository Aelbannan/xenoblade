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
#include "kyoshin/cf/IResInfo.hpp"  // real cf::IResInfo owner (getResourceBase/isInUse/cmpField4Eq)
#include "libs/monolib/src/scn/CScnEnvLgtCtrl.hpp"  // real CScnEnvLgtCtrlListItem owner (v25/v31/v32/v33/v35)
#include "kyoshin/cf/CTaskCulling.hpp"
#include "libs/monolib/src/scn/CScnItemModel.hpp"
#include "monolib/scn/CScnItemCamera.hpp"  // Scn_HasCamItem result (mTransform.mLocalMat)

// (Local CResLookup deleted: uses real cf::IResInfo in kyoshin/cf/IResInfo.hpp.)
// (Local CScnEnvLgtCtrlListItem deleted: uses real owner in
// libs/monolib/src/scn/CScnEnvLgtCtrl.hpp.)

extern const float lbl_eu_80666A84;

// Retail data + dtor imports for the D1 (the header declares the virtual
// dtor; the symbol is provided by the freestanding definition below).
extern const void* lbl_eu_80529128[];  // CfObjectMap vtable (defined at the end of this TU)
extern "C" void __dt__8047BDA8(void* self);
extern "C" void __dt__Q22cf13CfObjectModelFv(void* self, int flag);

// Fake table removed: retail slots at 0xC4/0xD0 are CfObject 29/32.
// Wrappers below now call the real CfObject virtuals directly.

// Calls vtable slot 0x18C (CfObjectModel_checkTargetNode) when the pointer at
// +0x70 is set; returns the call's result, or 1 when the pointer is NULL.
// The slot takes a void* arg (CfObjectMove.hpp vtable decl): passing
// this->mTarget70 keeps r4 live as the call argument, so MWCC keeps the ret
// default in r0 -- retail's exact allocation (FULL_MATCH).
#pragma scheduling off
void* cf::CfObjectMap::checkTarget() {
    void* ret = (void*)1;
    if (this->mTarget70) {
        ret = this->CfObjectModel_checkTargetNode((void*)this->mTarget70);
    }
    return ret;
}
#pragma scheduling on

void cf::CfObjectMap::cleanupMap() {
    this->CfObjectModel_releaseModelSub();
    if (this->field_0xEC != 0) {
        Scn_IsAnimActiveOrNull((CScnItemModel*)this->field_0xEC);
        this->field_0xEC = 0;
    }
    resetPoolState__17UnkClass_8047CD0CFv(&this->field_0x2F2C);
    if (this->field_0xE0 != 0) {
        this->field_0xE0 = 0;
        CDeviceVI::waitForDrawDone();
        resetMpfInstance__17UnkClass_8047BB54Fv(&this->field_0xF0);
        this->field_0x6C &= ~0x8000;
    }
    if (this->field_0x2F40 != 0) {
        CTaskLOD::resetActiveLOD(0);
        this->field_0x2F40 = 0;
    }
    CScnEnvLgtCtrlListItem* resource = this->field_0x2F3C;
    if (resource != 0) {
        scnLgtRemoveLgtItem(gmScene->mLgtCtrl, resource);
        this->field_0x2F3C = nullptr;
    }
    cf::CTaskCulling::clearOccFrustums();
}

// Retail symbol is fake-Fv (MWCC_CASES §fake-Fv): the splitter mangled
// no-args but the body reads r4 as a genuine input (used 3x: simSetFlag2OnTree
// flag, the field_100 |=4 / &=~2 select, and the vfn6C boolean). Defined as
// extern "C" with the explicit Fv-mangled name so the symbol matches retail.
extern "C" void setMapVisibility__Q22cf11CfObjectMapFv(cf::CfObjectMap* self, u32 arg) {
    struct V {
        u8 _00[0x6C];
        u32 field_6C;      // 0x6C
        u8 _70[0x98 - 0x70];
        void* mSub98;      // 0x98
        u8 _9C[0x100 - 0x9C];
        u32 field_100;     // 0x100
    };
    V* v = reinterpret_cast<V*>(self);
    if (v->mSub98) {
        simSetFlag2OnTree((CScnItemModel*)v->mSub98, arg);
        if (v->field_6C & 0x8000) {
            if (arg) {
                v->field_100 |= 4;
            } else {
                v->field_100 = DECOMP_PPC_RLWINM(v->field_100, 0, 30, 28);
            }
        }
        if (self->field_0x2F3C) {
            self->field_0x2F3C->v25(arg == 0);
        }
    }
}

extern "C" void* checkMpfFlags__17UnkClass_8047BB54Fv(void*, void*);
extern "C" void* Scn_HasCamItem(void*, void*);
// When the +0x6C bit-15 flag is set, refresh the region pairing through the
// shared scene-view globals and re-bind the +0xF0 sub-object's +0x9C offset.
void CfObjectMap_refreshRegion(void* mapObj) {
    cf::CfObjectMap* map = (cf::CfObjectMap*)mapObj;
    if (map->field_0x6C & 0x8000) {
        CScnItemCamera* camera = (CScnItemCamera*)Scn_HasCamItem(gmScene, gmCurrentView);
        checkMpfFlags__17UnkClass_8047BB54Fv(&map->field_0xF0, &camera->mTransform.mLocalMat);
    }
}

void cf::CfObjectMap::clearStatus() {
    field_0x8E = 0;
}

void noopMapStub() {}

int CfObjectMap_resolveResource(cf::CfObjectMap* self, u32 a, u32 b) {
    self->CfObjectModel_releaseModelSub();
    if (self->field_0xEC != 0) {
        Scn_IsAnimActiveOrNull((CScnItemModel*)self->field_0xEC);
        self->field_0xEC = 0;
    }
    void* handle = CfRes_tryResolveLink(a, b, 3);
    if (handle != 0) {
        self->field_0x2F38 = Tok_Pack08(a, b);
        self->mFlags68 &= 0x40000000;
        self->field_0x8E = 1;
        self->mTarget70 = (u32)handle;
    }
    u32 packed = self->field_0x2F38;
    if (packed != 0) {
        char buf[0x40];
        u32 len = 0;
        buf[0] = 0;
        int field1 = (packed >> 20) & 0x7F;
        int field2 = (packed >> 10) & 0x3FF;
        Tok_FormatStr(reinterpret_cast<ml::FixStr<64>&>(buf), packed, 1, 0);
        len += strlen(".lod");
        strcat(buf, ".lod");
        int size = CDeviceFile::getFileSize(buf, 1);
        if (size > 0) {
            u32 rounded = (size + 0x7FF) & ~0x7FF;
            UnkRes866A0* res = CfRes_getInstPtr134();
            if (res->field_0x2C->cmpField4Eq((ResInfoEntry*)res, Tok_Pack08(a, b)) != 0 && KyoshinHeap_GetField18() != 0) {
                self->field_0xE4 = KyoshinHeap_GetField18();
                self->field_0x2F40 = 1;
            } else {
                CfRes_cancelPendingRead((CfResCleanupEntry*)res->field_0x2C, (CfResCleanupEntry*)res);
                res->field_0x4 = 0;
                res->field_0x8 = 0;
                res->field_0x28 = 0;
                res->field_0x0 = 0;
                res->field_0x24 = 0;
                res->field_0x20 = 0;
                self->field_0xE4 = KyoshinHeap_AllocFld18(rounded);
                if (CfRes_tryResolveSlot130((u32)self->field_0xE4, field1, field2, 4) != 0) {
                    self->field_0x2F40 = 1;
                }
            }
        }
    }
    return handle != 0;
}

// Retail symbol name is setMapId__Q22cf11CfObjectMapFv (vtable slot); the
// body consumes r4, so keep the retail name via extern "C" (see func_800BA650).
extern "C" void setMapId__Q22cf11CfObjectMapFv(cf::CfObjectMap* self,
                                                    unsigned long v) {
    CfObjectMap_resolveResource(self, (v >> 20) & 0x7F, (v >> 10) & 0x3FF);
}

void CfObjectMap_updateEvents(cf::CfObjectMap* self) {
    UnkRes866A0* resA = CfRes_getInstPtrBC();
    UnkRes866A0* resB = CfRes_getInstPtr80();
    UnkRes866A0* resC = CfRes_getInstPtrF8();
    u32 packed = self->field_0x2F38;
    u32 field1 = (packed >> 20) & 0x7F;
    u32 field2 = (packed >> 10) & 0x3FF;

    if ((resB->field_0x0 & 0x10) != 0) {
        // Per-frame map event processing (model-space delegate list).
        if (resA->field_0x2C->isInUse((ResInfoEntry*)resA) != 0) {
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
                    self->field_0xE0 = obj;
                } else if (type == 3) {
                    obj = CfRes_getLazyField20(resC->field_0x2C, resC);
                    self->field_0xDC = obj;
                } else if (type == 4) {
                    obj = KyoshinHeap_GetField1C();
                    self->field_0xE8 = obj;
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
            resB->field_0x0 &= ~0x10;
            if (self->field_0xDC == 0) {
                CfRes_tryResolveSlotF4(field1, field2, 3);
            }
        }
        goto done;
    }

    // Map re-entry / setup path.
    if (resB->field_0x2C->isInUse((ResInfoEntry*)resB) == 0) {
        goto done;
    }
    if (self->field_0xDC == 0 && resC->field_0x2C->isInUse((ResInfoEntry*)resC) == 0) {
        goto done;
    }
    int loadedFlag;
    if (self->field_0x2F40 != 0) {
        UnkRes866A0* res = CfRes_getInstPtr134();
        loadedFlag = res->field_0x2C->isInUse((ResInfoEntry*)res);
    } else {
        loadedFlag = 1;
    }
    if (loadedFlag == 0) {
        goto done;
    }
    {
        char buf[0x40];
        u32 len = 0;
        self->field_0x8E += 1;
        buf[0] = 0;
        Tok_FormatStr(reinterpret_cast<ml::FixStr<64>&>(buf), resB->field_0x4, 1, 0);
        self->field_0x90 = (u8*)CfRes_getLazyField10(resB->field_0x2C, resB);
        self->field_0xDC = CfRes_getLazyField20(resC->field_0x2C, resC);
        void* sub = scnImN4BuildByIdx(gmScene, self->field_0x90, 5, 1, 0, 0x30);
        CfModel_InstallSub(self, (cf::CfObjectModelSub98*)sub);
        clearPoolData__17UnkClass_8047CD0CFv(&self->field_0x2F2C);
        if (self->field_0xDC != 0) {
            self->field_0xEC = Scn_InitGlobalB(gmScene, self->field_0xDC, buf);
            initNodePool__17UnkClass_8047CD0CFv(&self->field_0x2F2C,
                                                 (void*)mtl::MemManager::getHandleMEM1(), 0xB0000, 0x32);
            initFromConfig__17UnkClass_8047CD0CFv(&self->field_0x2F2C, self->field_0xDC);
        }
        if (self->field_0xE0 != 0) {
            if (initMpfSystem__17UnkClass_8047BB54Fv(&self->field_0xF0, self->field_0xE0,
                                                     gmScene, gmCurrentView) != 0) {
                self->field_0x6C |= 0x8000;
            }
        }
        if (self->field_0xE4 != 0) {
            CTaskLOD::acquireLODResource(self->field_0xE4, 0);
            CTaskLOD::bindTaskToLOD(self->mSubObj98);
            CTaskLOD::notifyLODTick(0.0f);
        }
        if (self->field_0xE8 != 0) {
            CScnEnvLgtCtrlListItem* fx = static_cast<CScnEnvLgtCtrlListItem*>(
                scnLgtCreateEnvController(gmScene->mLgtCtrl,
                              self->field_0xE8, 7));
            self->field_0x2F3C = fx;
            if (fx != 0) {
                fx->v31(1, 1);

                ml::CVec3 dir1(0.0f, 1.0f, 1.0f);
                f32 len1 = dir1.y * dir1.y + dir1.x * dir1.x + dir1.z * dir1.z;
                if (dir1.x == len1) {
                    dir1 = ml::CVec3::zero;
                } else {
                    PSVECNormalize(dir1, dir1);
                }
                ml::CVec3 scale1(0.5f, 0.5f, 0.5f);
                fx->v32(1, 0, &dir1, &scale1);

                ml::CVec3 dir2(0.0f, 1.0f, -1.0f);
                f32 len2 = dir2.y * dir2.y + dir2.x * dir2.x + dir2.z * dir2.z;
                if (dir2.x == len2) {
                    dir2 = ml::CVec3::zero;
                } else {
                    PSVECNormalize(dir2, dir2);
                }
                ml::CVec3 scale2(0.5f, 0.5f, 0.5f);
                fx->v32(1, 1, &dir2, &scale2);

                u32 bdat = getBdatStringColumnValue(::cf::CfBdat::spFldMapListFileData, "mapATR", gCurFldMapRow);
                if ((bdat & 1) == 0) {
                    fx->v31(1, 0);
                    ml::CVec3 dir3(0.15f, 46.0f, 0.15f);
                    fx->v33(0, 0, &dir3);
                    fx->v35(0, 0, 0x12, 0x1E, 5, 0x1E, 0x1E);
                }
                self->field_0x2F41 = 0;
            }
        }
    }
    self->field_0x2F44 = 10;
    cf::CTaskCulling::reloadOccFrustums();
    if (Scn_GetFrameDelta(gmScene) > 0.05f) {
        Scn_SetTimeScale(gmScene, 1.0f);
    }
    CfSoundMan_ClearFxEffect(0, 0);
    CfSoundMan_ClearFxEffect(1, 0);
done:
    ;
}

void CfObjectMap_updateFrame(cf::CfObjectMap* self) {
    float scale = Scn_GetFrameDelta(gmScene);
    float value = self->field_0x2F48 * scale;
    if (gmGameFlags & 0x04000000) {
        value = 0.0f;
    }
    if (&self->field_0xF0 != 0) {
        self->field_0xF0.setMpfFloatParam(value);
    }
    CTaskLOD::updateLODFrame(value);
    u32 v = getReloadParam2();
    if (getUnk80664658()->mFlags & 0x80) {
        v = getUnk80664658()->field_0x210 & 0xFFFF;
    }
    value = 60.0f;
    self->field_0x2F44--;
    if ((s32)self->field_0x2F44 < 0) {
        self->field_0x2F44 = 0;
    } else {
        value = 0.0f;
    }
    // v passed uncast so MWCC emits a separate clrlwi per u16 parameter site
    CTaskLOD::updateLODRange(v, value);
    scnLgtPushLgtValue(gmScene->mLgtCtrl, v, value);
    if (gmPauseFlags & 0x01000000) {
        v = 2;
    } else {
        v = getReloadParam1() & 0xFFFF;
    }
    syncLODTask__8CTaskLODFv(v);
    if (&self->field_0xF0 != 0) {
        self->field_0xF0.forwardMpfCallA(v);
    }
    CScnEnvLgtCtrlListItem* fx = self->field_0x2F3C;
    if (fx != 0) {
        if (gmGameFlags & 0x02000000) {
            if (self->field_0x2F41 == 0) {
                ml::CVec4 vec(0.085f, 0.111f, 0.19f, 10000.0f);
                fx->v33(0, 0, &vec);
                self->field_0x2F41 = !self->field_0x2F41;
            }
        } else if (self->field_0x2F41 != 0) {
            ml::CVec3 vec(0.15f, 46.0f, 0.15f);
            fx->v33(0, 0, &vec);
            self->field_0x2F41 = !self->field_0x2F41;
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
void cf::CfObjectMap::dispatchMapState() {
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

extern "C" void setMapEffectFlag__Q22cf11CfObjectMapFv(cf::CfObjectMap* self, void* task) {
    cf::CfObject* model = reinterpret_cast<cf::CfObject*>(self->mSubObj98);
    if (model != 0) {
        model->CfObject_snapMoveTarget(
            &model->mPos, lbl_eu_80666A84);
    }
    UnkClass_8047BB54* sub = &self->field_0xF0;
    if (sub != 0) {
        if (task != 0) {
            sub->field_0x10 |= 8;
        } else {
            sub->field_0x10 &= ~8;
        }
    }
    CTaskLOD::setLODFilterFlag(task);
    if (getMapEffectManager__Q22cf13CfGameManagerFv() != 0) {
        getMapEffectManager__Q22cf13CfGameManagerFv()->setSlotFlag((int)task);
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



void cf::CfObjectMap::nopMap() {}

// Retail D1 dtor for CfObjectMap: vtable reset (lbl_eu_80529128) then the
// CfObject_UnkVirtualFunc6 virtual at vtable+0x68 called via the constant
// (retail lwz r12,104(r12) on the just-written vtable), the embedded
// UnkClass_8047BB54 sub-object at +0xF0, the CfObjectModel base with
// NON-deleting flag 0, then delete-on-flag; returns this.
extern "C" void* __dt__Q22cf11CfObjectMapFv(void* self, int flag) {
    cf::CfObjectMap* this_ = reinterpret_cast<cf::CfObjectMap*>(self);
    if (this_ != 0) {
        u32 vt = (u32)lbl_eu_80529128;
        *(u32*)this_ = vt;
        this_->CfObject_releaseMoveTargets();
        void* sub = &this_->field_0xF0;
        if (sub != 0) {
            __dt__8047BDA8(sub);
        }
        __dt__Q22cf13CfObjectModelFv(this_, 0);
        if (flag > 0) {
            ::operator delete(this_);
        }
    }
    return self;
}

void cf::CfObjectModel::CfObject_applyMoveYaw(float value) {
    // Retail forwarder at 0xD4 -> slot 0xD0 (virtual CfObject_syncMoveHead).
    this->CfObject_syncMoveHead(value);
}

void cf::CfObjectModel::CfObject_setMoveYaw(float value) {
    // Retail forwarder at 0xC8 -> slot 0xC4 (virtual CfObject_setMoveHeadAngle).
    this->CfObject_setMoveHeadAngle(value);
}

// --- CfObjectMap .data (retail split 0x80529100-0x80529318) ---
// Hand-built CfObjectMap vtable (0x1C8) + RTTI base list (0x28). CfObjectMap
// is not yet a compiler-emitted polymorphic class, so its table stays
// typified; slots carrying relocs emit zero bytes + ADDR32 relocs.
extern "C" {
void CfObjectModel_releaseModelList__Q22cf13CfObjectModelFv();
void CfObject_syncMoveHead__Q22cf13CfObjectModelFf();
void CfObject_setRotVec__Q22cf13CfObjectModelFPCQ22ml5CVec3();
void CfObject_snapMoveTarget__Q22cf8CfObjectFPCQ22ml5CVec3f();
void CfObject_setImpl__Q22cf13CfObjectModelFPQ22cf12CfObjectImpl();
void setStateBitMask__Q22cf12CObjectStateFUl();
void checkStateFlags__Q22cf12CObjectStateFi();
void setStateBitFlag__Q22cf12CObjectStateFUl();
void clearStateWord4__Q22cf12CObjectStateFv();
void applyStateFlags__Q22cf12CObjectStateFi();
void clearStateWord8__Q22cf12CObjectStateFv();
void clearStateFlags8__Q22cf12CObjectStateFi();
void checkStateFlags8__Q22cf12CObjectStateFi();
void checkStateFlagsC__Q22cf12CObjectStateFi();
void setStateBitMask0__Q22cf12CObjectStateFii();
void getStateData__Q22cf12CObjectStateFv();
void setStateBitMask2__Q22cf12CObjectStateFv();
void setStateBitMask3__Q22cf12CObjectStateFv();
void CObjectParam_setObjectName__Q22cf12CObjectParamFPCc();
void* CObjectParam_getParamPtr__Q22cf13CfObjectModelFv(cf::CfObjectModel*);
void CObjectParam_hasObjectName__Q22cf12CObjectParamFv();
void CObjectParam_UnkVirtualFunc4__Q22cf12CObjectParamFv();
void CObjectParam_getSelfObjectId__Q22cf12CObjectParamFv();
void CObjectParam_signalActionEnd__Q22cf12CObjectParamFi();
void checkTarget__Q22cf11CfObjectMapFv();
void clearStatus__Q22cf11CfObjectMapFv();
void dispatchMapState__Q22cf11CfObjectMapFv();
void cleanupMap__Q22cf11CfObjectMapFv();
void nopMap__Q22cf11CfObjectMapFv();
void isObjectMapReady__Q22cf11CfObjectMapFv();
void CfObject_pushRefreshValue__Q22cf11CfObjectMapFf();
void CfObject_updateMoveRate__Q22cf8CfObjectFv();
void CfObject_forwardSubObject__Q22cf8CfObjectFv();
void CfObject_notifyMemberRemoved__Q22cf8CfObjectFv();
void CfObject_refreshSubB0__Q22cf8CfObjectFv();
void CfObject_queryTargetState__Q22cf8CfObjectFv();
void CfObject_getMoveSpeedRate__Q22cf8CfObjectFv();
void CfObject_pushRefreshExtra__Q22cf8CfObjectFf();
void CfObject_readRefreshValue__Q22cf8CfObjectFv();
void CfObject_checkTargetState__Q22cf8CfObjectFv();
void CfObject_setPosXYZ__Q22cf8CfObjectFfff();
void CfObject_applyMoveOffset__Q22cf8CfObjectFPCQ22ml5CVec3f();
void CfObject_resetAnimSlots__Q22cf8CfObjectFUl();
u32 CfObject_readKindFlagWord__Q22cf13CfObjectModelFv();
void CfObject_getMoveHeadAngle__Q22cf13CfObjectModelFv();
void CfObjectModel_setModelFloatA8__Q22cf13CfObjectModelFf();
void CfObjectModel_setModelRate__Q22cf13CfObjectModelFf();
void CfObjectModel_aimAtPosition__Q22cf13CfObjectModelFPCQ22ml5CVec3();
void CfObjectModel_bindModelTo__Q22cf13CfObjectModelFPQ22cf8CfObjectPCc();
void CfObject_clearAnimEntry__Q22cf8CfObjectFUl();
void CfObject_armAnimSlot0__Q22cf8CfObjectFUlUl();
void CfObject_armAnimSlot0N__Q22cf8CfObjectFUlUl();
void CfObject_UnkVirtualFunc41__Q22cf8CfObjectFv();
void CfObject_armAnimSlot1__Q22cf8CfObjectFUlUl();
void CfObject_armAnimSlot1N__Q22cf8CfObjectFUlUl();
void CfObject_UnkVirtualFunc44__Q22cf8CfObjectFv();
void CfObject_rearmAnimSlot__Q22cf8CfObjectFUlUl();
void CfObject_setMoveTargetPtr__Q22cf8CfObjectFPv();
void CfObject_createMoveTarget__Q22cf8CfObjectFi();
void CfObject_getCurrentTarget__Q22cf8CfObjectFv();
void CfObject_forwardNpcAction__Q22cf8CfObjectFi();
void CfObject_getNpcActionState__Q22cf8CfObjectFv();
void CfObject_getNpcTargetAction__Q22cf8CfObjectFv();
void CfObject_setMoveValue__Q22cf8CfObjectFf();
void CfObject_getMoveRateScale__Q22cf8CfObjectFv();
void CfObject_setMoveScale__Q22cf8CfObjectFf();
void CfObject_getMoveFactor__Q22cf8CfObjectFv();
void CfObject_setAnimSlotEntry__Q22cf8CfObjectFUlUl();
void CfObject_getSlotBits__Q22cf8CfObjectFUl();
void CfObject_setMoveBusyState__Q22cf8CfObjectFi();
void CfObject_setMoveReadyFlag__Q22cf8CfObjectFv();
void CfObject_getPosVector__Q22cf13CfObjectModelFv();
void CfObject_setMoveYaw__Q22cf13CfObjectModelFf();
void CfObject_applyMoveYaw__Q22cf13CfObjectModelFf();
void CfObject_getScaledAngle__Q22cf13CfObjectModelFv();
void CfObject_getProgressLow__Q22cf13CfObjectModelFv();
void CfObject_getProgressHigh__Q22cf13CfObjectModelFv();
void CfObjectModel_releaseModelSub__Q22cf13CfObjectModelFv();
void CfObjectModel_getAnimState__Q22cf13CfObjectModelFv();
void CfObjectModel_getAnimFlags__Q22cf13CfObjectModelFv();
void CfObjectModel_getModelFloatA8__Q22cf13CfObjectModelFv();
void CfObjectModel_getModelRate__Q22cf13CfObjectModelFv();
void CfObjectModel_setBoneRotate__Q22cf13CfObjectModelFi();
void CfObjectModel_getBindSource__Q22cf13CfObjectModelFv();
void CfObjectModel_detachEffectSlot__Q22cf13CfObjectModelFPv();
void CfObjectModel_setModelVisible__Q22cf13CfObjectModelFi();
void CfObjectModel_getModelVisible__Q22cf13CfObjectModelFv();
void CfObject_setPosXZ__Q22cf13CfObjectModelFff();
void CfObject_getPosTriple__Q22cf13CfObjectModelFv();
void CfObject_getField48__Q22cf13CfObjectModelFv();
void CfObject_setObjScale__Q22cf13CfObjectModelFf();
void CfObject_getObjScale__Q22cf13CfObjectModelFv();
void CfObject_getHeightDiff__Q22cf13CfObjectModelCFv();
void CfObject_findNodeMatrix__Q22cf13CfObjectModelCFPCc();
void CfObject_getIndexedNodeMatrix__Q22cf13CfObjectModelCFUl();
void CfObject_getSubPosWord__Q22cf13CfObjectModelFv();
void CfObject_getPosSample__Q22cf13CfObjectModelCFi();
void CfObject_UnkVirtualFunc68__Q22cf13CfObjectModelFPCQ22ml5CVec3();
void CfObjectModel_getModelName__Q22cf13CfObjectModelFv();
// Member definitions above emit these exact retail names; name them here for
// the hand-built vtable arrays below (no new symbols are introduced).
void CfObject_setMoveTargetVec__Q22cf13CfObjectModelFPCQ22ml5CVec3();
void CfObject_syncMoveTarget__Q22cf13CfObjectModelFPCQ22ml5CVec3();
void CfObject_setMoveHeadAngle__Q22cf13CfObjectModelFf();
void CfObject_syncModelRate__Q22cf13CfObjectModelFf();
void CfObjectModel_snapToBone__Q22cf13CfObjectModelFPQ22cf8CfObjectPCc();
void CfObjectModel_getSubFlag04__Q22cf13CfObjectModelFv();
void CfObject_setVisibleFlag__Q22cf13CfObjectModelFi();
void CfObject_setProgressHigh__Q22cf13CfObjectModelFf();
void CfObject_isVisibleFlag__Q22cf13CfObjectModelFv();
}
extern char __RTTI__Q22cf11CfObjectMap[];
extern char __RTTI__Q22cf13CfObjectModel[];
extern char __RTTI__Q22cf8CfObject[];
extern char __RTTI__Q22cf12CObjectParam[];
extern char __RTTI__Q22cf12CObjectState[];

// CfObjectMap-side vtable (0x1C8): sdata locator + CObjectState/Param slots,
// CfObjectMap/CfObject slots, then the CfObjectModel tail.
__declspec(section ".data") __attribute__((used, aligned(8))) const void* lbl_eu_80529128[114] = {
    __RTTI__Q22cf11CfObjectMap, 0,
    (const void*)setStateBitMask__Q22cf12CObjectStateFUl,
    (const void*)checkStateFlags__Q22cf12CObjectStateFi,
    (const void*)setStateBitFlag__Q22cf12CObjectStateFUl,
    (const void*)clearStateWord4__Q22cf12CObjectStateFv,
    (const void*)applyStateFlags__Q22cf12CObjectStateFi,
    (const void*)clearStateWord8__Q22cf12CObjectStateFv,
    (const void*)clearStateFlags8__Q22cf12CObjectStateFi,
    (const void*)checkStateFlags8__Q22cf12CObjectStateFi,
    (const void*)checkStateFlagsC__Q22cf12CObjectStateFi,
    (const void*)setStateBitMask0__Q22cf12CObjectStateFii,
    (const void*)getStateData__Q22cf12CObjectStateFv,
    (const void*)setStateBitMask2__Q22cf12CObjectStateFv,
    (const void*)setStateBitMask3__Q22cf12CObjectStateFv,
    (const void*)CObjectParam_setObjectName__Q22cf12CObjectParamFPCc,
    (const void*)CObjectParam_getParamPtr__Q22cf13CfObjectModelFv,
    (const void*)CObjectParam_hasObjectName__Q22cf12CObjectParamFv,
    (const void*)CObjectParam_UnkVirtualFunc4__Q22cf12CObjectParamFv,
    (const void*)CObjectParam_getSelfObjectId__Q22cf12CObjectParamFv,
    (const void*)CObjectParam_signalActionEnd__Q22cf12CObjectParamFi,
    (const void*)__dt__Q22cf11CfObjectMapFv,
    (const void*)checkTarget__Q22cf11CfObjectMapFv,
    (const void*)clearStatus__Q22cf11CfObjectMapFv,
    (const void*)dispatchMapState__Q22cf11CfObjectMapFv,
    (const void*)CfObject_updateMoveRate__Q22cf8CfObjectFv,
    (const void*)cleanupMap__Q22cf11CfObjectMapFv,
    (const void*)nopMap__Q22cf11CfObjectMapFv,
    (const void*)CfObject_setImpl__Q22cf13CfObjectModelFPQ22cf12CfObjectImpl,
    (const void*)isObjectMapReady__Q22cf11CfObjectMapFv,
    (const void*)CfObject_forwardSubObject__Q22cf8CfObjectFv,
    (const void*)CfObject_notifyMemberRemoved__Q22cf8CfObjectFv,
    (const void*)CfObject_refreshSubB0__Q22cf8CfObjectFv,
    (const void*)CfObject_queryTargetState__Q22cf8CfObjectFv,
    (const void*)CfObject_pushRefreshValue__Q22cf11CfObjectMapFf,
    (const void*)CfObject_getMoveSpeedRate__Q22cf8CfObjectFv,
    (const void*)CfObject_pushRefreshExtra__Q22cf8CfObjectFf,
    (const void*)CfObject_readRefreshValue__Q22cf8CfObjectFv,
    (const void*)CfObject_checkTargetState__Q22cf8CfObjectFv,
    (const void*)CfObject_setMoveTargetVec__Q22cf13CfObjectModelFPCQ22ml5CVec3,
    (const void*)CfObject_setPosXZ__Q22cf13CfObjectModelFff,
    (const void*)CfObject_setPosXYZ__Q22cf8CfObjectFfff,
    (const void*)CfObject_syncMoveTarget__Q22cf13CfObjectModelFPCQ22ml5CVec3,
    (const void*)CfObject_getPosVector__Q22cf13CfObjectModelFv,
    (const void*)CfObject_getPosTriple__Q22cf13CfObjectModelFv,
    (const void*)CfObject_snapMoveTarget__Q22cf8CfObjectFPCQ22ml5CVec3f,
    (const void*)CfObject_applyMoveOffset__Q22cf8CfObjectFPCQ22ml5CVec3f,
    (const void*)CfObject_setRotVec__Q22cf13CfObjectModelFPCQ22ml5CVec3,
    (const void*)CfObject_getField48__Q22cf13CfObjectModelFv,
    (const void*)CfObject_setMoveHeadAngle__Q22cf13CfObjectModelFf,
    (const void*)CfObject_setMoveYaw__Q22cf13CfObjectModelFf,
    (const void*)CfObject_getMoveHeadAngle__Q22cf13CfObjectModelFv,
    (const void*)CfObject_syncMoveHead__Q22cf13CfObjectModelFf,
    (const void*)CfObject_applyMoveYaw__Q22cf13CfObjectModelFf,
    (const void*)CfObject_getScaledAngle__Q22cf13CfObjectModelFv,
    (const void*)CfObject_setObjScale__Q22cf13CfObjectModelFf,
    (const void*)CfObject_getObjScale__Q22cf13CfObjectModelFv,
    (const void*)CfObject_resetAnimSlots__Q22cf8CfObjectFUl,
    (const void*)CfObject_clearAnimEntry__Q22cf8CfObjectFUl,
    (const void*)CfObject_armAnimSlot0__Q22cf8CfObjectFUlUl,
    (const void*)CfObject_armAnimSlot0N__Q22cf8CfObjectFUlUl,
    (const void*)CfObject_UnkVirtualFunc41__Q22cf8CfObjectFv,
    (const void*)CfObject_armAnimSlot1__Q22cf8CfObjectFUlUl,
    (const void*)CfObject_armAnimSlot1N__Q22cf8CfObjectFUlUl,
    (const void*)CfObject_UnkVirtualFunc44__Q22cf8CfObjectFv,
    (const void*)CfObject_rearmAnimSlot__Q22cf8CfObjectFUlUl,
    (const void*)CfObject_setMoveTargetPtr__Q22cf8CfObjectFPv,
    (const void*)CfObject_createMoveTarget__Q22cf8CfObjectFi,
    (const void*)CfObject_getCurrentTarget__Q22cf8CfObjectFv,
    (const void*)CfObject_forwardNpcAction__Q22cf8CfObjectFi,
    (const void*)CfObject_getNpcActionState__Q22cf8CfObjectFv,
    (const void*)CfObject_getNpcTargetAction__Q22cf8CfObjectFv,
    (const void*)CfObject_findNodeMatrix__Q22cf13CfObjectModelCFPCc,
    (const void*)CfObject_getIndexedNodeMatrix__Q22cf13CfObjectModelCFUl,
    (const void*)CfObject_getSubPosWord__Q22cf13CfObjectModelFv,
    (const void*)CfObject_getPosSample__Q22cf13CfObjectModelCFi,
    (const void*)CfObject_getHeightDiff__Q22cf13CfObjectModelCFv,
    (const void*)CfObject_setMoveValue__Q22cf8CfObjectFf,
    (const void*)CfObject_getMoveRateScale__Q22cf8CfObjectFv,
    (const void*)CfObject_setMoveScale__Q22cf8CfObjectFf,
    (const void*)CfObject_getMoveFactor__Q22cf8CfObjectFv,
    (const void*)CfObject_setAnimSlotEntry__Q22cf8CfObjectFUlUl,
    (const void*)CfObject_getSlotBits__Q22cf8CfObjectFUl,
    (const void*)CfObject_readKindFlagWord__Q22cf13CfObjectModelFv,
    (const void*)CfObject_setMoveBusyState__Q22cf8CfObjectFi,
    (const void*)CfObject_setMoveReadyFlag__Q22cf8CfObjectFv,
    (const void*)setMapVisibility__Q22cf11CfObjectMapFv,
    (const void*)CfObject_setVisibleFlag__Q22cf13CfObjectModelFi,
    (const void*)CfObject_UnkVirtualFunc68__Q22cf13CfObjectModelFPCQ22ml5CVec3,
    (const void*)CfObject_isVisibleFlag__Q22cf13CfObjectModelFv,
    (const void*)CfObject_syncModelRate__Q22cf13CfObjectModelFf,
    (const void*)CfObject_getProgressLow__Q22cf13CfObjectModelFv,
    (const void*)CfObject_setProgressHigh__Q22cf13CfObjectModelFf,
    (const void*)CfObject_getProgressHigh__Q22cf13CfObjectModelFv,
    (const void*)CfObjectModel_releaseModelSub__Q22cf13CfObjectModelFv,
    (const void*)CfObjectModel_releaseModelList__Q22cf13CfObjectModelFv,
    (const void*)CfObjectModel_getModelName__Q22cf13CfObjectModelFv,
    (const void*)CfObjectModel_getAnimState__Q22cf13CfObjectModelFv,
    (const void*)CfObjectModel_getAnimFlags__Q22cf13CfObjectModelFv,
    (const void*)setMapId__Q22cf11CfObjectMapFv,
    (const void*)setMapEffectFlag__Q22cf11CfObjectMapFv,
    (const void*)CfObjectModel_getSubFlag04__Q22cf13CfObjectModelFv,
    (const void*)CfObjectModel_getModelFloatA8__Q22cf13CfObjectModelFv,
    (const void*)CfObjectModel_setModelFloatA8__Q22cf13CfObjectModelFf,
    (const void*)CfObjectModel_getModelRate__Q22cf13CfObjectModelFv,
    (const void*)CfObjectModel_setModelRate__Q22cf13CfObjectModelFf,
    (const void*)CfObjectModel_aimAtPosition__Q22cf13CfObjectModelFPCQ22ml5CVec3,
    (const void*)CfObjectModel_bindModelTo__Q22cf13CfObjectModelFPQ22cf8CfObjectPCc,
    (const void*)CfObjectModel_snapToBone__Q22cf13CfObjectModelFPQ22cf8CfObjectPCc,
    (const void*)CfObjectModel_setBoneRotate__Q22cf13CfObjectModelFi,
    (const void*)CfObjectModel_getBindSource__Q22cf13CfObjectModelFv,
    (const void*)CfObjectModel_detachEffectSlot__Q22cf13CfObjectModelFPv,
    (const void*)CfObjectModel_setModelVisible__Q22cf13CfObjectModelFi,
    (const void*)CfObjectModel_getModelVisible__Q22cf13CfObjectModelFv,
};
// RTTI locator list (0x28): sdata pairs + nulls.
__declspec(section ".data") __attribute__((used)) const void* lbl_eu_805292F0[10] = {
    __RTTI__Q22cf12CObjectState, 0, __RTTI__Q22cf12CObjectParam, 0, __RTTI__Q22cf8CfObject, 0,
    __RTTI__Q22cf13CfObjectModel, 0, 0, 0,
};
