// Auto-scaffolded catalog TU for monolib/src/scn/CScnItemModel
// Replace stubs with high-level C/C++ during decomp.

#include <harness_catalog.h>
#include "libs/monolib/src/scn/CScnItemModel.hpp"
#include "monolib/device/CDeviceVI.hpp"
#include "monolib/scn/code_804BF59C.hpp"
#include "monolib/scn/CScn.hpp"
#include "monolib/util/MemManager.hpp"
#include <monolib/scn/CScnItemCameraNw4r.hpp>
#include "libs/monolib/src/scn/CScnItemModelNw4r.hpp"

// Cross-unit pool iterator (retail C-ABI, unmangled symbol; defined in
// CScnItemPool.cpp). Iterates the pool's reslist and clears matching
// references on every item via simClearNodeRefs.
extern "C" void CScnItemPool_forEachClearNodeRefs(CScnItemPool* pool, CScnItemModel* item);

// Tail-called from simGetLeafAnimDist / simGetLeafAnimDist2 (retail C-ABI, unmangled
// symbols; defined in CScn_80496B0C.cpp; declared in CScnItemModel.hpp so
// the call reloc names stay verbatim).
// Defined below in this TU; forward-declared for simSetLeafFlag4000's depth-5
// tail call. noinline: retail makes a real tail call here (MWCC_CASES
// MWCC_CASES 9135 - same-TU helpers get auto-inlined otherwise).

void simToggleWordBits(u8* itemModel, u32 flags, u32 enable);


// Same-TU chain-walk helpers (defined below in this TU); forward-declared
// so simCoupleModel can inline their walk shapes with the depth-5/4 handle
// calling the helper (the retail keeps those as real calls).
extern "C" void simSetLeafFlag4000(CScnItemModel* itemModel, u32 param);
void simMarkTree80000(CScnItemModel* itemModel, u32 param);
extern "C" u32 simQueryLeafAnim(CScnItemModel* node);

// CScnItemModel::CScnItemModel: kind-1 scene item. Initialises the anim
// sub-object at 0xC, the act-data floats at 0x2D8..0x318, the embedded light
// env at 0x31C, the model fields, clears the embedded transform, then zeroes
// both reference lists.
CScnItemModel::CScnItemModel(CScn* pParent, u32 resData)
    : CScnItem(pParent, 1), value2DC(0.0f), value2E0(0.0f), value2E4(0.0f),
      value2E8(0.0f), value2EC(0.0f), value2F0(0.0f), value2F4(0.0f),
      value2F8(0.0f), value2FC(0.0f), value300(0.0f), value304(1.0f),
      value308(1.0f), value30C(1.0f), value310(0.0f), value314(0.0f),
      value318(0.0f), flags7A4(0), flags7A8(0), value7AC(0.0f), value7B0(1.0f),
      field_0x7C4(0), field_0x7C8(0), value7CC(0.0f), value7D0(0.0f),
      value7D4(0.0f), value7D8(0.0f), value7DC(0.0f), value7E0(0.0f),
      value7E4(resData), value7E8(1), field_7EC(0), count820(0), field_854(0),
      value858(-1.0f), field_85C(0), field_860(0) {
    mTransform.clear();
    for (int i = 0; i < 4; i++) {
        slots7B4[i] = 0;
    }
    for (int i = 0; i < 4; i++) {
        slots834[i] = 0;
        field_844[i] = 0;
    }
}

// CScnItemModel824::~CScnItemModel824 (retail 0x8048268C): releases the owned
// buffer (field_C != 0xFFFFFFFF) and resets the fields. Defined right after
// the model ctor, so MWCC inlines it into ~CScnItemModel and keeps this copy.
CScnItemModel824::~CScnItemModel824() {
    field_4 = 0;
    if (field_C != 0xFFFFFFFF) {
        if (field_0 != nullptr) {
            mtl::MemManager::deallocate(field_0);
            field_0 = nullptr;
        }
    }
    field_0 = nullptr;
    field_8 = nullptr;
    field_C = -1;
}

// CScnItemModel::~CScnItemModel: the members destroy themselves (member824,
// mEnvLight, mChrAnim).
CScnItemModel::~CScnItemModel() {}

extern "C" void simResetAnimAtC(u8* itemModel, const char* name) { scn80496SetNodeIdByName((CScn80496B0C*)((char*)itemModel + 0xc), name); }

// simMarkTree100000: set/clear the 0x100000 flag at 0x7A4 on self, then walk
// simMarkTree100000: set/clear the 0x100000 flag at 0x7A4 on self, then walk
// the model tree: for every live model in the 4-slot list, then the linked
// model, repeat the flag and recurse two levels down the reference list
// before recursing simMarkTree100000 itself on the deepest nodes. The 7C4 chain
// is followed 2 levels at the top (the recursion covers deeper levels).
// Same shape as simMarkTree80000 (retail sizes identical, 0x2B8); extern "C"
// keeps the self-recursion reloc name verbatim (reloc-site gate).
// Flag helper comment retained at site; inline set/clear form matches retail
// branch-for-branch.
extern "C" void simMarkTree100000(CScnItemModel* itemModel, u32 param) {
    u32 i, j, k;
    if (param) {
        itemModel->flags7A4 |= 0x100000;
    } else {
        itemModel->flags7A4 &= ~0x100000;
    }
    for (i = 0; i < 4; i++) {
        CScnItemModel* a = itemModel->slots7B4[i];
        if (a != 0) {
            if (param != 0) {
                a->flags7A4 |= 0x100000;
            } else {
                a->flags7A4 &= ~0x100000;
            }
            for (j = 0; j < 4; j++) {
                CScnItemModel* b = a->slots7B4[j];
                if (b != 0) {
                    if (param != 0) {
                        b->flags7A4 |= 0x100000;
                    } else {
                        b->flags7A4 &= ~0x100000;
                    }
                    for (k = 0; k < 4; k++) {
                        CScnItemModel* c = b->slots7B4[k];
                        if (c != 0) {
                            simMarkTree100000(c, param);
                        }
                    }
                    if (b->field_0x7C4 != 0) {
                        simMarkTree100000(b->field_0x7C4, param);
                    }
                }
            }
            CScnItemModel* b = a->field_0x7C4;
            if (b != 0) {
                if (param != 0) {
                    b->flags7A4 |= 0x100000;
                } else {
                    b->flags7A4 &= ~0x100000;
                }
                for (k = 0; k < 4; k++) {
                    CScnItemModel* c = b->slots7B4[k];
                    if (c != 0) {
                        simMarkTree100000(c, param);
                    }
                }
                if (b->field_0x7C4 != 0) {
                    simMarkTree100000(b->field_0x7C4, param);
                }
            }
        }
    }
    CScnItemModel* b = itemModel->field_0x7C4;
    if (b != 0) {
        if (param != 0) {
            b->flags7A4 |= 0x100000;
        } else {
            b->flags7A4 &= ~0x100000;
        }
        for (j = 0; j < 4; j++) {
            CScnItemModel* c = b->slots7B4[j];
            if (c != 0) {
                if (param != 0) {
                    c->flags7A4 |= 0x100000;
                } else {
                    c->flags7A4 &= ~0x100000;
                }
                for (k = 0; k < 4; k++) {
                    CScnItemModel* d = c->slots7B4[k];
                    if (d != 0) {
                        simMarkTree100000(d, param);
                    }
                }
                if (c->field_0x7C4 != 0) {
                    simMarkTree100000(c->field_0x7C4, param);
                }
            }
        }
        CScnItemModel* c = b->field_0x7C4;
        if (c != 0) {
            if (param != 0) {
                c->flags7A4 |= 0x100000;
            } else {
                c->flags7A4 &= ~0x100000;
            }
            for (k = 0; k < 4; k++) {
                CScnItemModel* d = c->slots7B4[k];
                if (d != 0) {
                    simMarkTree100000(d, param);
                }
            }
            if (c->field_0x7C4 != 0) {
                simMarkTree100000(c->field_0x7C4, param);
            }
        }
    }
}

// simRemoveFromPool: remove `self` from every item in the pool owned by the
// parent scene (mParent). Tail-calls the pool iterator.
void CScnItemModel::vfuncCC() {
    CScnItemPool_forEachClearNodeRefs(mParent->mItemPool, this);
}

// retail: cnt=*(self+0x820); *(u32*)(self+cnt*4+0x7F0)=r4; *(self+0x820)=cnt+1
// Single-expression postfix form fixes the Chaitin colors (MWCC_CASES
// array-push-with-counter, pushWordToBuf).
extern "C" void simPushWordToBuf(CScnItemModel* itemModel, u32 val) {
    itemModel->field_0x7F0[itemModel->count820++] = val;
}

// simGetLeafActData: walk the field_0x7C4 chain to its last node and return the
// base of its act-data region (node + 0x1F8). Hand-unrolled 5 levels with a
// self tail-call, mirroring simSetLeafDist7B0 (MWCC does not auto-unroll
// pointer-chasing loops; retail is this shape). extern "C" keeps the self
// tail-call reloc name verbatim (reloc-site gate, same as simSetLeafDist7B0).
void* simGetLeafActData(void* object) {
    CScnItemModel* itemModel = (CScnItemModel*)object;
    CScnItemModel* n1 = itemModel->field_0x7C4;
    if (n1 != 0) {
        CScnItemModel* n2 = n1->field_0x7C4;
        if (n2 != 0) {
            CScnItemModel* n3 = n2->field_0x7C4;
            if (n3 != 0) {
                CScnItemModel* n4 = n3->field_0x7C4;
                if (n4 != 0) {
                    CScnItemModel* n5 = n4->field_0x7C4;
                    if (n5 != 0) {
                        return simGetLeafActData(n5);
                    }
                    return (u8*)&n4->mTransform;
                }
                return (u8*)&n3->mTransform;
            }
            return (u8*)&n2->mTransform;
        }
        return (u8*)&n1->mTransform;
    }
    return (u8*)&itemModel->mTransform;
}

// simAttachModel: when self has no linked model, fetch the model owned by
// self's scene owner (Scn_SetupAnimDefault), notify via the 1-arg virtual at vtable
// 0xAC, mark the whole model tree with the 0x80000 flag (simMarkTree80000 walk
// shape, recursing simMarkTree80000(c, 1) at depth 3), then sync bit 9 of
// self->flags7A4 onto the model (set 0x40 / clear 0x400000), notify via
// vtable 0x64 and return 1. extern "C" keeps the call reloc names verbatim.
extern "C" u32 simAttachModel(CScnItemModel* itemModel, nw4r::g3d::ResFileData* data) {
    CScnItemModel* model = itemModel->mParent->loadModel(data);
    if (model == 0) {
        return 0;
    }
    itemModel->vfuncAC(model);
    // 0x80000 flag tree walk (simMarkTree80000 shape, always set; recursion
    // hands the depth-3+ nodes to simMarkTree80000 with enable = 1).
    u32 i, j, k;
    model->flags7A4 |= 0x80000;
    for (i = 0; i < 4; i++) {
        CScnItemModel* a = model->slots7B4[i];
        if (a != 0) {
            a->flags7A4 |= 0x80000;
            for (j = 0; j < 4; j++) {
                CScnItemModel* b = a->slots7B4[j];
                if (b != 0) {
                    b->flags7A4 |= 0x80000;
                    for (k = 0; k < 4; k++) {
                        CScnItemModel* c = b->slots7B4[k];
                        if (c != 0) {
                            simMarkTree80000(c, 1);
                        }
                    }
                    if (b->field_0x7C4 != 0) {
                        simMarkTree80000(b->field_0x7C4, 1);
                    }
                }
            }
            CScnItemModel* b = a->field_0x7C4;
            if (b != 0) {
                b->flags7A4 |= 0x80000;
                for (k = 0; k < 4; k++) {
                    CScnItemModel* c = b->slots7B4[k];
                    if (c != 0) {
                        simMarkTree80000(c, 1);
                    }
                }
                if (b->field_0x7C4 != 0) {
                    simMarkTree80000(b->field_0x7C4, 1);
                }
            }
        }
    }
    CScnItemModel* b = model->field_0x7C4;
    if (b != 0) {
        b->flags7A4 |= 0x80000;
        for (j = 0; j < 4; j++) {
            CScnItemModel* c = b->slots7B4[j];
            if (c != 0) {
                c->flags7A4 |= 0x80000;
                for (k = 0; k < 4; k++) {
                    CScnItemModel* d = c->slots7B4[k];
                    if (d != 0) {
                        simMarkTree80000(d, 1);
                    }
                }
                if (c->field_0x7C4 != 0) {
                    simMarkTree80000(c->field_0x7C4, 1);
                }
            }
        }
        CScnItemModel* c2 = b->field_0x7C4;
        if (c2 != 0) {
            c2->flags7A4 |= 0x80000;
            for (k = 0; k < 4; k++) {
                CScnItemModel* d = c2->slots7B4[k];
                if (d != 0) {
                    simMarkTree80000(d, 1);
                }
            }
            if (c2->field_0x7C4 != 0) {
                simMarkTree80000(c2->field_0x7C4, 1);
            }
        }
    }
    // sync bit 9 of self->flags7A4 onto the model.
    if (itemModel->flags7A4 & 0x400000) {
        model->flags7A4 |= 0x400000;
    } else {
        model->flags7A4 &= ~0x400000;
    }
    model->vfunc64(4);
    return 1;
}

