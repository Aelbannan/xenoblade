// CScnEffectActNw4r: nw4r-model-backed effect-act table for scenes.
//
// The class keeps a fixed table of 64 effect acts (plus a parallel u16 id
// table) harvested from named nodes of the scene model, and forwards most
// lookups to the shared CScnEffectActMgr (its own local table first, then the
// manager's act chain). The .data vtable below binds these functions to the
// retail slots.

#include "monolib/scn/CScn.hpp"
#include <harness_catalog.h>
#include <string.h>
#include <nw4r/db/db_assert.h>
#include <nw4r/g3d/res/g3d_resmdl.h>
#include "libs/monolib/src/scn/CScnEffectActNw4r.hpp"
#include "libs/monolib/src/scn/CScnItemModelNw4r.hpp"

// This TU's .data vtable (defined at the bottom of this file); the constructor
// installs it. Global-scope data names are not mangled by MWCC.

// Constructor: installs the vtable and clears the act-table count.
// Retail order: vtable store first, then mCount = 0 (body, not init list).
CScnEffectActNw4r::CScnEffectActNw4r() { mCount = 0; }

// Dtor leaves the vtable untouched; as a virtual dtor MWCC generates the
// deleting form (null-this guard + operator delete on flag bit 0).
CScnEffectActNw4r::~CScnEffectActNw4r() {}

// ===== Vtable slot implementations =====
//
// Retail names are unrecovered plain func_* symbols, so these definitions keep
// C linkage to emit the exact linker names referenced by other TUs and by the
// vtable relocs below.

extern "C" void EffectActNw4rRegisterNodes(CScnEffectActNw4r* actNw4r, nw4r::g3d::ResNode* node);

// Scene-model init: binds the owning model, clears the act table, then walks
// the model's root node (EffectActNw4rRegisterNodes).
extern "C" void EffectActNw4rInitModel(CScnEffectActNw4r* actNw4r, CScnItemModelNw4r* model) {
    actNw4r->mpMgr = model;
    actNw4r->mCount = 0;
    nw4r::g3d::ResMdl resMdl(model->field_0x146C);
    nw4r::g3d::ResNode node = resMdl.GetResNode(0);
    EffectActNw4rRegisterNodes(actNw4r, &node);
}

const char* CScnEffectActNw4r::EffectActNw4rGetName() { return this->mpMgr->getName(); }

// Recursively register every node whose name is "<tag><NNN>" (three digits at
// offsets 2..4) into the effect-act table: the node's world matrix becomes the
// act, and the digits parse into the u16 id stored next to it. Then descend
// into the next sibling and the child.
// C linkage: the retail symbol (and the recursive calls) carry the plain
// unmangled name EffectActNw4rRegisterNodes.
void EffectActNw4rRegisterNodes(CScnEffectActNw4r* actNw4r, nw4r::g3d::ResNode* node) {
    if (node->ptr() == NULL) {
        return;
    }
    const char* n1 = node->GetName();
    if (strlen(n1) >= 5) {
        const char* n2 = node->GetName();
        if (memcmp(n2, lbl_eu_80663A18, strlen(lbl_eu_80663A18)) == 0) {
            u32 flag = 1;
            for (u32 i = 2; i < 5; i++) {
                if (node->GetName()[i] < '0' || node->GetName()[i] > '9') {
                    flag = 0;
                    break;
                }
            }
            if (flag != 0) {
                u32 mtxId = node->GetMtxID();
                actNw4r->mActs[actNw4r->mCount] =
                    actNw4r->mpMgr->field_0x147C->GetWldMtxArray() + mtxId;
                const char* p = node->GetName();
                const char* q = node->GetName();
                u16 v = (q[2] - '0') * 100 + (node->GetName()[3] - '0') * 10 + (p[4] - '0');
                actNw4r->mIds[actNw4r->mCount] = v;
                actNw4r->mCount++;
            }
        }
    }
    // Retail walks the next sibling first, then the child.
    nw4r::g3d::ResNode sibling = node->GetNextSibling();
    EffectActNw4rRegisterNodes(actNw4r, &sibling);
    nw4r::g3d::ResNode next = node->GetChildNode();
    EffectActNw4rRegisterNodes(actNw4r, &next);
}

