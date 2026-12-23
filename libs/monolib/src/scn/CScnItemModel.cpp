// Auto-scaffolded catalog TU for monolib/src/scn/CScnItemModel
// Replace stubs with high-level C/C++ during decomp.

#include <harness_catalog.h>
#include "libs/monolib/src/scn/CScnItemModel.hpp"
#include "libs/monolib/src/scn/CScnItemAnim.hpp"
#include "monolib/device/CDeviceVI.hpp"
#include "monolib/scn/code_804BF59C.hpp"
#include "monolib/scn/CScn.hpp"
#include "monolib/util/MemManager.hpp"
#include <monolib/scn/CScnItemCameraNw4r.hpp>
#include "libs/monolib/src/scn/CScnItemModelNw4r.hpp"
#include "monolib/scn/CScnItemPool.hpp"

float simGetTvFadeConst();

// Name-guess: sets or clears the mask bits of a flag word. Retail keeps an out-of-line
// copy after its first caller, setFlag2000Chain.
inline void setFlagBits(u32& word, u32 mask, u32 enable) {
    enable != 0 ? word |= mask : word &= ~mask;
}

// CScnItemModel::CScnItemModel: kind-1 scene item. Initialises the anim
// sub-object at 0xC, the act-data floats at 0x2D8..0x318, the embedded light
// env at 0x31C, the model fields, clears the embedded transform, then zeroes
// both reference lists.
CScnItemModel::CScnItemModel(CScn* pParent, nw4r::g3d::ResFileData* resData)
    : CScnItem(pParent, 1), mBoundCenter(0.0f, 0.0f, 0.0f),
      mBoundRadius(0.0f), value2EC(0.0f), value2F0(0.0f), value2F4(0.0f),
      value2F8(0.0f), value2FC(0.0f), value300(0.0f), mScale(1.0f, 1.0f, 1.0f),
      mPos(0.0f, 0.0f, 0.0f), flags7A4(0), flags7A8(0), value7AC(0.0f), value7B0(1.0f),
      field_0x7C4(0), field_0x7C8(0), mDeltaTrans(0.0f, 0.0f, 0.0f),
      mDeltaRot(0.0f, 0.0f, 0.0f),
      mResFileData(resData), value7E8(1), mPolyShadow(0), count820(0), field_854(0),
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
// buffer (mCapacity != 0xFFFFFFFF) and resets the fields. Defined right after
// the model ctor, so MWCC inlines it into ~CScnItemModel and keeps this copy.
CScnItemModel824::~CScnItemModel824() {
    mCount = 0;
    if (mCapacity != 0xFFFFFFFF) {
        if (mEntries != nullptr) {
            mtl::MemManager::deallocate(mEntries);
            mEntries = nullptr;
        }
    }
    mEntries = nullptr;
    mHeap = 0;
    mCapacity = -1;
}

// CScnItemModel::~CScnItemModel: the members destroy themselves (member824,
// mEnvLight, mChrAnim).
CScnItemModel::~CScnItemModel() {}

// Sets or clears the 0x2000 flag on every model of the 0x7C4 chain.
void CScnItemModel::setFlag2000Chain(u32 param) {
    setFlagBits(flags7A4, 0x2000, param);
    if (field_0x7C4 != 0) {
        field_0x7C4->setFlag2000Chain(param);
    }
}

// Sets or clears flag 1 on the whole model tree, second slot list included.
void CScnItemModel::setFlag1Tree(u32 enable) {
    setFlagBits(flags7A4, 1, enable);
    for (u32 i = 0; i < 4; i++) {
        CScnItemModel* item = slots7B4[i];
        if (item != 0) {
            item->setFlag1Tree(enable);
        }
    }
    if (field_0x7C4 != 0) {
        field_0x7C4->setFlag1Tree(enable);
    }
    for (int j = 0; j < 4; j++) {
        CScnItemModel* item = slots834[j];
        if (item != 0) {
            item->setFlag1Tree(enable);
        }
    }
}

