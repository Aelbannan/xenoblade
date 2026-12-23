// Chr animation blending of a scene model: two animation chains ("children")
// feeding one nw4r AnmObjChrBlend, cross-faded into each other.

#include "nw4r_g3d.mch"
#include <harness_catalog.h>
#include "monolib/scn/CScn.hpp"
#include "libs/monolib/src/scn/CScn_80496B0C.hpp"
#include "libs/monolib/src/scn/CScnItemModelNw4r.hpp"
#include <string.h>

#include "nw4r/g3d/res/g3d_resmdl.h"
#include "nw4r/g3d/res/g3d_resnode.h"
#include "nw4r/g3d/g3d_anmchr.h"
#include "nw4r/db/db_assert.h"
#include "monolib/math/CVec3.hpp"
#include <math.h>

#include "libs/monolib/src/scn/CScnItemAnim.hpp"

// Model listener registered in CScn80496B0C::field_0x1DC; slot +0x0C is told
// the counter stamp of the binding a new animation replaces.
struct CScnChrAnmListener {
    virtual void v0() = 0;
    virtual void OnBind(CScnItemModelNw4r* model, u32 stamp, u32 flag) = 0; // +0x0C
};

// Takes the record's animation object out of the chr blend and destroys it.
inline void CScnChild80496B0C::releaseNode(CScnNode80496B0C* node) {
    if (node->field_0x10 != NULL) {
        field_0x98->Detach(field_0x90 * 3 + node->field_0x0);
        field_0x92--;
        node->field_0x10->Release();
        node->field_0x10->Destroy();
        node->field_0x10 = NULL;
    }
    node->field_0x18 = NULL;
}

// Evaluates node `name` of the animation at `frame`.
inline void CScnNode80496B0C::getAnmResult(nw4r::g3d::ChrAnmResult* pResult, const char* name,
                                           f32 frame) const {
    nw4r::g3d::ResAnmChr anm = field_0x10->GetResAnm();
    anm.GetAnmResult(pResult, anm.GetNodeAnmIndex(name), frame);
}

inline void CScnChild80496B0C::releaseAll() {
    for (u32 i = 0; i < 3; i++) {
        if (field_0x84[i] != NULL) {
            releaseNode(field_0x84[i]);
            field_0x84[i] = NULL;
            field_0x9C = ml::CVec3::zero;
        }
    }
}

inline f32 CScnChild80496B0C::getFrame() const {
    return field_0x84[0] != NULL ? field_0x84[0]->field_0x10->GetFrame() : 0.0f;
}

inline void CScnChild80496B0C::setFrame(f32 frame) {
    if (field_0x84[0] != NULL) {
        field_0x84[0]->field_0x10->SetFrame(frame);
    }
}

// Takes the model node `nodeId` (and the nodes below it) out of the newest binding.
inline void CScnChild80496B0C::unbindModelNode(u32 nodeId) {
    if (nodeId != 0xFFFFFFFF) {
        for (int i = 0; i < 3; i++) {
            if (field_0x84[i] != NULL) {
                field_0x84[i]->field_0x10->Release(nw4r::g3d::ResMdl(field_0xA8), nodeId,
                                                   nw4r::g3d::AnmObjChr::BIND_PARTIAL);
                break;
            }
        }
    }
}

// Gives the model node `nodeId` back to the newest binding.
inline void CScnChild80496B0C::bindModelNode(u32 nodeId) {
    if (nodeId != 0xFFFFFFFF) {
        for (int i = 0; i < 3; i++) {
            if (field_0x84[i] != NULL) {
                field_0x84[i]->field_0x10->Bind(nw4r::g3d::ResMdl(field_0xA8), nodeId,
                                                nw4r::g3d::AnmObjChr::BIND_PARTIAL);
                break;
            }
        }
    }
}

inline void CScnChild80496B0C::setUpdateRate(f32 rate) {
    for (int i = 0; i < 3; i++) {
        if (field_0x84[i] == NULL) break;
        field_0x84[i]->field_0x10->SetUpdateRate(rate);
    }
}