// Most slots are one-line forwarders: load mpMgr and tail-call into the
// owning model.
void CScnEffectActNw4r::EffectActNw4rProbeAnimActive() { Scn_ReleaseItem(this->mpMgr); }

void CScnEffectActNw4r::EffectActNw4rSetLeafDist(f32 dist) { simSetLeafDist7B0(this->mpMgr, dist); }

void CScnEffectActNw4r::EffectActNw4rSetTreeFlag2(u32 enable) { simSetFlag2OnTree(this->mpMgr, enable); }

void CScnEffectActNw4r::EffectActNw4rSetB4(u32 enable) { this->mpMgr->vfuncB4(enable); }

void CScnEffectActNw4r::EffectActNw4rSet48(f32 value) { this->mpMgr->vfunc48(value); }

ml::CAttrTransform* CScnEffectActNw4r::EffectActNw4rGetLeafActData() {
    return static_cast<ml::CAttrTransform*>(simGetLeafActData(this->mpMgr));
}

void CScnEffectActNw4r::EffectActNw4rStoreMgrScale(const ml::CVec3* scale) {
    this->mpMgr->mScale = *scale;
}

// const this: MWCC hoists the mpMgr load above the LR-save store (retail
// prologue order lwz r3,4(r3) BEFORE stw r0,20(sp)); non-const emits stw-first.
const ml::CMat34* CScnEffectActNw4r::EffectActNw4rGetLocalMat() const {
    return &static_cast<ml::CAttrTransform*>(simGetLeafActData(this->mpMgr))->mLocalMat;
}

const ml::CMat34* CScnEffectActNw4r::EffectActNw4rGetLocalMatInv() const {
    return &static_cast<ml::CAttrTransform*>(simGetLeafActData(this->mpMgr))->mLocalMatInv;
}

const ml::CVec3* CScnEffectActNw4r::EffectActNw4rGetPrevPos() const {
    return &static_cast<ml::CAttrTransform*>(simGetLeafActData(this->mpMgr))->mPrevPos;
}

const ml::CVec3* CScnEffectActNw4r::EffectActNw4rGetPrevRot() const {
    return &static_cast<ml::CAttrTransform*>(simGetLeafActData(this->mpMgr))->mPrevRot;
}

// Name lookup, gated on the model's act flag: the model's own node first,
// then the linked model.
nw4r::math::MTX34* CScnEffectActNw4r::EffectActNw4rFindActGated(const char* name) const {
    if ((this->mpMgr->flags7A4 & 0x40000000) == 0) {
        return 0;
    }
    if (TexMan_FindNode_0AF4(this->mpMgr, name).IsValid()) {
        return this->mpMgr->vfunc3C(name);
    }
    CScnItemModel* link = this->mpMgr->field_0x7C4;
    if (link != 0) {
        return static_cast<CScnEffectActNw4r*>(link->vfuncA8())->EffectActNw4rFindActGated(name);
    }
    return 0;
}

// Translation of the named act; zero when the effect acts are disabled or the
// name is found nowhere.
ml::CVec3 CScnEffectActNw4r::EffectActNw4rGetActPos(const char* name) const {
    ml::CVec3 out;
    if ((this->mpMgr->flags7A4 & 0x40000000) == 0) {
        out.x = ml::CVec3::zero.x;
        out.y = ml::CVec3::zero.y;
        out.z = ml::CVec3::zero.z;
        return out;
    }
    if (TexMan_FindNode_0AF4(this->mpMgr, name).IsValid()) {
        nw4r::math::MTX34* act = this->mpMgr->vfunc3C(name);
        float z = act->_23;
        float y = act->_13;
        float x = act->_03;
        out.x = x;
        out.y = y;
        out.z = z;
        return out;
    }
    CScnItemModel* link = this->mpMgr->field_0x7C4;
    if (link != 0) {
        nw4r::math::MTX34* act =
            static_cast<CScnEffectActNw4r*>(link->vfuncA8())->EffectActNw4rFindActGated(name);
        float z = act->_23;
        float y = act->_13;
        float x = act->_03;
        out.x = x;
        out.y = y;
        out.z = z;
        return out;
    }
    out.x = ml::CVec3::zero.x;
    out.y = ml::CVec3::zero.y;
    out.z = ml::CVec3::zero.z;
    return out;
}