// simCoupleModel: model-coupling setup. When self has no linked model, create
// one: fetch the model owned by self's scene owner (Scn_SetupAnimDefault), copy
// self's chain-last 0x7B0 fade distance onto the model's chain-last node
// (the two 0x7B0 chain walks are inlined - shallow leaves use lfs/stfs,
// depth-5/4 handles call simGetLeafDist7B0 / simSetLeafDist7B0), notify via the
// 1-arg virtual at vtable 0xB0, sync the 0x4000 / 0x400000 flags from self
// onto the model chain's last node (simSetLeafFlag4000 shape; the 0x4000 param is
// bit 14 of self->flags7A4), sync the 0x4 flag at 0x7A8, mark the whole
// model tree with the 0x80000 flag (simMarkTree80000 walk shape, recursing
// simMarkTree80000(c, 1) at depth 3), then notify via vtable 0x64 and return 1.
// extern "C" keeps the call reloc names verbatim (reloc-site gate).
u32 simCoupleModel(CScnItemModel* itemModel, void* nameParam) {
    if (itemModel->field_0x7C4 != 0) {
        return 1;
    }
    CScnItemModel* model = itemModel->mParent->loadModel((nw4r::g3d::ResFileData*)nameParam);
    if (model == 0) {
        return 0;
    }
    // walk 1: last node's 0x7B0 distance of self's chain (simGetLeafDist7B0 /
    // lfs leaves), cur/next shape (alternating rotation with self in r30).
    f32 value;
    CScnItemModel* cur = itemModel;
    CScnItemModel* next = cur->field_0x7C4;
    if (next != 0) {
        cur = next;
        next = cur->field_0x7C4;
        if (next != 0) {
            cur = next;
            next = cur->field_0x7C4;
            if (next != 0) {
                cur = next;
                next = cur->field_0x7C4;
                if (next != 0) {
                    cur = next;
                    next = cur->field_0x7C4;
                    if (next != 0) {
                        value = simGetLeafDist7B0(next);
                    } else {
                        value = cur->value7B0;
                    }
                } else {
                    value = cur->value7B0;
                }
            } else {
                value = cur->value7B0;
            }
        } else {
            value = cur->value7B0;
        }
    } else {
        value = cur->value7B0;
    }
    // walk 2: store the distance onto model's chain last node (simSetLeafDist7B0
    // / stfs leaves).
    CScnItemModel* n1 = model->field_0x7C4;
    if (n1 != 0) {
        CScnItemModel* n2 = n1->field_0x7C4;
        if (n2 != 0) {
            CScnItemModel* n3 = n2->field_0x7C4;
            if (n3 != 0) {
                CScnItemModel* n4 = n3->field_0x7C4;
                if (n4 != 0) {
                    simSetLeafDist7B0(n4, value);
                } else {
                    n3->value7B0 = value;
                }
            } else {
                n2->value7B0 = value;
            }
        } else {
            n1->value7B0 = value;
        }
    } else {
        model->value7B0 = value;
    }
    itemModel->vfuncB0(model);
    // walk 3: set/clear the 0x4000 flag on model's chain last node (param =
    // bit 14 of self->flags7A4). Inline set/clear at depths 1-4, the depth-5
    // handle calls simSetLeafFlag4000 (which itself uses simToggleWordBits deeper).
    u32 param = (itemModel->flags7A4 >> 14) & 1;
    CScnItemModel* k1 = model->field_0x7C4;
    if (k1 != 0) {
        CScnItemModel* k2 = k1->field_0x7C4;
        if (k2 != 0) {
            CScnItemModel* k3 = k2->field_0x7C4;
            if (k3 != 0) {
                CScnItemModel* k4 = k3->field_0x7C4;
                if (k4 != 0) {
                    CScnItemModel* k5 = k4->field_0x7C4;
                    if (k5 != 0) {
                        simSetLeafFlag4000(k5, param);
                    } else {
                        if (param != 0) {
                            k4->flags7A4 |= 0x4000;
                        } else {
                            k4->flags7A4 &= ~0x4000;
                        }
                    }
                } else {
                    if (param != 0) {
                        k3->flags7A4 |= 0x4000;
                    } else {
                        k3->flags7A4 &= ~0x4000;
                    }
                }
            } else {
                if (param != 0) {
                    k2->flags7A4 |= 0x4000;
                } else {
                    k2->flags7A4 &= ~0x4000;
                }
            }
        } else {
            if (param != 0) {
                k1->flags7A4 |= 0x4000;
            } else {
                k1->flags7A4 &= ~0x4000;
            }
        }
    } else {
        if (param != 0) {
            model->flags7A4 |= 0x4000;
        } else {
            model->flags7A4 &= ~0x4000;
        }
    }
    // sync the 0x4 flag at 0x7A8 from self onto model.
    if (itemModel->flags7A8 & 0x4) {
        model->flags7A8 |= 0x4;
    } else {
        model->flags7A8 &= ~0x4;
    }
    // 0x80000 flag tree walk (simMarkTree80000 shape, always set; recursion
    // hands the depth-3+ nodes to simMarkTree80000 with enable = 1).
    u32 i, j, k;
    model->flags7A4 |= 0x80000;
    for (i = 0; i < 4; i++) {
        CScnItemModel* a = model->slots7B4[i];
        if (a != 0) {
            a->flags7A4 |= 0x80000;
            for (j = 0; j < 4; j++) {
                CScnItemModel* b = a->slots7B4[j];
                if (b != 0) {
                    b->flags7A4 |= 0x80000;
                    for (k = 0; k < 4; k++) {
                        CScnItemModel* c = b->slots7B4[k];
                        if (c != 0) {
                            simMarkTree80000(c, 1);
                        }
                    }
                    if (b->field_0x7C4 != 0) {
                        simMarkTree80000(b->field_0x7C4, 1);
                    }
                }
            }
            CScnItemModel* b = a->field_0x7C4;
            if (b != 0) {
                b->flags7A4 |= 0x80000;
                for (u32 k = 0; k < 4; k++) {
                    CScnItemModel* c = b->slots7B4[k];
                    if (c != 0) {
                        simMarkTree80000(c, 1);
                    }
                }
                if (b->field_0x7C4 != 0) {
                    simMarkTree80000(b->field_0x7C4, 1);
                }
            }
        }
    }
    CScnItemModel* b = model->field_0x7C4;
    if (b != 0) {
        b->flags7A4 |= 0x80000;
        for (j = 0; j < 4; j++) {
            CScnItemModel* c = b->slots7B4[j];
            if (c != 0) {
                c->flags7A4 |= 0x80000;
                for (u32 k = 0; k < 4; k++) {
                    CScnItemModel* d = c->slots7B4[k];
                    if (d != 0) {
                        simMarkTree80000(d, 1);
                    }
                }
                if (c->field_0x7C4 != 0) {
                    simMarkTree80000(c->field_0x7C4, 1);
                }
            }
        }
        CScnItemModel* c = b->field_0x7C4;
        if (c != 0) {
            c->flags7A4 |= 0x80000;
            for (u32 k = 0; k < 4; k++) {
                CScnItemModel* d = c->slots7B4[k];
                if (d != 0) {
                    simMarkTree80000(d, 1);
                }
            }
            if (c->field_0x7C4 != 0) {
                simMarkTree80000(c->field_0x7C4, 1);
            }
        }
    }
    // sync the 0x400000 flag from self onto model.
    if (itemModel->flags7A4 & 0x400000) {
        model->flags7A4 |= 0x400000;
    } else {
        model->flags7A4 &= ~0x400000;
    }
    model->vfunc64(4);
    return 1;
}

// simSetFlag2OnTree: set/clear the 0x2 flag (bit 30) on self to match `param`
// (skipping the whole body when the flag already equals it), notify via the
// 1-arg virtual at vtable 0xA4, then recurse into every live model in both
// 4-slot reference lists and the linked model at 0x7C4. extern "C" keeps
// the self-recursion reloc names verbatim (reloc-site gate, same as
// simGetLeafAnimDist).
extern "C" void simSetFlag2OnTree(CScnItemModel* itemModel, u32 param) {
    if (param ^ ((itemModel->flags7A4 >> 1) & 1)) {
        // volatile: retail re-reads the field in each branch (MWCC CSE would
        // otherwise reuse the guard's loaded value and shrink the function).
        if (param != 0) {
            *(volatile u32*)&itemModel->flags7A4 |= 0x2;
        } else {
            *(volatile u32*)&itemModel->flags7A4 &= ~0x2;
        }
        itemModel->vfuncA4(1);
        for (u32 i = 0; i < 4; i++) {
            CScnItemModel* item = itemModel->slots7B4[i];
            if (item != 0) {
                simSetFlag2OnTree(item, param);
            }
        }
        if (itemModel->field_0x7C4 != 0) {
            simSetFlag2OnTree(itemModel->field_0x7C4, param);
        }
        for (u32 i = 0; i < 4; i++) {
            CScnItemModel* item = itemModel->slots834[i];
            if (item != 0) {
                simSetFlag2OnTree(item, param);
            }
        }
    }
}