inline void CScnChild80496B0C::setUpdateRateInt(int rate) {
    for (int i = 0; i < 3; i++) {
        if (field_0x84[i] == NULL) break;
        field_0x84[i]->field_0x10->SetUpdateRate(rate);
    }
}

// Drops the bindings behind the head.
inline void CScnChild80496B0C::releaseTail() {
    for (int i = 2; i >= 1; i--) {
        if (field_0x84[i] != NULL) {
            releaseNode(field_0x84[i]);
            field_0x84[i] = NULL;
        }
    }
}

// Tells the listeners that the binding stamped `stamp` was replaced.
inline void CScn80496B0C::notifyReplaced(u32 stamp, u32 secondChild) {
    for (u32 i = 0; i < 4; i++) {
        if (field_0x1DC[i] != NULL) {
            field_0x1DC[i]->OnBind(field_0x4, stamp, secondChild);
        }
    }
}

CScn80496B0C::CScn80496B0C()
    : field_0x0(0), field_0x4(0), field_0x8(0), field_0xC(0),
      field_0x170(0.0f), field_0x174(0.0f), field_0x178(1.0f),
      field_0x17C(0), field_0x17E(0), field_0x1CC(0), field_0x1D4(0),
      field_0x1D8(-1) {
    for (int i = 0; i < 4; i++) {
        field_0x1DC[i] = 0;
    }
    field_0x8 = &field_0x10;
    field_0xC = &field_0xC0;
}

CScn80496B0C::~CScn80496B0C() {}

// Releases every binding of both children and the chr blend itself.
void CScn80496B0C::ReleaseChildren() {
    field_0x10.releaseAll();
    field_0xC0.releaseAll();
    if (this->field_0x1CC != 0) {
        this->field_0x1CC->Destroy();
        this->field_0x1CC = 0;
    }
}

// Sets up both child slots from the model: stores the scene/model handles,
// copies the ResMdl and animation object out of the model, constructs the
// chr-blend with the scene allocator, then wires both children to it.
void CScn80496B0C::SetupChildren(CScn* scn, CScnItemModelNw4r* model, u16 slot) {
    this->field_0x0 = scn;
    this->field_0x4 = model;
    nw4r::g3d::ResMdl resMdl(model->field_0x146C);
    this->field_0x1D0 = resMdl;
    this->field_0x1D4 = model->field_0x147C;
    u32 size;
    nw4r::g3d::AnmObjChrBlend* blend =
        nw4r::g3d::AnmObjChrBlend::Construct(
            getScnRootSel47C(scn), &size, resMdl, 6);
    this->field_0x1CC = blend;
    nw4r::g3d::ResMdlData* resData = this->field_0x1D0.ptr();
    CScnChild80496B0C* a = this->field_0x8;
    a->field_0xAC = this;
    a->field_0x98 = blend;
    a->field_0x94 = slot;
    a->field_0x90 = 0;
    a->field_0xA8 = resData;
    CScnChild80496B0C* b;
    nw4r::g3d::AnmObjChrBlend* bBlend;
    nw4r::g3d::ResMdlData* bResData;
    bBlend = this->field_0x1CC;
    bResData = this->field_0x1D0.ptr();
    b = this->field_0xC;
    b->field_0xAC = this;
    b->field_0x98 = bBlend;
    b->field_0x94 = slot;
    b->field_0x90 = 1;
    b->field_0xA8 = bResData;
}

// Evaluates node `name` of the head's animation at `frame`. The result stays in
// field_0x180; without a head it is the one of the last call.
nw4r::g3d::ChrAnmResult* CScn80496B0C::FindChrAnm(const char* name, f32 frame) {
    if (this->field_0x8 == NULL) {
        return NULL;
    }
    if (this->field_0x8->HasHead()) {
        this->field_0x8->field_0x84[0]->getAnmResult(&this->field_0x180, name, frame);
    }
    return &this->field_0x180;
}

