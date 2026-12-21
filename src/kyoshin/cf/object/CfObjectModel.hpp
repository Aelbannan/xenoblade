#pragma once

#include <types.h>
#include "kyoshin/cf/object/CfObject.hpp"
class CScnItemModelNw4r;
class CScnItemAnim;
#include "monolib/math/CVec3.hpp"

// Retail data labels referenced by this unit.
extern u8 lbl_eu_804FC548[];   // CfObjectModel_getModelName null placeholder (rodata, 8 bytes)
extern u8 __vt__Q22cf8CfObject[];   // cf::CfObject vtable (compiler-emitted; hand-inlined ctors store it)

namespace nw4r {
namespace g3d {
struct ResMdlData;  // forward decl (full type in nw4r/g3d/res/g3d_resmdl.h)
class ScnMdlSimple; // owner of the world-matrix array at +0xEC
}
}


// Effect-act owner for the +0xA8/+0x44 chain (CfObject_getPosSample): +0xA8 on
// the Nw4r scene model returns its embedded CScnEffectActNw4r, whose +0x44 slot is
// the id-table lookup.
#include "libs/monolib/src/scn/CScnEffectActNw4r.hpp"

namespace cf { class CfResImpl; }

namespace cf {
    // Sub-object at CfObjectModel+0x98: flag words read by CfModel_GetFlag7A8
    // (bit 0 of field_7A8) and CfObject_isVisibleFlag (bit 1 of field_7A4).
    // Tiny iface for the +0xB0 resource-impl word: DELETED (Batch F). The
    // slot +0x08 table head is the owning impl class's deleting destructor
    // (CfResTboxImpl, vptr at +0x10 via its prefix); the dtor now uses
    // delete (CfResTboxImpl*)mSubObjB0 (cf. CfObjectTbox ctor, MWCC_PATTERNS
    // "Foreign sub-object dtor slot"), so no view is needed here.
    // (The +0xA8/+0x44 effect-act chain likewise goes through the real
    // owner ::CScnEffectActNw4r.)