// simBindChrAnim: bind the chr animation resource to the model tree. After an
// entry guard on the resFile's chr-entry count vs `index`, walks the 7C4
// chain re-checking the count at each of the first 3 nodes (a failed check
// clears the result to 0 but still runs the trailing 0x80 flag on self).
// Deeper than 3 the function recurses on the next node. When the chain ends
// at n1/n2 the node is bound directly: simQueryLeafAnim finds the leaf (the
// deep walk), scn80496BindChrAnmPack binds the resource on the node's 0xC sub-object,
// and the 0x200 flag is set iff the first leaf is null but the re-walk finds
// a leaf. When self has no 7C4 child, the deep walk runs from the 7C4 / 7C8
// / self chain (simQueryLeafAnim shape inlined twice) and self gets the same
// 0x200 treatment, then self's 0x80 flag is set and the resource result is
// returned. extern "C" keeps the call reloc names verbatim.
extern "C" u32 simBindChrAnim(CScnItemModel* itemModel, CScnItemAnimResFile* resFile,
                             int index, u32 c, s32 f, u32 g, u32 h) {
    if ((int)resFile->resFile.GetResAnmChrNumEntries() <= index || index < 0) {
        return 0;
    }
    u32 result;
    CScnItemModel* n1 = itemModel->field_0x7C4;
    if (n1 != 0) {
        if ((int)resFile->resFile.GetResAnmChrNumEntries() <= index || index < 0) {
            result = 0;
        } else {
            CScnItemModel* n2 = n1->field_0x7C4;
            if (n2 != 0) {
                if ((int)resFile->resFile.GetResAnmChrNumEntries() <= index || index < 0) {
                    result = 0;
                } else {
                    CScnItemModel* n3 = n2->field_0x7C4;
                    if (n3 != 0) {
                        result = simBindChrAnim(n3, resFile, index, c, f, g, h);
                    } else {
                        u32 leaf = simQueryLeafAnim(n2);
                        result = scn80496BindChrAnmPack(&n2->mChrAnim, (CScnItemAnim*)resFile, index, c, f, g, h);
                        if (leaf == 0 && simQueryLeafAnim(n2) != 0) {
                            n2->flags7A4 |= 0x200;
                        } else {
                            n2->flags7A4 &= ~0x200;
                        }
                    }
                    n2->flags7A4 |= 0x80;
                }
            } else {
                u32 leaf = simQueryLeafAnim(n1);
                result = scn80496BindChrAnmPack(&n1->mChrAnim, (CScnItemAnim*)resFile, index, c, f, g, h);
                if (leaf == 0 && simQueryLeafAnim(n1) != 0) {
                    n1->flags7A4 |= 0x200;
                } else {
                    n1->flags7A4 &= ~0x200;
                }
            }
            n1->flags7A4 |= 0x80;
        }
    } else {
        // deep walk #1: leaf of the tree below self. E(base, 3) descent
        // (simQueryLeafAnim shape, one level shallower than the helper: the
        // depth-3 handle calls simQueryLeafAnim itself; H budgets 0..2).
        u32 leafAnim;
        CScnItemModel* base = itemModel->field_0x7C4;
        if (base != 0) {
            CScnItemModel* e1 = base->field_0x7C4;
            if (e1 != 0) {
                CScnItemModel* e2 = e1->field_0x7C4;
                if (e2 != 0) {
                    CScnItemModel* e3 = e2->field_0x7C4;
                    if (e3 != 0) {
                        leafAnim = simQueryLeafAnim(e3);
                    } else if (e2->field_0x7C8 != 0) {
                        leafAnim = simQueryLeafAnim(e2->field_0x7C8);
                    } else {
                        leafAnim = scn80496HasChild1Node((u8*)&e2->mChrAnim);
                    }
                } else {
                    CScnItemModel* m1 = e1->field_0x7C8;
                    if (m1 != 0) {
                        CScnItemModel* d1 = m1->field_0x7C4;
                        if (d1 != 0) {
                            leafAnim = simQueryLeafAnim(d1);
                        } else if (m1->field_0x7C8 != 0) {
                            leafAnim = simQueryLeafAnim(m1->field_0x7C8);
                        } else {
                            leafAnim = scn80496HasChild1Node((u8*)&m1->mChrAnim);
                        }
                    } else {
                        leafAnim = scn80496HasChild1Node((u8*)&e1->mChrAnim);
                    }
                }
            } else {
                CScnItemModel* m1 = base->field_0x7C8;
                if (m1 != 0) {
                    CScnItemModel* d1 = m1->field_0x7C4;
                    if (d1 != 0) {
                        CScnItemModel* d2 = d1->field_0x7C4;
                        if (d2 != 0) {
                            leafAnim = simQueryLeafAnim(d2);
                        } else if (d1->field_0x7C8 != 0) {
                            leafAnim = simQueryLeafAnim(d1->field_0x7C8);
                        } else {
                            leafAnim = scn80496HasChild1Node((u8*)&d1->mChrAnim);
                        }
                    } else {
                        CScnItemModel* m2 = m1->field_0x7C8;
                        if (m2 != 0) {
                            CScnItemModel* e1b = m2->field_0x7C4;
                            if (e1b != 0) {
                                leafAnim = simQueryLeafAnim(e1b);
                            } else if (m2->field_0x7C8 != 0) {
                                leafAnim = simQueryLeafAnim(m2->field_0x7C8);
                            } else {
                                leafAnim = scn80496HasChild1Node((u8*)&m2->mChrAnim);
                            }
                        } else {
                            leafAnim = scn80496HasChild1Node((u8*)&m1->mChrAnim);
                        }
                    }
                } else {
                    leafAnim = scn80496HasChild1Node((u8*)&base->mChrAnim);
                }
            }
        } else {
            CScnItemModel* base2 = itemModel->field_0x7C8;
            if (base2 != 0) {
                CScnItemModel* e1 = base2->field_0x7C4;
                if (e1 != 0) {
                    CScnItemModel* e2 = e1->field_0x7C4;
                    if (e2 != 0) {
                        CScnItemModel* e3 = e2->field_0x7C4;
                        if (e3 != 0) {
                            leafAnim = simQueryLeafAnim(e3);
                        } else if (e2->field_0x7C8 != 0) {
                            leafAnim = simQueryLeafAnim(e2->field_0x7C8);
                        } else {
                            leafAnim = scn80496HasChild1Node((u8*)&e2->mChrAnim);
                        }
                    } else {
                        CScnItemModel* m1 = e1->field_0x7C8;
                        if (m1 != 0) {
                            CScnItemModel* d1 = m1->field_0x7C4;
                            if (d1 != 0) {
                                leafAnim = simQueryLeafAnim(d1);
                            } else if (m1->field_0x7C8 != 0) {
                                leafAnim = simQueryLeafAnim(m1->field_0x7C8);
                            } else {
                                leafAnim = scn80496HasChild1Node((u8*)&m1->mChrAnim);
                            }
                        } else {
                            leafAnim = scn80496HasChild1Node((u8*)&e1->mChrAnim);
                        }
                    }
                } else {
                    CScnItemModel* m1 = base2->field_0x7C8;
                    if (m1 != 0) {
                        CScnItemModel* d1 = m1->field_0x7C4;
                        if (d1 != 0) {
                            CScnItemModel* d2 = d1->field_0x7C4;
                            if (d2 != 0) {
                                leafAnim = simQueryLeafAnim(d2);
                            } else if (d1->field_0x7C8 != 0) {
                                leafAnim = simQueryLeafAnim(d1->field_0x7C8);
                            } else {
                                leafAnim = scn80496HasChild1Node((u8*)&d1->mChrAnim);
                            }
                        } else {
                            CScnItemModel* m2 = m1->field_0x7C8;
                            if (m2 != 0) {
                                CScnItemModel* e1b = m2->field_0x7C4;
                                if (e1b != 0) {
                                    leafAnim = simQueryLeafAnim(e1b);
                                } else if (m2->field_0x7C8 != 0) {
                                    leafAnim = simQueryLeafAnim(m2->field_0x7C8);
                                } else {
                                    leafAnim = scn80496HasChild1Node((u8*)&m2->mChrAnim);
                                }
                            } else {
                                leafAnim = scn80496HasChild1Node((u8*)&m1->mChrAnim);
                            }
                        }
                    } else {
                        leafAnim = scn80496HasChild1Node((u8*)&base2->mChrAnim);
                    }
                }
            } else {
                leafAnim = scn80496HasChild1Node((u8*)&itemModel->mChrAnim);
            }
        }
        result = scn80496BindChrAnmPack(&itemModel->mChrAnim, (CScnItemAnim*)resFile, index, c, f, g, h);
        if (leafAnim == 0) {
            // deep walk #2: re-walk when the first leaf was null.
            u32 w2;
            CScnItemModel* base = itemModel->field_0x7C4;
            if (base != 0) {
                CScnItemModel* e1 = base->field_0x7C4;
                if (e1 != 0) {
                    CScnItemModel* e2 = e1->field_0x7C4;
                    if (e2 != 0) {
                        CScnItemModel* e3 = e2->field_0x7C4;
                        if (e3 != 0) {
                            w2 = simQueryLeafAnim(e3);
                        } else if (e2->field_0x7C8 != 0) {
                            w2 = simQueryLeafAnim(e2->field_0x7C8);
                        } else {
                            w2 = scn80496HasChild1Node((u8*)&e2->mChrAnim);
                        }
                    } else {
                        CScnItemModel* m1 = e1->field_0x7C8;
                        if (m1 != 0) {
                            CScnItemModel* d1 = m1->field_0x7C4;
                            if (d1 != 0) {
                                w2 = simQueryLeafAnim(d1);
                            } else if (m1->field_0x7C8 != 0) {
                                w2 = simQueryLeafAnim(m1->field_0x7C8);
                            } else {
                                w2 = scn80496HasChild1Node((u8*)&m1->mChrAnim);
                            }
                        } else {
                            w2 = scn80496HasChild1Node((u8*)&e1->mChrAnim);
                        }
                    }
                } else {
                    CScnItemModel* m1 = base->field_0x7C8;
                    if (m1 != 0) {
                        CScnItemModel* d1 = m1->field_0x7C4;
                        if (d1 != 0) {
                            CScnItemModel* d2 = d1->field_0x7C4;
                            if (d2 != 0) {
                                w2 = simQueryLeafAnim(d2);
                            } else if (d1->field_0x7C8 != 0) {
                                w2 = simQueryLeafAnim(d1->field_0x7C8);
                            } else {
                                w2 = scn80496HasChild1Node((u8*)&d1->mChrAnim);
                            }
                        } else {
                            CScnItemModel* m2 = m1->field_0x7C8;
                            if (m2 != 0) {
                                CScnItemModel* e1b = m2->field_0x7C4;
                                if (e1b != 0) {
                                    w2 = simQueryLeafAnim(e1b);
                                } else if (m2->field_0x7C8 != 0) {
                                    w2 = simQueryLeafAnim(m2->field_0x7C8);
                                } else {
                                    w2 = scn80496HasChild1Node((u8*)&m2->mChrAnim);
                                }
                            } else {
                                w2 = scn80496HasChild1Node((u8*)&m1->mChrAnim);
                            }
                        }
                    } else {
                        w2 = scn80496HasChild1Node((u8*)&base->mChrAnim);
                    }
                }
            } else {
                CScnItemModel* base2 = itemModel->field_0x7C8;
                if (base2 != 0) {
                    CScnItemModel* e1 = base2->field_0x7C4;
                    if (e1 != 0) {
                        CScnItemModel* e2 = e1->field_0x7C4;
                        if (e2 != 0) {
                            CScnItemModel* e3 = e2->field_0x7C4;
                            if (e3 != 0) {
                                w2 = simQueryLeafAnim(e3);
                            } else if (e2->field_0x7C8 != 0) {
                                w2 = simQueryLeafAnim(e2->field_0x7C8);
                            } else {
                                w2 = scn80496HasChild1Node((u8*)&e2->mChrAnim);
                            }
                        } else {
                            CScnItemModel* m1 = e1->field_0x7C8;
                            if (m1 != 0) {
                                CScnItemModel* d1 = m1->field_0x7C4;
                                if (d1 != 0) {
                                    w2 = simQueryLeafAnim(d1);
                                } else if (m1->field_0x7C8 != 0) {
                                    w2 = simQueryLeafAnim(m1->field_0x7C8);
                                } else {
                                    w2 = scn80496HasChild1Node((u8*)&m1->mChrAnim);
                                }
                            } else {
                                w2 = scn80496HasChild1Node((u8*)&e1->mChrAnim);
                            }
                        }
                    } else {
                        CScnItemModel* m1 = base2->field_0x7C8;
                        if (m1 != 0) {
                            CScnItemModel* d1 = m1->field_0x7C4;
                            if (d1 != 0) {
                                CScnItemModel* d2 = d1->field_0x7C4;
                                if (d2 != 0) {
                                    w2 = simQueryLeafAnim(d2);
                                } else if (d1->field_0x7C8 != 0) {
                                    w2 = simQueryLeafAnim(d1->field_0x7C8);
                                } else {
                                    w2 = scn80496HasChild1Node((u8*)&d1->mChrAnim);
                                }
                            } else {
                                CScnItemModel* m2 = m1->field_0x7C8;
                                if (m2 != 0) {
                                    CScnItemModel* e1b = m2->field_0x7C4;
                                    if (e1b != 0) {
                                        w2 = simQueryLeafAnim(e1b);
                                    } else if (m2->field_0x7C8 != 0) {
                                        w2 = simQueryLeafAnim(m2->field_0x7C8);
                                    } else {
                                        w2 = scn80496HasChild1Node((u8*)&m2->mChrAnim);
                                    }
                                } else {
                                    w2 = scn80496HasChild1Node((u8*)&m1->mChrAnim);
                                }
                            }
                        } else {
                            w2 = scn80496HasChild1Node((u8*)&base2->mChrAnim);
                        }
                    }
                } else {
                    w2 = scn80496HasChild1Node((u8*)&itemModel->mChrAnim);
                }
            }
            if (w2 != 0) {
                itemModel->flags7A4 |= 0x200;
            } else {
                itemModel->flags7A4 &= ~0x200;
            }
        } else {
            itemModel->flags7A4 &= ~0x200;
        }
    }
    itemModel->flags7A4 |= 0x80;
    return result;
}

// simBindChrAnimChain: walk the field_0x7C4 chain binding the chr animation
// resource. At each of the first 4 nodes (self..n3) the resFile's entry
// count must exceed `index` (signed compare), else 0 is returned; the
// walk's tail calls scn80496CrossfadeStep on the last node's 0xC sub-object, and
// chains longer than 4 recurse. Nested form: the four scn80496CrossfadeStep
// return-handlers fall to the bottom of the function (retail order) and
// the `return 0` blocks stay inline after each count check.
extern "C" u32 simBindChrAnimChain(CScnItemModel* itemModel, CScnItemAnimResFile* resFile,
                             int index, u32 c, s32 f) {
    if ((int)resFile->resFile.GetResAnmChrNumEntries() <= index) {
        return 0;
    }
    CScnItemModel* n1 = itemModel->field_0x7C4;
    if (n1 != 0) {
        if ((int)resFile->resFile.GetResAnmChrNumEntries() <= index) {
            return 0;
        }
        CScnItemModel* n2 = n1->field_0x7C4;
        if (n2 != 0) {
            if ((int)resFile->resFile.GetResAnmChrNumEntries() <= index) {
                return 0;
            }
            CScnItemModel* n3 = n2->field_0x7C4;
            if (n3 != 0) {
                if ((int)resFile->resFile.GetResAnmChrNumEntries() <= index) {
                    return 0;
                }
                CScnItemModel* n4 = n3->field_0x7C4;
                if (n4 != 0) {
                    return simBindChrAnimChain(n4, resFile, index, c, f);
                }
                return scn80496CrossfadeStep(&n3->mChrAnim, (CScnItemAnim*)resFile, index, c, f);
            }
            return scn80496CrossfadeStep(&n2->mChrAnim, (CScnItemAnim*)resFile, index, c, f);
        }
        return scn80496CrossfadeStep(&n1->mChrAnim, (CScnItemAnim*)resFile, index, c, f);
    }
    return scn80496CrossfadeStep(&itemModel->mChrAnim, (CScnItemAnim*)resFile, index, c, f);
}