// Binds the model's named ResNode id into the root (or -1 when the name is
// NULL, 0 when the node is absent).
void CScn80496B0C::SetNodeIdByName(const char* name) {
    if (name != 0) {
        nw4r::g3d::ResNode node = this->field_0x1D0.GetResNode(name);
        this->field_0x1D8 = node.GetID();
    } else {
        this->field_0x1D8 = -1;
    }
}

// Returns bit 1 of the +0x02 flag word on the node reached via
// root->field_0x8->field_0x84, or 0 when that chain is absent.
u32 CScn80496B0C::IsNodeFlagBit() {
    CScnChild80496B0C* child = this->field_0x8;
    if (child == 0) return 0;
    CScnNode80496B0C* node = child->field_0x84[0];
    if (node == 0) return 0;
    return (node->field_0x2 >> 1) & 1;
}

// Binds chr animation `index` of `anim` to the first child and, while a
// cross-fade is running, to the second one as well. Returns both stamps (the
// second child's in the high half).
u32 CScn80496B0C::BindChrAnmPack(CScnItemAnim* anim, int index, u32 c, u32 d, u32 e, u32 f) {
    u32 result = 0;
    if (this->field_0x1D8 != 0xFFFFFFFF && this->field_0xC->HasHead() && e != 0) {
        result = SetupChrAnim(this->field_0xC, anim, anim->getChr(index), c, 0, f) << 16;
    }
    result |= SetupChrAnim(this->field_0x8, anim, anim->getChr(index), c, d, f) & 0xFFFF;
    if (this->field_0xC->HasHead()) {
        this->field_0x8->unbindModelNode(this->field_0x1D8);
    }
    return result;
}

// Starts the animation at the head of `src` on `dst` too, without blending in.
inline u32 CScn80496B0C::copyHead(CScnChild80496B0C* dst, CScnChild80496B0C* src) {
    return SetupChrAnim(dst, src->getHeadAnim(), src->getHeadResAnm(), 0, 0, -1);
}

// Cross-fades to chr animation `index` of `anim` over `frame` frames. The
// animation playing on the first child is moved over to the second one first.
u32 CScn80496B0C::CrossfadeStep(CScnItemAnim* anim, int index, unsigned int frame, u32 g) {
    u32 result = 0;
    this->field_0x170 = (f32)frame;

    if (this->field_0x1D8 != 0xFFFFFFFF && !this->field_0xC->HasHead() &&
        this->field_0x8->HasHead() && this->field_0x8->IsHeadStepped() == 0) {
        result = copyHead(this->field_0xC, this->field_0x8) << 16;
        this->field_0xC->setFrame(this->field_0x8->getFrame());
        this->field_0x8->unbindModelNode(this->field_0x1D8);
        this->field_0x170 = 0.0f;
    }

    // A head that was not stepped yet keeps playing on the first child, so the
    // new one goes to the second.
    if (this->field_0x8->HasHead() && this->field_0x8->IsHeadStepped() == 0) {
        result = SetupChrAnim(this->field_0xC, anim, anim->getChr(index), frame, 0, g) << 16;
    } else {
        result |= SetupChrAnim(this->field_0x8, anim, anim->getChr(index), frame, 0, g) & 0xFFFF;
        if (this->field_0x8->HasHead()) {
            this->field_0x8->field_0x84[0]->field_0x2 |= 4;
        }
    }
    return result;
}

