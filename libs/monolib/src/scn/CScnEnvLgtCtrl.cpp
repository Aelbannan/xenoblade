// monolib/src/scn/CScnEnvLgtCtrl.cpp
#include <harness_catalog.h>
#include "monolib/scn/CScn.hpp"
#include <nw4r/db/db_assert.h>            // nw4r::db::Panic
#include <nw4r/g3d/g3d_anmclr.h>
#include <nw4r/g3d/g3d_anmobj.h>
#include <nw4r/g3d/g3d_anmscn.h>
#include <nw4r/g3d/g3d_anmtexpat.h>
#include <nw4r/g3d/g3d_anmtexsrt.h>
#include <nw4r/g3d/g3d_fog.h>
#include <nw4r/g3d/g3d_scnmdl.h>
#include <nw4r/g3d/g3d_scnobj.h>
#include <nw4r/g3d/g3d_scnroot.h>         // ScnRoot::GetFog / G3DState::SetFog
#include <nw4r/g3d/res/g3d_resfile.h>
#include <nw4r/g3d/res/g3d_resmdl.h>
#include <nw4r/g3d/res/g3d_resanmchr.h>
#include <nw4r/math/math_arithmetic.h>   // nw4r::math::FrSqrt
#include <nw4r/math/math_triangular.h>   // nw4r::math::SinFIdx / CosFIdx
#include <revolution/MTX.h>              // PSMTXConcat / PSMTXIdentity / PSVECNormalize
#include "monolib/math/CCol3.hpp"        // ml::CCol3::black (CVec3 via CLight.hpp)
#include "libs/monolib/src/scn/CScnEnvLgtCtrl.hpp"
#include "libs/monolib/src/scn/CLightEnv.hpp"
#include <new>
#include "monolib/scn/code_804BD8E8.hpp"
#include "libs/monolib/src/scn/CScnCameraMan.hpp"
#include "libs/monolib/src/scn/CScnItemModelNw4r.hpp"  // getScnG3dRoot / CScn::getFrameDelta queries
#include "libs/monolib/src/scn/CScnFogMan.hpp"
#include "monolib/scn/CScnBloom.hpp"
#include "monolib/scn/CScnBloomView.hpp"
#include "monolib/math/CVec4.hpp"       // ml::CVec4 (scnLgtDispatchEnv slot/walk vecs)
#include "monolib/scn/code_804BF59C.hpp"  // CScnEnvLgtData (mAmbColorBase / mFlags)
#include "monolib/util/MemManager.hpp"    // mtl::MemManager (allocate / deallocate)
#include "monolib/util/reslist.hpp"       // reslist<T> (embedded light-item list)

CScnEnvLgtCtrl::CScnEnvLgtCtrl(CScnEnvLgtCtrlHeader* data, s32 lightCap) {
    const CScnEnvLgtCtrlCtorElem* elem = data->mElems;
    this->field_0x04 = 0;
    this->mBuffer = 0;
    this->mItems = 0;
    this->mFogRows = 0;
    this->mRows = 0;
    this->mSlots = 0;
    this->mOffBits = 0;
    this->mLgtCtl = 0;
    this->mSpheres = 0;
    this->mFogCtl = 0;
    this->mTypeCtl = 0;
    this->mAnimCtl = 0;
    this->mBlendRows = 0;
    this->field_0xA8 = 0;
    this->mResource = (const u8*)data;
    this->field_0xBE = 0;
    this->field_0xC0 = 0.0f;
    this->field_0xC4 = 1.0f;
    this->field_0xC8 = 0.0f;
    this->field_0xCC = 1.0f;
    this->field_0xBC = -1;
    this->mColor90 = ml::CCol3::black;
    this->mColor9C = ml::CCol3::black;
    this->field_0xAC = lightCap;
    this->field_0x04 = 0;
    if (data->mFlags & 1) {
        this->field_0x04 |= 0x10000100;
    }
    if (data->mFlags & 2) {
        this->field_0x04 |= 0x20000000;
    }
    if (data->mElemCount != 0) {
        // Work-buffer layout: the byte size of every part, and the total.
        int total = 0;
        int itemSize = 0;
        int prevItemSize = 0;
        int rowSize = 0;
        int slotSize = 0;
        int fogRowSize = 0;
        int prevFogRowSize = 0;
        int typeEntrySize = 0;
        int offBitSize = 0;
        for (u32 i = 0; i < data->mElemCount; i++, elem++) {
            if (elem->mType == 1) {
                this->mLgtCtl = (const CScnEnvLgtCtrlCtorCtl*)(this->mResource + elem->mOffset);
                this->mLgtKeys = (const CScnEnvLgtCtrlScanRow*)(this->mResource + this->mLgtCtl->mOff34);
                if (this->mLgtCtl->mFlag38 != 0) {
                    this->mSpheres = (const CScnEnvLgtCtrlLgtGate*)(this->mResource + this->mLgtCtl->mOff38);
                    this->mSphereIds = (const u16*)(this->mResource + this->mLgtCtl->mOff3C);
                }
                if (this->mLgtCtl->mCount0C != 0) {
                    itemSize = this->mLgtCtl->mCount0C * sizeof(CScnEnvLgtCtrlLgtItem20);
                    total += itemSize;
                }
                if (this->mLgtCtl->mFlags & 1) {
                    prevItemSize = this->mLgtCtl->mCount18 * sizeof(CScnEnvLgtCtrlLgtItem20);
                    total += prevItemSize;
                }
                if (this->mLgtCtl->mFlags & 2) {
                    rowSize = this->mLgtCtl->mCount20 * sizeof(CScnEnvLgtCtrlWorkDst40);
                    total += rowSize;
                }
                if (!(data->mFlags & 1)) {
                    slotSize = 4 * sizeof(CScnEnvLgtCtrlLgtSlot);
                    total += slotSize;
                }
                offBitSize = 0x28;
                total += offBitSize;
            }
            if (elem->mType == 2) {
                this->mFogCtl = (const CScnEnvLgtCtrlFogGate*)(this->mResource + elem->mOffset);
                this->mFogKeys = (const CScnEnvLgtCtrlFogKey*)(this->mResource + this->mFogCtl->mOff44);
                if (this->mFogCtl->mCount10 != 0) {
                    fogRowSize = this->mFogCtl->mCount10 * sizeof(CScnEnvLgtCtrlRow1C);
                    total += fogRowSize;
                }
                if (this->mFogCtl->mFlags & 2) {
                    prevFogRowSize = this->mFogCtl->mCount1C * sizeof(CScnEnvLgtCtrlRow1C);
                    total += prevFogRowSize;
                }
            }
            if (elem->mType == 3) {
                this->mAnimCtl = (const CScnEnvLgtCtrlLgtLimit*)(this->mResource + elem->mOffset);
                this->field_0x04 |= 0x80;
            }
            if (elem->mType == 5) {
                this->mTypeCtl = (const CScnEnvLgtCtrlLgtCtl*)(this->mResource + elem->mOffset);
                typeEntrySize += this->mTypeCtl->mCount * sizeof(CScnEnvLgtCtrlLgtTypeEntry);
                total += typeEntrySize;
                if (this->mTypeCtl->field_0x00 & 1) {
                    this->field_0x04 |= 1;
                }
                if (this->mTypeCtl->field_0x00 & 2) {
                    this->field_0x04 |= 2;
                }
                if (this->mTypeCtl->field_0x00 & 4) {
                    this->field_0x04 |= 4;
                }
            }
            if (elem->mType == 6) {
                this->mBlendRows = (const f32*)(this->mResource + elem->mOffset);
            }
        }
        if (total != 0) {
            this->mBuffer = mtl::MemManager::allocate_head(mtl::MemManager::getHandleMEM1(), total, 0x20);
        }
        total = 0;
        if (itemSize != 0) {
            this->mItems = (CScnEnvLgtCtrlLgtItem20*)((u8*)this->mBuffer + total);
            total += itemSize;
            for (u32 i = 0; i < this->mLgtCtl->mCount0C; i++) {
                this->mItems[i].mFlags.clear();
            }
        }
        if (prevItemSize != 0) {
            this->mPrevItems = (CScnEnvLgtCtrlLgtItem20*)((u8*)this->mBuffer + total);
            total += prevItemSize;
        }
        if (rowSize != 0) {
            this->mRows = (CScnEnvLgtCtrlWorkDst40*)((u8*)this->mBuffer + total);
            total += rowSize;
        }
        if (slotSize != 0) {
            this->mSlots = (CScnEnvLgtCtrlLgtSlot*)((u8*)this->mBuffer + total);
            total += slotSize;
            for (int i = 0; i < 4; i++) {
                this->mSlots[i].field_0x28 = 0;
            }
        }
        if (fogRowSize != 0 || prevFogRowSize != 0) {
            this->mFogRows = (CScnEnvLgtCtrlRow1C*)((u8*)this->mBuffer + total);
            for (u32 i = 0; i < this->mFogCtl->mCount10; i++) {
                this->mFogRows[i].field_0x18 = 0;
            }
            this->mPrevFogRows = (CScnEnvLgtCtrlRow1C*)((u8*)this->mBuffer + (total + fogRowSize));
            for (u32 i = 0; i < this->mFogCtl->mCount1C; i++) {
                this->mPrevFogRows[i].field_0x18 = 0;
            }
            total += fogRowSize + prevFogRowSize;
        }
        if (typeEntrySize != 0) {
            this->mTypeEntries = (CScnEnvLgtCtrlLgtTypeEntry*)((u8*)this->mBuffer + total);
            total += typeEntrySize;
            const CScnEnvLgtCtrlLgtSrc* src = this->mTypeCtl->mSrc;
            for (u32 i = 0; i < this->mTypeCtl->mCount; i++, src++) {
                this->mTypeEntries[i].scnLgtBuildHeader(src, (u32)this->mResource);
            }
        }
        if (offBitSize != 0) {
            this->mOffBits = (u32*)((u8*)this->mBuffer + total);
            memset(this->mOffBits, 0, offBitSize);
        }
    }
    if (this->mLgtCtl != NULL && this->mOffBits != NULL) {
        const CScnEnvLgtCtrlLgtEntry30* lightA = (const CScnEnvLgtCtrlLgtEntry30*)(this->mResource + this->mLgtCtl->mBaseA);
        for (u32 i = 0; i < this->mLgtCtl->mCountA; i++, lightA++) {
            if (lightA->mLight.flags & 0x4000) {
                setLightOff(lightA->mLight.id);
            }
        }
        const CScnEnvLgtCtrlLgtEntry3C* lightB = (const CScnEnvLgtCtrlLgtEntry3C*)(this->mResource + this->mLgtCtl->mBaseB);
        for (u32 i = 0; i < this->mLgtCtl->mCountB; i++, lightB++) {
            if (lightB->mLight.flags & 0x4000) {
                setLightOff(lightB->mLight.id);
            }
        }
        const CScnEnvLgtCtrlLgtEntry50* lightC = (const CScnEnvLgtCtrlLgtEntry50*)(this->mResource + this->mLgtCtl->mBaseC);
        for (u32 i = 0; i < this->mLgtCtl->mCountC; i++, lightC++) {
            if (lightC->mPoint.mLight.flags & 0x4000) {
                setLightOff(lightC->mPoint.mLight.id);
            }
        }
        const CScnEnvLgtCtrlLgtEntry64* lightD = (const CScnEnvLgtCtrlLgtEntry64*)(this->mResource + this->mLgtCtl->mBaseD);
        for (u32 i = 0; i < this->mLgtCtl->mCountD; i++, lightD++) {
            if (lightD->mPoint.mLight.flags & 0x4000) {
                setLightOff(lightD->mPoint.mLight.id);
            }
        }
    }
    this->field_0x04 |= 0x80000000;
    for (int i = 0; i < 7; i++) {
        this->mFlashWeights[i] = 1.0f;
    }
}