// Id lookup: scan the u16 id table before falling back to the linked model.
nw4r::math::MTX34* CScnEffectActNw4r::EffectActNw4rFindActById(u32 id) const {
    if ((this->mpMgr->flags7A4 & 0x40000000) == 0) {
        return 0;
    }
    for (u32 i = 0; i < this->mCount; i++) {
        if (this->mIds[i] == id) {
            return this->mActs[i];
        }
    }
    CScnItemModel* link = this->mpMgr->field_0x7C4;
    if (link != 0) {
        return static_cast<CScnEffectActNw4r*>(link->vfuncA8())->EffectActNw4rFindActById(id);
    }
    return 0;
}

// Id lookup that copies the act's translation into out; 1 on success.
u32 CScnEffectActNw4r::EffectActNw4rGetActPosById(u32 id, ml::CVec3* out) const {
    u32 count = this->mCount;
    for (u32 i = 0; i < count; i++) {
        if (this->mIds[i] == id) {
            // Named in z,y,x order so MWCC's load scheduler matches retail.
            nw4r::math::MTX34* act = this->mActs[i];
            float z = act->_23;
            float y = act->_13;
            float x = act->_03;
            out->x = x;
            out->y = y;
            out->z = z;
            return 1;
        }
    }
    CScnItemModel* link = this->mpMgr->field_0x7C4;
    if (link != 0) {
        return static_cast<CScnEffectActNw4r*>(link->vfuncA8())->EffectActNw4rGetActPosById(id, out);
    }
    return 0;
}

// Index lookup: the local table first, then the linked model's table.
nw4r::math::MTX34* CScnEffectActNw4r::EffectActNw4rFindActIndexed(u32 idx) const {
    if (this->mCount > idx) {
        return this->mActs[idx];
    }
    CScnItemModel* link = this->mpMgr->field_0x7C4;
    if (link != 0) {
        return static_cast<CScnEffectActNw4r*>(link->vfuncA8())->EffectActNw4rFindActIndexed(idx);
    }
    return 0;
}

void CScnEffectActNw4r::EffectActNw4rPushWordBuf(u32 word) { simPushWordToBuf(this->mpMgr, word); }

void CScnEffectActNw4r::EffectActNw4rRemoveWordBuf(u32 word) {
    simRemoveWordFromBuf(this->mpMgr, word);
}

void CScnEffectActNw4r::EffectActNw4rPushXform() {
    scnImN4PushXform(this->mpMgr);
}

// Effect-range gate on the model's scale: usable while mScale.x sits outside
// the (1 - eps, 1 + eps) band, or always when the 0x20000000 flag disables
// the check. Returns 1 usable / 0 otherwise.
u32 CScnEffectActNw4r::EffectActNw4rCheckRange() {
    u32 result;
    u32 ok;
    CScnItemModelNw4r* mgr;
    mgr = this->mpMgr;
    result = 1;
    ok = 1;
    if ((mgr->flags7A4 & 0x20000000) == 0) {
        if (!(mgr->mScale.x >= 1.0f + ml::epsilon)) {
            ok = 0;
        }
    }
    if (ok == 0) {
        if (!(mgr->mScale.x <= 1.0f - ml::epsilon)) {
            result = 0;
        }
    }
    return result;
}

// Bit 30 of the model's flag word: the effect acts are enabled.
u32 CScnEffectActNw4r::EffectActNw4rHasDirectAct() { return (this->mpMgr->flags7A4 >> 30) & 1; }

u32 CScnEffectActNw4r::EffectActNw4rGetActCount() { return this->mCount; }