// Builds the animation object for `anmRes`, binds it to the model (the second
// child only drives the part below node field_0x1D8) and hands it to `child`.
// f == 0 starts at the last frame, f > 0 at frame f.
u32 CScn80496B0C::SetupChrAnim(CScnChild80496B0C* child, CScnItemAnim* anim,
                               nw4r::g3d::ResAnmChr anmRes, u32 c, u32 e, int f) {
    u32 size;
    nw4r::g3d::AnmObjChrRes* anmObj = nw4r::g3d::AnmObjChrRes::Construct(
        getScnRootSel47C(this->field_0x0), &size, anmRes, this->field_0x1D0, false);

    if (child->field_0x90 != 0) {
        if (this->field_0x1D8 != 0xFFFFFFFF) {
            anmObj->Bind(this->field_0x1D0, this->field_0x1D8,
                         nw4r::g3d::AnmObjChr::BIND_PARTIAL);
        } else {
            anmObj->Bind(this->field_0x1D0);
        }
    } else {
        anmObj->Bind(this->field_0x1D0);
    }

    u32 result = child->BindChrAnim(anmRes, anmObj, anim, c, e);

    if (this->field_0x17E == 0) {
        this->field_0x1D4->SetAnmObj(this->field_0x1CC, nw4r::g3d::ScnMdlSimple::ANMOBJTYPE_NOT_SPECIFIED);
        this->field_0x17E = 1;
    }

    if (f == 0) {
        f32 frameNum = child->getHeadFrameNum();
        if (child->HasHead()) {
            child->field_0x84[0]->field_0x10->SetFrame(frameNum - 1.0f);
        }
    } else if (f > 0) {
        child->setFrame(f);
    }
    return result;
}

void CScn80496B0C::SetFloat178(float val) { this->field_0x178 = val; }

// Returns the virtual value at vtable offset 0x20 of the object at
// root->field_0x8->field_0x84->field_0x10, or the default constant when
// that chain is missing.
f32 CScn80496B0C::GetChild1V6() {
    CScnChild80496B0C* child = this->field_0x8;
    if (child == 0) return 0.0f;
    CScnNode80496B0C* node = child->field_0x84[0];
    if (node != 0) return node->field_0x10->GetFrame();
    return 0.0f;
}

void CScn80496B0C::CallChild1V5(f32 frame) {
    CScnChild80496B0C* child = this->field_0x8;
    if (child == 0) return;
    CScnNode80496B0C* node = child->field_0x84[0];
    if (node == 0) return;
    node->field_0x10->SetFrame(frame);
}

float CScn80496B0C::GetChild1Float() {
    CScnChild80496B0C* child = this->field_0x8;
    if (child == 0) return 0.0f;
    CScnNode80496B0C* node = child->field_0x84[0];
    if (node != 0) return node->field_0x1C;
    return 0.0f;
}

float CScn80496B0C::GetChild2Float() {
    CScnChild80496B0C* child = this->field_0xC;
    if (child == 0) return 0.0f;
    CScnNode80496B0C* node = child->field_0x84[0];
    if (node != 0) return node->field_0x1C;
    return 0.0f;
}

// Same as scn80496GetChild1V6 but walks the second child (root->field_0xC).
f32 CScn80496B0C::GetChild2V6() {
    CScnChild80496B0C* child = this->field_0xC;
    if (child == 0) return 0.0f;
    CScnNode80496B0C* node = child->field_0x84[0];
    if (node != 0) return node->field_0x10->GetFrame();
    return 0.0f;
}

// Refreshes both child chains, then, when the first chain is unbound and an
// animation object is present, resets the pending-blend flag and asks the
// animation object to pick up the blend (virtual, vtable +0x38).
void CScn80496B0C::RefreshBlendTag(CScnItemAnim* tag) {
    if (this->field_0x8 != 0) {
        this->field_0x8->RefreshTag(tag);
        this->field_0xC->RefreshTag(tag);
        if (this->field_0x1D4 != 0 && this->field_0x8->field_0x84[0] == 0) {
            this->field_0x17E = 0;
            this->field_0x1D4->RemoveAnmObj(this->field_0x1CC);
        }
    }
}

bool CScn80496B0C::HasChild1Node() const { return this->field_0x8->field_0x84[0] != 0; }

// Returns whether the two chains' nodes play different animations, or 0 when
// either chain is missing.
u32 CScn80496B0C::ChildIdsDiffer() {
    CScnChild80496B0C* a = this->field_0x8;
    CScnChild80496B0C* b = this->field_0xC;
    CScnNode80496B0C* na;
    CScnNode80496B0C* nb;
    if ((na = a->field_0x84[0]) == 0 || (nb = b->field_0x84[0]) == 0)
        return 0;
    return nb->GetResAnm() != na->GetResAnm();
}