// us-804c71c8: full object destructor (key function of CScnEnvLgtCtrl).
// MWCC installs __vt__14CScnEnvLgtCtrl, releases the +0x08 buffer, emits
// the extab unwind record for base IScnEnvCtl::~IScnEnvCtl(), and generates
// the deleting-dtor scaffold. The nested identical null-tests reproduce
// retail's double `beq` before deallocate.
CScnEnvLgtCtrl::~CScnEnvLgtCtrl() {
    void* cache = mBuffer;
    if (cache != 0) {
        if (cache != 0) {
            mtl::MemManager::deallocate(cache);
            mBuffer = 0;
        }
    }
}


// Forward decls for the two per-frame light-update helpers called at the end
// of scnLgtFrameStep (stubs below; separate targets). extern "C" keeps the flat
// retail name on the call-site relocs; the unit's -inline noauto policy keeps
// the calls out-of-line so the retail `bl`s survive (inlining the empty stubs
// would drop them and the FPR-save prologue would shrink the frame).
// (memberized: scnLgtStepWorkBlob -> CScnEnvLgtCtrl::StepWorkBlob; declaration moved into class CScnEnvLgtCtrl)

// scnLgtFrameStep (us-804c7244): one-frame step of the env-light controller.
// Guarded by +0x04 bit 31 (MSB, `clrrwi. r0, r4, 31`); the frame delta is
// field_0xCC * step (kept in f31 across the virtual call and the two helper
// calls - MWCC FPR-save prologue).
// With +0x04 bits 0x6000 set, advance field_0xB0 by the delta and, when the
// old field_0xB4 no longer exceeds it, dispatch the self vtable slot 0x70
// (item index field_0xBC, arg 0), reset field_0xBC to -1 and clear bits
// 0x6000; otherwise write the remaining-ratio into field_0xB8 (either
// (b4-new)/b4 when bit 0x4000 is set, or new/b4 without it). Then hand the
// delta to the two helper calls.
void CScnEnvLgtCtrl::scnLgtFrameStep(float step) {
    u32 flags = this->field_0x04;
    if (flags & 0x80000000) {
        f32 delta = this->field_0xCC * step;
        if (flags & 0x6000) {
            f32 newB0 = this->field_0xB0 + delta;
            f32 b4 = this->field_0xB4;
            this->field_0xB0 = newB0;
            if (b4 <= newB0) {
                if (flags & 0x4000) {
                    scnLgtSetLightBit(this->field_0xBC, 0);
                }
                this->field_0xBC = -1;
                this->field_0x04 &= ~0x6000;
            } else {
                if (flags & 0x4000)
                    this->field_0xB8 = (b4 - newB0) / b4;
                else
                    this->field_0xB8 = newB0 / b4;
            }
        }
        scnLgtDispatchFadeEntries(delta);
        this->StepWorkBlob(delta);
    }
}

// scnLgtBlendCurveSlots (us-804c7324): walk the 4 light-slot entries at +0x24. For
// each slot with bit 0 set in its +0x28 control flags, bit 2 selects a
// curve-blend: the three u16 params (+0x2A/+0x2C/+0x2E, each * 60) frame a
// window around the +0xA8 bound; when the window contains the bound, the
// slot's +0x0C vec3 is scaled by a blend factor (1.0 minus the fraction of
// the curve that overshoots the bound, or the fraction that undershoots it)
// into +0x00 and control bit 3 is set; otherwise bit 3 is cleared. Slots
// with bit 1 set also receive the caller's vec3 at +0x18.
void CScnEnvLgtCtrl::scnLgtBlendCurveSlots(const ml::CVec3* src) {
    CScnEnvLgtCtrlLgtSlot* slot = this->mSlots;
    if (slot == 0) return;
    for (int i = 0; i < 4; i++) {
        u16 flags = slot->field_0x28;
        if (flags & 1) {
            if (flags & 4) {
                int v0 = (int)slot->field_0x2A * 60;
                int v1 = (int)slot->field_0x2C * 60;
                int v2 = (int)slot->field_0x2E * 60;
                int changed = 0;
                f32 f = 1.0f;
                if (v0 > v1) {
                    if (v0 <= this->field_0xA8) {
                        if (v2 != 0 && v0 + v2 > this->field_0xA8) {
                            f = 1.0f - (f32)(v0 + v2 - this->field_0xA8) / (f32)v2;
                        }
                        changed = 1;
                    } else {
                        if (v1 >= this->field_0xA8) {
                            if (v2 != 0 && v1 - v2 < this->field_0xA8) {
                                f = (f32)(v1 - this->field_0xA8) / (f32)v2;
                            }
                            changed = 1;
                        }
                    }
                } else {
                    if (v0 <= this->field_0xA8 && v1 >= this->field_0xA8) {
                        if (v2 != 0) {
                            if (v0 + v2 > this->field_0xA8) {
                                f = 1.0f - (f32)(v0 + v2 - this->field_0xA8) / (f32)v2;
                            } else if (v1 - v2 < this->field_0xA8) {
                                f = (f32)(v1 - this->field_0xA8) / (f32)v2;
                            }
                        }
                        changed = 1;
                    }
                }
                if (changed) {
                    slot->field_0x28 |= 8;
                    slot->mColor = slot->mBaseColor * f;
                } else {
                    slot->field_0x28 &= 0xFFF7;
                }
            }
            if (slot->field_0x28 & 2) {
                slot->field_0x18 = *src;
            }
        }
        slot++;
    }
}

void CScnEnvLgtCtrl::scnLgtRebuildSlots(CLightEnv* env) {
    if (this->mLgtCtl == 0)
        return;
    scnLgtRebuildSlotColors(env);
}

// scnLgtApplyAmbColor (us-804c7560): push the default light value to +0xEC (the
// +0x30 pointer is only null-checked; the value itself is the .sdata2
// constant 0.0f) and the 3-word color triple to +0xD0, then
// refresh the four CLightEnv slot fields: each slot field is copied to +0xE4
// and recomputed by scnLgtRecomputeSlotField. The loop walks a byte offset (off)
// against the env base (p); both inductions stay independent so MWCC keeps
// the five nonvolatile registers (savegpr/restgpr 27) like retail.
void CScnEnvLgtCtrl::scnLgtApplyAmbColor(CLightEnv* env, const ml::CVec3* pos) {
    if (this->mLgtCtl == 0) return;
    this->field_0xEC = 0.0f;
    this->mPos = *pos;
    for (u32 i = 0; i < 4; i++) {
        this->field_0xE4 = env->getSlotField(i);
        env->setSlotField(scnLgtRecomputeSlotField(env->getSlotPtr(i), i, 0), i);
    }
}

// scnLgtRebuildSlotColors (us-804c75fc): rebuild the four CLightEnv slot colors from
// the resource sub-array A. Each layer (bit 1<<layer) accumulates the
// entries whose id bit is clear and whose flags contain the layer bit;
// entries flagged 0x8000/0x4000 pull precomputed rows instead.
void CScnEnvLgtCtrl::scnLgtRebuildSlotColors(CLightEnv* env) {
    this->mAmb54.set(0.0f, 0.0f, 0.0f, 0.0f);
    this->mAmb64.set(0.0f, 0.0f, 0.0f, 0.0f);
    if (this->mLgtCtl->mCountA == 0) return;
    for (u32 layer = 0; layer < 4; layer++) {
        u32 bit = 1 << layer;
        const CScnEnvLgtCtrlLgtEntry30* item =
            (const CScnEnvLgtCtrlLgtEntry30*)(this->mResource + this->mLgtCtl->mBaseA);
        ml::CCol4 sum(0.0f, 0.0f, 0.0f, 1.0f);
        for (u32 j = 0; j < this->mLgtCtl->mCountA; j++, item++) {
            if (isLightOff(item->mLight.id)) continue;
            if (!(item->mLight.flags & bit)) continue;
            if (item->mLight.flags & 0x8000) {
                sum += ml::CCol4(this->mRows[item->mLight.entry40].mColor, 1.0f);
            } else if (item->mLight.flags & 0x10000) {
                const CScnEnvLgtCtrlLgtItem20* row = &this->mItems[item->mLight.sel20];
                f32 scale = row->f;
                sum += ml::CCol4(row->mColor * scale, 1.0f);
            } else {
                sum.r += item->mLight.mColor.r * item->mLight.weight;
                sum.g += item->mLight.mColor.g * item->mLight.weight;
                sum.b += item->mLight.mColor.b * item->mLight.weight;
            }
        }
        sum.a = 1.0f;
        env->selectSlot(layer);
        env->blendSlotAmbient(&sum);
        env->resetSlotIndex();
        if (layer == 1) {
            this->field_0x04 |= 0x200;
            this->mAmb54 = sum;
        }
        if (layer == 3) {
            this->field_0x04 |= 0x400;
            this->mAmb64 = sum;
        }
    }
}