// Sets or clears the 0x1000000 flag on the whole model tree, second slot list included.
void CScnItemModel::SetFlag1MTree(u32 enable) {
    setFlagBits(flags7A4, 0x1000000, enable);
    for (u32 i = 0; i < 4; i++) {
        CScnItemModel* item = this->slots7B4[i];
        if (item != 0) {
            item->SetFlag1MTree(enable);
        }
    }
    if (this->field_0x7C4 != 0) {
        this->field_0x7C4->SetFlag1MTree(enable);
    }
    for (int j = 0; j < 4; j++) {
        CScnItemModel* item = this->slots834[j];
        if (item != 0) {
            item->SetFlag1MTree(enable);
        }
    }
}

void CScnItemModel::pushWordToBuf(u32 val) {
    field_0x7F0[count820++] = val;
}

// removeWordFromBuf: remove the first field_0x7F0 element equal to `value` by
// shifting the tail down one slot and decrementing count820. count820 is
// read fresh inside the shift loop (retail reloads it each iteration).
void CScnItemModel::removeWordFromBuf(u32 value) {
    int count = count820;
    for (int i = 0; i < count; i++) {
        u32 item = field_0x7F0[i];
        if (item == value) {
            for (int j = i; j < count820 - 1; j++) {
                field_0x7F0[j] = field_0x7F0[j + 1];
            }
            count820 = count820 - 1;
            return;
        }
    }
}

// Sets or clears the 0x80000 flag on the whole model tree.
void CScnItemModel::markTree80000(u32 param) {
    setFlagBits(flags7A4, 0x80000, param);
    for (u32 i = 0; i < 4; i++) {
        if (slots7B4[i] != 0) {
            slots7B4[i]->markTree80000(param);
        }
    }
    if (field_0x7C4 != 0) {
        field_0x7C4->markTree80000(param);
    }
}

// Sets or clears the 0x100000 flag on the whole model tree.
void CScnItemModel::markTree100000(u32 param) {
    setFlagBits(flags7A4, 0x100000, param);
    for (u32 i = 0; i < 4; i++) {
        if (slots7B4[i] != 0) {
            slots7B4[i]->markTree100000(param);
        }
    }
    if (field_0x7C4 != 0) {
        field_0x7C4->markTree100000(param);
    }
}

// simRemoveFromPool: remove `self` from every item in the pool owned by the
// parent scene (mParent). Tail-calls the pool iterator.
void CScnItemModel::vfuncCC() {
    mParent->mItemPool->forEachClearNodeRefs(this);
}

void CScnItemModel::vfunc84(u32 enable) {
    setFlagBits(flags7A4, 0x200000, enable);
}

void CScnItemModel::vfunc80(u32 enable) {
    setFlagBits(flags7A8, 0x100, enable);
}

void CScnItemModel::vfunc88(int enable) {
    setFlagBits(flags7A4, 0x08000000, enable);
}

void CScnItemModel::SetFlag2000000(u32 enable) {
    setFlagBits(flags7A4, 0x02000000, enable);
}

// The transform of the last model of the 0x7C4 chain.
ml::CAttrTransform* CScnItemModel::getLeafActData() {
    if (field_0x7C4 != 0) {
        return field_0x7C4->getLeafActData();
    }
    return &mTransform;
}

// Loads a model from data and links it into the first slot list.
u32 CScnItemModel::attachModel(nw4r::g3d::ResFileData* data) {
    CScnItemModel* model = mParent->loadModel(data);
    if (model == 0) {
        return 0;
    }
    vfuncAC(model);
    model->markTree80000(1);
    setFlagBits(model->flags7A4, 0x400000, flags7A4 & 0x400000);
    model->vfunc64(4);
    return 1;
}

// Loads a model from data and links it at 0x7C4, carrying this chain's state over.
u32 CScnItemModel::coupleModel(nw4r::g3d::ResFileData* data) {
    if (field_0x7C4 != 0) {
        return 1;
    }
    CScnItemModel* model = mParent->loadModel(data);
    if (model == 0) {
        return 0;
    }
    model->setLeafDist7B0(getLeafDist7B0());
    vfuncB0(model);
    model->setLeafFlag4000((flags7A4 >> 14) & 1);
    setFlagBits(model->flags7A8, 0x4, flags7A8 & 0x4);
    model->markTree80000(1);
    setFlagBits(model->flags7A4, 0x400000, flags7A4 & 0x400000);
    model->vfunc64(4);
    return 1;
}