// simQueryLeafAnim: depth-first walk of the field_0x7C4 / field_0x7C8 tree,
// preferring the 7C4 child, down to the first leaf (both children null),
// then tail-calls scn80496HasChild1Node on the leaf's 0xC sub-object. The 7C4
// descent is unrolled 4 levels from the entry node; after a 7C8 escape the
// remaining descent budget shrinks by one (retail shape: E(node,4) with
// H(c,b) = { if c->7C8 == 0 -> scn80496HasChild1Node(c+0xC); else E(c->7C8, b) }).
// Every call is a tail call, so no frame is needed (retail starts with the
// first load).
extern "C" u32 simQueryLeafAnim(CScnItemModel* node) {
    // E(node, 4): descend the 7C4 chain 4 levels.
    CScnItemModel* n1 = node->field_0x7C4;
    if (n1 != 0) {
        CScnItemModel* n2 = n1->field_0x7C4;
        if (n2 != 0) {
            CScnItemModel* n3 = n2->field_0x7C4;
            if (n3 != 0) {
                CScnItemModel* n4 = n3->field_0x7C4;
                if (n4 != 0) {
                    return simQueryLeafAnim(n4);
                }
                // H(n3, 0)
                if (n3->field_0x7C8 != 0) {
                    return simQueryLeafAnim(n3->field_0x7C8);
                }
                return scn80496HasChild1Node((u8*)&n3->mChrAnim);
            }
            // H(n2, 1)
            CScnItemModel* m1 = n2->field_0x7C8;
            if (m1 != 0) {
                CScnItemModel* d1 = m1->field_0x7C4;
                if (d1 != 0) {
                    return simQueryLeafAnim(d1);
                }
                // H(m1, 0)
                if (m1->field_0x7C8 != 0) {
                    return simQueryLeafAnim(m1->field_0x7C8);
                }
                return scn80496HasChild1Node((u8*)&m1->mChrAnim);
            }
            return scn80496HasChild1Node((u8*)&n2->mChrAnim);
        }
        // H(n1, 2)
        CScnItemModel* m1 = n1->field_0x7C8;
        if (m1 != 0) {
            CScnItemModel* d1 = m1->field_0x7C4;
            if (d1 != 0) {
                CScnItemModel* d2 = d1->field_0x7C4;
                if (d2 != 0) {
                    return simQueryLeafAnim(d2);
                }
                // H(d1, 0)
                if (d1->field_0x7C8 != 0) {
                    return simQueryLeafAnim(d1->field_0x7C8);
                }
                return scn80496HasChild1Node((u8*)&d1->mChrAnim);
            }
            // H(m1, 1)
            CScnItemModel* m2 = m1->field_0x7C8;
            if (m2 != 0) {
                CScnItemModel* e1 = m2->field_0x7C4;
                if (e1 != 0) {
                    return simQueryLeafAnim(e1);
                }
                // H(m2, 0)
                if (m2->field_0x7C8 != 0) {
                    return simQueryLeafAnim(m2->field_0x7C8);
                }
                return scn80496HasChild1Node((u8*)&m2->mChrAnim);
            }
            return scn80496HasChild1Node((u8*)&m1->mChrAnim);
        }
        return scn80496HasChild1Node((u8*)&n1->mChrAnim);
    }
    // H(node, 3)
    CScnItemModel* m1 = node->field_0x7C8;
    if (m1 != 0) {
        CScnItemModel* d1 = m1->field_0x7C4;
        if (d1 != 0) {
            CScnItemModel* d2 = d1->field_0x7C4;
            if (d2 != 0) {
                CScnItemModel* d3 = d2->field_0x7C4;
                if (d3 != 0) {
                    return simQueryLeafAnim(d3);
                }
                // H(d2, 0)
                if (d2->field_0x7C8 != 0) {
                    return simQueryLeafAnim(d2->field_0x7C8);
                }
                return scn80496HasChild1Node((u8*)&d2->mChrAnim);
            }
            // H(d1, 1)
            CScnItemModel* m2 = d1->field_0x7C8;
            if (m2 != 0) {
                CScnItemModel* e1 = m2->field_0x7C4;
                if (e1 != 0) {
                    return simQueryLeafAnim(e1);
                }
                // H(m2, 0)
                if (m2->field_0x7C8 != 0) {
                    return simQueryLeafAnim(m2->field_0x7C8);
                }
                return scn80496HasChild1Node((u8*)&m2->mChrAnim);
            }
            return scn80496HasChild1Node((u8*)&d1->mChrAnim);
        }
        // H(m1, 2)
        CScnItemModel* m2 = m1->field_0x7C8;
        if (m2 != 0) {
            CScnItemModel* e1 = m2->field_0x7C4;
            if (e1 != 0) {
                CScnItemModel* e2 = e1->field_0x7C4;
                if (e2 != 0) {
                    return simQueryLeafAnim(e2);
                }
                // H(e1, 0)
                if (e1->field_0x7C8 != 0) {
                    return simQueryLeafAnim(e1->field_0x7C8);
                }
                return scn80496HasChild1Node((u8*)&e1->mChrAnim);
            }
            // H(m2, 1)
            CScnItemModel* m3 = m2->field_0x7C8;
            if (m3 != 0) {
                CScnItemModel* f1 = m3->field_0x7C4;
                if (f1 != 0) {
                    return simQueryLeafAnim(f1);
                }
                // H(m3, 0)
                if (m3->field_0x7C8 != 0) {
                    return simQueryLeafAnim(m3->field_0x7C8);
                }
                return scn80496HasChild1Node((u8*)&m3->mChrAnim);
            }
            return scn80496HasChild1Node((u8*)&m2->mChrAnim);
        }
        return scn80496HasChild1Node((u8*)&m1->mChrAnim);
    }
    return scn80496HasChild1Node((u8*)&node->mChrAnim);
}

// simGetLeafFlagBit9: walk the field_0x7C4 / field_0x7C8 tree preferring the
// 7C4 child. E(node) unrolls a 4-level 7C4 descent; when 7C4 is null at
// depth k the fallback H(node_at_depth_k, 3-k) is entered: check node->7C8,
// then descend its 7C4 chain (with the budget shrinking by 2), falling back
// to H(m, b-1) when the 7C8 node's 7C4 is null. Returns bit 9 of the
// terminal node's 0x7A4. All calls are tail calls, so no frame is needed
// (retail starts with the first load). extern "C" keeps the self-recursion
// reloc name verbatim (reloc-site gate, same as simQueryLeafAnim).
extern "C" u32 simGetLeafFlagBit9(CScnItemModel* node) {
    // E(node): 4-level 7C4 descent.
    CScnItemModel* n1 = node->field_0x7C4;
    if (n1 != 0) {
        CScnItemModel* n2 = n1->field_0x7C4;
        if (n2 != 0) {
            CScnItemModel* n3 = n2->field_0x7C4;
            if (n3 != 0) {
                CScnItemModel* n4 = n3->field_0x7C4;
                if (n4 != 0) {
                    return simGetLeafFlagBit9(n4);
                }
                // H(n3, 0)
                if (n3->field_0x7C8 != 0) {
                    return simGetLeafFlagBit9(n3->field_0x7C8);
                }
                return (n3->flags7A4 >> 9) & 1;
            }
            // H(n2, 1)
            CScnItemModel* m1 = n2->field_0x7C8;
            if (m1 != 0) {
                CScnItemModel* d1 = m1->field_0x7C4;
                if (d1 != 0) {
                    return simGetLeafFlagBit9(d1);
                }
                // H(m1, 0)
                if (m1->field_0x7C8 != 0) {
                    return simGetLeafFlagBit9(m1->field_0x7C8);
                }
                return (m1->flags7A4 >> 9) & 1;
            }
            return (n2->flags7A4 >> 9) & 1;
        }
        // H(n1, 2): the 7C8 node's 7C4 chain descends one extra level
        // (budget 2 => d1->7C4 checked, then H(d1, 0) / E(d2)).
        CScnItemModel* m1 = n1->field_0x7C8;
        if (m1 != 0) {
            CScnItemModel* d1 = m1->field_0x7C4;
            if (d1 != 0) {
                CScnItemModel* d2 = d1->field_0x7C4;
                if (d2 != 0) {
                    return simGetLeafFlagBit9(d2);
                }
                // H(d1, 0)
                if (d1->field_0x7C8 != 0) {
                    return simGetLeafFlagBit9(d1->field_0x7C8);
                }
                return (d1->flags7A4 >> 9) & 1;
            }
            // H(m1, 1)
            CScnItemModel* m2 = m1->field_0x7C8;
            if (m2 != 0) {
                CScnItemModel* e1 = m2->field_0x7C4;
                if (e1 != 0) {
                    return simGetLeafFlagBit9(e1);
                }
                // H(m2, 0)
                if (m2->field_0x7C8 != 0) {
                    return simGetLeafFlagBit9(m2->field_0x7C8);
                }
                return (m2->flags7A4 >> 9) & 1;
            }
            return (m1->flags7A4 >> 9) & 1;
        }
        return (n1->flags7A4 >> 9) & 1;
    }
    // H(node, 3): the 7C8 node's 7C4 chain descends two extra levels
    // (d1->7C4, d2->7C4, then H(d1, 1) / H(d2, 0) / E(d3)).
    CScnItemModel* m1 = node->field_0x7C8;
    if (m1 != 0) {
        CScnItemModel* d1 = m1->field_0x7C4;
        if (d1 != 0) {
            CScnItemModel* d2 = d1->field_0x7C4;
            if (d2 != 0) {
                CScnItemModel* d3 = d2->field_0x7C4;
                if (d3 != 0) {
                    return simGetLeafFlagBit9(d3);
                }
                // H(d2, 0)
                if (d2->field_0x7C8 != 0) {
                    return simGetLeafFlagBit9(d2->field_0x7C8);
                }
                return (d2->flags7A4 >> 9) & 1;
            }
            // H(d1, 1)
            CScnItemModel* x1 = d1->field_0x7C8;
            if (x1 != 0) {
                CScnItemModel* y1 = x1->field_0x7C4;
                if (y1 != 0) {
                    return simGetLeafFlagBit9(y1);
                }
                // H(x1, 0)
                if (x1->field_0x7C8 != 0) {
                    return simGetLeafFlagBit9(x1->field_0x7C8);
                }
                return (x1->flags7A4 >> 9) & 1;
            }
            return (d1->flags7A4 >> 9) & 1;
        }
        // H(m1, 2)
        CScnItemModel* m2 = m1->field_0x7C8;
        if (m2 != 0) {
            CScnItemModel* d = m2->field_0x7C4;
            if (d != 0) {
                CScnItemModel* d2 = d->field_0x7C4;
                if (d2 != 0) {
                    return simGetLeafFlagBit9(d2);
                }
                // H(d, 0)
                if (d->field_0x7C8 != 0) {
                    return simGetLeafFlagBit9(d->field_0x7C8);
                }
                return (d->flags7A4 >> 9) & 1;
            }
            // H(m2, 1)
            CScnItemModel* m3 = m2->field_0x7C8;
            if (m3 != 0) {
                CScnItemModel* e1 = m3->field_0x7C4;
                if (e1 != 0) {
                    return simGetLeafFlagBit9(e1);
                }
                // H(m3, 0)
                if (m3->field_0x7C8 != 0) {
                    return simGetLeafFlagBit9(m3->field_0x7C8);
                }
                return (m3->flags7A4 >> 9) & 1;
            }
            return (m2->flags7A4 >> 9) & 1;
        }
        return (m1->flags7A4 >> 9) & 1;
    }
    return (node->flags7A4 >> 9) & 1;
}

// simSyncBuf824Flags: update the flags of every element in the 0x824 buffer
// holder, then notify via the 1-arg virtual at vtable 0xA4. When `param`
// is zero every element's 0x4 flag is set; otherwise each element's 0x4
// flag is synced to its 0x2 flag. Returns 0 when the model's 0x2 flag is
// clear; otherwise 1 (or the model's 0x4 flag bit for the sync path). The
// loop condition re-reads the buffer base/count every iteration (retail
// shape - MWCC cannot hoist them past the store through the loaded
// pointer).
int simSyncBuf824Flags(CScnItemModel* itemModel, u32 param) {
    if (!(itemModel->flags7A4 & 0x2)) {
        return 0;
    }
    if (param == 0) {
        CScnItemModel824Entry* p = (CScnItemModel824Entry*)itemModel->member824.field_0;
        while (p != (CScnItemModel824Entry*)(itemModel->member824.field_0 + itemModel->member824.field_4 * 4)) {
            p->flags |= 0x4;
            p++;
        }
        itemModel->vfuncA4(1);
        return 1;
    }
    {
        CScnItemModel824Entry* p = (CScnItemModel824Entry*)itemModel->member824.field_0;
        while (p != (CScnItemModel824Entry*)(itemModel->member824.field_0 + itemModel->member824.field_4 * 4)) {
            // volatile: retail re-reads the u16 after the bit test in each
            // branch (MWCC CSE would otherwise reuse the test's loaded value).
            if (p->flags & 0x2) {
                *(volatile u16*)&p->flags |= 0x4;
            } else {
                *(volatile u16*)&p->flags &= ~0x4;
            }
            p++;
        }
        itemModel->vfuncA4((itemModel->flags7A4 >> 2) & 1);
        return (itemModel->flags7A4 >> 2) & 1;
    }
}