// scnLgtApplyLightCmd (us-804c78d4): apply a light command with an implicit 1.0
// scale (sibling of scnLgtApplyLightCmdScaled without the intensity parameter). Returns 0 when
// the command's light index bit is already set in the +0x28 bit array, or
// when the fallback path's scnLgtFillLightVec4 rejects the control. The +0x8000
// flag path uses the +0x20 0x40-byte entry rows (indexed by the control's
// u16 at +0x1E), scaling their vec3 by the +0xB8 slot factor when the index
// matches the stored +0xBC slot (else by 1.0).
int CScnEnvLgtCtrl::scnLgtApplyLightCmd(CLight* view,
                  const CScnEnvLgtCtrlLgtEntry3C* ctl) {
    u16 index = ctl->mLight.id;
    if (isLightOff(index)) {
        return 0;
    }
    ml::CCol4 out;
    if (ctl->mLight.flags & 0x8000) {
        CScnEnvLgtCtrlWorkDst40* entry = &this->mRows[ctl->mLight.entry40];
        view->setAttnMode(1);
        if (ctl->mLight.id == this->field_0xBC) {
            ml::CCol4 col;
            ml::CCol3 tmp = entry->mColor * this->field_0xB8;
            col.set(tmp.r, tmp.g, tmp.b, 1.0f);
            view->setColor(&col);
        } else {
            ml::CCol4 col;
            col.r = entry->mColor.r;
            col.g = entry->mColor.g;
            col.b = entry->mColor.b;
            col.a = 1.0f;
            view->setColor(&col);
        }
        view->setDir(&entry->mDir);
        view->setEnable(1);
        return 1;
    }
    f32 scale;
    if (ctl->mLight.id == this->field_0xBC) {
        scale = this->field_0xB8;
    } else {
        scale = 1.0f;
    }
    if (scnLgtFillLightVec4(&out, &ctl->mLight, scale)) {
        out.a = 1.0f;
        view->setAttnMode(1);
        view->setColor(&out);
        view->setDir(&static_cast<const ml::CVec3&>(ctl->mDir));
        view->setEnable(1);
        return 1;
    }
    return 0;
}

// scnLgtApplyLightCmdScaled (us-804c7a88): apply a light command. Returns 0 when the
// command's light index bit is already set in the +0x28 bit array, or when
// the fallback path's scnLgtFillLightVec4 rejects the control. The +0x8000 flag
// path uses the +0x20 64-byte entry rows (indexed by the control's u16 at
// +0x1E), scaling their vec3 by intensity.
int CScnEnvLgtCtrl::scnLgtApplyLightCmdScaled(CLight* view,
                  const CScnEnvLgtCtrlLgtEntry50* ctl, float intensity) {
    u16 index = ctl->mPoint.mLight.id;
    if (isLightOff(index)) {
        return 0;
    }
    if (index == this->field_0xBC) {
        intensity *= this->field_0xB8;
    }
    ml::CCol4 out;
    if (ctl->mPoint.mLight.flags & 0x8000) {
        CScnEnvLgtCtrlWorkDst40* entry =
            &this->mRows[ctl->mPoint.mLight.entry40];
        view->setAttnMode(3);
        ml::CCol4 col;
        ml::CCol3 tmp = entry->mColor * intensity;
        col.set(tmp.r, tmp.g, tmp.b, 1.0f);
        view->setColor(&col);
        view->setPos(&entry->mPos);
        view->initDistAttn(entry->getAttnRef(), entry->getAttnRefBright(),
                             entry->mAttnFn);
        view->setEnable(1);
        return 1;
    }
    if (scnLgtFillLightVec4(&out, &ctl->mPoint.mLight, intensity)) {
        out.a = 1.0f;
        view->setAttnMode(3);
        view->setColor(&out);
        view->setPos(&static_cast<const ml::CVec3&>(ctl->mPoint.mPos));
        view->initDistAttn(ctl->attnRef, ctl->attnRefBright, ctl->attnFn);
        view->setEnable(1);
        return 1;
    }
    return 0;
}

// scnLgtApplyLightCmdEx (us-804c7c24): apply a light command with an explicit intensity
// scale (superset of scnLgtApplyLightCmd: the entry path also pushes the row's
// direction pair via LightCtlInitDistAttn/LightCtlInitSpot, and the fallback pushes
// the control's +0x44/+0x50 block). Returns 0 when the index bit is already
// set or scnLgtFillLightVec4 rejects the control.
int CScnEnvLgtCtrl::scnLgtApplyLightCmdEx(CLight* view,
                  const CScnEnvLgtCtrlLgtEntry64* ctl, float intensity) {
    u16 index = ctl->mPoint.mLight.id;
    if (isLightOff(index)) {
        return 0;
    }
    if (index == this->field_0xBC) {
        intensity *= this->field_0xB8;
    }
    ml::CCol4 out;
    if (ctl->mPoint.mLight.flags & 0x8000) {
        CScnEnvLgtCtrlWorkDst40* entry = &this->mRows[ctl->mPoint.mLight.entry40];
        view->setAttnMode(4);
        ml::CCol4 col;
        ml::CCol3 tmp = entry->mColor * intensity;
        col.set(tmp.r, tmp.g, tmp.b, 1.0f);
        view->setColor(&col);
        view->setPos(&entry->mPos);
        view->setDir(&entry->mDir);
        view->initDistAttn(entry->getAttnRef(), entry->getAttnRefBright(),
                             entry->mAttnFn);
        view->initSpot(entry->mCutoff, entry->mSpotFn);
        view->setEnable(1);
        return 1;
    }
    if (scnLgtFillLightVec4(&out, &ctl->mPoint.mLight, intensity)) {
        out.a = 1.0f;
        view->setAttnMode(4);
        view->setColor(&out);
        view->setPos(&static_cast<const ml::CVec3&>(ctl->mPoint.mPos));
        view->setDir(&static_cast<const ml::CVec3&>(ctl->mDir));
        view->initDistAttn(ctl->attnRef, ctl->attnRefBright, ctl->attnFn);
        view->initSpot(ctl->cutoff, ctl->spotFn);
        view->setEnable(1);
        return 1;
    }
    return 0;
}

// scnLgtPushSlotLights (us-804c7df8): refresh up to two light-slot entries into
// the CLight array. Each active slot entry either projects its position
// onto the attenuation sphere around the ambient color or pushes the raw
// position; accepted lights record a zero priority and bump the count.
void CScnEnvLgtCtrl::scnLgtPushSlotLights(CLight* lights, int flag) {
    CScnEnvLgtCtrlLgtSlot* slot = &this->mSlots[flag != 0 ? 2 : 0];
    for (int i = 0; i < 2; i++, slot++) {
        if (!(slot->field_0x28 & 1)) continue;
        CLight& light = lights[this->field_0xE4];
        CLight* view = &light;
        if ((slot->field_0x28 & 4) && !(slot->field_0x28 & 8)) continue;
        if (slot->field_0x28 & 2) {
            ml::CVec3 diff;
            diff.sub(this->mPos, slot->field_0x18);
            f32 d2 = diff.lenSq();
            f32 slotRadius = slot->field_0x24;
            f32 radius = this->field_0xEC + slotRadius;
            if (!(radius * radius >= d2)) continue;
            view->setAttnMode(3);
            view->setPos(&slot->field_0x18);
            view->initDistAttn(14.0f, 0.4f, GX_DA_OFF);
            f32 inner = 0.9f * radius;
            if (inner * inner < d2) {
                f32 t = (radius - ml::math::sqrt(d2)) / (radius - inner);
                view->setColor(&ml::CCol4(slot->mColor * t, 1.0f));
            } else {
                view->setColor(&ml::CCol4(slot->mColor, 1.0f));
            }
        } else {
            view->setAttnMode(1);
            view->setDir(&slot->field_0x18);
            view->setColor(&ml::CCol4(slot->mColor, 1.0f));
        }
        this->field_0x130[this->field_0xE4] = 0.0f;
        view->setEnable(1);
        this->field_0xE4++;
    }
}

// scnLgtFillLightVec4 (us-804c80b4): fill a 4-float output from a light entry.
// When the param control's +0x04 bit 0x10000 is clear, scale the control's
// own +0x08 vec3 by intensity*+0x14. Otherwise pick the 0x14-byte item row at
// +0x0C + index*0x14; bit 0 of its +0x10 flags rejects the update. When
// +0x04 bit 0x8000 and the item's bit 2 are both set, scale the
// controller's +0x90 vec3 and set bit 0x8000; otherwise scale the item's
// own vec3. The +0x0C output word is the shared .sdata2 constant.
int CScnEnvLgtCtrl::scnLgtFillLightVec4(ml::CCol4* out,
                  const CScnEnvLgtCtrlLgtEntry* ctl, float intensity) {
    if (ctl->flags & 0x10000) {
        CScnEnvLgtCtrlLgtItem20* item =
            &this->mItems[ctl->sel20];
        if (item->mFlags.test(1)) return 0;
        if (this->field_0x04 & 0x8000 && item->mFlags.test(4)) {
            ml::CCol3 tmp = this->mColor90 * (intensity * item->f);
            out->set(tmp.r, tmp.g, tmp.b, 1.0f);
            this->field_0x04 |= 0x8000;
        } else {
            ml::CCol3 tmp = item->mColor * (intensity * item->f);
            out->set(tmp.r, tmp.g, tmp.b, 1.0f);
        }
    } else {
        f32 scale = ctl->weight * intensity;
        // Batch the three products before the stores (retail emits all
        // multiplies together, no store/load interleaving).
        f32 sx = ctl->mColor.r * scale;
        f32 sy = ctl->mColor.g * scale;
        f32 sz = ctl->mColor.b * scale;
        out->r = sx;
        out->g = sy;
        out->b = sz;
    }
    return 1;
}