    //min size: 0xbe
    class CfObjectModel : public CfObject {
    public:
        //vtable 1 (CfObject)
        virtual ~CfObjectModel();
        //vtable 1 (CfObjectModel)
        // Wave-64: UVF1/19 primaries flipped to behavior names (same as
        // Wave-62 for the rest of this block). Hand-built vtables / Fv
        // free-function bodies keep the Unk mangled linker names
        // (CREvtModel / CfCollSphereImpl / Map stubs). Unk* below are
        // non-virtual same-arity aliases. UVF1 stays an out-of-line
        // non-virtual member so Move's Class::UnkVirtualFunc1 call and
        // the Model hand-table Fv keep the retail Unk symbol (0x0 spare:
        // no extra trampoline). Locked CfObject-base Unk Fv names that
        // Model overrides (UVF24/28/34/35/36/52/54/55/67/68/69/70/72)
        // stay Unk on CfObject.hpp: Coll.hpp still redeclares those Unk
        // spellings (out of scope); Point's local mirror already flipped.
        virtual void CfObjectModel_releaseModelSub();  //0x178 (teardown: release mSubObj98)
        virtual void CfObjectModel_releaseModelList();  //0x17C (teardown: release model lists; Move overrides with real work)
        void CfObjectModel_UnkVirtualFunc2() { CfObjectModel_releaseModelList(); }  // alias for legacy callers (same arity)
        virtual void* CfObjectModel_getModelName();  //0x180 (retail returns a pointer)
        // Wave-62: promote behavior aliases to the virtual decls. Hand-built
        // vtables / Fv free-function bodies keep the Unk mangled linker names;
        // Unk* below are non-virtual same-arity aliases.
        virtual void* CfObjectModel_getAnimState();  //0x184
        virtual u32 CfObjectModel_getAnimFlags();  //0x188
        virtual void* CfObjectModel_checkTargetNode(void* arg);  //0x18C (retail returns a pointer)
        virtual void CfObjectModel_setMono(u32 enable);  //0x190 red-mono flag, forwarded to the sub model's vfuncB4
        virtual u32 CfObjectModel_getSubFlag04();   //0x194 (bit 4 of sub +0x7A4)
        virtual float CfObjectModel_getModelFloatA8();  //0x198 (read +0xA8)
        virtual void CfObjectModel_setModelFloatA8(float value); //0x19C (store +0xA8)
        virtual float CfObjectModel_getModelRate(); //0x1A0 (read +0xAC; pairs with setModelRate)
        virtual void CfObjectModel_setModelRate(float value); //0x1A4
        virtual void CfObjectModel_aimAtPosition(const ml::CVec3* pos); //0x1A8 (retail passes a stack vector)
        virtual void CfObjectModel_bindModelTo(cf::CfObject* other, const char* name); //0x1AC
        // Retail lookAt leaves (actor, name) live into the 0x1B0 bctr and a
        // booleanized int into 0x1B4 (ocUnit.cpp); impls are Fv-named free
        // functions with hidden args (snapToBone forwards to bindModelTo,
        // setBoneRotate stores field_BD). Decls carry the retail arity.
        virtual void CfObjectModel_snapToBone(cf::CfObject* other, const char* name); //0x1B0
        virtual void CfObjectModel_setBoneRotate(int flag); //0x1B4
        virtual u32 CfObjectModel_getBindSource(); //0x1B8 (field_B4 bind source pointer as u32)
        virtual void CfObjectModel_detachEffectSlot(void* arg); //0x1BC
        virtual void CfObjectModel_setModelVisible(int flag); //0x1C0 (mFlags68 bit 21; Move walks +0x6F8)
        virtual u32 CfObjectModel_getModelVisible(); //0x1C4 (+0x68 bit 21; pairs with setModelVisible)
        // Non-virtual same-arity aliases: legacy Unk spellings + densest
        // call-site names. MWCC inlines each into the identical virtual
        // dispatch. Fv linker bodies / hand-built vtables keep Unk mangled names.
        // UVF1: out-of-line non-virtual (def in .cpp) = retail Fv body + Move
        // Class:: call target; must NOT be an inline alias (would recolor Move).
        void* CfObjectModel_UnkVirtualFunc4() { return CfObjectModel_getAnimState(); } //0x184
        u32 CfObjectModel_UnkVirtualFunc5() { return CfObjectModel_getAnimFlags(); } //0x188
        void CfObjectModel_UnkVirtualFunc12(float value) { CfObjectModel_setModelRate(value); } //0x1A4
        void CfObjectModel_UnkVirtualFunc13(const ml::CVec3* pos) { CfObjectModel_aimAtPosition(pos); } //0x1A8
        void CfObjectModel_UnkVirtualFunc14(cf::CfObject* other, const char* name) { CfObjectModel_bindModelTo(other, name); } //0x1AC
        void CfObjectModel_lookAtBone(cf::CfObject* other, const char* name) { CfObjectModel_bindModelTo(other, name); } //0x1AC
        void CfObjectModel_UnkVirtualFunc15(cf::CfObject* other, const char* name) { CfObjectModel_snapToBone(other, name); } //0x1B0
        void CfObjectModel_UnkVirtualFunc16(int flag) { CfObjectModel_setBoneRotate(flag); } //0x1B4
        void CfObjectModel_UnkVirtualFunc19(int flag) { CfObjectModel_setModelVisible(flag); } //0x1C0
        void CfObjectModel_UnkVirtualFunc7(u32 enable) { CfObjectModel_setMono(enable); } //0x190
        u32 CfObjectModel_UnkVirtualFunc8() { return CfObjectModel_getSubFlag04(); } //0x194
        float CfObjectModel_UnkVirtualFunc9() { return CfObjectModel_getModelFloatA8(); } //0x198
        void CfObjectModel_UnkVirtualFunc10(float value) { CfObjectModel_setModelFloatA8(value); } //0x19C
        float CfObjectModel_UnkVirtualFunc11() { return CfObjectModel_getModelRate(); } //0x1A0
        u32 CfObjectModel_UnkVirtualFunc17() { return CfObjectModel_getBindSource(); } //0x1B8
        u32 CfObjectModel_UnkVirtualFunc20() { return CfObjectModel_getModelVisible(); } //0x1C4

        //0x0: vtable
        // CfObject ends at 0x90 (0x70-0x8F: mTarget70 / field_0x74 actor id /
        // mObjectName / mObjectNameLen / unk8C_3 / field_0x8E).
        u8* field_0x90;              // 0x90-0x93: resource handle (CfRes_findEntryById result; CfResObjImpl/CfResPcImpl)
        // 0x94-0x97: motion (mca) resource of the reload/obj impls
        // (lookupNameSlot1 -> initMcaFile); code_800B06A4 reads the same word
        // as a type id through CfObject list payloads.
        union {
            s32 field_0x94;
            u8* mMcaRes94;
        };
        CScnItemModelNw4r* mSubObj98; // 0x98 model
        CScnItemAnim* field_0x9C;    // 0x9C-0x9F: anim item (initMcaFile result)
        float field_A0;              // 0xA0-0xA3
        ml::CVec3 mMoveRates;        // 0xA4 approach/speed/factor
        cf::CfResImpl* mSubObjB0;    // 0xB0-0xB3 resource impl (CfResObjImpl/CfResPcImpl/CfResReloadImpl/CfResTboxImpl)
        cf::CfObjectModel* field_B4; // 0xB4 (source object stored by bindModelTo)
        const char* field_B8;        // 0xB8 (name/fallback label stored by bindModelTo)
        u8 field_BC;          // 0xBC
        u8 field_BD;          // 0xBD
        IEffectAct* mFieldC0; // 0xC0 effect act parked by detachTrgPrt_ (non-zero gates the +0x38 sub-object release in CfObjectModel_UnkVirtualFunc1)
    CfObjectModel();
    int CfObject_initialize(CfObjectImpl* impl);
    void CfObject_releaseMoveTargets();
    void CfObject_setImpl(CfObjectImpl* impl);
    virtual u32 CfObject_readKindFlagWord() override;
    ml::CVec3* CfObject_getPosVector();