// Returns whether both chains are complete (nodes present, no +0x88 child),
// the two nodes share a +0x18 tag and play the same animation.
u32 CScn80496B0C::IsComplete() { return this->field_0x8->isSameAnim(this->field_0xC); }

u32 CScn80496B0C::HasChild2Node() { return this->field_0xC->field_0x84[0] != 0; }

// Translation of model node `nodeIdx` as the first child animates it (see
// AdvanceChrAnims), or its rest translation while nothing is bound.
void CScn80496B0C::RefreshTRS(ml::CVec3* outA, ml::CVec3* outB, ml::CVec3* outC, u32 nodeIdx) {
    if (!HasChild1Node()) {
        nw4r::g3d::ResNode node = this->field_0x1D0.GetResNode(nodeIdx);
        if (node.IsValid()) {
            nw4r::math::VEC3 t(node.GetTranslate());
            *outC = *(ml::CVec3*)&t;
        } else {
            outC->set(0.0f, 0.0f, 0.0f);
        }
        outA->set(0.0f, 0.0f, 0.0f);
        outB->set(0.0f, 0.0f, 0.0f);
        return;
    }
    this->field_0x8->AdvanceChrAnims(outA, outB, outC, nodeIdx);
}

// Per-frame update: sets every binding's rate to the scene's frame step, moves
// the cross-fade forward and, once both children play the same animation again,
// drops the second child's bindings.
void CScn80496B0C::UpdateCrossfade() {
    if (this->field_0x0 == NULL) {
        return;
    }
    if (!this->field_0x8->HasHead()) {
        return;
    }
    if (this->field_0x4->flags7A4 & 0x2000) {
        // Whole frames only.
        int frames = this->field_0x178 * this->field_0x0->getFrameDelta() + 0.5f;
        this->field_0x8->setUpdateRateInt(frames);
        this->field_0xC->setUpdateRateInt(frames);
    } else {
        this->field_0x8->setUpdateRate(this->field_0x178 * this->field_0x0->getFrameDelta());
        this->field_0xC->setUpdateRate(this->field_0x178 * this->field_0x0->getFrameDelta());
    }

    f32 weight = 1.0f;
    if (this->field_0xC->HasHead()) {
        this->field_0x174 += this->field_0x178 * this->field_0x0->getFrameDelta();
        if (this->field_0x170 <= this->field_0x174) {
            weight = 0.5f;
            // The fade ended during this step.
            if (this->field_0x170 >
                this->field_0x174 - this->field_0x178 * this->field_0x0->getFrameDelta()) {
                this->field_0x8->unbindModelNode(this->field_0x1D8);
            }
        } else {
            weight = 0.5f + 0.5f * ((this->field_0x170 - this->field_0x174) / this->field_0x170);
        }
    }
    this->field_0x8->StepBlendWeight(weight);

    if (!this->field_0xC->isHeadFlag8() && this->field_0xC->isSameAnim(this->field_0x8)) {
        this->field_0xC->releaseAll();
        this->field_0x8->bindModelNode(this->field_0x1D8);
    }
    this->field_0xC->StepBlendWeight(1.0f - weight);
}

// Child-object initializer: zeroes the three node-binding slots and the
// anim/scale state, then stamps the per-slot ids 0/1/2.
CScnChild80496B0C::CScnChild80496B0C() {
    field_0x90 = 0;
    field_0x92 = 0;
    field_0x94 = 0;
    field_0x96 = 0;
    field_0x98 = 0;
    field_0x9C.x = 0.0f;
    field_0x9C.y = 0.0f;
    field_0x9C.z = 0.0f;
    field_0xA8 = 0;
    field_0xAC = 0;
    memset(elems, 0, sizeof(elems));
    memset(field_0x84, 0, sizeof(field_0x84));
    elems[0].field_0x0 = 0;
    elems[1].field_0x0 = 1;
    elems[2].field_0x0 = 2;
}