void CScnEnvLgtCtrl::scnLgtDispatchFadeEntries(float f) {
    // Three shared loop locals: p = entry cursor, i = index / cached count /
    // slot index, j = the two unconditional counters, q = fog cursor.
    // i/j are signed so the gate walk compares with `cmp` (the count compares
    // widen to unsigned because the counts are u32 fields).
    const CScnEnvLgtCtrlFogEnt* q;
    int i;
    int j;
    if (this->mLgtCtl != NULL) {
        // Four control sub-arrays
        // with bit 16 set at +0x04 receives the refresh dispatch. The count
        // is re-read from this+0x30 every iteration (the dispatch call may
        // alias the control blob).
        { const CScnEnvLgtCtrlLgtEntry30* p; u32 i;
        for (i = 0,
            p = (const CScnEnvLgtCtrlLgtEntry30*)(this->mResource +
                this->mLgtCtl->mBaseA);
             i < this->mLgtCtl->mCountA;
             i++, p++) {
            if (p->mLight.flags & 0x10000) {
                scnLgtRefreshEntryFade(&p->mLight);
            }
        }
        }
        { const CScnEnvLgtCtrlLgtEntry3C* p; u32 i;
        for (i = 0,
            p = (const CScnEnvLgtCtrlLgtEntry3C*)(this->mResource +
                this->mLgtCtl->mBaseB);
             i < this->mLgtCtl->mCountB;
             i++, p++) {
            if (p->mLight.flags & 0x10000) {
                scnLgtRefreshEntryFade(&p->mLight);
            }
        }
        }
        { const CScnEnvLgtCtrlLgtEntry50* p; u32 i;
        for (i = 0,
            p = (const CScnEnvLgtCtrlLgtEntry50*)(this->mResource +
                this->mLgtCtl->mBaseC);
             i < this->mLgtCtl->mCountC;
             i++, p++) {
            if (p->mPoint.mLight.flags & 0x10000) {
                scnLgtRefreshEntryFade(&p->mPoint.mLight);
            }
        }
        }
        { const CScnEnvLgtCtrlLgtEntry64* p; u32 i;
        for (i = 0,
            p = (const CScnEnvLgtCtrlLgtEntry64*)(this->mResource +
                this->mLgtCtl->mBaseD);
             i < this->mLgtCtl->mCountD;
             i++, p++) {
            if (p->mPoint.mLight.flags & 0x10000) {
                scnLgtRefreshEntryFade(&p->mPoint.mLight);
            }
        }
        }
    }
    if (this->mFogCtl != NULL) {
        // Fog-gate entry array: unconditional dispatch per entry; the count
        // is cached in i before the loop.
        j = 0;
        q = (const CScnEnvLgtCtrlFogEnt*)(this->mResource + this->mFogCtl->mOffset);
        i = this->mFogCtl->mCount;
        for (; j < i; j++, q++) {
            scnLgtWalkFogGateEntry(q);
        }
    }
    if (this->mTypeCtl != NULL) {
        // Entry refresh over the 0xd8-stride array at +0x14; walked by byte
        // offset (kept in p) against a freshly loaded +0x14 base each call.
        // The slot index comes from +0xBE (+1), kept in i, only when flag
        // bit 0x8 is set.
        i = 0;
        if (this->field_0x04 & 0x8) {
            i = this->field_0xBE + 1;
        }
        j = 0;
        for (; j < this->mTypeCtl->mCount; j++) {
            this->mTypeEntries[j].scnLgtEvalSlotFade(this->field_0xA8, i, this->field_0xC0);
        }
    }
    // Advance the fog blend accumulator
    f32 lim = 1.0f;
    f32 c0;
    f32 c4;
    c4 = this->field_0xC4;
    c0 = this->field_0xC0;
    f32 v = f * c4 + c0;
    this->field_0xC0 = v;
    if (v > lim) {
        this->field_0xC0 = lim;
    }
    this->field_0x04 |= 0x40;
}


// scnLgtStepWorkBlob (us-804c8404): frame-step the env-light controller when
// +0x04 bit 0x80 is set: accumulate the delta into field_0xC8 and clamp it
// to the +0x4C object's +0x08 limit (bit 0x40 selects the limit, otherwise
// the shared .sdata2 constant), build the 0x20-byte work blob, push it to
// the +0x30/+0x20 pair when both exist, then dispatch scnLgtDispatchEntryEvents for
// every entry in the +0x48 control's list (the ctl and the +0x14 base are
// re-loaded per iteration because the dispatch call may alias them).
void CScnEnvLgtCtrl::StepWorkBlob(float f) {
    u32 flags = this->field_0x04;
    if (!(flags & 0x80)) return;
    // reuse the parameter register for the accumulation (retail fadds f1)
    f = this->field_0xC8 + f;
    this->field_0xC8 = f;
    f32 limit = this->mAnimCtl->mLength;
    if (limit < f) {
        if (flags & 0x100) {
            this->field_0xC8 = limit;
        } else {
            this->field_0xC8 = 0.0f;
        }
    }
    CScnEnvLgtCtrlWorkBlob blob;
    scnLgtInitWorkBlob(&blob, this->mResource, this->mAnimCtl, this->field_0xC8, this->mItems);
    // The null checks double as argument setup (retail loads field_0x30 /
    // field_0x20 into r4/r5 while testing them, then calls).
    if (this->mLgtCtl != 0 && this->mRows != 0) {
        scnLgtPushControlRows(&blob, this->mLgtCtl,
                      this->mRows);
    }
    const CScnEnvLgtCtrlLgtCtl* ctl = this->mTypeCtl;
    if (ctl != 0 && (ctl->field_0x00 & 0x10)) {
        u32 off;
        u32 i;
        for (i = 0, off = 0; i < this->mTypeCtl->mCount;
             off += 0xd8, i++) {
            scnLgtDispatchEntryEvents(&blob, &this->mTypeEntries[i]);
        }
    }
}

// scnLgtRefreshEntryFade (us-804c8500): per-entry fade refresh dispatched by
// scnLgtDispatchFadeEntries. Phase 1 scans the 0x20-stride rows at self+0x34 starting at
// item->start for the last row whose weight*60 fits under the +0xA8 curve
// bound; the winning row is blended (by the overshoot ratio, when any) into
// the 0x14-stride item row at self+0x0C selected by item->sel20, and the
// row's flash-center fold runs when that row's bit 1 is set and exactly one
// candidate was accepted. Phase 2 (self flags 0x18 + entry flags 0xF00000)
// pulls a precomputed row pair from the table at self+0x50, applies the
// +0xC0 fade factor against another 0x14-stride row picked by item->sel22
// and folds the center triple into the controller's +0x90 vec3.
void CScnEnvLgtCtrl::scnLgtRefreshEntryFade(const CScnEnvLgtCtrlLgtEntry* item) {
    const CScnEnvLgtCtrlScanRow* cur = NULL;
    const CScnEnvLgtCtrlScanRow* prev = NULL;
    int row = 0;
    int count = item->count;
    const CScnEnvLgtCtrlScanRow* key = &this->mLgtKeys[item->start];
    for (int i = 0; i < count; i++, key++) {
        if (key->mTime * 60 > this->field_0xA8) {
            break;
        }
        prev = cur;
        cur = key;
        row = i + 1;
    }
    CScnEnvLgtCtrlLgtItem20* dst = &this->mItems[item->sel20];
    dst->mFlags.reset(5);
    f32 weight;
    f32 t = 0.0f;
    f32 u = t;
    ml::CCol3 color;
    ml::CCol3 flash;
    if (cur != NULL) {
        int fade = cur->mFade;
        int fadeEnd = (cur->mTime + fade) * 60;
        if (fadeEnd > this->field_0xA8) {
            t = (f32)(fadeEnd - this->field_0xA8) / (f32)(fade * 60);
            u = 1.0f - t;
            color.set(cur->mColor.r, cur->mColor.g, cur->mColor.b);
            color *= u;
            weight = cur->f * u;
            if (dst->mFlags.test(2) && row == 1) {
                // First key while a flash runs: the flash starts from the grey of the colour.
                dst->mFlags.set(4);
                flash.r = flash.g = flash.b = (1.0f / 3.0f) * (color.r + color.g + color.b);
                if (prev != NULL) {
                    flash.r += prev->mColor.r * t;
                    flash.g += prev->mColor.g * t;
                    flash.b += prev->mColor.b * t;
                } else {
                    flash.r += item->mColor.r * t;
                    flash.g += item->mColor.g * t;
                    flash.b += item->mColor.b * t;
                }
            }
            if (prev != NULL) {
                color.r += prev->mColor.r * t;
                color.g += prev->mColor.g * t;
                color.b += prev->mColor.b * t;
                weight += prev->f * t;
            } else {
                color.r += item->mColor.r * t;
                color.g += item->mColor.g * t;
                color.b += item->mColor.b * t;
                weight += item->weight * t;
            }
        } else {
            color.set(cur->mColor.r, cur->mColor.g, cur->mColor.b);
            weight = cur->f;
            if (dst->mFlags.test(2) && row == 1) {
                dst->mFlags.set(4);
                flash.r = flash.g = flash.b = (1.0f / 3.0f) * (color.r + color.g + color.b);
            }
            if (cur->mFlags & 1) {
                dst->mFlags.set(1);
            }
        }
    } else {
        color.set(item->mColor.r, item->mColor.g, item->mColor.b);
        weight = item->weight;
        if (weight == 0.0f) {
            dst->mFlags.set(1);
        }
    }
    if ((this->field_0x04 & 0x18) && (item->flags & 0x003C0000)) {
        int blended = 0;
        if (this->field_0x04 & 8) {
            int slot = this->field_0xBE;
            if (item->flags & (0x40000 << slot)) {
                int n = 0;
                // Column = number of enabled slots below this one, as in scnLgtWalkFogGateEntry.
                for (int k = 0; k < slot; k++) {
                    if (slot == k) {
                        break;
                    }
                    if (item->flags & (0x40000 << k)) {
                        n++;
                    }
                }
                n = n * 16u; // words per slot: 4 rows of 4
                const f32* cell;
                const f32* rows = &this->mBlendRows[item->rowBase + n];
                cell = &rows[row * 4];
                color.r = cell[0];
                color.g = cell[1];
                color.b = cell[2];
                weight = cell[3];
                if (t != 0.0f) {
                    cell = &rows[(row - 1) * 4];
                    color *= u;
                    weight *= u;
                    color.r += cell[0] * t;
                    color.g += cell[1] * t;
                    color.b += cell[2] * t;
                    weight += cell[3] * t;
                }
                this->field_0x04 |= 0x10;
                blended = 1;
            }
        }
        f32 w = this->field_0xC0;
        if (w >= 1.0f) {
            if (!blended) {
                this->field_0x04 &= ~0x10;
            }
            if (dst->mFlags.test(4)) {
                this->mColor90 = color;
                dst->mFlags.reset(4);
            }
        } else {
            f32 rem = 1.0f - w;
            const CScnEnvLgtCtrlLgtItem20* old = &this->mPrevItems[item->sel22];
            weight *= w;
            weight += rem * old->f;
            color *= w;
            color += old->mColor * rem;
            if (dst->mFlags.test(4)) {
                if (this->field_0x04 & 8) {
                    flash = color * w;
                } else {
                    flash *= w;
                }
                flash += this->mColor9C * rem;
            }
        }
    }
    dst->mColor = color;
    dst->f = weight;
    if (dst->mFlags.test(4)) {
        this->mColor90 = flash;
    }
}