// simSetAndPropRate: store the float at 0x858, then propagate it via the
// 1-arg float virtual (vtable 0x48) to every live model in the 4-slot
// reference list (0x7B4), the linked model at 0x7C4, then the second
// 4-slot list (0x834).
void CScnItemModel::vfunc48(float param) {
    value858 = param;
    for (u32 i = 0; i < 4; i++) {
        CScnItemModel* item = slots7B4[i];
        if (item != 0) {
            item->vfunc48(param);
        }
    }
    if (field_0x7C4 != 0) {
        field_0x7C4->vfunc48(param);
    }
    for (u32 i = 0; i < 4; i++) {
        CScnItemModel* item = slots834[i];
        if (item != 0) {
            item->vfunc48(param);
        }
    }
}

float CScnItemModel::vfunc4C() { return value858; }

void CScnItemModel::vfuncB4(u32 param) {
    for (u32 i = 0; i < 4; i++) {
        CScnItemModel* item = slots7B4[i];
        if (item != 0) {
            item->vfuncB4(param);
        }
    }
    if (field_0x7C4 != 0) {
        field_0x7C4->vfuncB4(param);
    }
    for (u32 i = 0; i < 4; i++) {
        CScnItemModel* item = slots834[i];
        if (item != 0) {
            item->vfuncB4(param);
        }
    }
}

// simNotifyVfunc8C: same triple-list traversal as simNotifyVfuncB4, calling the
// 1-arg virtual at vtable 0x8C.
void CScnItemModel::vfunc8C(u32 param) {
    for (u32 i = 0; i < 4; i++) {
        CScnItemModel* item = slots7B4[i];
        if (item != 0) {
            item->vfunc8C(param);
        }
    }
    if (field_0x7C4 != 0) {
        field_0x7C4->vfunc8C(param);
    }
    for (u32 i = 0; i < 4; i++) {
        CScnItemModel* item = slots834[i];
        if (item != 0) {
            item->vfunc8C(param);
        }
    }
}

// simProbeModelVec: call the 2-arg query virtual (vtable 0x90) on every live
// model in the 4-slot reference list (0x7B4), the linked model at 0x7C4,
// then the second 4-slot list (0x834). Returns whether ANY call reported
// handled - the accumulator is re-bool-ized after each call (retail shape:
// `or` first, then the neg/or/srwi setnz).
int CScnItemModel::vfunc90(const void* vec, u32 flags) {
    int result = 0;
    for (u32 i = 0; i < 4; i++) {
        CScnItemModel* item = slots7B4[i];
        if (item != 0) {
            result = (result | item->vfunc90(vec, flags)) != 0;
        }
    }
    if (field_0x7C4 != 0) {
        result = (result | field_0x7C4->vfunc90(vec, flags)) != 0;
    }
    for (u32 i = 0; i < 4; i++) {
        CScnItemModel* item = slots834[i];
        if (item != 0) {
            result = (result | item->vfunc90(vec, flags)) != 0;
        }
    }
    return result;
}

// simNotifyVfunc94: same triple-list traversal as simNotifyVfuncB4, calling the
// 1-arg virtual at vtable 0x94.
void CScnItemModel::vfunc94(const CScnItemModelBlock76C* param) {
    for (u32 i = 0; i < 4; i++) {
        CScnItemModel* item = slots7B4[i];
        if (item != 0) {
            item->vfunc94(param);
        }
    }
    if (field_0x7C4 != 0) {
        field_0x7C4->vfunc94(param);
    }
    for (u32 i = 0; i < 4; i++) {
        CScnItemModel* item = slots834[i];
        if (item != 0) {
            item->vfunc94(param);
        }
    }
}

// simNotifyReadyTree: invoke the no-arg virtual (vtable 0x98) on every live model
// in the 4-slot reference list (0x7B4), on the linked model at 0x7C4, then
// on every live model in the second 4-slot list (0x834).
void CScnItemModel::vfunc98() {
    for (u32 i = 0; i < 4; i++) {
        CScnItemModel* item = slots7B4[i];
        if (item != 0) {
            item->vfunc98();
        }
    }
    if (field_0x7C4 != 0) {
        field_0x7C4->vfunc98();
    }
    for (u32 i = 0; i < 4; i++) {
        CScnItemModel* item = slots834[i];
        if (item != 0) {
            item->vfunc98();
        }
    }
}

// simNotifyVfunc9C: call the 2-arg virtual (vtable 0x9C) on every live model in
// the 4-slot reference list (0x7B4), on the linked model at 0x7C4, then on
// every live model in the second 4-slot list (0x834).
void CScnItemModel::vfunc9C(u32 a, u32 b) {
    for (u32 i = 0; i < 4; i++) {
        CScnItemModel* item = slots7B4[i];
        if (item != 0) {
            item->vfunc9C(a, b);
        }
    }
    if (field_0x7C4 != 0) {
        field_0x7C4->vfunc9C(a, b);
    }
    for (u32 i = 0; i < 4; i++) {
        CScnItemModel* item = slots834[i];
        if (item != 0) {
            item->vfunc9C(a, b);
        }
    }
}

extern "C" void simSetValue7E8(u8* itemModel, u32 val) { ((CScnItemModel*)itemModel)->value7E8 = val; }

void CScnItemModel::vfunc50(u32 param) {}

extern "C" void simSetFlags7A8_12(u8* itemModel, u32 a, u32 b) {
    u32* f = &((CScnItemModel*)itemModel)->flags7A8;
    if (a != 0) {
        *f |= 0x1;
    } else {
        *f &= ~0x1;
    }
    if (b != 0) {
        *f |= 0x2;
    } else {
        *f &= ~0x2;
    }
}

// simSetLeafDist7B0: walk the field_0x7C4 chain to its last node and store
// `value` at its 0x7B0 field. Hand-unrolled 4 levels with a self tail-call
// (MWCC does not auto-unroll pointer-chasing loops; retail is this shape).
// extern "C" keeps the self tail-call reloc name verbatim (reloc-site gate,
// same as KizunaEntryFindListHead).
extern "C" void simSetLeafDist7B0(CScnItemModel* itemModel, float value) {
    CScnItemModel* cur = itemModel;
    CScnItemModel* next = cur->field_0x7C4;
    if (next != 0) {
        cur = next;
        next = cur->field_0x7C4;
        if (next != 0) {
            cur = next;
            next = cur->field_0x7C4;
            if (next != 0) {
                cur = next;
                next = cur->field_0x7C4;
                if (next != 0) {
                    simSetLeafDist7B0(next, value);
                } else {
                    cur->value7B0 = value;
                }
            } else {
                cur->value7B0 = value;
            }
        } else {
            cur->value7B0 = value;
        }
    } else {
        cur->value7B0 = value;
    }
}

// simGetLeafDist7B0: walk the field_0x7C4 chain to its last node and return its
// 0x7B0 value. Same hand-unrolled 5-level self tail-call shape as
// simSetLeafDist7B0 (MWCC does not auto-unroll pointer-chasing loops; retail is
// this shape). extern "C" keeps the self tail-call reloc name verbatim.
extern "C" float simGetLeafDist7B0(CScnItemModel* itemModel) {
    CScnItemModel* n1 = itemModel->field_0x7C4;
    if (n1 != 0) {
        CScnItemModel* n2 = n1->field_0x7C4;
        if (n2 != 0) {
            CScnItemModel* n3 = n2->field_0x7C4;
            if (n3 != 0) {
                CScnItemModel* n4 = n3->field_0x7C4;
                if (n4 != 0) {
                    CScnItemModel* n5 = n4->field_0x7C4;
                    if (n5 != 0) {
                        return simGetLeafDist7B0(n5);
                    }
                    return n4->value7B0;
                }
                return n3->value7B0;
            }
            return n2->value7B0;
        }
        return n1->value7B0;
    }
    return itemModel->value7B0;
}

// simGetLeafAnimDist: walk the field_0x7C4 chain to its last node and tail-call
// scn80496GetChild1V6 with the node's 0xC sub-object. Same hand-unrolled 5-level
// self tail-call shape as simSetLeafDist7B0. extern "C" keeps both the self and
// the scn80496GetChild1V6 tail-call reloc names verbatim (reloc-site gate).
extern "C" float simGetLeafAnimDist(CScnItemModel* itemModel) {
    CScnItemModel* n1 = itemModel->field_0x7C4;
    if (n1 != 0) {
        CScnItemModel* n2 = n1->field_0x7C4;
        if (n2 != 0) {
            CScnItemModel* n3 = n2->field_0x7C4;
            if (n3 != 0) {
                CScnItemModel* n4 = n3->field_0x7C4;
                if (n4 != 0) {
                    CScnItemModel* n5 = n4->field_0x7C4;
                    if (n5 != 0) {
                        return simGetLeafAnimDist(n5);
                    }
                    return scn80496GetChild1V6(&n4->mChrAnim);
                }
                return scn80496GetChild1V6(&n3->mChrAnim);
            }
            return scn80496GetChild1V6(&n2->mChrAnim);
        }
        return scn80496GetChild1V6(&n1->mChrAnim);
    }
    return scn80496GetChild1V6(&itemModel->mChrAnim);
}

// simRefreshFlag8: refresh the 0x8 flag at 0x7A8 on self and every model in
// the field_0x7C4 chain when the sub-object distance (scn80496GetChild1V6) no
// longer equals `value`. The first 4 chain nodes inline the ori; the walk's
// tail calls scn80496CallChild1V5 on the last node's 0xC sub-object, and chains
// longer than 4 recurse. Hand-unrolled like the other chain walks.
extern "C" void simRefreshFlag8(CScnItemModel* itemModel, float value) {
    if (scn80496GetChild1V6(&itemModel->mChrAnim) != value) {
        itemModel->flags7A8 |= 0x8;
    }
    CScnItemModel* n1 = itemModel->field_0x7C4;
    if (n1 != 0) {
        if (scn80496GetChild1V6(&n1->mChrAnim) != value) {
            n1->flags7A8 |= 0x8;
        }
        CScnItemModel* n2 = n1->field_0x7C4;
        if (n2 != 0) {
            if (scn80496GetChild1V6(&n2->mChrAnim) != value) {
                n2->flags7A8 |= 0x8;
            }
            CScnItemModel* n3 = n2->field_0x7C4;
            if (n3 != 0) {
                if (scn80496GetChild1V6(&n3->mChrAnim) != value) {
                    n3->flags7A8 |= 0x8;
                }
                CScnItemModel* n4 = n3->field_0x7C4;
                if (n4 != 0) {
                    simRefreshFlag8(n4, value);
                } else {
                    scn80496CallChild1V5((u8*)&n3->mChrAnim, value);
                }
            } else {
                scn80496CallChild1V5((u8*)&n2->mChrAnim, value);
            }
        } else {
            scn80496CallChild1V5((u8*)&n1->mChrAnim, value);
        }
    } else {
        scn80496CallChild1V5((u8*)&itemModel->mChrAnim, value);
    }
}

// simGetLeafAnimDist2: walk the field_0x7C4 chain to its last node and tail-call
// scn80496GetChild1Float with the node's 0xC sub-object. Same shape as simGetLeafAnimDist.
extern "C" float simGetLeafAnimDist2(CScnItemModel* itemModel) {
    CScnItemModel* n1 = itemModel->field_0x7C4;
    if (n1 != 0) {
        CScnItemModel* n2 = n1->field_0x7C4;
        if (n2 != 0) {
            CScnItemModel* n3 = n2->field_0x7C4;
            if (n3 != 0) {
                CScnItemModel* n4 = n3->field_0x7C4;
                if (n4 != 0) {
                    CScnItemModel* n5 = n4->field_0x7C4;
                    if (n5 != 0) {
                        return simGetLeafAnimDist2(n5);
                    }
                    return scn80496GetChild1Float((u8*)&n4->mChrAnim);
                }
                return scn80496GetChild1Float((u8*)&n3->mChrAnim);
            }
            return scn80496GetChild1Float((u8*)&n2->mChrAnim);
        }
        return scn80496GetChild1Float((u8*)&n1->mChrAnim);
    }
    return scn80496GetChild1Float((u8*)&itemModel->mChrAnim);
}