// Changes flag 2 on the whole model tree, notifying each model it changes on.
void CScnItemModel::setFlag2OnTree(u32 param) {
    if (param ^ getFlag2()) {
        setFlagBits(flags7A4, 0x2, param);
        vfuncA4(1);
        for (u32 i = 0; i < 4; i++) {
            CScnItemModel* item = slots7B4[i];
            if (item != 0) {
                item->setFlag2OnTree(param);
            }
        }
        if (field_0x7C4 != 0) {
            field_0x7C4->setFlag2OnTree(param);
        }
        for (u32 i = 0; i < 4; i++) {
            CScnItemModel* item = slots834[i];
            if (item != 0) {
                item->setFlag2OnTree(param);
            }
        }
    }
}

// Binds chr animation `index` to the last model of the 0x7C4 chain. Flag 0x200 records
// that this gave a model its first animation.
u32 CScnItemModel::bindChrAnim(CScnItemAnim* resFile,
                             int index, u32 c, s32 f, u32 g, u32 h) {
    if ((int)resFile->mResFile.GetResAnmChrNumEntries() <= index || index < 0) {
        return 0;
    }
    u32 result;
    if (field_0x7C4 != 0) {
        result = field_0x7C4->bindChrAnim(resFile, index, c, f, g, h);
    } else {
        bool hadAnim = QueryLeafAnim();
        result = mChrAnim.BindChrAnmPack(resFile, index, c, f, g, h);
        setFlagBits(flags7A4, 0x200, hadAnim == 0 && QueryLeafAnim());
    }
    flags7A4 |= 0x80;
    return result;
}

// Crossfades the last model of the 0x7C4 chain to chr animation `index`.
u32 CScnItemModel::bindChrAnimChain(CScnItemAnim* resFile,
                             int index, u32 c, s32 f) {
    if ((int)resFile->mResFile.GetResAnmChrNumEntries() <= index) {
        return 0;
    }
    if (field_0x7C4 != 0) {
        return field_0x7C4->bindChrAnimChain(resFile, index, c, f);
    }
    return mChrAnim.CrossfadeStep(resFile, index, c, f);
}

// Whether the leaf model, reached through 0x7C4 first and then 0x7C8, plays an animation.
bool CScnItemModel::QueryLeafAnim() const {
    if (field_0x7C4 != 0) {
        return field_0x7C4->QueryLeafAnim();
    }
    if (field_0x7C8 != 0) {
        return field_0x7C8->QueryLeafAnim();
    }
    return mChrAnim.HasChild1Node();
}

// Flag 0x200 of the leaf model, reached through 0x7C4 first and then 0x7C8.
u32 CScnItemModel::GetLeafFlagBit9() {
    if (field_0x7C4 != 0) {
        return field_0x7C4->GetLeafFlagBit9();
    }
    if (field_0x7C8 != 0) {
        return field_0x7C8->GetLeafFlagBit9();
    }
    return (flags7A4 >> 9) & 1;
}

void CScnItemModel::resetAnimAtC(const char* name) { mChrAnim.SetNodeIdByName(name); }