// scnLgtBlendRow5 (us-804c8e84): copy the 5-float row selected by (r7, r8) out
// of the light-row array at +0x50 into three outputs (vec3 -> r4, row[3] ->
// r5, row[4] -> r6). Unless the caller's prevWeight equals the shared .sdata2
// constant, scale the outputs by scale and blend in the previous row (r8-1)
// scaled by prevWeight (fmadds).
void CScnEnvLgtCtrl::scnLgtBlendRow5(f32* out4, f32* out5, f32* out6,
                   f32 prevWeight, f32 scale, u32 col, u32 rowIdx) {
    f32 v = 0.0f;
    const f32* row = this->mBlendRows + col + rowIdx * 5;
    f32 x = row[0];
    f32 y;
    f32 z;
    z = row[2];
    y = row[1];
    out4[1] = y;
    out4[0] = x;
    out4[2] = z;
    out5[0] = row[3];
    out6[0] = row[4];
    if (v == prevWeight) return;
    // computed before the output rescale so the base/offset math schedules
    // with the first blend block (retail subi/mulli/add right after beqlr)
    const f32* prev = this->mBlendRows + col + (rowIdx - 1) * 5;
    out5[0] *= scale;
    out6[0] *= scale;
    out4[0] *= scale;
    out4[1] *= scale;
    out4[2] *= scale;
    out4[0] += prev[0] * prevWeight;
    out4[1] += prev[1] * prevWeight;
    out4[2] += prev[2] * prevWeight;
    out5[0] += prev[3] * prevWeight;
    out6[0] += prev[4] * prevWeight;
}

// scnLgtWalkFogGateEntry (us-804c8ab0): blend one fog-gate entry into its
// +0x10 fog row. The entry's keyframes (self+0x44) are walked up to the +0xA8
// bound; the newest active key fades in over fade*60 frames from the previous
// key (or the entry's own defaults). Flag bit 3 then pulls the per-slot row
// out of the +0x50 table (scnLgtBlendRow5), and a +0xC0 weight below 1.0
// mixes in the saved +0x1C row.
void CScnEnvLgtCtrl::scnLgtWalkFogGateEntry(const CScnEnvLgtCtrlFogEnt* ent) {
    const CScnEnvLgtCtrlFogKey* cur = NULL;
    const CScnEnvLgtCtrlFogKey* prev = NULL;
    int row = 0;
    const CScnEnvLgtCtrlFogKey* key = &this->mFogKeys[ent->keyStart];
    int count = ent->keyCount;
    int i;
    for (i = 0; i < count; i++, key++) {
        if (key->time * 60 > this->field_0xA8) {
            break;
        }
        prev = cur;
        cur = key;
        row = i + 1;
    }
    CScnEnvLgtCtrlRow1C* dst = &this->mFogRows[ent->idxSrc];
    f32 t = 0.0f;
    f32 u = t;
    ml::CCol3 color;
    f32 start;
    f32 end;
    if (cur != NULL) {
        int fade = cur->fade;
        int fadeEnd = (cur->time + fade) * 60;
        if (fadeEnd > this->field_0xA8) {
            t = (f32)(fadeEnd - this->field_0xA8) / (f32)(fade * 60);
            u = 1.0f - t;
            color.set(cur->color.r, cur->color.g, cur->color.b);
            start = cur->start * u;
            end = cur->end * u;
            color *= u;
            if (prev != NULL) {
                color.r += prev->color.r * t;
                color.g += prev->color.g * t;
                color.b += prev->color.b * t;
                start += prev->start * t;
                end += prev->end * t;
            } else {
                color.r += ent->color.r * t;
                color.g += ent->color.g * t;
                color.b += ent->color.b * t;
                start += ent->start * t;
                end += ent->end * t;
            }
        } else {
            color.set(cur->color.r, cur->color.g, cur->color.b);
            start = cur->start;
            end = cur->end;
        }
    } else {
        color.set(ent->color.r, ent->color.g, ent->color.b);
        start = ent->start;
        end = ent->end;
    }
    u32 flags = this->field_0x04;
    if ((flags & 0x28) && (ent->flags & 0x1E)) {
        int slot;
        int blended = 0;
        if (flags & 8) {
            slot = this->field_0xBE;
            if (ent->flags & (2 << slot)) {
                int n = 0;
                // Column = number of enabled slots below this one. Retail
                // reloads the flags word through the raw entry pointer on
                // every pass and keeps the redundant slot == k exit.
                for (int k = 0; k < slot; k++) {
                    if (slot == k) {
                        break;
                    }
                    if (ent->flags & (2 << k)) {
                        n++;
                    }
                }
                n = n * 20u; // words per slot: 4 rows of 5
                scnLgtBlendRow5(&color.r, &start, &end, t, u, ent->colBase + n, row);
                this->field_0x04 |= 0x20;
                blended = 1;
            }
        }
        f32 w = this->field_0xC0;
        if (w >= 1.0f) {
            if (!blended) {
                this->field_0x04 &= ~0x20;
            }
        } else {
            f32 rem = 1.0f - w;
            CScnEnvLgtCtrlRow1C* old = &this->mPrevFogRows[ent->idxDst];
            color.r *= w;
            color.g *= w;
            color.b *= w;
            start *= w;
            end *= w;
            ml::CCol3 tmp = old->mColor * rem;
            color.r += tmp.r;
            color.g += tmp.g;
            color.b += tmp.b;
            start += rem * old->field_0x0C;
            end += rem * old->field_0x10;
        }
    }
    dst->mColor = color;
    dst->field_0x0C = start;
    dst->field_0x10 = end;
}

// us-804c8f60: fog refresh.
void CScnEnvLgtCtrl::scnLgtRefreshFogList(nw4r::g3d::ScnRoot* root, u32 flag) {
    if (this->mFogCtl == NULL) return;
    const CScnEnvLgtCtrlFogEnt* ent = (const CScnEnvLgtCtrlFogEnt*)(this->mResource + this->mFogCtl->mOffset);
    int count = this->mFogCtl->mCount;
    for (int i = 0; i < count; i++, ent++) {
        nw4r::g3d::Fog fog = root->GetFog(ent->fogIdx);
        CScnEnvLgtCtrlRow1C* row = &this->mFogRows[ent->idxSrc];
        fog.SetFogColor(row->mColor);
        f32 end = row->field_0x10;
        f32 start = row->field_0x0C;
        fog.SetZ(start, end);
        if (!(row->field_0x18 & 1)) {
            GXFogType type;
            fog.GetFog(&type, NULL, NULL, NULL, NULL, NULL);
            row->mFogType = type;
            row->field_0x18 |= 1;
        } else {
            fog.SetFogType(row->mFogType);
        }
    }
    if (this->mFogCtl->mFlags & 1) {
        nw4r::g3d::Fog fogA = root->GetFog(this->mFogCtl->mFogCount);
        fogA.GetFog(&this->mFog.mType[0], &this->mFog.mStart[0], &this->mFog.mEnd[0], NULL, NULL,
                    &this->mFog.mColor[0]);
        nw4r::g3d::Fog fogB = root->GetFog(0);
        fogB.GetFog(&this->mFog.mType[1], &this->mFog.mStart[1], &this->mFog.mEnd[1], NULL, NULL,
                    &this->mFog.mColor[1]);
        if (flag != 0) {
            for (int i = 0; i < 2; i++) {
                int lum = (int)(0.298912f * this->mFog.mColor[i].r + 0.586611f * this->mFog.mColor[i].g +
                                0.114477f * this->mFog.mColor[i].b);
                if (lum > 255) lum = 255;
                this->mFog.mColor[i].r = lum;
                this->mFog.mColor[i].g = lum;
                this->mFog.mColor[i].b = lum;
            }
        }
    }
}

bool CScnEnvLgtCtrl::scnLgtReadLightDataWords(ml::CCol4* out) const {
    if (this->field_0x04 & 0x200) {
        *out = this->mAmb54;
        return true;
    }
    return false;
}

bool CScnEnvLgtCtrl::scnLgtReadLightDataRaw(ml::CCol4* out) const {
    if (this->field_0x04 & 0x400) {
        *out = this->mAmb64;
        return true;
    }
    return false;
}

// Push the light view's ambient color triple into CScnEnvLgtData::mAmbColorBase.
// Outermost flag (mFlags bit 0) picks between the view's +0x64 triple (bit 0x400)
// and its +0x54 triple (bit 0x200); each path early-returns when its bit is clear.
void CScnEnvLgtCtrl::scnLgtCopyAmbBase(CScnEnvLgtData* data) {
    if (data->isFlag(1)) {
        if (this->field_0x04 & 0x400) {
            data->mAmbColorBase[0] = this->mAmb64.r;
            data->mAmbColorBase[1] = this->mAmb64.g;
            data->mAmbColorBase[2] = this->mAmb64.b;
        }
    } else if (this->field_0x04 & 0x200) {
        data->mAmbColorBase[0] = this->mAmb54.r;
        data->mAmbColorBase[1] = this->mAmb54.g;
        data->mAmbColorBase[2] = this->mAmb54.b;
    }
}

// scnLgtRefreshSlot (us-804c93c8): refresh the current light slot. When
// this->field_0xAC (the light-count cap) does not exceed the new index r6,
// return the stored +0xE4 slot field unchanged. Otherwise record the index,
// the r5 color triple and radiusBias, then (when the +0x484 bit-0 path is selected
// and the +0x30 control exists) optionally refresh the control via
// scnLgtPushSlotLights and recompute the slot field via scnLgtRecomputeSlotField; the
// +0x8000 flag is set around the recompute on the bit-0-clear path. The
// return value is the recomputed slot field, or the original r6 when no
// recompute ran.
u32 CScnEnvLgtCtrl::scnLgtRefreshSlot(CScnEnvLgtData* data, const ml::CVec3* pos, u32 index, float radiusBias) {
    if (this->field_0xAC <= (s32)index) {
        return this->field_0xE4;
    }
    u32 ret = index;
    this->field_0xEC = radiusBias;
    this->field_0xE4 = index;
    this->mPos = *pos;
    if (data->isFlag(1)) {
        if (this->mLgtCtl != 0) {
            if (this->field_0x04 & 0x1000) {
                scnLgtPushSlotLights(data->mLights, 1);
            }
            ret = scnLgtRecomputeSlotField(&data->mLights[this->field_0xE4], 3, 1);
        }
    } else {
        if (this->mLgtCtl != 0) {
            if (this->field_0x04 & 0x800) {
                scnLgtPushSlotLights(data->mLights, 0);
            }
            this->field_0x04 |= 0x8000;
            ret = scnLgtRecomputeSlotField(&data->mLights[this->field_0xE4], 0, 1);
            this->field_0x04 &= ~0x8000;
        }
    }
    return ret;
}