CScnChild80496B0C::~CScnChild80496B0C() { releaseAll(); }

// Drops the bindings made from item-anim `tag` (all of them when it is NULL);
// the bindings behind a dropped one move up.
void CScnChild80496B0C::RefreshTag(CScnItemAnim* tag) {
    u32 i = 0;
    while (i < 3) {
        if (this->field_0x84[i] == NULL) {
            return;
        }
        if (this->field_0x84[i]->field_0x18 == tag || tag == NULL) {
            releaseNode(this->field_0x84[i]);
            for (u32 k = i; k < 2; k++) {
                this->field_0x84[k] = this->field_0x84[k + 1];
                this->field_0x84[k + 1] = NULL;
            }
        } else {
            i++;
        }
    }
}

// Makes a new animation object the head binding. `value` is the number of
// frames to blend in over; 0 drops the bindings made so far.
u32 CScnChild80496B0C::BindChrAnim(nw4r::g3d::ResAnmChr chr, nw4r::g3d::AnmObjChrRes* pAnmObj,
                                   CScnItemAnim* tag, u32 value, u32 flag) {
    if (value == 0) {
        releaseAll();
    }

    int count;
    for (count = 0; count < 3; count++) {
        if (this->field_0x84[count] == NULL) break;
    }
    if (count >= this->field_0x94) {
        // Full: drop the oldest binding behind the head.
        for (int i = 2; i >= 1; i--) {
            if (this->field_0x84[i] != NULL) {
                releaseNode(this->field_0x84[i]);
                this->field_0x84[i] = NULL;
                break;
            }
        }
    }

    CScnNode80496B0C* rec = NULL;
    for (int i = 0; i < 3; i++) {
        if (this->elems[i].field_0x10 == NULL) {
            rec = &this->elems[i];
            break;
        }
    }

    rec->mResAnm = chr;
    rec->field_0x10 = pAnmObj;
    rec->field_0x18 = tag;
    rec->field_0x4 = value;
    rec->field_0x8 = 0.0f;
    rec->field_0xC = 1.0f;
    rec->field_0x20 = 0.0f;
    rec->field_0x1C = pAnmObj->GetResAnm().GetNumFrame();
    rec->field_0x2 = 0;
    if (flag != 0) {
        rec->field_0x2 |= 1;
    } else {
        rec->field_0x2 &= ~1;
    }
    rec->field_0x24 = 0.0f;
    if (pAnmObj->GetResAnm().GetAnmPolicy() == nw4r::g3d::ANM_POLICY_LOOP) {
        rec->field_0x2 |= 2;
    } else {
        rec->field_0x2 &= ~2;
    }

    rec->field_0x28 = this->field_0xAC->nextStamp();

    nw4r::g3d::AnmObjChrBlend* blend = this->field_0x98;
    int idx = this->field_0x90 * 3 + rec->field_0x0;
    blend->SetWeight(idx, 0.0f);
    blend->Attach(idx, pAnmObj);
    this->field_0x92++;
    this->field_0x96 = flag;

    if (this->field_0x84[0] != NULL && !(this->field_0x84[0]->field_0x2 & 2)) {
        this->field_0x84[0]->field_0x10->SetUpdateRate(0.0f);
    }
    for (int i = 2; i > 0; i--) {
        this->field_0x84[i] = this->field_0x84[i - 1];
    }
    if (this->field_0x84[0] != NULL) {
        this->field_0xAC->notifyReplaced(this->field_0x84[0]->field_0x28, this->field_0x90 != 0);
    }
    this->field_0x84[0] = rec;
    return rec->field_0x28;
}