    void CfObject_setMoveTargetVec(const ml::CVec3* vec);

    void CfObject_setRotVec(const ml::CVec3* vec);
    void CfObject_setMoveYaw(float value);
    void CfObject_syncMoveHead(float deg);
    void CfObject_applyMoveYaw(float amount);
    void CfObject_setMoveHeadAngle(float value);

    float CfObject_getScaledAngle();
    void* CObjectParam_getParamPtr();
    void setPointEnabled(int flag); //0x158 override (base renamed; keeps CfObjectModel non-abstract)
    void CfObject_syncMoveTarget(const ml::CVec3* vec);
    void CfObject_syncModelRate(float value);
    int CfObject_checkSubReady() override;
    float CfObject_getMoveHeadAngle();
    // CfObject slot overrides (retail CfObjectModel symbols in the
    // CfObjectActor / CfObjectMove vtables).
    void CfObject_setPosXZ(float a, float b);           //0xA0
    ml::CVec3* CfObject_getPosTriple();                  //0xB0
    void* CfObject_getField48();                  //0xC0
    void CfObject_setObjScale(float value);        //0xDC
    float CfObject_getObjScale();                  //0xE0
    nw4r::math::MTX34* CfObject_findNodeMatrix(const char* name) const;  //0x120
    nw4r::math::MTX34* CfObject_getIndexedNodeMatrix(u32 idx) const;     //0x124
    nw4r::math::MTX34* CfObject_getSubPosWord();     //0x128
    nw4r::math::MTX34* CfObject_getPosSample(int arg) const;           //0x12C
    float CfObject_getHeightDiff() const;                     //0x130
    void CfObject_setVisibleFlag(int flag);           //0x15C
    u32 CfObject_isVisibleFlag();                    //0x164
    float CfObject_getProgressLow();                    //0x16C
    void CfObject_setProgressHigh(float value);         //0x170
    float CfObject_getProgressHigh();                   //0x174
    void syncVisFlag(u32 flag);
    u32 getFlag7A8();
    void installSub(CScnItemModelNw4r* arg);
    void notifyReady();
    CScnItemModelNw4r* getSubModel(); // out of line in code_800B06A4.cpp (us-800b6dd8)
    };
}

// Output vector pair filled by TexMan_GetDefaultXf_0A44 (monolib scene helper used by
// CfObject_UnkVirtualFunc56: the two positions' Y difference is returned).
struct CfObjectModelVec3 {
    float x;  // 0x00
    float y;  // 0x04
    float z;  // 0x08
};

// Imports (retail uses unmangled names; extern "C" so the linkage matches
// the CfObjectMap.hpp declarations of the same helpers).
// Releases a sub-object (used by CfObjectModel_UnkVirtualFunc1).
// Fills the two output vectors for the model sub-object (used by
// CfObject_UnkVirtualFunc56).
extern "C" void TexMan_GetDefaultXf_0A44(CScnItemModelNw4r* obj, CfObjectModelVec3* outA, CfObjectModelVec3* outB);

// C-linkage imports (retail symbol names - keep linkage/signatures verbatim)
// EXwp attach-tag index for a model name (CfObjectModel.cpp; tail-calls
// lookupExwpTag). Callers treat <= 0 as "no tag".
extern "C" int CfModel_UpdateBdat(const char* name);
// Bdat string-table entry by index (defined in CfObjectModel.cpp).
extern "C" const char* CfModel_GetBdatString(u16 index);

// C-linkage import from libs/monolib/src/scn/CScnItemModel.cpp (retail uses
// the unmangled name); tail-called by CfModel_SyncVisFlag with the model sub-object.

// operator delete (retail symbol __dl__FPv is the unmangled C name; declare
// extern "C" so the bl reloc references exactly __dl__FPv).

// Imports for CfObjectModel_UnkVirtualFunc13 (sets sub-object +0x7A8 flag
// bits; defined in libs/monolib CScnItemModel.cpp) and CfModel_InstallSub
// (reattaches a detached effect target; defined in CfObjectEff.cpp).
// extern "C" so the bl relocs reference the unmangled retail names (a plain
// C++ header declaration makes MWCC emit a mangled __F<params> name).
extern "C" void simSetFlags7A8_12(void* self, u32 a, u32 b);
void CfModel_ReleaseAll(cf::CfObjectModel* model);
IEffectAct* CfModel_GetEffOwner(cf::CfObjectModel* model);
void CfModel_ReattachTrg(cf::CfObjectModel* model);
// Move-object probe (CfObjectModel.cpp): the object as its CfObjectMove when
// any of the +0x64 move-kind bits is set, else null.
namespace cf { class CfObjectMove; }
cf::CfObjectMove* func_800BBC0C(cf::CfObject* object);