// scnLgtPushFogView0 (us-804c94dc): push fog view 0 into the scene root's fog
// slot 0. Gated by the +0x40 fog-enable object's bit 0; the FogData fields
// (type/color/start/end) come from mFog view 0 (+0xF8/+0xF0/+0x100/+0x108).
void CScnEnvLgtCtrl::scnLgtPushFogView0(nw4r::g3d::ScnRoot* root) {
    const CScnEnvLgtCtrlFogGate* gate = this->mFogCtl;
    if (gate != NULL && (gate->mFlags & 1)) {
        nw4r::g3d::Fog fog = root->GetFog(0);
        fog.SetFogType(this->mFog.mType[0]);
        fog.SetFogColor(this->mFog.mColor[0]);
        fog.SetZ(this->mFog.mStart[0], this->mFog.mEnd[0]);
        nw4r::g3d::G3DState::SetFog(fog, 0);
    }
}

// scnLgtPushFogView1 (us-804c9630): mirror of scnLgtPushFogView0 pushing fog view 1
// (+0xF4/+0xFC/+0x104/+0x10C).
void CScnEnvLgtCtrl::scnLgtPushFogView1(nw4r::g3d::ScnRoot* root) {
    const CScnEnvLgtCtrlFogGate* gate = this->mFogCtl;
    if (gate != NULL && (gate->mFlags & 1)) {
        nw4r::g3d::Fog fog = root->GetFog(0);
        fog.SetFogType(this->mFog.mType[1]);
        fog.SetFogColor(this->mFog.mColor[1]);
        fog.SetZ(this->mFog.mStart[1], this->mFog.mEnd[1]);
        nw4r::g3d::G3DState::SetFog(fog, 0);
    }
}

// scnLgtPushFogSlot0 (us-804c9784): push this controller's fog state into the
// scene root's fog slot 0 when the +0x40 gate permits it. The fog type word
// (view 0/1 of mFog.mType) is selected by the sign of f; the color bytes at
// mFog.mColor are converted from bytes and blended between view 0 and view 1
// by t = 1.0 - f, clamped to the shared ceiling; start/end get the same
// blend from mFog.mStart/mEnd. The fog slot is asserted free (Panic when a
// fog already exists) before every store.
void CScnEnvLgtCtrl::scnLgtPushFogSlot0(nw4r::g3d::ScnRoot* root, float f) {
    if (this->mFogCtl != NULL && (this->mFogCtl->mFlags & 1)) {
        nw4r::g3d::Fog fog = root->GetFog(0);
        if (f <= 0.0f) {
            fog.SetFogType(this->mFog.mType[0]);
        } else {
            fog.SetFogType(this->mFog.mType[1]);
        }
        f32 t = 1.0f - f;
        f32 r = this->mFog.mColor[0].r * f + this->mFog.mColor[1].r * t;
        f32 g = this->mFog.mColor[0].g * f + this->mFog.mColor[1].g * t;
        f32 b = this->mFog.mColor[0].b * f + this->mFog.mColor[1].b * t;
        if (r > 255.0f) r = 255.0f;
        if (g > 255.0f) g = 255.0f;
        if (b > 255.0f) b = 255.0f;
        GXColor col = {0, 0, 0, 255};
        col.r = (u8)r;
        col.g = (u8)g;
        col.b = (u8)b;
        fog.SetFogColor(col);
        f32 start = this->mFog.mStart[0] * f + this->mFog.mStart[1] * t;
        f32 end = this->mFog.mEnd[0] * f + this->mFog.mEnd[1] * t;
        fog.SetZ(start, end);
        nw4r::g3d::G3DState::SetFog(fog, 0);
    }
}

// scnLgtBindType1Entry (us-804c9a34): when the light-count control at +0x48 exists
// and +0x04 bit 0 is set, scan the 0xd8-byte entry array at +0x14 for the
// first entry whose u16 type word is 1, hand it to scnLgtFillTargetBack and toggle
// the blend filter's mFlags bit 1 on the result; return 1 on a hit, 0 otherwise. The loop
// keeps the byte-offset (off) and index (i) double induction so MWCC emits
// the add-for-the-type-check / mulli-for-the-call pair like retail.
int CScnEnvLgtCtrl::scnLgtBindType1Entry(CScnBlend* blend, int row) {
    const CScnEnvLgtCtrlLgtCtl* ctl = this->mTypeCtl;
    if (ctl != 0 && (this->field_0x04 & 1)) {
        u32 off = 0;
        u32 count = ctl->mCount;
        u32 i = 0;
        for (; i < count; off += 0xd8, i++) {
            if (this->mTypeEntries[i].field_0x02 == 1) {
                // Forward the caller's row value (retail leaves r5 undefined
                // at this call - both sides treat it as don't-care).
                if (this->mTypeEntries[i].scnLgtFillTargetBack(blend, row)) {
                    blend->mFlags.set(2);
                } else {
                    blend->mFlags.reset(2);
                }
                return 1;
            }
        }
    }
    return 0;
}

// scnLgtBindType2Entry (us-804c9aec): twin of scnLgtBindType1Entry with +0x04 bit 1 as
// the guard, u16 type word 2 as the selector, scnLgtFillTargetFront as the dispatch
// and the scene bloom's mFlags bit 0 toggled on the result.
int CScnEnvLgtCtrl::scnLgtBindType2Entry(CScnBloomView* view, int row) {
    const CScnEnvLgtCtrlLgtCtl* ctl = this->mTypeCtl;
    if (ctl != 0 && (this->field_0x04 & 2)) {
        u32 off = 0;
        u32 count = ctl->mCount;
        u32 i = 0;
        for (; i < count; off += 0xd8, i++) {
            if (this->mTypeEntries[i].field_0x02 == 2) {
                // See scnLgtBindType1Entry: forward the caller's row value.
                if (this->mTypeEntries[i].scnLgtFillTargetFront(view, row)) {
                    view->mFlags |= 1;
                } else {
                    view->mFlags &= ~1;
                }
                return 1;
            }
        }
    }
    return 0;
}

// scnLgtBindType3Entry (us-804c9ba4): twin of scnLgtBindType1Entry with +0x04 bit 2 as
// the guard, u16 type word 3 as the selector, scnLgtFillTargetFront as the dispatch
// and the bloom filter's CScnFilter::mFlags bit 1 toggled on the result.
int CScnEnvLgtCtrl::scnLgtBindType3Entry(CScnBloom* bloom, int row) {
    const CScnEnvLgtCtrlLgtCtl* ctl = this->mTypeCtl;
    if (ctl != 0 && (this->field_0x04 & 4)) {
        u32 off = 0;
        u32 count = ctl->mCount;
        u32 i = 0;
        for (; i < count; off += 0xd8, i++) {
            if (this->mTypeEntries[i].field_0x02 == 3) {
                // See scnLgtBindType1Entry: forward the caller's row value.
                if (this->mTypeEntries[i].scnLgtFillTargetFront(bloom, row)) {
                    bloom->mFlags.set(2);
                } else {
                    bloom->mFlags.reset(2);
                }
                return 1;
            }
        }
    }
    return 0;
}

// scnLgtSetFlashSlot (us-804c9c5c): toggle the +0x04 bit-0x8 light-control flag
// (set when r4 != 0, clear otherwise) and update the s16 slot index at
// +0xBE (clamped to 1 when r4 != 0). Both paths run a light refresh through
// scnLgtRefreshLightRows when +0x04 bit 0x40 is set - the bit-0x8-set path only when
// the stored +0xBE index differs from the new one - and otherwise reset the
// +0xC0 color to the shared .sdata2 constant. Then the +0xC0/+0xC4 color
// pair is derived from duration (B014/duration, or both set to B014 when duration equals the
// 1.0 constant).

void CScnEnvLgtCtrl::scnLgtSetFlashSlot(int enable, int slot, float duration) {
    if (enable != 0) {
        if (slot >= 2) slot = 1;
        u32 flags = this->field_0x04;
        if (flags & 0x40) {
            if (flags & 0x8) {
                if (slot != this->field_0xBE) {
                    scnLgtRefreshLightRows();
                }
            } else {
                scnLgtRefreshLightRows();
            }
        } else {
            this->field_0xC0 = 1.0f;
        }
        this->field_0xBE = slot;
        this->field_0x04 |= 0x8;
    } else {
        u32 flags = this->field_0x04;
        if (flags & 0x40) {
            if (flags & 0x8) {
                scnLgtRefreshLightRows();
            }
        } else {
            this->field_0xC0 = 1.0f;
        }
        this->field_0x04 &= ~0x8;
    }
    f32 z = 0.0f;
    if (duration != z) {
        this->field_0xC4 = 1.0f / duration;
    } else {
        f32 v = 1.0f;
        this->field_0xC0 = v;
        this->field_0xC4 = v;
    }
}


// Set/clear one bit in the +0x28 bit array. bit is validated < 0x140 (320 bits);
// `clear` non-zero clears the bit (andc), zero sets it (or).
void CScnEnvLgtCtrl::scnLgtSetLightBit(int bit, int clear) {
    u32* arr = this->mOffBits;
    if (arr == 0) return;
    if (bit >= 0x140) return;
    if (clear != 0) {
        arr[bit >> 5] &= ~(1u << (bit & 31));
    } else {
        arr[bit >> 5] |= (1u << (bit & 31));
    }
}

// scnLgtStartFlash (us-804c9dc8): update the light-flash state. With +0x04 bit
// 0x4000 set, re-dispatch the stored s16 slot index through the controller
// vtable slot 0x70; then clear +0x04 bits 0xC000 and, unless duration exceeds the
// shared .sdata2 bound, dispatch v26(r4, r5) and reset +0xBC to -1.
// Otherwise store the new slot index, dispatch v26((s16)r4, 1), reset the
// +0xB0/+0xB4/+0xB8 timers and record the direction bit (0x2000 when
// r5 != 0, else 0x4000).
void CScnEnvLgtCtrl::scnLgtStartFlash(int slot, int dir, float duration) {
    if (this->field_0x04 & 0x4000) {
        scnLgtSetLightBit(this->field_0xBC, 0);
    }
    f32 v = 0.0f;
    this->field_0x04 &= ~0x6000;
    if (duration <= v) {
        scnLgtSetLightBit(slot, dir);
        this->field_0xBC = -1;
    } else {
        this->field_0xBC = slot;
        scnLgtSetLightBit((s16)slot, 1);
        f32 w = 0.0f;
        this->field_0xB0 = w;
        this->field_0xB4 = duration;
        this->field_0xB8 = w;
        if (dir != 0) {
            this->field_0x04 |= 0x2000;
        } else {
            this->field_0x04 |= 0x4000;
        }
    }
}