// Moves the head's blend-in forward and spreads the blend weights over the
// bindings; `rate` is this child's share of the cross-fade.
void CScnChild80496B0C::StepBlendWeight(f32 rate) {
    if (this->field_0x84[0] == NULL) {
        return;
    }
    this->field_0x84[0]->field_0x24 = getFrame();

    // Keep the bindings behind the head sorted by weight, heaviest first.
    bool swapped;
    do {
        swapped = false;
        for (int i = 1; i < 2; i++) {
            if (this->field_0x84[i + 1] != NULL &&
                this->field_0x84[i]->field_0xC < this->field_0x84[i + 1]->field_0xC) {
                CScnNode80496B0C* node = this->field_0x84[i + 1];
                this->field_0x84[i + 1] = this->field_0x84[i];
                this->field_0x84[i] = node;
                swapped = true;
            }
        }
    } while (swapped);

    CScnNode80496B0C* head = this->field_0x84[0];
    if (head->field_0x8 < head->field_0x4) {
        head->field_0x8 += ml::math::abs(head->field_0x18->mParent->getFrameDelta());
        if (head->field_0x8 > head->field_0x4) {
            head->field_0x8 = head->field_0x4;
        }
        head->field_0xC = head->field_0x8 / head->field_0x4;
        if (head->field_0x8 >= head->field_0x4) {
            releaseTail();
        }
    } else if (head->field_0x4 <= 0.0001f) {
        releaseTail();
    }

    f32 weight = head->field_0xC;
    if (this->field_0x92 == 1) {
        weight = 1.0f;
    }
    head->field_0x20 = weight;
    f32 total = head->field_0x20;
    f32 rest = 1.0f - weight;
    for (int i = 1; i < 3; i++) {
        if (this->field_0x84[i] == NULL) break;
        this->field_0x84[i]->field_0x20 = rest * this->field_0x84[i]->field_0xC;
        total += this->field_0x84[i]->field_0x20;
    }
    if (total > 0.0f) {
        for (int i = 0; i < 3; i++) {
            if (this->field_0x84[i] == NULL) break;
            this->field_0x84[i]->field_0x20 /= total;
        }
    }
    for (int i = 0; i < 3; i++) {
        CScnNode80496B0C* node = this->field_0x84[i];
        if (node == NULL) break;
        this->field_0x98->SetWeight(this->field_0x90 * 3 + node->field_0x0, rate * node->field_0x20);
    }
}

// Sums the bindings' weighted translation of model node `arg`: into vecB (x/z of
// a head that moves the model) or vecC. For a moving head outDelta receives
// how far it moved since the last call.
void CScnChild80496B0C::AdvanceChrAnims(ml::CVec3* outDelta, ml::CVec3* vecB, ml::CVec3* vecC, u32 arg) {
    outDelta->set(0.0f, 0.0f, 0.0f);
    vecB->set(0.0f, 0.0f, 0.0f);
    vecC->set(0.0f, 0.0f, 0.0f);

    for (int i = 0; i < 3; i++) {
        if (this->field_0x84[i] == NULL) break;
        nw4r::g3d::ChrAnmResult result;
        ml::CVec3 trans;
        this->field_0x84[i]->field_0x10->GetResult(&result, arg);
        result.GetTranslate(trans);
        nw4r::math::VEC3Scale(trans, trans, this->field_0x84[i]->field_0x20);
        if (i == 0) {
            if (this->field_0x84[i]->field_0x2 & 1) {
                vecB->x += trans.x;
                vecC->y += trans.y;
                vecB->z += trans.z;
            } else {
                *vecC += trans;
            }
        } else {
            if (this->field_0x84[i]->field_0x2 & 1) {
                vecC->y += trans.y;
            } else {
                *vecC += trans;
            }
        }
    }

    if (this->field_0x84[0] != NULL && (this->field_0x84[0]->field_0x2 & 1)) {
        if (this->field_0x96 != 0) {
            this->field_0x96 = 0;
            this->field_0x9C = *vecB;
        } else {
            outDelta->x = vecB->x - this->field_0x9C.x;
            outDelta->z = vecB->z - this->field_0x9C.z;
            this->field_0x9C = *vecB;
        }
    }
}