// simSyncBuf824Flags: update the flags of every element in the 0x824 buffer
// holder, then notify via the 1-arg virtual at vtable 0xA4. When `param`
// is zero every element's 0x4 flag is set; otherwise each element's 0x4
// flag is synced to its 0x2 flag. Returns 0 when the model's 0x2 flag is
// clear; otherwise 1 (or the model's 0x4 flag bit for the sync path). The
// loop condition re-reads the buffer base/count every iteration (retail
// shape - MWCC cannot hoist them past the store through the loaded
// pointer).
int CScnItemModel::SyncBuf824Flags(u32 param) {
    if (!(this->flags7A4 & 0x2)) {
        return 0;
    }
    if (param == 0) {
        CScnItemModel824Entry* p = this->member824.mEntries;
        while (p != this->member824.mEntries + this->member824.mCount) {
            p->flags |= 0x4;
            p++;
        }
        this->vfuncA4(1);
        return 1;
    }
    {
        CScnItemModel824Entry* p = this->member824.mEntries;
        while (p != this->member824.mEntries + this->member824.mCount) {
            if (p->checkFlag(0x2)) {
                p->flags |= 0x4;
            } else {
                p->flags &= ~0x4;
            }
            p++;
        }
        this->vfuncA4((this->flags7A4 >> 2) & 1);
        return (this->flags7A4 >> 2) & 1;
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
void CScnItemModel::vfunc8C(const f32* rgb) {
    for (u32 i = 0; i < 4; i++) {
        CScnItemModel* item = slots7B4[i];
        if (item != 0) {
            item->vfunc8C(rgb);
        }
    }
    if (field_0x7C4 != 0) {
        field_0x7C4->vfunc8C(rgb);
    }
    for (u32 i = 0; i < 4; i++) {
        CScnItemModel* item = slots834[i];
        if (item != 0) {
            item->vfunc8C(rgb);
        }
    }
}

// simProbeModelVec: call the 2-arg query virtual (vtable 0x90) on every live
// model in the 4-slot reference list (0x7B4), the linked model at 0x7C4,
// then the second 4-slot list (0x834). Returns whether ANY call reported
// handled - the accumulator is re-bool-ized after each call (retail shape:
// `or` first, then the neg/or/srwi setnz).
int CScnItemModel::vfunc90(const f32* rgb, s32 lightSet) {
    int result = 0;
    for (u32 i = 0; i < 4; i++) {
        CScnItemModel* item = slots7B4[i];
        if (item != 0) {
            result = (result | item->vfunc90(rgb, lightSet)) != 0;
        }
    }
    if (field_0x7C4 != 0) {
        result = (result | field_0x7C4->vfunc90(rgb, lightSet)) != 0;
    }
    for (u32 i = 0; i < 4; i++) {
        CScnItemModel* item = slots834[i];
        if (item != 0) {
            result = (result | item->vfunc90(rgb, lightSet)) != 0;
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

void CScnItemModel::setValue7E8(u32 val) { value7E8 = val; }

void CScnItemModel::vfunc50(u32 param) {}

void CScnItemModel::setFlags7A8_12(u32 a, u32 b) {
    setFlagBits(flags7A8, 0x1, a);
    setFlagBits(flags7A8, 0x2, b);
}

void CScnItemModel::setLeafDist7B0(float value) {
    if (field_0x7C4 != 0) {
        field_0x7C4->setLeafDist7B0(value);
    } else {
        value7B0 = value;
    }
}

float CScnItemModel::getLeafDist7B0() {
    if (field_0x7C4 != 0) {
        return field_0x7C4->getLeafDist7B0();
    }
    return value7B0;
}

float CScnItemModel::getLeafAnimDist() {
    if (field_0x7C4 != 0) {
        return field_0x7C4->getLeafAnimDist();
    }
    return mChrAnim.GetChild1V6();
}

// Sets flag 8 on every model of the chain whose frame differs from value, then moves the
// last model to it.
void CScnItemModel::refreshFlag8(float value) {
    if (mChrAnim.GetChild1V6() != value) {
        flags7A8 |= 0x8;
    }
    if (field_0x7C4 != 0) {
        field_0x7C4->refreshFlag8(value);
    } else {
        mChrAnim.CallChild1V5(value);
    }
}

float CScnItemModel::getLeafAnimDist2() {
    if (field_0x7C4 != 0) {
        return field_0x7C4->getLeafAnimDist2();
    }
    return mChrAnim.GetChild1Float();
}

float CScnItemModel::GetLeafAnimDist3() {
    if (field_0x7C4 != 0) {
        return field_0x7C4->GetLeafAnimDist3();
    }
    return mChrAnim.GetChild2Float();
}

f32 CScnItemModel::getLeafAnimDist4() {
    if (field_0x7C4 != 0) {
        return field_0x7C4->getLeafAnimDist4();
    }
    return mChrAnim.GetChild2V6();
}

u32 CScnItemModel::GetLeafAnimStatus() {
    if (field_0x7C4 != 0) {
        return field_0x7C4->GetLeafAnimStatus();
    }
    return mChrAnim.IsNodeFlagBit();
}

// Whether the first animation chain reaches its end this frame (playing forwards or backwards).
bool CScnItemModel::refreshFadeDist() {
    return (value7B0 >= 0.0f && getLeafAnimDist2() - simGetTvFadeConst() <= getLeafAnimDist()) ||
           (value7B0 < 0.0f && 0.0f >= getLeafAnimDist());
}

// The same as refreshFadeDist for the second animation chain.
bool CScnItemModel::refreshFadeDist2() {
    return (value7B0 >= 0.0f && GetLeafAnimDist3() - simGetTvFadeConst() <= getLeafAnimDist4()) ||
           (value7B0 < 0.0f && 0.0f >= getLeafAnimDist4());
}

// Sets or clears the 0x4000 flag on the last model of the 0x7C4 chain.
void CScnItemModel::setLeafFlag4000(u32 param) {
    field_0x7C4 != 0 ? field_0x7C4->setLeafFlag4000(param) : setFlagBits(flags7A4, 0x4000, param);
}

void CScnItemModel::setLeafAnimTag(CScnItemAnim* tag) {
    field_0x7C4 != 0 ? field_0x7C4->setLeafAnimTag(tag) : mChrAnim.RefreshBlendTag(tag);
}

void CScnItemModel::vfuncD4(CScnItemModel* parent) {
    flags7A4 |= 0x20;
    field_0x7C8 = parent;
}

void CScnItemModel::vfuncD8(CScnItemModel* node) {
    flags7A4 |= 0x100;
    field_0x7C8 = node;
}

// Copies the light environment to this model, or takes this model's own when param is null,
// and passes it down the tree.
void CScnItemModel::PropagateEnvLgt(CScnEnvLgtData* param) {
    if (param != 0) {
        *(CScnEnvLgtData*)&((CScnItemModelActData*)&this->mTransform)->envLight = *param;
    } else {
        param = (CScnEnvLgtData*)&((CScnItemModelActData*)&this->mTransform)->envLight;
    }
    for (u32 i = 0; i < 4; i++) {
        CScnItemModel* item = this->slots7B4[i];
        if (item != 0) {
            item->PropagateEnvLgt(param);
        }
    }
    if (this->field_0x7C4 != 0) {
        this->field_0x7C4->PropagateEnvLgt(param);
    }
    for (u32 i = 0; i < 4; i++) {
        CScnItemModel* item = this->slots834[i];
        if (item != 0) {
            item->PropagateEnvLgt(param);
        }
    }
}

// Links node into the first free slot. Returns 0 if it is linked already.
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

// Drops every reference to node from the slot list and 0x7C8.
void CScnItemModel::ClearNodeRefs(CScnItemModel* node) {
    // Constant-trip loop: MWCC fully unrolls it, hoisting the zero constant
    // into one register and folding the last two slots onto a self+8 base.
    // The final 0x7C8 check uses a not-equal early return (retail bnelr).
    for (int i = 0; i < 4; i++) {
        if (this->slots7B4[i] == node) this->slots7B4[i] = 0;
    }
    if (this->field_0x7C8 != node) return;
    this->field_0x7C8 = 0;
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
        mChrAnim.SetFloat178(0.0f);
        flags7A4 &= ~0x80000000u;
    } else {
        mChrAnim.SetFloat178(value7B0);
    }
    ((CScnItemModelActData*)&mTransform)->value2E8 =
        value7AC * ((CScnItemModelActData*)&mTransform)->value304;
    mChrAnim.UpdateCrossfade();
    ((CScnItemModelActData*)&mTransform)->transform.update();
}

// Holds the first animation chain on its last frame once it gets there.
void CScnItemModel::vfuncD0() {
    if (GetLeafAnimStatus() != 0) {
        return;
    }
    f32 length = getLeafAnimDist2();
    if (length >= 1.0f && getLeafAnimDist() >= length - 1.0f) {
        refreshFlag8(length - 1.0f);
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
    return CDeviceVI::isTvFormatPal() ? 1.5f : 1.0f;
}