void CScnEnvLgtCtrl::scnLgtGetFogCount(u32* out) {
    const CScnEnvLgtCtrlFogGate* gate = this->mFogCtl;
    if (gate == nullptr) return;
    if (!(gate->mFlags & 1)) return;
    *out = gate->mFogCount;
}

// scnLgtSetSlotBits (us-804c9efc): set/clear one of two light-control flag bits
// on the controller (0x1000 when r5 != 0, else 0x800); r4 selects set vs
// clear. No-op while the light-slot array at +0x24 is not yet allocated.
void CScnEnvLgtCtrl::scnLgtSetSlotBits(int set, int bit) {
    if (this->mSlots == 0) return;
    if (bit != 0) {
        if (set != 0)
            this->field_0x04 |= 0x1000;
        else
            this->field_0x04 &= ~0x1000;
    } else {
        if (set != 0)
            this->field_0x04 |= 0x800;
        else
            this->field_0x04 &= ~0x800;
    }
}

// scnLgtWriteSlotVecs (us-804c9f60): write two vec3s (r7 -> +0x00, r6 -> +0x18)
// into the selected light slot (same index math as scnLgtClearSlotEn) and poke
// the slot's +0x28 flags: set bit 0, clear bit 1. The member accesses are
// written as this->mSlots[r5] each time: the stores through the slot
// alias the field, so MWCC reloads the base after each (as retail does).
void CScnEnvLgtCtrl::scnLgtWriteSlotVecs(int unit, int sub,
                   const ml::CVec3* pos,
                   const ml::CCol3* color) {
    if (this->mSlots == 0) return;
    if (sub > 1) sub = 0;
    sub += ((-unit | unit) >> 31) & 2;
    this->mSlots[sub].mColor = *color;
    this->mSlots[sub].field_0x18 = *pos;
    this->mSlots[sub].field_0x28 |= 0x1;
    this->mSlots[sub].field_0x28 &= ~0x2;
}

// scnLgtWriteSlotScale (us-804c9ff8): same slot-index math as scnLgtWriteSlotVecs with a
// third flavor: the r6 vec3 is copied to both +0x00 and +0x0C, the +0x18
// triple is set to a zero vector built on the stack, the +0x24 word receives
// radius and the +0x28 flags get bits 0 and 1 set.
void CScnEnvLgtCtrl::scnLgtWriteSlotScale(int unit, int sub,
                   const ml::CCol3* color, float radius) {
    if (this->mSlots == 0) return;
    if (sub > 1) sub = 0;
    f32 v = 0.0f;
    sub += ((-unit | unit) >> 31) & 2;
    // explicit base refetch per member block: the stores through the slot
    // alias field_0x24, so retail reloads and re-adds the stride each time
    CScnEnvLgtCtrlLgtSlot* slot = &this->mSlots[sub];
    slot->mColor = *color;
    slot = &this->mSlots[sub];
    slot->mBaseColor = *color;
    slot = &this->mSlots[sub];
    // A stack ml::CVec3 (x/y/z at sp+0x8/0xc/0x10) copied bitwise: the
    // stfs-to-stack then lwz/stw word copy retail shows.
    ml::CVec3 pos(v, v, v);
    slot->field_0x18 = pos;
    slot = &this->mSlots[sub];
    slot->field_0x24 = radius;
    slot = &this->mSlots[sub];
    slot->field_0x28 |= 0x1;
    slot = &this->mSlots[sub];
    slot->field_0x28 |= 0x2;
}

// Clear bit 0 of a light slot's +0x28 flags. Slot index: r5 clamped to 0..1,
// plus 2 when r4 is non-zero (the (r4 | -r4) >> 31 idiom yields -1 iff r4 != 0).
void CScnEnvLgtCtrl::scnLgtClearSlotEn(int unit, int sub) {
    CScnEnvLgtCtrlLgtSlot* slot = this->mSlots;
    if (slot == 0) return;
    if (sub > 1) sub = 0;
    sub += ((-unit | unit) >> 31) & 2;
    slot[sub].field_0x28 &= 0xFFFE;
}

// Set bit 2 of a light slot's +0x28 flags and write the three u16 params at
// +0x2A..+0x2E (curve values: base + idx*60, base + idx*60, and a raw u16).
void CScnEnvLgtCtrl::scnLgtSetSlotCurve(int unit, int sub, int base0, int idx0, int base1, int idx1, int raw) {
    CScnEnvLgtCtrlLgtSlot* slot = this->mSlots;
    if (slot == 0) return;
    if (sub > 1) sub = 0;
    sub += ((-unit | unit) >> 31) & 2;
    CScnEnvLgtCtrlLgtSlot* cur = &slot[sub];
    cur->field_0x28 |= 0x4;
    cur->field_0x2A = (u16)(idx0 + base0 * 0x3C);
    cur->field_0x2C = (u16)(idx1 + base1 * 0x3C);
    cur->field_0x2E = (u16)raw;
}

// Clear bit 2 of a light slot's +0x28 flags (same slot-index math as scnLgtClearSlotEn).
void CScnEnvLgtCtrl::scnLgtClrSlotCurve(int unit, int sub) {
    CScnEnvLgtCtrlLgtSlot* slot = this->mSlots;
    if (slot == 0) return;
    if (sub > 1) sub = 0;
    sub += ((-unit | unit) >> 31) & 2;
    slot[sub].field_0x28 &= 0xFFFB;
}

// scnLgtToggleItemBit (us-804ca1b0): walk the 0x3C-stride parameter array at
// field_0x2C + mOffset for the first entry with bit 15 set; poke bit 1 of
// the item row (0x14-stride from +0x0C) selected by the entry's u16 index:
// set when r4 != 0, clear otherwise. The two loops are duplicated in the
// source so MWCC emits the two identical retail walk bodies (the branch on
// r4 happens before either walk's setup).
void CScnEnvLgtCtrl::scnLgtToggleItemBit(int set) {
    const CScnEnvLgtCtrlCtorCtl* ctl = this->mLgtCtl;
    if (ctl == 0) return;
    if (set != 0) {
        u32 off = ctl->mBaseB;
        const CScnEnvLgtCtrlLgtEntry3C* p =
            (const CScnEnvLgtCtrlLgtEntry3C*)(this->mResource + off);
        u32 count = ctl->mCountB;
        for (u32 i = 0; i < count; i++, p++) {
            if (p->mLight.flags & 0x10000) {
                u32 idx = p->mLight.sel20;
                CScnEnvLgtCtrlLgtItem20* item =
                    &this->mItems[idx];
                item->mFlags.set(2);
                return;
            }
        }
    } else {
        u32 off = ctl->mBaseB;
        const CScnEnvLgtCtrlLgtEntry3C* p =
            (const CScnEnvLgtCtrlLgtEntry3C*)(this->mResource + off);
        u32 count = ctl->mCountB;
        for (u32 i = 0; i < count; i++, p++) {
            if (p->mLight.flags & 0x10000) {
                u32 idx = p->mLight.sel20;
                CScnEnvLgtCtrlLgtItem20* item =
                    &this->mItems[idx];
                item->mFlags.reset(2);
                return;
            }
        }
    }
}

// Flat retail name; defined later in this TU (row refresh per 0xD8 entry).

// scnLgtRefreshLightRows (us-804ca26c): per-frame light-row refresh. Walks the four
// control sub-arrays (strides 0x30/0x3C/0x50/0x64): entries whose flags have
// any of bits 10-13 set copy their indexed 0x14-byte source row
// (self+0x0C array) into the destination row (self+0x18 array), and when the
// copied row's flag word has bit 30 set the +0x90 color triple rotates into
// +0x9C. Then walks the fog-gate's entry list (+0x3C stride, bits 27-30)
// copying 0x1C rows between the self+0x10 / self+0x1C arrays, and finally
// calls scnLgtCopyPrevRows on every 0xD8 entry of the +0x14 array before storing
// the shared constant into +0xC0.
void CScnEnvLgtCtrl::scnLgtRefreshLightRows() {
    const CScnEnvLgtCtrlLgtItem20* src;
    CScnEnvLgtCtrlLgtItem20* dst;
    if (this->mLgtCtl != NULL) {
        const CScnEnvLgtCtrlLgtEntry30* eA = (const CScnEnvLgtCtrlLgtEntry30*)(this->mResource + this->mLgtCtl->mBaseA);
        for (u32 i = 0; i < this->mLgtCtl->mCountA; i++, eA++) {
            if (eA->mLight.flags & 0x003C0000) {
                dst = &this->mPrevItems[eA->mLight.sel22];
                src = &this->mItems[eA->mLight.sel20];
                *dst = *src;
                if (src->mFlags.test(2)) {
                    this->mColor9C = this->mColor90;
                }
            }
        }
        const CScnEnvLgtCtrlLgtEntry3C* eB = (const CScnEnvLgtCtrlLgtEntry3C*)(this->mResource + this->mLgtCtl->mBaseB);
        for (u32 i = 0; i < this->mLgtCtl->mCountB; i++, eB++) {
            if (eB->mLight.flags & 0x003C0000) {
                dst = &this->mPrevItems[eB->mLight.sel22];
                src = &this->mItems[eB->mLight.sel20];
                *dst = *src;
                if (src->mFlags.test(2)) {
                    this->mColor9C = this->mColor90;
                }
            }
        }
        const CScnEnvLgtCtrlLgtEntry50* eC = (const CScnEnvLgtCtrlLgtEntry50*)(this->mResource + this->mLgtCtl->mBaseC);
        for (u32 i = 0; i < this->mLgtCtl->mCountC; i++, eC++) {
            if (eC->mPoint.mLight.flags & 0x003C0000) {
                dst = &this->mPrevItems[eC->mPoint.mLight.sel22];
                src = &this->mItems[eC->mPoint.mLight.sel20];
                *dst = *src;
                if (src->mFlags.test(2)) {
                    this->mColor9C = this->mColor90;
                }
            }
        }
        const CScnEnvLgtCtrlLgtEntry64* eD = (const CScnEnvLgtCtrlLgtEntry64*)(this->mResource + this->mLgtCtl->mBaseD);
        for (u32 i = 0; i < this->mLgtCtl->mCountD; i++, eD++) {
            if (eD->mPoint.mLight.flags & 0x003C0000) {
                dst = &this->mPrevItems[eD->mPoint.mLight.sel22];
                src = &this->mItems[eD->mPoint.mLight.sel20];
                *dst = *src;
                if (src->mFlags.test(2)) {
                    this->mColor9C = this->mColor90;
                }
            }
        }
    }
    if (this->mFogCtl != NULL) {
        const CScnEnvLgtCtrlFogEnt* fog = (const CScnEnvLgtCtrlFogEnt*)(this->mResource + this->mFogCtl->mOffset);
        int count = this->mFogCtl->mCount;
        for (int i = 0; i < count; i++, fog++) {
            if (fog->flags & 0x1E) {
                CScnEnvLgtCtrlRow1C* dst = &this->mPrevFogRows[fog->idxDst];
                CScnEnvLgtCtrlRow1C* src = &this->mFogRows[fog->idxSrc];
                *dst = *src;
            }
        }
    }
    if (this->mTypeCtl != NULL) {
        for (u32 i = 0; i < this->mTypeCtl->mCount; i++) {
            this->mTypeEntries[i].scnLgtCopyPrevRows();
        }
    }
    this->field_0xC0 = 0.0f;
}