// simGetLeafAnimDist3: walk the field_0x7C4 chain to its last node and tail-call
// scn80496GetChild2Float with the node's 0xC sub-object. Five named locals reproduce
// the retail register rotation (r4,r3,r4,r5,r3); the cur/next shape used by
// the simSetLeafDist7B0 family rotates differently (reg-swap-only there).
float simGetLeafAnimDist3(CScnItemModel* itemModel) {
    CScnItemModel* n1 = itemModel->field_0x7C4;
    if (n1 != 0) {
        CScnItemModel* n2 = n1->field_0x7C4;
        if (n2 != 0) {
            CScnItemModel* n3 = n2->field_0x7C4;
            if (n3 != 0) {
                CScnItemModel* n4 = n3->field_0x7C4;
                if (n4 != 0) {
                    CScnItemModel* n5 = n4->field_0x7C4;
                    if (n5 != 0) {
                        return simGetLeafAnimDist3(n5);
                    }
                    return scn80496GetChild2Float((u8*)&n4->mChrAnim);
                }
                return scn80496GetChild2Float((u8*)&n3->mChrAnim);
            }
            return scn80496GetChild2Float((u8*)&n2->mChrAnim);
        }
        return scn80496GetChild2Float((u8*)&n1->mChrAnim);
    }
    return scn80496GetChild2Float((u8*)&itemModel->mChrAnim);
}

// simGetLeafAnimDist4: same 5-level chain walk as simGetLeafAnimDist3, tail-calling
// scn80496GetChild2V6 with the last node's 0xC sub-object.
extern "C" f32 simGetLeafAnimDist4(CScnItemModel* itemModel) {
    CScnItemModel* n1 = itemModel->field_0x7C4;
    if (n1 != 0) {
        CScnItemModel* n2 = n1->field_0x7C4;
        if (n2 != 0) {
            CScnItemModel* n3 = n2->field_0x7C4;
            if (n3 != 0) {
                CScnItemModel* n4 = n3->field_0x7C4;
                if (n4 != 0) {
                    CScnItemModel* n5 = n4->field_0x7C4;
                    if (n5 != 0) {
                        return simGetLeafAnimDist4(n5);
                    }
                    return scn80496GetChild2V6(&n4->mChrAnim);
                }
                return scn80496GetChild2V6(&n3->mChrAnim);
            }
            return scn80496GetChild2V6(&n2->mChrAnim);
        }
        return scn80496GetChild2V6(&n1->mChrAnim);
    }
    return scn80496GetChild2V6(&itemModel->mChrAnim);
}

// simGetLeafAnimStatus: same 5-level chain walk as simGetLeafAnimDist3, tail-calling
// scn80496IsNodeFlagBit with the last node's 0xC sub-object.
u32 simGetLeafAnimStatus(CScnItemModel* itemModel) {
    CScnItemModel* n1 = itemModel->field_0x7C4;
    if (n1 != 0) {
        CScnItemModel* n2 = n1->field_0x7C4;
        if (n2 != 0) {
            CScnItemModel* n3 = n2->field_0x7C4;
            if (n3 != 0) {
                CScnItemModel* n4 = n3->field_0x7C4;
                if (n4 != 0) {
                    CScnItemModel* n5 = n4->field_0x7C4;
                    if (n5 != 0) {
                        return simGetLeafAnimStatus(n5);
                    }
                    return scn80496IsNodeFlagBit(&n4->mChrAnim);
                }
                return scn80496IsNodeFlagBit(&n3->mChrAnim);
            }
            return scn80496IsNodeFlagBit(&n2->mChrAnim);
        }
        return scn80496IsNodeFlagBit(&n1->mChrAnim);
    }
    return scn80496IsNodeFlagBit(&itemModel->mChrAnim);
}

// simRefreshFadeDist: when value7B0 reaches 1.0, re-seed the fade distances from
// the TV-format constant; returns whether the fade is still active. The two
// chain walks are written inline (MWCC does not auto-inline the 0x68-byte
// helpers; retail shows the 5-level unrolled walk with a real call to
// simGetLeafAnimDist2 / simGetLeafAnimDist for chains deeper than 5).
extern "C" bool simRefreshFadeDist(CScnItemModel* itemModel) {
    // b starts as the >= 1.0 test (MWCC materialises it with the extrwi.,
    // whose r3 = 0 also serves as b = false on the < 1.0 path).
    bool b = itemModel->value7B0 >= lbl_eu_8066A8C0;
    f32 f31, d1, d2;
    if (b) {
        f31 = CDeviceVI::isTvFormatPal() ? 1.5f : lbl_eu_8066A8C4;
        // walk 1: last node's distance (scn80496GetChild1Float leaves). Written as one
        // nested-ternary assignment (loads stay conditional via short-circuit)
        // so MWCC places the single fmr f30, f1 at the chain's join (retail
        // shares one move instead of emitting it in every leaf).
        CScnItemModel* n1 = itemModel->field_0x7C4;
        CScnItemModel* n2 = 0;
        CScnItemModel* n3 = 0;
        CScnItemModel* n4 = 0;
        CScnItemModel* n5 = 0;
        d1 = (n1 != 0)
                 ? ((n2 = n1->field_0x7C4) != 0
                        ? ((n3 = n2->field_0x7C4) != 0
                               ? ((n4 = n3->field_0x7C4) != 0
                                      ? ((n5 = n4->field_0x7C4) != 0
                                             ? simGetLeafAnimDist2(n5)
                                             : scn80496GetChild1Float((u8*)&n4->mChrAnim))
                                      : scn80496GetChild1Float((u8*)&n3->mChrAnim))
                               : scn80496GetChild1Float((u8*)&n2->mChrAnim))
                        : scn80496GetChild1Float((u8*)&n1->mChrAnim))
                 : scn80496GetChild1Float((u8*)&itemModel->mChrAnim);
        // walk 2: last node's distance (scn80496GetChild1V6 leaves)
        CScnItemModel* m1 = itemModel->field_0x7C4;
        if (m1 != 0) {
            CScnItemModel* m2 = m1->field_0x7C4;
            if (m2 != 0) {
                CScnItemModel* m3 = m2->field_0x7C4;
                if (m3 != 0) {
                    CScnItemModel* m4 = m3->field_0x7C4;
                    if (m4 != 0) {
                        CScnItemModel* m5 = m4->field_0x7C4;
                        if (m5 != 0) {
                            d2 = simGetLeafAnimDist(m5);
                        } else {
                            d2 = scn80496GetChild1V6(&m4->mChrAnim);
                        }
                    } else {
                        d2 = scn80496GetChild1V6(&m3->mChrAnim);
                    }
                } else {
                    d2 = scn80496GetChild1V6(&m2->mChrAnim);
                }
            } else {
                d2 = scn80496GetChild1V6(&m1->mChrAnim);
            }
        } else {
            d2 = scn80496GetChild1V6(&itemModel->mChrAnim);
        }
        b = (d1 - f31) <= d2;
    }
    if (!b) {
        // materialised via srwi. (retail reuses its r3 = 0 as the path-2
        // return value, so no `li r3, 0` appears)
        bool c = itemModel->value7B0 < lbl_eu_8066A8C0;
        if (c) {
            // walk 3: last node's distance (scn80496GetChild1V6 leaves)
            f32 d3;
            CScnItemModel* p1 = itemModel->field_0x7C4;
            if (p1 != 0) {
                CScnItemModel* p2 = p1->field_0x7C4;
                if (p2 != 0) {
                    CScnItemModel* p3 = p2->field_0x7C4;
                    if (p3 != 0) {
                        CScnItemModel* p4 = p3->field_0x7C4;
                        if (p4 != 0) {
                            CScnItemModel* p5 = p4->field_0x7C4;
                            if (p5 != 0) {
                                d3 = simGetLeafAnimDist(p5);
                            } else {
                                d3 = scn80496GetChild1V6(&p4->mChrAnim);
                            }
                        } else {
                            d3 = scn80496GetChild1V6(&p3->mChrAnim);
                        }
                    } else {
                        d3 = scn80496GetChild1V6(&p2->mChrAnim);
                    }
                } else {
                    d3 = scn80496GetChild1V6(&p1->mChrAnim);
                }
            } else {
                d3 = scn80496GetChild1V6(&itemModel->mChrAnim);
            }
            return lbl_eu_8066A8C0 >= d3;
        }
        return c;
    }
    return b;
}

// simRefreshFadeDist2: twin of simRefreshFadeDist using the scn80496GetChild2Float /
// scn80496GetChild2V6 leaf walks (simGetLeafAnimDist3 / simGetLeafAnimDist4 deep-chain calls).
extern "C" bool simRefreshFadeDist2(CScnItemModel* itemModel) {
    bool b = itemModel->value7B0 >= lbl_eu_8066A8C0;
    f32 f31, d1, d2;
    if (b) {
        f31 = CDeviceVI::isTvFormatPal() ? 1.5f : lbl_eu_8066A8C4;
        // walk 1: last node's distance (scn80496GetChild2Float leaves), nested-ternary
        // single assignment so MWCC shares the fmr f30, f1 at the join.
        CScnItemModel* n1 = itemModel->field_0x7C4;
        CScnItemModel* n2 = 0;
        CScnItemModel* n3 = 0;
        CScnItemModel* n4 = 0;
        CScnItemModel* n5 = 0;
        d1 = (n1 != 0)
                 ? ((n2 = n1->field_0x7C4) != 0
                        ? ((n3 = n2->field_0x7C4) != 0
                               ? ((n4 = n3->field_0x7C4) != 0
                                      ? ((n5 = n4->field_0x7C4) != 0
                                             ? simGetLeafAnimDist3(n5)
                                             : scn80496GetChild2Float((u8*)&n4->mChrAnim))
                                      : scn80496GetChild2Float((u8*)&n3->mChrAnim))
                               : scn80496GetChild2Float((u8*)&n2->mChrAnim))
                        : scn80496GetChild2Float((u8*)&n1->mChrAnim))
                 : scn80496GetChild2Float((u8*)&itemModel->mChrAnim);
        f32 d2;
        CScnItemModel* m1 = itemModel->field_0x7C4;
        if (m1 != 0) {
            CScnItemModel* m2 = m1->field_0x7C4;
            if (m2 != 0) {
                CScnItemModel* m3 = m2->field_0x7C4;
                if (m3 != 0) {
                    CScnItemModel* m4 = m3->field_0x7C4;
                    if (m4 != 0) {
                        CScnItemModel* m5 = m4->field_0x7C4;
                        if (m5 != 0) {
                            d2 = simGetLeafAnimDist4(m5);
                        } else {
                            d2 = scn80496GetChild2V6(&m4->mChrAnim);
                        }
                    } else {
                        d2 = scn80496GetChild2V6(&m3->mChrAnim);
                    }
                } else {
                    d2 = scn80496GetChild2V6(&m2->mChrAnim);
                }
            } else {
                d2 = scn80496GetChild2V6(&m1->mChrAnim);
            }
        } else {
            d2 = scn80496GetChild2V6(&itemModel->mChrAnim);
        }
        b = (d1 - f31) <= d2;
    }
    if (!b) {
        bool c = itemModel->value7B0 < lbl_eu_8066A8C0;
        if (c) {
            f32 d3;
            CScnItemModel* p1 = itemModel->field_0x7C4;
            if (p1 != 0) {
                CScnItemModel* p2 = p1->field_0x7C4;
                if (p2 != 0) {
                    CScnItemModel* p3 = p2->field_0x7C4;
                    if (p3 != 0) {
                        CScnItemModel* p4 = p3->field_0x7C4;
                        if (p4 != 0) {
                            CScnItemModel* p5 = p4->field_0x7C4;
                            if (p5 != 0) {
                                d3 = simGetLeafAnimDist4(p5);
                            } else {
                                d3 = scn80496GetChild2V6(&p4->mChrAnim);
                            }
                        } else {
                            d3 = scn80496GetChild2V6(&p3->mChrAnim);
                        }
                    } else {
                        d3 = scn80496GetChild2V6(&p2->mChrAnim);
                    }
                } else {
                    d3 = scn80496GetChild2V6(&p1->mChrAnim);
                }
            } else {
                d3 = scn80496GetChild2V6(&itemModel->mChrAnim);
            }
            return lbl_eu_8066A8C0 >= d3;
        }
        return c;
    }
    return b;
}