u32 CScnEnvLgtCtrl::scnLgtRecomputeSlotField(CLight* light, u32 slot,
                                                    u32 reset) {
    this->field_0xE0 = reset;
    this->field_0xDC = 1 << slot;
    const CScnEnvLgtCtrlLgtEntry3C* ent =
        (const CScnEnvLgtCtrlLgtEntry3C*)(this->mResource +
                                   this->mLgtCtl->mBaseB);
    for (u32 i = 0; i < this->mLgtCtl->mCountB;
         i++, ent++) {
        int idx = ent->mLight.id;
        if (this->mOffBits[idx >> 5] & (1 << (idx & 31))) continue;
        if (!(ent->mLight.flags & this->field_0xDC)) continue;
        if (scnLgtApplyLightCmd(light, ent)) {
            this->field_0x130[this->field_0xE4] = 0.0f;
            light++;
            this->field_0xE4++;
            if (this->field_0xAC <= this->field_0xE4) {
                return this->field_0xE4;
            }
        }
    }
    const CScnEnvLgtCtrlLgtGate* gate = this->mSpheres;
    if (gate != NULL) {
        this->field_0xE8 = this->field_0xE4;
        scnLgtRankGateLights(gate);
        const CScnEnvLgtCtrlCtorCtl* ctl = this->mLgtCtl;
        const CScnEnvLgtCtrlLgtEntry50* rows50 =
            (const CScnEnvLgtCtrlLgtEntry50*)(this->mResource + ctl->mBaseC);
        const CScnEnvLgtCtrlLgtEntry64* rows64 =
            (const CScnEnvLgtCtrlLgtEntry64*)(this->mResource + ctl->mBaseD);
        for (int i = this->field_0xE8; i < this->field_0xE4; i++) {
            if (this->field_0x160[i] != 0) {
                const CScnEnvLgtCtrlLgtEntry64* row = &rows64[this->field_0x150[i]];
                f32 d2 = this->field_0x110[i];
                f32 scale = 1.0f;
                f32 inner = this->field_0xEC + row->mPoint.inner;
                if (inner * inner < d2) {
                    f32 dist = nw4r::math::FSqrt(d2);
                    scale = (row->mPoint.outer + this->field_0xEC - dist) /
                            (row->mPoint.outer - row->mPoint.inner);
                }
                if (scnLgtApplyLightCmdEx(light, row, scale)) light++;
            } else {
                const CScnEnvLgtCtrlLgtEntry50* row = &rows50[this->field_0x150[i]];
                f32 d2 = this->field_0x110[i];
                f32 scale = 1.0f;
                f32 inner = this->field_0xEC + row->mPoint.inner;
                if (inner * inner < d2) {
                    f32 dist = nw4r::math::FSqrt(d2);
                    scale = (row->mPoint.outer + this->field_0xEC - dist) /
                            (row->mPoint.outer - row->mPoint.inner);
                }
                if (scnLgtApplyLightCmdScaled(light, row, scale)) light++;
            }
        }
    }
    return this->field_0xE4;
}

// scnLgtRankGateLights (us-804ca8e8): rank the gate's phase-1 light rows by
// distance from the controller's ambient position and record the best ones
// into the +0x110/+0x130/+0x150/+0x160 tables (bounded by the +0xAC cap,
// replacing the lowest-priority entry once full), then walk the phase-2
// vec4 rows and recurse into each row whose radius reaches it.
void CScnEnvLgtCtrl::scnLgtRankGateLights(const CScnEnvLgtCtrlLgtGate* gate) {
    if (gate->mLightCount != 0) {
        const CScnEnvLgtCtrlLgtIdPair* ids =
            (const CScnEnvLgtCtrlLgtIdPair*)(this->mSphereIds + gate->mLightStart);
        for (int i = 0; i < gate->mLightCount; i++, ids++) {
            const CScnEnvLgtCtrlLgtPosEntry* row;
            if (ids->sel != 0) {
                row = &((const CScnEnvLgtCtrlLgtEntry64*)(this->mResource + this->mLgtCtl->mBaseD))[ids->idx].mPoint;
            } else {
                row = &((const CScnEnvLgtCtrlLgtEntry50*)(this->mResource + this->mLgtCtl->mBaseC))[ids->idx].mPoint;
            }
            if (row->mLight.flags & 0x10000) {
                if (this->mItems[row->mLight.sel20].mFlags.test(1)) continue;
            }
            if (row->mLight.flags & 0x8000) {
                if (this->mRows[row->mLight.entry40].mFlags & 1) continue;
            }
            if (!(row->mLight.flags & this->field_0xDC) && (row->mLight.flags & 0xF) != this->field_0xE0) continue;
            ml::CVec3 diff;
            diff.sub(this->mPos, row->mPos);
            f32 d2 = diff.lenSq();
            f32 radius = this->field_0xEC + row->outer;
            if (radius * radius >= d2) {
                f32 priority;
                if (row->outer >= 100.0f) {
                    priority = 4.0f;
                } else {
                    priority = d2;
                }
                int slot;
                if (this->field_0xE4 < this->field_0xAC) {
                    slot = this->field_0xE4++;
                } else {
                    int found = 0;
                    for (int k = this->field_0xE8; k < this->field_0xAC; k++) {
                        if (this->field_0x130[k] >= priority) {
                            if (!found || !(this->field_0x130[slot] > this->field_0x130[k])) {
                                found = 1;
                                slot = k;
                            }
                        }
                    }
                    if (!found) continue;
                }
                this->field_0x150[slot] = ids->idx;
                this->field_0x110[slot] = d2;
                this->field_0x130[slot] = priority;
                this->field_0x160[slot] = ids->sel;
            }
        }
    }
    if (gate->mChildCount == 0) return;
    const u16* child = this->mSphereIds + gate->mChildStart;
    for (int i = 0; i < gate->mChildCount; i++, child++) {
        const CScnEnvLgtCtrlLgtGate* sphere = &this->mSpheres[*child];
        ml::CVec3 diff;
        diff.sub(this->mPos, sphere->mCenter);
        f32 d2 = diff.lenSq();
        f32 radius = this->field_0xEC + sphere->mRadius;
        if (radius * radius >= d2) {
            scnLgtRankGateLights(sphere);
        }
    }
}

// scnLgtFactoryCreate (us-804cabcc): 'STGL' resource factory. Validates the magic
// word at data[0], allocates a CScnEnvLgtCtrl (0x168 bytes) on `handle` and
// runs the constructor over the resource header.
// Note: the -O4,p scheduler hoists the magic-check chain into the prologue
// store shadow (retail keeps it after the arg saves); 6 structural + 2
// reg_swap remain in the 8-instruction prologue window (schedule artifact).
// -inline noauto keeps the retail out-of-line `bl scnLgtFactoryCreate` from
// scnLgtCreateEnvController (the factory body would otherwise be inlined there).
CScnEnvLgtCtrl* scnLgtFactoryCreate(u32 handle, CScnEnvLgtCtrlHeader* data, s32 lightCap) {
    CScnEnvLgtCtrl* obj;
    if (data->mMagic == 0x5354474C) {   // 'STGL'
        obj = new ((mtl::ALLOC_HANDLE)handle) CScnEnvLgtCtrl(data, lightCap);
    } else {
        obj = 0;
    }
    return obj;
}

// retail: lwz r0,0x4(r3); extrwi r3,r0,1,2 = (x>>29)&1
u32 CScnEnvLgtCtrl::scnLgtGetFlag29() { return (this->field_0x04 >> 29) & 1; }

int CScnEnvLgtCtrl::scnLgtGetFlag28() {
    return (this->field_0x04 >> 28) & 1;
}

void CScnEnvLgtCtrl::scnLgtSetFlag30(int flag) {
    if (flag != 0) {
        this->field_0x04 |= 0x40000000u;
    } else {
        this->field_0x04 &= ~0x40000000u;
    }
}

void CScnEnvLgtCtrl::scnLgtSetFlag31(int flag) {
    if (flag != 0) {
        this->field_0x04 |= 0x80000000u;
    } else {
        this->field_0x04 &= ~0x80000000u;
    }
}

// retail: flags(0x4): return 1 iff bit 0x80000000 set and bit 0x40000000 clear
u32 CScnEnvLgtCtrl::scnLgtIsStepping() {
    u32 flags = this->field_0x04;
    u32 ret = 0;
    if ((flags & 0x80000000) && !(flags & 0x40000000))
        ret = 1;
    return ret;
}


float CScnEnvLgtCtrl::scnLgtGetLimit() {
    const CScnEnvLgtCtrlLgtLimit* obj = this->mAnimCtl;
    if (obj != 0)
        return obj->mLength;
    return 0.0f;
}

float CScnEnvLgtCtrl::scnLgtGetTime() { return this->field_0xC8; }

void CScnEnvLgtCtrl::scnLgtSetTime(float val) { this->field_0xC8 = val; }

float CScnEnvLgtCtrl::scnLgtGetDelta() { return this->field_0xCC; }

void CScnEnvLgtCtrl::scnLgtSetDelta(float val) { this->field_0xCC = val; }


void CScnEnvLgtCtrl::scnLgtSetBound(u32 val) { this->field_0xA8 = (s32)val; }