// simSetLeafFlag4000: walk the field_0x7C4 chain to its last node and set/clear
// the 0x4000 flag at its 0x7A4 according to `param`. The depth-5 handle
// tail-calls the shared bit-set helper simToggleWordBits (retail shape); the
// four shallow handles inline the ori/rlwinm. Chains longer than 5 recurse
// (tail call) with the next node. extern "C" keeps the self-recursion and
// simToggleWordBits tail-call reloc names verbatim (reloc-site gate, same as
// simGetLeafAnimDist).
extern "C" void simSetLeafFlag4000(CScnItemModel* itemModel, u32 param) {
    CScnItemModel* n1 = itemModel->field_0x7C4;
    if (n1 != 0) {
        CScnItemModel* n2 = n1->field_0x7C4;
        if (n2 != 0) {
            CScnItemModel* n3 = n2->field_0x7C4;
            if (n3 != 0) {
                CScnItemModel* n4 = n3->field_0x7C4;
                if (n4 != 0) {
                    CScnItemModel* n5 = n4->field_0x7C4;
                    if (n5 != 0) {
                        simSetLeafFlag4000(n5, param);
                    } else {
                        simToggleWordBits((u8*)&n4->flags7A4, 0x4000, param);
                    }
                } else {
                    if (param != 0) {
                        n3->flags7A4 |= 0x4000;
                    } else {
                        n3->flags7A4 &= ~0x4000;
                    }
                }
            } else {
                if (param != 0) {
                    n2->flags7A4 |= 0x4000;
                } else {
                    n2->flags7A4 &= ~0x4000;
                }
            }
        } else {
            if (param != 0) {
                n1->flags7A4 |= 0x4000;
            } else {
                n1->flags7A4 &= ~0x4000;
            }
        }
    } else {
        if (param != 0) {
            itemModel->flags7A4 |= 0x4000;
        } else {
            itemModel->flags7A4 &= ~0x4000;
        }
    }
}

// simSetLeafAnimTag: walk the field_0x7C4 chain to its last node and tail-call
// scn80496RefreshBlendTag with the node's 0xC sub-object, forwarding `tag`. The live
// tag occupies r4, so the walk rotates r5,r3,r5,r6,r3 (retail shape).
extern "C" void simSetLeafAnimTag(CScnItemModel* itemModel, u32 tag) {
    CScnItemModel* n1 = itemModel->field_0x7C4;
    if (n1 != 0) {
        CScnItemModel* n2 = n1->field_0x7C4;
        if (n2 != 0) {
            CScnItemModel* n3 = n2->field_0x7C4;
            if (n3 != 0) {
                CScnItemModel* n4 = n3->field_0x7C4;
                if (n4 != 0) {
                    CScnItemModel* n5 = n4->field_0x7C4;
                    if (n5 != 0) {
                        simSetLeafAnimTag(n5, tag);
                    } else {
                        scn80496RefreshBlendTag(&n4->mChrAnim, tag);
                    }
                } else {
                    scn80496RefreshBlendTag(&n3->mChrAnim, tag);
                }
            } else {
                scn80496RefreshBlendTag(&n2->mChrAnim, tag);
            }
        } else {
            scn80496RefreshBlendTag(&n1->mChrAnim, tag);
        }
    } else {
        scn80496RefreshBlendTag(&itemModel->mChrAnim, tag);
    }
}

void CScnItemModel::vfuncD4(CScnItemModel* parent) {
    flags7A4 |= 0x20;
    field_0x7C8 = parent;
}

void CScnItemModel::vfuncD8(CScnItemModel* node) {
    flags7A4 |= 0x100;
    field_0x7C8 = node;
}

// simPropagateEnvLgt: propagate a light-environment to every live model in both
// reference lists (0x7B4 / 0x834) and the linked model at 0x7C4. When a
// non-null env is supplied it is first copied into self's own embedded
// CScnEnvLgtData at 0x31C (copy-assign via ScnEnvLgt_Propagate); when null, self's
// env is used as the default for the recursion.
// extern "C" keeps the self-recursion reloc names verbatim (reloc-site
// gate, same as simSetLeafDist7B0).
void simPropagateEnvLgt(CScnItemModel* itemModel, CScnEnvLgtData* param) {
    if (param != 0) {
        ScnEnvLgt_Propagate((CScnEnvLgtData*)&((CScnItemModelActData*)&itemModel->mTransform)->envLight, param);
    } else {
        param = (CScnEnvLgtData*)&((CScnItemModelActData*)&itemModel->mTransform)->envLight;
    }
    for (u32 i = 0; i < 4; i++) {
        CScnItemModel* item = itemModel->slots7B4[i];
        if (item != 0) {
            simPropagateEnvLgt(item, param);
        }
    }
    if (itemModel->field_0x7C4 != 0) {
        simPropagateEnvLgt(itemModel->field_0x7C4, param);
    }
    for (u32 i = 0; i < 4; i++) {
        CScnItemModel* item = itemModel->slots834[i];
        if (item != 0) {
            simPropagateEnvLgt(item, param);
        }
    }
}

// simLinkSlot7B4: link `node` into the first free slot of the 4-slot
// reference list (0x7B4), rejecting a node that is already present, then
// notify the node via the slot-list link callback (vtable 0xD4) with `self`
// as the parent. Returns 1 when a slot was found (or the list was full), 0
// when the node was already linked. Both scans are constant-trip loops:
// MWCC fully unrolls the duplicate check, folding the first three slot
// reads to direct offsets and re-materialising a self+8 base register for
// the last two (same unroll shape as simClearNodeRefs), and strength-reduces
// the fill loop into a walked self+0x7B4 pointer while keeping the store
// address as self + i*4.
int CScnItemModel::vfuncAC(CScnItemModel* node) {
    for (u32 i = 0; i < 4; i++) {
        if (slots7B4[i] == node) return 0;
    }
    for (u32 i = 0; i < 4; i++) {
        if (slots7B4[i] == 0) {
            slots7B4[i] = node;
            node->vfuncD4(this);
            return 1;
        }
    }
    return 1;
}

// simLinkModel7C4: link `node` into self's field_0x7C4 slot (rejecting an
// already-linked node), mark node's 0x800 flag, then notify via the vtable
// method at 0xD8.
int CScnItemModel::vfuncB0(CScnItemModel* node) {
    if (field_0x7C4 == node) {
        return 0;
    }
    field_0x7C4 = node;
    node->flags7A8 |= 0x800;
    vfuncD8(node);
    return 1;
}

// simClearNodeRefs: clear every reference slot equal to `node`. The slots live
// in the self+8 view; retail unrolls the 4-slot loop, folding the first slot
// to direct offsets and walking the rest via a base register.
extern "C" void simClearNodeRefs(CScnItemModel* itemModel, CScnItemModel* node) {
    // Constant-trip loop: MWCC fully unrolls it, hoisting the zero constant
    // into one register and folding the last two slots onto a self+8 base.
    // The final 0x7C8 check uses a not-equal early return (retail bnelr).
    for (int i = 0; i < 4; i++) {
        if (itemModel->slots7B4[i] == node) itemModel->slots7B4[i] = 0;
    }
    if (itemModel->field_0x7C8 != node) return;
    itemModel->field_0x7C8 = 0;
}

// simNotifyVfunc28: call the 2-arg virtual (vtable 0x28) on every live model in
// the 4-slot reference list (0x7B4), then on the linked model at 0x7C4.
void CScnItemModel::vfunc28(const char* a, u32 b) {
    for (u32 i = 0; i < 4; i++) {
        CScnItemModel* item = slots7B4[i];
        if (item != 0) {
            item->vfunc28(a, b);
        }
    }
    if (field_0x7C4 != 0) {
        field_0x7C4->vfunc28(a, b);
    }
}

// simProbeVfunc2C: call the 1-arg virtual (vtable 0x2C) on every live model in
// the 4-slot reference list (0x7B4), then on the linked model at 0x7C4,
// returning 1 as soon as any call reports handled (non-zero).
int CScnItemModel::vfunc2C(const char* param) {
    for (u32 i = 0; i < 4; i++) {
        CScnItemModel* item = slots7B4[i];
        if (item != 0) {
            if (item->vfunc2C(param)) {
                return 1;
            }
        }
    }
    if (field_0x7C4 != 0) {
        if (field_0x7C4->vfunc2C(param)) {
            return 1;
        }
    }
    return 0;
}

// simNotifyVfunc30: call the 2-arg virtual (vtable 0x30) on every live model in
// the 4-slot reference list (0x7B4), then on the linked model at 0x7C4.
void CScnItemModel::vfunc30(u32 a, u32 b) {
    for (u32 i = 0; i < 4; i++) {
        CScnItemModel* item = slots7B4[i];
        if (item != 0) {
            item->vfunc30(a, b);
        }
    }
    if (field_0x7C4 != 0) {
        field_0x7C4->vfunc30(a, b);
    }
}

// simProbeVfunc34: call the 1-arg virtual (vtable 0x34) on every live model in
// the 4-slot reference list (0x7B4), then on the linked model at 0x7C4,
// returning 1 as soon as any call reports handled (non-zero).
int CScnItemModel::vfunc34(u32 param) {
    for (u32 i = 0; i < 4; i++) {
        CScnItemModel* item = slots7B4[i];
        if (item != 0) {
            if (item->vfunc34(param)) {
                return 1;
            }
        }
    }
    if (field_0x7C4 != 0) {
        if (field_0x7C4->vfunc34(param)) {
            return 1;
        }
    }
    return 0;
}

// simRefreshActDist: refresh the sub-object's distance (0x2E8) from the
// transform scale, seeding the sub-object with the TV-format constant (flag
// bit 0 set) or the stored value7B0, then refresh the sub-object and the
// embedded CAttrTransform at 0x1F8.
void CScnItemModel::update() {
    if (flags7A4 & 0x80000000) {
        scn80496SetFloat178((u8*)&mChrAnim, lbl_eu_8066A8C0);
        flags7A4 &= ~0x80000000u;
    } else {
        scn80496SetFloat178((u8*)&mChrAnim, value7B0);
    }
    ((CScnItemModelActData*)&mTransform)->value2E8 =
        value7AC * ((CScnItemModelActData*)&mTransform)->value304;
    scn80496UpdateCrossfade((u8*)&mChrAnim);
    ((CScnItemModelActData*)&mTransform)->transform.update();
}

// simRefreshFadeChain: fade-distance refresh. Three 5-level chain walks run inline
// (retail shape: shallow leaves call scn80496IsNodeFlagBit / scn80496GetChild1Float /
// scn80496GetChild1V6 directly, only the depth-5 handle calls the walk helper
// simGetLeafAnimStatus / simGetLeafAnimDist2 / simGetLeafAnimDist). Walk 1 and 3 use the
// if/else form (retail: the self leaf falls into the result join); walk 2
// uses one nested-ternary single assignment (retail: the n1 leaf falls into
// the fmr f31 join placed before the self leaf - same shape as
// simRefreshFadeDist's walk 1). Guards: walk-1 result must be 0, then the last
// node's distance (f31) must be >= the TV constant, then walk-3's distance
// must be >= f31 - C4. Finally the 0x8 flag at 0x7A8 is refreshed on the
// first 4 chain nodes (scn80496GetChild1V6 distance mismatch) with the walk
// tail-calling simRefreshFlag8 / scn80496CallChild1V5. extern "C" keeps the call
// reloc names verbatim (reloc-site gate).
void CScnItemModel::vfuncD0() {
    // walk 1: last node's status (simGetLeafAnimStatus / scn80496IsNodeFlagBit leaves).
    u32 result;
    CScnItemModel* n1 = field_0x7C4;
    if (n1 != 0) {
        CScnItemModel* n2 = n1->field_0x7C4;
        if (n2 != 0) {
            CScnItemModel* n3 = n2->field_0x7C4;
            if (n3 != 0) {
                CScnItemModel* n4 = n3->field_0x7C4;
                if (n4 != 0) {
                    CScnItemModel* n5 = n4->field_0x7C4;
                    if (n5 != 0) {
                        result = simGetLeafAnimStatus(n5);
                    } else {
                        result = scn80496IsNodeFlagBit(&n4->mChrAnim);
                    }
                } else {
                    result = scn80496IsNodeFlagBit(&n3->mChrAnim);
                }
            } else {
                result = scn80496IsNodeFlagBit(&n2->mChrAnim);
            }
        } else {
            result = scn80496IsNodeFlagBit(&n1->mChrAnim);
        }
    } else {
        result = scn80496IsNodeFlagBit(&mChrAnim);
    }
    if (result != 0) {
        return;
    }
    // walk 2: last node's distance (simGetLeafAnimDist2 / scn80496GetChild1Float leaves),
    // nested-ternary single assignment (saved into f31 for the later checks).
    CScnItemModel* m1 = field_0x7C4;
    CScnItemModel* m2 = 0;
    CScnItemModel* m3 = 0;
    CScnItemModel* m4 = 0;
    CScnItemModel* m5 = 0;
    f32 f31 = (m1 != 0)
                  ? ((m2 = m1->field_0x7C4) != 0
                         ? ((m3 = m2->field_0x7C4) != 0
                                ? ((m4 = m3->field_0x7C4) != 0
                                       ? ((m5 = m4->field_0x7C4) != 0
                                              ? simGetLeafAnimDist2(m5)
                                              : scn80496GetChild1Float((u8*)&m4->mChrAnim))
                                       : scn80496GetChild1Float((u8*)&m3->mChrAnim))
                                : scn80496GetChild1Float((u8*)&m2->mChrAnim))
                         : scn80496GetChild1Float((u8*)&m1->mChrAnim))
                  : scn80496GetChild1Float((u8*)&mChrAnim);
    // The float guards are written as >= (not <) so MWCC emits the retail
    // `fcmpo; cror eq,gt,eq; bne` idiom (a < guard would lower to blt).
    if (f31 >= lbl_eu_8066A8C4) {
        // walk 3: last node's distance (simGetLeafAnimDist / scn80496GetChild1V6
        // leaves), if/else form (used immediately by the guard below).
        f32 d;
        CScnItemModel* p1 = field_0x7C4;
        if (p1 != 0) {
            CScnItemModel* p2 = p1->field_0x7C4;
            if (p2 != 0) {
                CScnItemModel* p3 = p2->field_0x7C4;
                if (p3 != 0) {
                    CScnItemModel* p4 = p3->field_0x7C4;
                    if (p4 != 0) {
                        CScnItemModel* p5 = p4->field_0x7C4;
                        if (p5 != 0) {
                            d = simGetLeafAnimDist(p5);
                        } else {
                            d = scn80496GetChild1V6(&p4->mChrAnim);
                        }
                    } else {
                        d = scn80496GetChild1V6(&p3->mChrAnim);
                    }
                } else {
                    d = scn80496GetChild1V6(&p2->mChrAnim);
                }
            } else {
                d = scn80496GetChild1V6(&p1->mChrAnim);
            }
        } else {
            d = scn80496GetChild1V6(&mChrAnim);
        }
        if (d >= f31 - lbl_eu_8066A8C4) {
            // refresh the 0x8 flag: first 4 chain nodes inline, the tail
            // handled by simRefreshFlag8 (chain deeper than 4) or
            // scn80496CallChild1V5 (leaf).
            if (scn80496GetChild1V6(&mChrAnim) != f31 - lbl_eu_8066A8C4) {
                flags7A8 |= 0x8;
            }
            CScnItemModel* q1 = field_0x7C4;
            if (q1 != 0) {
                if (scn80496GetChild1V6(&q1->mChrAnim) != f31 - lbl_eu_8066A8C4) {
                    q1->flags7A8 |= 0x8;
                }
                CScnItemModel* q2 = q1->field_0x7C4;
                if (q2 != 0) {
                    if (scn80496GetChild1V6(&q2->mChrAnim) != f31 - lbl_eu_8066A8C4) {
                        q2->flags7A8 |= 0x8;
                    }
                    CScnItemModel* q3 = q2->field_0x7C4;
                    if (q3 != 0) {
                        if (scn80496GetChild1V6(&q3->mChrAnim) != f31 - lbl_eu_8066A8C4) {
                            q3->flags7A8 |= 0x8;
                        }
                        CScnItemModel* q4 = q3->field_0x7C4;
                        if (q4 != 0) {
                            simRefreshFlag8(q4, f31 - lbl_eu_8066A8C4);
                        } else {
                            scn80496CallChild1V5((u8*)&q3->mChrAnim, f31 - lbl_eu_8066A8C4);
                        }
                    } else {
                        scn80496CallChild1V5((u8*)&q2->mChrAnim, f31 - lbl_eu_8066A8C4);
                    }
                } else {
                    scn80496CallChild1V5((u8*)&q1->mChrAnim, f31 - lbl_eu_8066A8C4);
                }
            } else {
                scn80496CallChild1V5((u8*)&mChrAnim, f31 - lbl_eu_8066A8C4);
            }
        }
    }
}

extern "C" CScnItemModel* simFwdAnimSetup102(CScn* scene, nw4r::g3d::ResFileData* data, s32 param, u32 enable, int index) {
    return scnImN4BuildByIdx(scene, data, param, enable, index, 102);
}
extern "C" CScnItemModel* simFwdAnimReset(CScn* scene, nw4r::g3d::ResFileData* data, u32 param) {
    return scnImN4CreateModel(scene, data, param);
}

// simGetTvFadeConst: return the TV-format dependent float constant.
float simGetTvFadeConst() {
    return CDeviceVI::isTvFormatPal() ? 1.5f : lbl_eu_8066A8C4;
}

void CScnItemModel::vfunc84(u32 enable) {
    if (enable != 0) {
        flags7A4 |= 0x200000;
    } else {
        flags7A4 &= ~0x200000;
    }
}

void CScnItemModel::vfunc80(u32 enable) {
    if (enable != 0) {
        flags7A8 |= 0x100;
    } else {
        flags7A8 &= ~0x100;
    }
}

void CScnItemModel::vfunc88(int enable) {
    if (enable != 0) {
        flags7A4 |= 0x08000000;
    } else {
        flags7A4 &= ~0x08000000;
    }
}

extern "C" void simSetFlag2000000(CScnItemModel* itemModel, u32 enable) {
    if (enable != 0) {
        itemModel->flags7A4 |= 0x02000000;
    } else {
        itemModel->flags7A4 &= ~0x02000000;
    }
}

// simSetFlag2000Chain: set/clear the 0x2000 flag at 0x7A4 on self and every
// model in the field_0x7C4 chain according to `param`. The first 3 chain
// nodes inline the ori/rlwinm; the depth-4 handle calls the shared bit-set
// helper simToggleWordBits; chains longer than 4 recurse. Same hand-unrolled
// register shape as simSetLeafFlag4000 (retail).
extern "C" void simSetFlag2000Chain(CScnItemModel* itemModel, u32 param) {
    if (param != 0) {
        itemModel->flags7A4 |= 0x2000;
    } else {
        itemModel->flags7A4 &= ~0x2000;
    }
    CScnItemModel* n1 = itemModel->field_0x7C4;
    if (n1 != 0) {
        if (param != 0) {
            n1->flags7A4 |= 0x2000;
        } else {
            n1->flags7A4 &= ~0x2000;
        }
        CScnItemModel* n2 = n1->field_0x7C4;
        if (n2 != 0) {
            if (param != 0) {
                n2->flags7A4 |= 0x2000;
            } else {
                n2->flags7A4 &= ~0x2000;
            }
            CScnItemModel* n3 = n2->field_0x7C4;
            if (n3 != 0) {
                if (param != 0) {
                    n3->flags7A4 |= 0x2000;
                } else {
                    n3->flags7A4 &= ~0x2000;
                }
                CScnItemModel* n4 = n3->field_0x7C4;
                if (n4 != 0) {
                    simToggleWordBits((u8*)&n4->flags7A4, 0x2000, param);
                    if (n4->field_0x7C4 != 0) {
                        simSetFlag2000Chain(n4->field_0x7C4, param);
                    }
                }
            }
        }
    }
}
// simSetFlag1Tree: set/clear bit 0 of +0x7A4 on self, then recurse on every
// live model in both 4-slot reference lists (0x7B4, 0x834) and the linked
// model at 0x7C4. Declared in CScnItemModelNw4r.hpp over the nw4r overlay
// class; the referenced offsets share CScnItemModel's layout, so the walk
// runs on a CScnItemModel view. extern "C" keeps the self-recursion reloc
// name verbatim (reloc-site gate).
// The flag update mirrors simToggleWordBits's body inlined with flags = 1.
static inline void SetItemEnableBits(u32* word, u32 mask, u32 enable) {
    if (enable != 0) {
        *word |= mask;
    } else {
        *word &= ~mask;
    }
}
extern "C" void simSetFlag1Tree(CScnItemModel* itemModel, u32 enable) {
    SetItemEnableBits(&itemModel->flags7A4, 1, enable);
    for (u32 i = 0; i < 4; i++) {
        CScnItemModel* item = itemModel->slots7B4[i];
        if (item != 0) {
            simSetFlag1Tree(item, enable);
        }
    }
    if (itemModel->field_0x7C4 != 0) {
        simSetFlag1Tree(itemModel->field_0x7C4, enable);
    }
    for (int j = 0; j < 4; j++) {
        CScnItemModel* item = itemModel->slots834[j];
        if (item != 0) {
            simSetFlag1Tree(item, enable);
        }
    }
}
// simSetFlag1MTree: like simSetFlag1Tree, but toggles the 0x1000000 flag at 0x7A4
// and recurses on itself down the model tree.
extern "C" void simSetFlag1MTree(CScnItemModel* itemModel, u32 enable) {
    if (enable != 0) {
        itemModel->flags7A4 |= 0x1000000;
    } else {
        itemModel->flags7A4 &= ~0x1000000;
    }
    for (u32 i = 0; i < 4; i++) {
        CScnItemModel* item = itemModel->slots7B4[i];
        if (item != 0) {
            simSetFlag1MTree(item, enable);
        }
    }
    if (itemModel->field_0x7C4 != 0) {
        simSetFlag1MTree(itemModel->field_0x7C4, enable);
    }
    for (int j = 0; j < 4; j++) {
        CScnItemModel* item = itemModel->slots834[j];
        if (item != 0) {
            simSetFlag1MTree(item, enable);
        }
    }
}
// simRemoveWordFromBuf: remove the first field_0x7F0 element equal to `value` by
// shifting the tail down one slot and decrementing count820. count820 is
// read fresh inside the shift loop (retail reloads it each iteration).
extern "C" void simRemoveWordFromBuf(CScnItemModel* itemModel, u32 value) {
    int count = itemModel->count820;
    for (int i = 0; i < count; i++) {
        u32 item = itemModel->field_0x7F0[i];
        if (item == value) {
            for (int j = i; j < itemModel->count820 - 1; j++) {
                itemModel->field_0x7F0[j] = itemModel->field_0x7F0[j + 1];
            }
            itemModel->count820 = itemModel->count820 - 1;
            return;
        }
    }
}
// simMarkTree80000: set/clear the 0x80000 flag at 0x7A4 on `self`, then walk
// the model tree: for every live model in the 4-slot list, then the linked
// model, repeat the flag and recurse two levels down the reference list
// before recursing simMarkTree80000 itself on the deepest nodes. The 7C4 chain
// is followed 2 levels at the top (the recursion covers deeper levels).
// simMarkTree80000: set/clear the 0x80000 flag at 0x7A4 on `self`, then walk
// the model tree: for every live model in the 4-slot list, then the linked
// model, repeat the flag and recurse two levels down the reference list
// before recursing simMarkTree80000 itself on the deepest nodes. The 7C4 chain
// is followed 2 levels at the top (the recursion covers deeper levels).
// Flag helper: set/clear the 0x80000 bit at +0x7A4 (inlined at every site).
static inline void SetFlag80(CScnItemModel* m, u32 en) {
    if (en != 0) {
        m->flags7A4 |= 0x80000;
    } else {
        m->flags7A4 &= ~0x80000;
    }
}

void simMarkTree80000(CScnItemModel* itemModel, u32 param) {
    CScnItemModel* a;
    u32 i;
    SetFlag80(itemModel, param);
    for (i = 0; i < 4; i++) {
        a = itemModel->slots7B4[i];
        if (a != 0) {
            SetFlag80(a, param);
            for (u32 j = 0; j < 4; j++) {
                CScnItemModel* b = a->slots7B4[j];
                if (b != 0) {
                    SetFlag80(b, param);
                    for (u32 k = 0; k < 4; k++) {
                        CScnItemModel* c = b->slots7B4[k];
                        if (c != 0) {
                            simMarkTree80000(c, param);
                        }
                    }
                    if (b->field_0x7C4 != 0) {
                        simMarkTree80000(b->field_0x7C4, param);
                    }
                }
            }
            CScnItemModel* b = a->field_0x7C4;
            if (b != 0) {
                SetFlag80(b, param);
                for (u32 k = 0; k < 4; k++) {
                    CScnItemModel* c = b->slots7B4[k];
                    if (c != 0) {
                        simMarkTree80000(c, param);
                    }
                }
                if (b->field_0x7C4 != 0) {
                    simMarkTree80000(b->field_0x7C4, param);
                }
            }
        }
    }
    CScnItemModel* b = itemModel->field_0x7C4;
    if (b != 0) {
        SetFlag80(b, param);
        for (u32 j = 0; j < 4; j++) {
            CScnItemModel* c = b->slots7B4[j];
            if (c != 0) {
                SetFlag80(c, param);
                for (u32 k = 0; k < 4; k++) {
                    CScnItemModel* d = c->slots7B4[k];
                    if (d != 0) {
                        simMarkTree80000(d, param);
                    }
                }
                if (c->field_0x7C4 != 0) {
                    simMarkTree80000(c->field_0x7C4, param);
                }
            }
        }
        CScnItemModel* c = b->field_0x7C4;
        if (c != 0) {
            SetFlag80(c, param);
            for (u32 k = 0; k < 4; k++) {
                CScnItemModel* d = c->slots7B4[k];
                if (d != 0) {
                    simMarkTree80000(d, param);
                }
            }
            if (c->field_0x7C4 != 0) {
                simMarkTree80000(c->field_0x7C4, param);
            }
        }
    }
}

// simToggleWordBits: set/clear the `flags` bits at self+0.

void simToggleWordBits(u8* itemModel, u32 flags, u32 enable) {
    if (enable != 0) {
        *(u32*)((u8*)itemModel + 0) |= flags;
    } else {
        *(u32*)((u8*)itemModel + 0) &= ~flags;
    }
}

