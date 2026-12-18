#include "kyoshin/cf/CfBdat.hpp"
#include "kyoshin/cf/CtrlObjectParam.hpp"
#include <types.h>
#include "kyoshin/cf/CBattleManager.hpp"
#include "kyoshin/cf/CfGameManager.hpp"
#include "kyoshin/cf/CfObjectEnumList.hpp"
#include "kyoshin/cf/CfMapItemManager.hpp"
#include "kyoshin/cf/object/CAIAction.hpp"
// Owner-header decls for imports whose copies were removed from CAIAction.hpp:
// getArtsSlotRC/getArtsParamRC2 (canonical const void*/short forms) and
// CtrlObjectParam_GetCharEntry (single owner decl on CArtsInfo.hpp).
#include "kyoshin/cf/chain/CChainActorList.hpp"
#include "kyoshin/CArtsInfo.hpp"
#include "kyoshin/cf/object/CObjectState.hpp"
#include "kyoshin/cf/object/CActorParam.hpp"
#include "kyoshin/cf/CArtsSet.hpp"
#include "kyoshin/cf/object/CObjectParam.hpp"
#include "kyoshin/cf/object/CfObject.hpp"
#include "kyoshin/cf/object/CfObjectActor.hpp"
#include "kyoshin/cf/object/CfObjectEne.hpp"

#include <cstring>
#include "kyoshin/cf/chain/CChainActorListImports.hpp"  // TU imports formerly reached via the fat CBattleManager/chain headers
#include "kyoshin/CfEnumListHolder.hpp"
#include "kyoshin/cf/object/CAIActionApi.hpp"
#include "kyoshin/cf/object/CBattleState.hpp"
#include "kyoshin/cfsys/CfObjectImpl.hpp"
#include "kyoshin/cf/CVision.hpp"
#include "monolib/scn/code_804BD8E8.hpp"
#include "monolib/coli/CTaskColiManager.hpp"
#include "kyoshin/cf/CtrlRemote.hpp"
#include "kyoshin/cf/CPartsChange.hpp"

namespace cf {

CAIAction::CAIAction() {
    unkAFC = 1;
    ring.unk0 = 1;
    mArtsName[0] = 0;
    mArtsNameLen = 0;
    mOwner = 0;
    unkB18 = 0;
}

} // namespace cf

cf::CAIActionTable* gAIActionTable;

// Exports the trailer slot to outA and the queued ring slots to outB.
void cf::CAIAction::CAIAction_UnkVirtualFunc1(cf::CAIActionSlot* outA, cf::CAIActionSlotQueue* outB) {
    *outA = this->trailer;

    outB->clear();
    for (u32 i = 0; i < this->ring.queue.size(); i++) {
        outB->push_back(this->ring.queue[i]);
    }
}

// Inverse of UnkVirtualFunc1: imports the trailer from inA and the ring
// entries from inB.
void cf::CAIAction::CAIAction_UnkVirtualFunc2(cf::CAIActionSlot* inA, cf::CAIActionSlotQueue* inB) {
    this->ring.queue.clear();
    this->trailer = *inA;

    for (u32 i = 0; i < inB->size(); i++) {
        this->ring.queue.push_back((*inB)[i]);
    }
}

void clearAIActionTable() {
    gAIActionTable = 0;
}
void cf::CAIAction::CAIAction_setOwner(cf::CfObjectActor* owner) {
    mOwner = owner;
}

// Appends a slot to the ring buffer, inserting before the current head
// (decrementing ring.queue.mFront with modulo wraparound). If an existing ring entry
// already matches bytes [0x5..0xD] of `in`, returns 0 (duplicate); otherwise
// stores the slot, increments ring.queue.mSize, sets bit 0x8 in the new slot's flags,
// and returns 1.
u32 cf::CAIAction::ringPrepend(const cf::CAIActionSlot* in) {
    u32 count = ring.queue.mSize;
    for (u32 i = 0; i < count; i++) {
        u32 ringIdx = (ring.queue.mFront + i) % ring.queue.mCapacity;
        const cf::CAIActionSlot* sb = &ring.queue.mArrayPtr[ringIdx];
        // Byte-wise duplicate test over [0x5..0xD]; retail materializes each
        // comparison into a "duplicate" flag via an if/else-if chain.
        u32 dup;
        if (sb->entry.b1 != in->entry.b1) dup = 0;
        else if (sb->entry.b2 != in->entry.b2) dup = 0;
        else if (sb->entry.b3 != in->entry.b3) dup = 0;
        else if (sb->entry.b4 != in->entry.b4) dup = 0;
        else if (sb->entry.b5 != in->entry.b5) dup = 0;
        else if (sb->entry.b6 != in->entry.b6) dup = 0;
        else if (sb->entry.b7 != in->entry.b7) dup = 0;
        else if (sb->entry.b8 != in->entry.b8) dup = 0;
        else dup = (u32)(sb->entry.b9 == in->entry.b9);
        if (dup)
            return 0;
    }
    ring.queue.push_front(*in);
    ring.queue.front().entry.flags |= 0x8;
    return 1;
}
// Erases every queued slot whose flag bit 0x8 is set (fixed_ring::erase, so
// the loop re-examines the offset that now holds the next entry).
void cf::CAIAction::ringCompact() {
    for (u32 i = 0; i < ring.queue.size(); i++) {
        if (ring.queue[i].entry.flags & 0x8) {
            ring.queue.erase(i);
            i--;
        }
    }
}
int cf::CAIAction::ringAppend(const cf::CAIActionSlot* in) {
    for (u32 i = 0; i < ring.queue.size(); i++) {
        if (ring.queue[i].entry.isSameAction(in->entry))
            return 0;
    }
    ring.queue.push_back(*in);
    return 1;
}
void cf::CAIAction::clearTrailer() {
    memset(&trailer, 0, sizeof(trailer));
}
void cf::CAIAction::updateEntriesDelta(f32 delta) {
    if (ring.testFlag(2))
        return;
    u32 i = 0;
    while (i < ring.queue.mSize) {
        u32 index = (ring.queue.mFront + i) % ring.queue.mCapacity;
        ring.queue.mArrayPtr[index].unk14 -= delta;
        ++i;
    }
}

// Consumes the AI action queued at ring offset `index`: a terminal id byte
// (0x3F..0x48) latches `id-0x3E` into ring.unk0/trailer and flushes the ring;
// otherwise the entry is copied to the trailer and compacted out of the ring.
void cf::CAIAction::ringConsume(u32 index) {
    cf::CAIActionSlot* slot = &this->ring.queue[index];

    u8 tag = slot->entry.b9;
    if (cf::CAIActionEntry::AI_ACTION_TYPE_63 <= tag) {
        if (tag <= cf::CAIActionEntry::AI_ACTION_TYPE_72) {
            u32 v = tag - 0x3E;
            this->ring.unk0 = v;
            this->ring.unk4 = this->ring.unk4 | 1;
            this->unkAFC = v;
            this->ring.queue.clear();
            return;
        }
    }

    u16 flags = slot->entry.flags;
    if (flags & 2)
        slot->entry.flags = flags & 0xfffd;

    cf::CAIActionSlot* trailer = &this->trailer;
    *trailer = this->ring.queue[index];

    // If bit0 of ring.unk4 was pending and the entry's payload byte matches the
    // cached unkAFC value, drop the pending flag.
    if (this->ring.testFlag(1) && (int)this->unkAFC == trailer->entry.b0)
        this->ring.unk4 &= ~1;

    this->ring.queue.erase(index);
}
void cf::CAIAction::storeEntry(int index, int b0, int b1, int b2, int b3, int b4, int b5, int b6,
                               int b7, int b8, int b9, int b10, int flags) {
    ring.entries[index].b0 = b0;
    ring.entries[index].b1 = b1;
    ring.entries[index].b2 = b2;
    ring.entries[index].b3 = b3;
    ring.entries[index].b4 = b4;
    ring.entries[index].b5 = b5;
    ring.entries[index].b6 = b6;
    ring.entries[index].b7 = b7;
    ring.entries[index].b8 = b8;
    ring.entries[index].b9 = b9;
    ring.entries[index].b10 = b10;
    ring.entries[index].flags = flags;
    if (b5 == 11 || b7 == 11) ring.entries[index].flags |= 1;
    if (b5 == 10 || b7 == 10) ring.entries[index].flags |= 1;
    if (b5 == 7 || b7 == 7) ring.entries[index].flags |= 2;
}
void cf::CAIAction::clearRingBits0006() {
    ring.unk4 &= ~0x0006;
}

// Loads the AI config table pointer into gAIActionTable and walks the
// variable-length entries once (copying each art name to a scratch buffer),
// so that later lookups can rely on the cached table pointer.
// The AI action table is a little-endian export: its u16 fields are
// byte-swapped on read.
static inline u16 aiSwap16(u32 v) { return (u16)(((v >> 8) & 0xFF) | ((v << 8) & 0xFF00)); }

void initAIActionTable(void* tableArg) {
    cf::CAIActionTable* table = (cf::CAIActionTable*)tableArg;
    gAIActionTable = table;
    u32 raw = table->count;
    s32 count = (s32)aiSwap16(raw);
    const cf::CAIActionTableEntry* e = table->entries;
    char name[0x11];
    for (s32 i = 0; i < count; i++) {
        std::memcpy(name, e->name, 0x10);
        name[0x10] = 0;
        e = (const cf::CAIActionTableEntry*)(e->actions + e->actionCount);
    }
}
// memset the 160-element x 14-byte action table at +0x21C.
void cf::CAIAction::resetEntries() {
    cf::CAIActionEntry* p = ring.entries;
    for (int i = 0; i < 160; i++) {
        memset(p, 0, sizeof(cf::CAIActionEntry));
        p++;
    }
}
// Probe the actor's state tag (state sub-object vt 0x30) against `id`.
static inline long aiProbeStatus(cf::CfObjectActor* actor, u32 id) {
    u32 tag = *(u32*)actor->CActorState::unk4->getStateData();
    return testActorStatus(actor, &tag, id);
}

static inline int aiStatusActive(cf::CfObjectActor* obj, u32 id) {
    return obj->CBattleState_isStatusActive(id);
}

// True when the remote touch bit `id` is clear.
static inline bool aiTouchBitClear(int id) {
    return !CtrlRemote_TouchBitByArg(id);
}

void cf::CAIAction::rebootAction() {
    ring.unk4 |= 4;
    ring.queue.clear();
    std::memset(&trailer, 0, 0x20);
    if (!aiProbeStatus(mOwner, 3) && !aiProbeStatus(mOwner, 0x1C) && !aiProbeStatus(mOwner, 0x805))
        mOwner->setAnimModeArgs(0x31, 0, -1, 1);
    cf::CfObjectActor* obj =
        MapFx_ResolveOwner(findObjectById(mOwner->CObjectParam_getSelfObjectId()));
    if (obj == mOwner || mOwner->CfObjectActor_sharesMoveFlags(obj))
        mOwner->CObjectParam_signalActionEnd(0);
}

// Picks the next AI action for the owning actor into `out`; returns 1 when an
// action is ready to run. A held trailer (flag 0x20, or the 0x806 state)
// is re-dispatched first. Otherwise the queued ring entries are scanned:
// a ready entry (timer run down and its tag dispatch accepted) is consumed,
// stale ones are dropped, and when nothing is pending the 160-entry action
// table is judged and the hits are appended to the ring.
//
// Open residual (2026-12-18): retail keeps every scalarized field store of the
// two inlined fixed_ring::erase return copies (frame 1328 = 272 + 2 * 528, the
// same 528-byte block ringConsume has). In our build the in-loop copies fold to
// a single stfs, as in every erase-in-a-loop probe and in retail ringCompact.
// Loop form, erase shape, unused-result binding and function size do not change
// this; an asm barrier keeps the stores but unscalarized.
int cf::CAIAction::fetchAction(cf::CAIActionSlot* out) {
    if (ring.testFlag(2))
        return 0;

    cf::CfObjectActor* actor = mOwner;
    cf::CAIActionSlot* cur = &actor->trailer;
    if (cur->entry.flags & 2) {
        *out = *cur;
        return 0;
    }

    if ((cur->entry.flags & 0x20) || aiProbeStatus(actor, 0x806)) {
        if (tagDispatch(cur)) {
            *out = *cur;
            return 1;
        }
        u32 id = cur->unk00;
        if (id != 0 && id != mOwner->CObjectParam_getSelfObjectId() &&
            id != mOwner->getTargetId() && (cur->entry.flags & 0x400)) {
            mOwner->mSubObj38->rebindHandler(id);
        }
        *out = *cur;
        if (cur->entry.b9 == cf::CAIActionEntry::AI_ACTION_TYPE_0 &&
            mOwner->CActorParam_getBattleStats()->unk4 == 0) {
            rebootAction();
            clearRingBits0006();
        }
        if (cur->unk1C == 8) {
            rebootAction();
            clearRingBits0006();
        }
        return 0;
    }

    if (mOwner->checkStateFlags(0x200))
        return 0;
    if (mOwner->CBattleState_isStatusActive(0xF) || mOwner->CBattleState_isStatusActive(9))
        return 0;
    if (!CBattleManager::getInstance()->isChainActive() && aiProbeStatus(mOwner, 0x807))
        return 0;

    int pending = 0;
    CVisionSub* vision = CBattleManager::getInstance()->CBattleMan_FetchVisionObj();
    if (ring.queue.mSize != 0) {
        bool rebound = false;
        for (int i = 0; i < (int)ring.queue.mSize; i++) {
            cf::CAIActionSlot* s = &ring.queue[i];
            if ((s->entry.flags & 1) == 0)
                pending++;
            int hit = tagDispatch(s);
            if (s->unk14 <= 0.0f && hit) {
                u32 id = s->unk00;
                if (id != 0 && id != mOwner->CObjectParam_getSelfObjectId() &&
                    id != mOwner->getTargetId() && (s->entry.flags & 0x400)) {
                    s->entry.flags &= ~0x20;
                    if (!rebound)
                        mOwner->mSubObj38->rebindHandler(s->unk00);
                    rebound = true;
                    continue;
                }
                if (vision != 0 && vision->field_00 == mOwner->getTargetId()) {
                    if (aiProbeStatus(mOwner, 0x806) || aiProbeStatus(mOwner, 0xA) ||
                        aiProbeStatus(mOwner, 0xB))
                        continue;
                }
                *out = *s;
                ringConsume(i);
                return 1;
            }

            u16 flags = s->entry.flags;
            if (!(flags & 2) || (flags & 4) || s->unk14 < -15.0f) {
                if ((s->unk1C >= 6 && s->unk1C <= 12) || ((flags & 4) && s->unk1C != 3)) {
                    ring.queue.erase(i);
                    i--;
                    continue;
                }
                if ((s->getReason() == 4 || s->getReason() == 13) && s->unk14 < -3.0f) {
                    ring.queue.erase(i);
                    ring.unk4 &= ~1;
                    i--;
                    continue;
                }
            }

            if (s->unk1C != 3) {
                u32 id = s->unk00;
                if (id != 0 && id != mOwner->CObjectParam_getSelfObjectId() &&
                    id != mOwner->getTargetId() && (s->entry.flags & 0x400) &&
                    !mOwner->checkStateFlags(4)) {
                    mOwner->mSubObj38->rebindHandler(s->unk00);
                }
            }
        }
        if (pending > 0)
            return 0;
    } else {
        cf::CfObjectActor* owner =
            MapFx_ResolveOwner(findObjectById(mOwner->CObjectParam_getSelfObjectId()));
        if (owner != 0 && owner->CfObjectActor_sharesMoveFlags(mOwner) &&
            !mOwner->checkStateFlags(4) && !aiProbeStatus(mOwner, 0x1F) &&
            !mOwner->checkStateFlags(0x800)) {
            mOwner->mSubObj38->rebindHandler(0);
        }
    }

    if (ring.testFlag(4))
        return 0;
    if (mOwner->CBattleState_isStatusActive(0xF0))
        return 0;
    if (mOwner->CBattleState_isStatusActive(0xF1))
        return 0;
    if (!aiProbeStatus(mOwner, 6))
        return 0;

    if (mOwner->CBattleState_isStatusActive(0xB) && !aiProbeStatus(mOwner, 0x1C0)) {
        cf::CAIActionSlot slot;
        slot.entry.b9 = cf::CAIActionEntry::AI_ACTION_TYPE_48;
        slot.entry.b2 = cf::CAIActionEntry::AI_ACTION_TARGET_DEFAULT;
        ringAppend(&slot);
        return 0;
    }

    cf::CAIActionEntry* e = ring.entries;
    for (int i = 0; i < 160; i++, e++) {
        cf::CAIActionSlot slot;
        if (e->b0 == (int)ring.unk0 && judgeAction(e, &slot)) {
            if (pending <= 0 || (slot.entry.flags & 1)) {
                if (slot.unk1C != 3 && slot.unk00 != 0 && slot.unk00 != mOwner->CObjectParam_getSelfObjectId() &&
                    (slot.entry.flags & 0x400)) {
                    mOwner->mSubObj38->rebindHandler(slot.unk00);
                }
                ringAppend(&slot);
                if (!(e->flags & 1))
                    return 0;
            }
        }
    }
    return 0;
}



// CAIAction::judgeAction - evaluate one AI action entry for the owner and fill
// the 0x20-byte result slot. Returns 1 when the action is usable.
int cf::CAIAction::judgeAction(const cf::CAIActionEntry* e, cf::CAIActionSlot* out) {
    using namespace cf;
    // Gate 1: weight bytes must be non-zero, then a rand()%100 roll vs weight.
    if (e->b9 == cf::CAIActionEntry::AI_ACTION_TYPE_0 || e->b10 == 0)
        return 0;
    if (rand() % 100 >= e->b10)
        return 0;

    // Result power (out+0x14): virtual probe when either key is 14,
    // value/10 or raw value otherwise.
    if (e->b5 == 0xE || e->b7 == 0xE) {
        out->unk14 = mOwner->CActorParam_getArtsPower();
    } else if (e->b5 == 0xB || e->b5 == 0xD) {
        out->unk14 = (f32)(u32)e->b6 / 10.0f;
    } else if (e->b5 == 0xA || e->b5 == 0xC) {
        out->unk14 = (f32)(u32)e->b6;
    } else if (e->b7 == 0xB || e->b7 == 0xD) {
        out->unk14 = (f32)(u32)e->b8 / 10.0f;
    } else if (e->b7 == 0xA || e->b7 == 0xC) {
        out->unk14 = (f32)(u32)e->b8;
    }

    // Copy the entry into the result slot (the action record + its flags).
    out->entry = *e;

    // Two condition pairs: (kind, value) = (e5, e6) and (e7, e8).
    int a[2];
    int b[2];
    a[0] = e->b5; a[1] = e->b7;
    b[0] = e->b6; b[1] = e->b8;

    for (int i = 0; i < 2; i++) {
        int k = a[i];
        switch (k) {
        case 7:
            // State-tag probe must be accepted by the handler.
            if (!aiProbeStatus(mOwner, 0x8000000))
                return 0;
            break;
        case 9:
            if (!ring.testFlag(1))
                return 0;
            break;
        case 1: case 2: case 3: {
            // Enumerated member count vs the pair value.
            CfEnumListHolder h;
            u32 sel = 0x20;
            if (mOwner->unk64 & 4)
                sel = 0x80000000;
            h.get()->startEnumObjects(sel, 0x800);
            switch (a[i]) {
            case 1:
                if ((u32)b[i] != h.get()->mObjList.mCount)
                    return 0;
                break;
            case 2:
                if (h.get()->mObjList.mCount < (u32)b[i])
                    return 0;
                break;
            case 3:
                if (h.get()->mObjList.mCount > (u32)b[i])
                    return 0;
                break;
            }
            break;
        }
        case 4: case 5: case 6: {
            // Same gate with the inverted selector.
            CfEnumListHolder h;
            u32 sel = 0x80000000;
            if (mOwner->unk64 & 4)
                sel = 0x20;
            h.get()->startEnumObjects(sel, 0x800);
            switch (a[i]) {
            case 4:
                if ((u32)b[i] != h.get()->mObjList.mCount)
                    return 0;
                break;
            case 5:
                if (h.get()->mObjList.mCount < (u32)b[i])
                    return 0;
                break;
            case 6:
                if (h.get()->mObjList.mCount > (u32)b[i])
                    return 0;
                break;
            }
            break;
        }
        case 0xF:
            if (!mOwner->ring.testFlag(0x8))
                return 0;
            break;
        case 0x10:
            if (mOwner->ring.testFlag(0x8))
                return 0;
            break;
        case 0x1C: case 0x1D: case 0x1E: case 0x1F: case 0x20: case 0x21: case 0x22: case 0x23:
        case 0x24: case 0x25: case 0x26: case 0x27: case 0x28: case 0x29: case 0x2A: case 0x2B: {
            void* artsParam = lookupArtsParamById(mOwner->CActorParam_getArtsSet(), k - 0x1C);
            if (canAIUseArts(artsParam, mOwner, 0) == 0)
                return 0;
            break;
        }
        case 0x2C: case 0x2D: case 0x2E: {
            // Count active PC effect slots and compare against the pair value.
            int cnt = 0;
            if (isPcEffectSlotActive(0))
                cnt++;
            if (isPcEffectSlotActive(1))
                cnt++;
            if (isPcEffectSlotActive(2))
                cnt++;
            switch (a[i]) {
            case 0x2C:
                if (cnt != b[i])
                    return 0;
                break;
            case 0x2D:
                if (cnt < b[i])
                    return 0;
                break;
            case 0x2E:
                if (cnt > b[i])
                    return 0;
                break;
            }
            break;
        }
        case 0x2F: case 0x30: case 0x31: case 0x32: case 0x33: case 0x34: case 0x35:
        case 0x36: case 0x37: case 0x38: case 0x39: case 0x3A: case 0x3B:
            // World-state id must equal key-46.
            if (k - 0x2E != getReloadParam0())
                return 0;
            break;
        case 0x3E: {
            // Character category must match.
            cf::CtrlObjectParamEntry* ch = CtrlObjectParam_GetCharEntry(mOwner->unk8C_3);
            if (b[i] != (int)ch->getCurrentRowKey())
                return 0;
            break;
        }
        case 0x3F: {
            // Equipment category (BDAT column byte) of the character's weapon.
            cf::CtrlObjectParamEntry* ch = CtrlObjectParam_GetCharEntry(mOwner->unk8C_3);
            u16 id = CItem_getNameIdFromFam(ch->field_02[4]);
            if (id) {
                BdatValue col;
                col.w = getBdatStringColumnValue((void*)::cf::CfBdat::spItmEquipListFileData,
                                                 (const char*)&lbl_eu_80501968[1], id);
                if (col.b - 3 != b[i])
                    return 0;
            }
            break;
        }
        case 0x40: case 0x41:
            // Battle-time window.
            switch (k) {
            case 0x40:
                if (cf::CBattleManager::getInstance()->unk194.gaugeValue < b[i] * 10)
                    return 0;
                break;
            case 0x41:
                if (cf::CBattleManager::getInstance()->unk194.gaugeValue > b[i] * 10)
                    return 0;
                break;
            }
            break;
        case 0x42:
            if (mOwner->unkB18 != 0 || mOwner->ring.testFlag(0x10))
                return 0;
            break;
        case 0x43:
            if (mOwner->unkB18 == 0)
                return 0;
            break;
        case 0x44:
            if (!mOwner->ring.testFlag(0x10))
                return 0;
            break;
        case 0x45: case 0x46: case 0x47: {
            // Enemy part row gate.
            if (!(mOwner->unk64 & 4))
                return 0;
            cf::CfObjectEne* obj = getEffOwner__(mOwner);
            cf::CPartsChangeWorkSlot* work = (cf::CPartsChangeWorkSlot*)CPartsChange_FindActorById(
                CPartsChange_GetActorTable(), obj->field_0x45c0);
            if (work == 0)
                return 0;
            s16 ev = work->mFieldA2;
            switch (a[i]) {
            case 0x45:
                if (ev != b[i])
                    return 0;
                break;
            case 0x46:
                if (ev < b[i])
                    return 0;
                break;
            case 0x47:
                if (ev > b[i])
                    return 0;
                break;
            }
            break;
        }
        case 0x4E: case 0x4F: {
            // Status 0x8D counter plus status table sum vs the pair value.
            int acc = 0;
            if (mOwner->CBattleState_isStatusActive(0x8D))
                acc = mOwner->CBattleState_findStatusEntry(0x8D)->unk10;
            if (mOwner->CActorParam_getStatusTable() != 0) {
                s32 val;
                if (IdTable_GetSum(mOwner->CActorParam_getStatusTable(), 0x57, &val))
                    acc += val;
            }
            switch (a[i]) {
            case 0x4E:
                if (acc < b[i])
                    return 0;
                break;
            case 0x4F:
                if (acc > b[i])
                    return 0;
                break;
            }
            break;
        }
        }
    }

    // Post-loop: optional target selection, then an extra filter.
    if (out->entry.b2 != cf::CAIActionEntry::AI_ACTION_TARGET_NONE) {
        u32 r = targetQuery(out);
        out->unk00 = r;
        if (r == 0)
            return 0;
    }
    if (e->b3 != cf::CAIActionEntry::AI_ACTION_FILTER_0 &&
        e->b4 != cf::CAIActionEntry::AI_ACTION_CANDIDATE_0) {
        if (dispatchAct(out) == 0)
            return 0;
    }

    // Final dispatch on the action class byte (result byte 0xD): an else-if
    // ladder on the u8, which MWCC lowers to an unsigned (cmplwi) compare tree.
    if ((cf::CAIActionEntry::AI_ACTION_TYPE_63 <= out->entry.b9 &&
         out->entry.b9 <= cf::CAIActionEntry::AI_ACTION_TYPE_72)) {
        return 1;
    } else if (out->entry.b9 == cf::CAIActionEntry::AI_ACTION_TYPE_1) {
        return 1;
    } else if (out->entry.b9 == cf::CAIActionEntry::AI_ACTION_TYPE_53) {
        cf::CfObjectActor* obj = MapFx_ResolveOwner(findObjectById((int)out->unk00));
        if (obj != 0 && !(obj->unk64 & 2))
            return 0;
        if (!(mOwner->unk64 & 2))
            return 0;
        if (cf::CBattleManager::getInstance()->unk194.gaugeValue < 100)
            return 0;
        return !aiTouchBitClear(0x335f);
    } else if (out->entry.b9 == cf::CAIActionEntry::AI_ACTION_TYPE_54 ||
               out->entry.b9 == cf::CAIActionEntry::AI_ACTION_TYPE_55) {
        cf::CfObjectActor* obj = MapFx_ResolveOwner(findObjectById((int)out->unk00));
        if (obj != 0 && !(obj->unk64 & 2))
            return 0;
        if (!(mOwner->unk64 & 2))
            return 0;
        if (aiProbeStatus(obj, 0x1A))
            return 0;
        return !aiTouchBitClear(0x335f);
    } else if (out->entry.b9 == cf::CAIActionEntry::AI_ACTION_TYPE_61 ||
               out->entry.b9 == cf::CAIActionEntry::AI_ACTION_TYPE_62) {
        if (mOwner->unk64 & 2)
            return 0;
        if (out->entry.b9 == cf::CAIActionEntry::AI_ACTION_TYPE_61 &&
            mOwner->CBattleState_isStatusActive(0x111))
            return 0;
        if (out->entry.b9 == cf::CAIActionEntry::AI_ACTION_TYPE_62 &&
            mOwner->CBattleState_isStatusActive(0x112))
            return 0;
        if (mOwner->CBattleState_isStatusActive(0x117))
            return 0;
        return 1;
    } else if (out->entry.b9 == cf::CAIActionEntry::AI_ACTION_TYPE_56 ||
               (cf::CAIActionEntry::AI_ACTION_TYPE_58 <= out->entry.b9 &&
                out->entry.b9 <= cf::CAIActionEntry::AI_ACTION_TYPE_60)) {
        if (!(mOwner->unk64 & 2))
            return 0;
        if (out->entry.b9 == cf::CAIActionEntry::AI_ACTION_TYPE_59) {
            cf::CfObjectActor* obj = MapFx_ResolveOwner(findObjectById((int)out->unk00));
            if (obj != 0 && aiProbeStatus(obj, 0x1A))
                return 0;
            if (aiTouchBitClear(0x335f))
                return 0;
        }
        return 1;
    } else if ((cf::CAIActionEntry::AI_ACTION_TYPE_39 <= out->entry.b9 &&
                out->entry.b9 <= cf::CAIActionEntry::AI_ACTION_TYPE_52) ||
               out->entry.b9 == cf::CAIActionEntry::AI_ACTION_TYPE_83) {
        if (!mOwner->CBattleState_isStatusActive(6))
            return 1;
    } else if ((cf::CAIActionEntry::AI_ACTION_TYPE_73 <= out->entry.b9 &&
                out->entry.b9 <= cf::CAIActionEntry::AI_ACTION_TYPE_80)) {
        return 1;
    } else if (out->entry.b9 == cf::CAIActionEntry::AI_ACTION_TYPE_81 ||
               out->entry.b9 == cf::CAIActionEntry::AI_ACTION_TYPE_82) {
        return 1;
    } else if (out->entry.b9 == cf::CAIActionEntry::AI_ACTION_TYPE_2 ||
               out->entry.b9 == cf::CAIActionEntry::AI_ACTION_TYPE_3 ||
               out->entry.b9 == cf::CAIActionEntry::AI_ACTION_TYPE_84 ||
               out->entry.b9 == cf::CAIActionEntry::AI_ACTION_TYPE_85) {
        if (mOwner->CBattleState_isStatusActive(0xCA))
            return 0;
        out->unk12 = -1;
        return 1;
    } else if ((cf::CAIActionEntry::AI_ACTION_TYPE_86 <= out->entry.b9 &&
                out->entry.b9 <= cf::CAIActionEntry::AI_ACTION_TYPE_88)) {
        // Attack-slot pick with parameter fetch.
        if (mOwner->CBattleState_isStatusActive(0xCA))
            return 0;
        int idx = out->entry.b9 - 0x56;
        if (((u16*)mOwner->CActorParam_getArtsSlotIds())[(s16)idx] != 0) {
            out->unk18 = getAtkParam(mOwner->CActorParam_getArtsSlotIds(), idx);
            out->unk12 = idx;
            return 1;
        }
    } else if (out->entry.b9 == cf::CAIActionEntry::AI_ACTION_TYPE_4) {
        // Vision exclusion sweep + arts-slot lottery with power gates.
        cf::CVisionSub* vision = cf::CBattleManager::getInstance()->CBattleMan_FetchVisionObj();
        if (vision != 0 && !(mOwner->unk64 & 2)
            && vision->field_00 != mOwner->getTargetId() && !(vision->field_824 & 0x20000))
            return 0;

        // Sweep the enumerator: no tagged member may be busy.
        if (!(mOwner->unk64 & 2)) {
            CfEnumListHolder h;
            h.get()->startEnumObjects(0x20, 0x800);
            for (u32 i = 0; i < h.get()->mObjList.mCount; i++) {
                cf::CfObjectActor* obj = MapFx_ResolveOwner(h.get()->getObjectAt(i));
                if (obj != 0) {
                    if (aiProbeStatus(obj, 0x1F) || obj->checkStateFlags(0x800))
                        return 0;
                }
            }
        }

        if (mOwner->CBattleState_isStatusActive(0xC))
            return 0;
        if (mOwner->CBattleState_isStatusActive(0xCB))
            return 0;

        // Collect usable arts slot indices.
        u32 buf[8];
        int count = 0;
        for (int j = 0; j < 8; j++) {
            if (mOwner->CActorParam_getArtsSet()->getArtsSlotAtCnt((s16)j)) {
                buf[count] = j;
                count++;
            }
        }
        if (count != 0) {
            // Weighted random pick over count*100 tickets.
            int idx = rand() % (count * 100) / 100;
            out->unk12 = buf[idx];
            if (out->unk18 == 0
                && mOwner->CActorParam_getArtsSet()->getArtsSlotAtCnt((s16)idx))
                out->unk18 = mOwner->CActorParam_getArtsSet()->getArtsParamByIdx(idx);

            cf::CAttackParam* param = out->unk18;
            if (param != 0) {
                if (mOwner->CBattleState_isStatusActive(0x117) && isBattleEventKind3(param->unk48))
                    return 0;
                if (!mOwner->CBattleState_isStatusActive(0x2F) && param->unk80 - out->unk14 > 0.0f)
                    return 0;
                if (!mOwner->CBattleState_isStatusActive(0x30)
                    && 0.0f > mOwner->CActorParam_getHitCharge())
                    return 0;
                if (!mOwner->CBattleState_isStatusActive(0x31)) {
                    s16 cost = param->unk34;
                    if (cost > mOwner->CActorParam_getArtsGauge())
                        return 0;
                }
                return 1;
            }
        }
    } else if ((cf::CAIActionEntry::AI_ACTION_TYPE_17 <= out->entry.b9 &&
                out->entry.b9 <= cf::CAIActionEntry::AI_ACTION_TYPE_32)) {
        // Scan the arts list for a category match, then the full gate chain.
        if (mOwner->CBattleState_isStatusActive(0xC))
            return 0;
        if (mOwner->CBattleState_isStatusActive(0xCB))
            return 0;
        out->unk12 = -1;
        int want = out->entry.b9 - 0x11;
        int sel;
        for (int j = 0; j < 0x10; j++) {
            if (getArtsSlotByFlatIdx(mOwner->CActorParam_getArtsSet(), (s16)j)) {
                if (want == mOwner->CActorParam_getArtsSet()->getArtsParamByIdx(j)->unk77) {
                    sel = out->unk12 = j;
                    break;
                }
            }
        }
        if (out->unk12 == -1)
            return 0;

        if (getArtsSlotByFlatIdx(mOwner->CActorParam_getArtsSet(), (s16)sel)) {
            cf::CArtsParam* param = mOwner->CActorParam_getArtsSet()->getArtsParamByIdx(sel);
            if (mOwner->CBattleState_isStatusActive(0x117) && isBattleEventKind3(param->unk48))
                return 0;
            if (ArtsGateClear(param, mOwner, 0x200) == 0)
                return 0;
            if (!mOwner->CBattleState_isStatusActive(0x2F)) {
                if (!((int)param->unk48 == 0xEB && mOwner->CBattleState_isStatusActive(0xEB))
                    && param->unk80 - out->unk14 > 0.0f)
                    return 0;
            }
            if (!mOwner->CBattleState_isStatusActive(0x30)
                && 0.0f > mOwner->CActorParam_getHitCharge())
                return 0;
            if (!mOwner->CBattleState_isStatusActive(0x31)) {
                s16 cost = param->unk34;
                if (cost > mOwner->CActorParam_getArtsGauge())
                    return 0;
            }

            // Vision exclusion, relaxed when either flag bit is set.
            cf::CVisionSub* vision = cf::CBattleManager::getInstance()->CBattleMan_FetchVisionObj();
            if (vision != 0 && !(mOwner->unk64 & 2)
                && !(param->unk78 & 0x8000)
                && vision->field_00 != mOwner->getTargetId() && !(vision->field_824 & 0x20000))
                return 0;
            return 1;
        }
    } else if (out->entry.b9 == cf::CAIActionEntry::AI_ACTION_TYPE_5) {
        // State probe + arts row 2 parameter fetch.
        if (!aiProbeStatus(mOwner, 6))
            return 0;
        if (mOwner->CBattleState_isStatusActive(0xCC))
            return 0;
        int idx = out->entry.b9 - 5;
        if (mOwner->CActorParam_getArtsSet()->getArtsSlotRC(2, idx)) {
            mOwner->CActorParam_getArtsSet()->getArtsParamRC2(2, idx);
            return 1;
        }
    }
    return 0;
}
// Ticket draw over n weighted entries (100 tickets each). The parameter is
// reassigned, so the inliner gives it its own local: retail computes the
// ticket count into a saved register before the rand() call.
static inline int aiLottery(int tickets) {
    tickets = rand() % tickets;
    return tickets / 100;
}

// Checks whether the queued action (class tag at byte 0xD) can run now,
// resolving its target and arts record on the way. Returns 1 when it can;
// otherwise returns 0 with the reason code in unk1C.
int cf::CAIAction::tagDispatch(cf::CAIActionSlot* in) {
    in->unk1C = 0;
    if (aiProbeStatus(mOwner, 0x1000)
        || (mOwner->checkStateFlags(4) && (cf::CfObject*)mOwner != CfGameManager::getPlayer(0))) {
        in->unk1C = 3;
        return 0;
    }

    switch (in->entry.b9) {
    case cf::CAIActionEntry::AI_ACTION_TYPE_63: case cf::CAIActionEntry::AI_ACTION_TYPE_64: case cf::CAIActionEntry::AI_ACTION_TYPE_65: case cf::CAIActionEntry::AI_ACTION_TYPE_66: case cf::CAIActionEntry::AI_ACTION_TYPE_67:
    case cf::CAIActionEntry::AI_ACTION_TYPE_68: case cf::CAIActionEntry::AI_ACTION_TYPE_69: case cf::CAIActionEntry::AI_ACTION_TYPE_70: case cf::CAIActionEntry::AI_ACTION_TYPE_71: case cf::CAIActionEntry::AI_ACTION_TYPE_72:
        return 1;

    case cf::CAIActionEntry::AI_ACTION_TYPE_1:
        in->entry.flags |= 0x400;
        in->unk00 = targetQuery(in);
        if (in->unk14 > 0.0f) {
            in->unk1C = 1;
            return 0;
        }
        return 1;

    case cf::CAIActionEntry::AI_ACTION_TYPE_81: case cf::CAIActionEntry::AI_ACTION_TYPE_82:
        return 1;

    case cf::CAIActionEntry::AI_ACTION_TYPE_53: {
        in->unk00 = targetQuery(in);
        cf::CfObjectActor* obj = MapFx_ResolveOwner(findObjectById(in->unk00));
        in->entry.flags &= ~2;
        if (obj == 0 || (obj != 0 && !(obj->unk64 & 2))) {
            in->unk1C = 6;
            return 0;
        }
        if (!aiProbeStatus(mOwner, 6) && !aiProbeStatus(mOwner, 0x12)
            && !aiProbeStatus(mOwner, 0x13) && !aiProbeStatus(mOwner, 0x14)) {
            in->unk1C = 0xD;
            in->entry.flags |= 2;
            return 0;
        }
        CfObjectImplPc* pc = dynamic_cast<CfObjectImplPc*>(mOwner->mSubObj38);
        int r = CfCmd_PickChain(&pc->mField368, pc->mActor, 1, obj);
        if (in->unk14 > -10.0f && r != 1) {
            in->unk1C = 4;
            in->entry.flags |= 2;
            if ((cf::CfObject*)mOwner == CfGameManager::getPlayer(0))
                in->entry.flags |= 4;
            return 0;
        }
        in->unk00 = obj->getTargetId();
        return 1;
    }
    case cf::CAIActionEntry::AI_ACTION_TYPE_54: {
        in->unk00 = targetQuery(in);
        cf::CfObjectActor* obj = MapFx_ResolveOwner(findObjectById(in->unk00));
        in->entry.flags &= ~2;
        if (obj == 0 || (obj != 0 && !(obj->unk64 & 2))) {
            in->unk1C = 6;
            return 0;
        }
        if (!aiProbeStatus(mOwner, 6) && !aiProbeStatus(mOwner, 0x12)
            && !aiProbeStatus(mOwner, 0x13) && !aiProbeStatus(mOwner, 0x14)) {
            in->unk1C = 0xD;
            in->entry.flags |= 2;
            return 0;
        }
        CfObjectImplPc* pc = dynamic_cast<CfObjectImplPc*>(mOwner->mSubObj38);
        int r = CfCmd_PickChain(&pc->mField368, pc->mActor, 2, obj);
        if (in->unk14 > -10.0f && r != 2) {
            in->unk1C = 4;
            in->entry.flags |= 2;
            if ((cf::CfObject*)mOwner == CfGameManager::getPlayer(0))
                in->entry.flags |= 4;
            return 0;
        }
        in->unk00 = obj->getTargetId();
        return 1;
    }
    case cf::CAIActionEntry::AI_ACTION_TYPE_55: {
        in->unk00 = targetQuery(in);
        cf::CfObjectActor* obj = MapFx_ResolveOwner(findObjectById(in->unk00));
        in->entry.flags &= ~2;
        if (obj == 0 || (obj != 0 && !(obj->unk64 & 2))) {
            in->unk1C = 6;
            return 0;
        }
        if (!aiProbeStatus(mOwner, 6) && !aiProbeStatus(mOwner, 0x12)
            && !aiProbeStatus(mOwner, 0x13) && !aiProbeStatus(mOwner, 0x14)) {
            in->unk1C = 0xD;
            in->entry.flags |= 2;
            return 0;
        }
        CfObjectImplPc* pc = dynamic_cast<CfObjectImplPc*>(mOwner->mSubObj38);
        int r = CfCmd_PickChain(&pc->mField368, pc->mActor, 3, obj);
        if (in->unk14 > -10.0f && r != 3) {
            in->unk1C = 4;
            in->entry.flags |= 2;
            if ((cf::CfObject*)mOwner == CfGameManager::getPlayer(0))
                in->entry.flags |= 4;
            return 0;
        }
        in->unk00 = obj->getTargetId();
        return 1;
    }
    case cf::CAIActionEntry::AI_ACTION_TYPE_59: {
        in->unk00 = targetQuery(in);
        cf::CfObjectActor* obj = MapFx_ResolveOwner(findObjectById(in->unk00));
        in->entry.flags &= ~2;
        if (obj == 0) {
            in->unk1C = 6;
            return 0;
        }
        CfObjectImplPc* pc = dynamic_cast<CfObjectImplPc*>(mOwner->mSubObj38);
        int r = CfCmd_PickChain(&pc->mField368, pc->mActor, 7, 0);
        if (in->unk14 > -10.0f && r != 7) {
            in->unk1C = 4;
            in->entry.flags |= 2;
            if ((cf::CfObject*)mOwner == CfGameManager::getPlayer(0))
                in->entry.flags |= 4;
            return 0;
        }
        in->unk00 = obj->getTargetId();
        return 1;
    }
    case cf::CAIActionEntry::AI_ACTION_TYPE_60: {
        in->unk00 = targetQuery(in);
        cf::CfObjectActor* obj = MapFx_ResolveOwner(findObjectById(in->unk00));
        in->entry.flags &= ~2;
        if (obj == 0) {
            in->unk1C = 6;
            return 0;
        }
        CfObjectImplPc* pc = dynamic_cast<CfObjectImplPc*>(mOwner->mSubObj38);
        int r = CfCmd_PickChain(&pc->mField368, pc->mActor, 8, 0);
        if (r != 8) {
            in->unk1C = 4;
            in->entry.flags |= 2;
            if ((cf::CfObject*)mOwner == CfGameManager::getPlayer(0))
                in->entry.flags |= 4;
            return 0;
        }
        in->unk00 = obj->getTargetId();
        return 1;
    }
    case cf::CAIActionEntry::AI_ACTION_TYPE_56: {
        in->unk00 = targetQuery(in);
        cf::CfObjectActor* obj = MapFx_ResolveOwner(findObjectById(in->unk00));
        in->entry.flags &= ~2;
        if (obj == 0) {
            in->unk1C = 6;
            return 0;
        }
        CfObjectImplPc* pc = dynamic_cast<CfObjectImplPc*>(mOwner->mSubObj38);
        int r = CfCmd_PickChain(&pc->mField368, pc->mActor, 4, 0);
        if (r != 4) {
            in->unk1C = 4;
            in->entry.flags |= 2;
            if ((cf::CfObject*)mOwner == CfGameManager::getPlayer(0))
                in->entry.flags |= 4;
            return 0;
        }
        in->unk00 = obj->getTargetId();
        return 1;
    }

    case cf::CAIActionEntry::AI_ACTION_TYPE_39: case cf::CAIActionEntry::AI_ACTION_TYPE_40: case cf::CAIActionEntry::AI_ACTION_TYPE_41: case cf::CAIActionEntry::AI_ACTION_TYPE_42: case cf::CAIActionEntry::AI_ACTION_TYPE_43: case cf::CAIActionEntry::AI_ACTION_TYPE_44: case cf::CAIActionEntry::AI_ACTION_TYPE_45:
    case cf::CAIActionEntry::AI_ACTION_TYPE_46: case cf::CAIActionEntry::AI_ACTION_TYPE_47: case cf::CAIActionEntry::AI_ACTION_TYPE_48: case cf::CAIActionEntry::AI_ACTION_TYPE_49: case cf::CAIActionEntry::AI_ACTION_TYPE_50: case cf::CAIActionEntry::AI_ACTION_TYPE_51: case cf::CAIActionEntry::AI_ACTION_TYPE_52:
    case cf::CAIActionEntry::AI_ACTION_TYPE_83: {
        in->unk00 = targetQuery(in);
        cf::CfObjectActor* obj = MapFx_ResolveOwner(findObjectById(in->unk00));
        in->entry.flags &= ~2;
        if (obj == 0) {
            in->unk1C = 6;
            return 0;
        }
        if (!aiProbeStatus(mOwner, 6)) {
            in->unk1C = 0xD;
            in->entry.flags |= 2;
            return 0;
        }
        return 1;
    }

    case cf::CAIActionEntry::AI_ACTION_TYPE_61: case cf::CAIActionEntry::AI_ACTION_TYPE_62: {
        in->unk00 = targetQuery(in);
        cf::CfObjectActor* obj = MapFx_ResolveOwner(findObjectById(in->unk00));
        if (obj == 0) {
            in->unk1C = 6;
            return 0;
        }
        if (mOwner->CBattleState_isStatusActive(0x117)) {
            in->unk1C = 0xA;
            return 0;
        }
        return 1;
    }

    case cf::CAIActionEntry::AI_ACTION_TYPE_2: case cf::CAIActionEntry::AI_ACTION_TYPE_3: case cf::CAIActionEntry::AI_ACTION_TYPE_84: case cf::CAIActionEntry::AI_ACTION_TYPE_85: {
        in->entry.flags |= 0x400;
        if (in->unk18 == 0) {
            int idx = in->unk12;
            if (idx == -1) {
                int buf[6];
                int* bp = buf;
                int n = 0;
                for (int i = 0; i < 6; i++) {
                    if (((u16*)mOwner->CActorParam_getArtsSlotIds())[(s16)i] != 0)
                        { *bp++ = i; n++; }
                }
                if (n != 0) {
                    in->unk12 = buf[aiLottery(n * 100)];
                    idx = in->unk12;
                }
            }
            if (((u16*)mOwner->CActorParam_getArtsSlotIds())[(s16)idx] != 0) {
                in->unk18 = getAtkParam(mOwner->CActorParam_getArtsSlotIds(), idx);
            } else {
                in->unk1C = 9;
                return 0;
            }
        }
        in->unk00 = targetQuery(in);
        cf::CfObjectActor* obj = MapFx_ResolveOwner(findObjectById(in->unk00));
        if (obj == 0 || obj->CActorParam_isBattleLocked() || obj->CfObjectActor_sharesMoveFlags(mOwner)) {
            in->unk1C = 6;
            return 0;
        }
        if (in->unk14 > 0.0f) {
            in->unk1C = 1;
            return 0;
        }
        if (mOwner->CBattleState_isStatusActive(0xCA)) {
            in->unk1C = 0xA;
            return 0;
        }
        if (mOwner->CBattleState_isStatusActive(7)) {
            int rate = mOwner->CActorParam_UnkVirtualFunc111();
            if (rand() % 100 < rate) {
                in->unk1C = 0xA;
                in->entry.flags &= ~2;
                return 0;
            }
        }
        if (in->entry.b9 == cf::CAIActionEntry::AI_ACTION_TYPE_84) {
            if (!aiProbeStatus(mOwner, 6) && !aiProbeStatus(mOwner, 9)
                && !aiProbeStatus(mOwner, 0x12)) {
                in->unk1C = 0xD;
                return 0;
            }
        } else if (in->entry.b9 == cf::CAIActionEntry::AI_ACTION_TYPE_85) {
            if (!aiProbeStatus(mOwner, 6) && !aiProbeStatus(mOwner, 9)) {
                in->unk1C = 0xD;
                return 0;
            }
        } else {
            if (!aiProbeStatus(mOwner, 6) && !aiProbeStatus(mOwner, 0x12)) {
                in->unk1C = 0xD;
                return 0;
            }
            if (mOwner->CBattleState_isStatusActive(0xEB)) {
                in->unk1C = 0xD;
                return 0;
            }
        }
        ml::CVec3 d = *obj->CfObject_getPosVector() - *mOwner->CfObject_getPosVector();
        // The SDK-vector view is read again for the angle, so it stays a
        // pointer of its own (retail addi r0 / mr r3,r0 into PSVECMag).
        const Vec* pd = d;
        PSVECMag(pd);
        f32 dir = 0.024543693f * nw4r::math::Atan2FIdx(pd->x, pd->z);
        f32 angle = dir - mOwner->CfObject_getMoveHeadAngle();
        while (ml::pi <= angle)
            angle -= ml::tau;
        while (angle < -ml::pi)
            angle += ml::tau;
        if (!ArtsGateClear(in->unk18, mOwner, 0x20)) {
            in->unk1C = 4;
            return 0;
        }
        return 1;
    }

    case cf::CAIActionEntry::AI_ACTION_TYPE_73: case cf::CAIActionEntry::AI_ACTION_TYPE_74: case cf::CAIActionEntry::AI_ACTION_TYPE_75: case cf::CAIActionEntry::AI_ACTION_TYPE_76:
    case cf::CAIActionEntry::AI_ACTION_TYPE_77: case cf::CAIActionEntry::AI_ACTION_TYPE_78: case cf::CAIActionEntry::AI_ACTION_TYPE_79: case cf::CAIActionEntry::AI_ACTION_TYPE_80: {
        in->unk12 = in->entry.b9 - 0x49;
        int id = in->unk12;
        if (!(in->entry.flags & 0x800)) {
            for (int i = 0; i < 0x10; i++) {
                if (getArtsSlotByFlatIdx(mOwner->CActorParam_getArtsSet(), (s16)i)
                    && mOwner->CActorParam_getArtsSet()->getArtsParamByIdx(i)->unk77 == id) {
                    in->unk12 = i;
                    break;
                }
            }
        }
        return 1;
    }

    case cf::CAIActionEntry::AI_ACTION_TYPE_86: case cf::CAIActionEntry::AI_ACTION_TYPE_87: case cf::CAIActionEntry::AI_ACTION_TYPE_88: {
        if (in->unk18 == 0) {
            int idx = in->entry.b9 - 0x56;
            if (((u16*)mOwner->CActorParam_getArtsSlotIds())[(s16)idx] != 0) {
                in->unk18 = getAtkParam(mOwner->CActorParam_getArtsSlotIds(), idx);
            } else {
                in->unk1C = 9;
                return 0;
            }
            in->unk12 = idx;
        }
        in->unk00 = targetQuery(in);
        cf::CfObjectActor* obj = MapFx_ResolveOwner(findObjectById(in->unk00));
        if (obj == 0 || obj->CActorParam_isBattleLocked() || obj->CfObjectActor_sharesMoveFlags(mOwner)) {
            in->unk1C = 6;
            return 0;
        }
        if (in->unk14 > 0.0f) {
            in->unk1C = 1;
            return 0;
        }
        if (mOwner->CBattleState_isStatusActive(0xCA)) {
            in->unk1C = 0xA;
            return 0;
        }
        if (mOwner->CBattleState_isStatusActive(7)) {
            int rate = mOwner->CActorParam_UnkVirtualFunc111();
            if (rand() % 100 < rate) {
                in->unk1C = 0xA;
                in->entry.flags &= ~2;
                return 0;
            }
        }
        ml::CVec3 d = *obj->CfObject_getPosVector() - *mOwner->CfObject_getPosVector();
        const Vec* pd = d;
        f32 dist = PSVECMag(pd);
        f32 dir = 0.024543693f * nw4r::math::Atan2FIdx(pd->x, pd->z);
        f32 angle = dir - mOwner->CfObject_getMoveHeadAngle();
        while (ml::pi <= angle)
            angle -= ml::tau;
        while (angle < -ml::pi)
            angle += ml::tau;
        if (!aiProbeStatus(mOwner, 6) && !aiProbeStatus(mOwner, 0x12)) {
            in->unk1C = 0xD;
            return 0;
        }
        f32 radius = obj->mColi.field_0x24[3];
        if (dist > radius + *mOwner->CActorParam_UnkVirtualFunc75()) {
            int far = 1;
            if ((obj->mFlags68 & 0x20000000)
                && ColiCheckMoveGate(&obj->mColi, mOwner->CfObject_getPosVector(),
                                     *mOwner->CActorParam_UnkVirtualFunc75()))
                far = 0;
            if (far) {
                in->unk1C = 4;
                return 0;
            }
        }
        if (-(*(f32*)mOwner->CActorParam_getMoveRate() / 2.0f) > angle
            || angle >= *(f32*)mOwner->CActorParam_getMoveRate() / 2.0f) {
            in->unk1C = 5;
            return 0;
        }
        return 1;
    }

    case cf::CAIActionEntry::AI_ACTION_TYPE_4: case cf::CAIActionEntry::AI_ACTION_TYPE_13: case cf::CAIActionEntry::AI_ACTION_TYPE_14:
    case cf::CAIActionEntry::AI_ACTION_TYPE_17: case cf::CAIActionEntry::AI_ACTION_TYPE_18: case cf::CAIActionEntry::AI_ACTION_TYPE_19: case cf::CAIActionEntry::AI_ACTION_TYPE_20: case cf::CAIActionEntry::AI_ACTION_TYPE_21: case cf::CAIActionEntry::AI_ACTION_TYPE_22: case cf::CAIActionEntry::AI_ACTION_TYPE_23: case cf::CAIActionEntry::AI_ACTION_TYPE_24:
    case cf::CAIActionEntry::AI_ACTION_TYPE_25: case cf::CAIActionEntry::AI_ACTION_TYPE_26: case cf::CAIActionEntry::AI_ACTION_TYPE_27: case cf::CAIActionEntry::AI_ACTION_TYPE_28: case cf::CAIActionEntry::AI_ACTION_TYPE_29: case cf::CAIActionEntry::AI_ACTION_TYPE_30: case cf::CAIActionEntry::AI_ACTION_TYPE_31: case cf::CAIActionEntry::AI_ACTION_TYPE_32:
    case cf::CAIActionEntry::AI_ACTION_TYPE_89: case cf::CAIActionEntry::AI_ACTION_TYPE_90: {
        in->entry.flags |= 0x400;
        if (in->unk18 == 0) {
            int idx;
            if (in->entry.b9 == cf::CAIActionEntry::AI_ACTION_TYPE_4) {
                idx = in->unk12;
                if (idx == -1) {
                    int buf[8];
                int* bp = buf;
                    int n = 0;
                    for (int i = 0; i < 8; i++) {
                        if (mOwner->CActorParam_getArtsSet()->getArtsSlotAtCnt((s16)i))
                            { *bp++ = i; n++; }
                    }
                    if (n != 0) {
                        int col = buf[aiLottery(n * 100)];
                        int row = mOwner->CActorParam_getArtsSet()->unk0;
                        idx = (s16)col + (s16)row * 8;
                        in->unk12 = idx;
                    }
                }
            } else if (in->entry.b9 == cf::CAIActionEntry::AI_ACTION_TYPE_89 ||
                       in->entry.b9 == cf::CAIActionEntry::AI_ACTION_TYPE_90) {
                idx = in->unk12;
                if (idx >= 0) {
                    int buf[8];
                int* bp = buf;
                    int n = 0;
                    for (int i = 0; i < 8; i++) {
                        if (!mOwner->CActorParam_getArtsSet()->getArtsSlotAtCnt((s16)i))
                            continue;
                        CArtsParam* p = getArtsParamAtCnt(mOwner->CActorParam_getArtsSet(), i);
                        if (getArtsParamAtCnt(mOwner->CActorParam_getArtsSet(), i)->unk77 == idx)
                            continue;
                        if (p->unk80 > 0.0f)
                            continue;
                        if (!mOwner->CBattleState_isStatusActive(0x31)) {
                            s16 cost = p->unk34;
                            if (cost > mOwner->CActorParam_getArtsGauge()) {
                                in->unk1C = 8;
                                continue;
                            }
                            if ((p->unk78 & 0x40) && mOwner->CActorParam_getArtsGauge() < 10.0f) {
                                in->unk1C = 8;
                                continue;
                            }
                        }
                        // CAttackParam's u16 kind fields compare as int (cmpwi), as in
                        // CBattleManager; the skip form keeps the two compares unfolded.
                        if (in->entry.b9 == cf::CAIActionEntry::AI_ACTION_TYPE_90 &&
                            (int)p->unk3C != cf::CAttackParam::ARTS_ATK_TYPE_1 &&
                            (int)p->unk3C != cf::CAttackParam::ARTS_ATK_TYPE_2)
                            continue;
                        *bp++ = i;
                        n++;
                    }
                    if (n != 0) {
                        int col = buf[aiLottery(n * 100)];
                        int row = mOwner->CActorParam_getArtsSet()->unk0;
                        idx = (s16)col + (s16)row * 8;
                        in->entry.b9 = cf::CAIActionEntry::AI_ACTION_TYPE_4;
                        in->unk12 = idx;
                    } else {
                        in->entry.b9 = idx + 0x11;
                        in->entry.flags &= ~0x800;
                    }
                }
            } else if (in->entry.b9 == cf::CAIActionEntry::AI_ACTION_TYPE_13 ||
                       in->entry.b9 == cf::CAIActionEntry::AI_ACTION_TYPE_14) {
                idx = in->unk12;
                if (idx == -1) {
                    int buf[8];
                int* bp = buf;
                    int n = 0;
                    for (int i = 0; i < 8; i++) {
                        if (!mOwner->CActorParam_getArtsSet()->getArtsSlotAtCnt((s16)i))
                            continue;
                        if (in->entry.b9 == cf::CAIActionEntry::AI_ACTION_TYPE_14 &&
                            !mOwner->CBattleState_isStatusActive(0x2F)
                            && getArtsParamAtCnt(mOwner->CActorParam_getArtsSet(), i)->unk80 > 0.0f)
                            continue;
                        if (!mOwner->CBattleState_isStatusActive(0x31)) {
                            s16 cost = getArtsParamAtCnt(mOwner->CActorParam_getArtsSet(), i)->unk34;
                            if (cost > mOwner->CActorParam_getArtsGauge())
                                continue;
                        }
                        if ((int)getArtsParamAtCnt(mOwner->CActorParam_getArtsSet(), i)->unk3C != cf::CAttackParam::ARTS_ATK_TYPE_1
                            && (int)getArtsParamAtCnt(mOwner->CActorParam_getArtsSet(), i)->unk3C != cf::CAttackParam::ARTS_ATK_TYPE_2)
                            continue;
                        *bp++ = i;
                        n++;
                    }
                    if (n != 0) {
                        int col = buf[aiLottery(n * 100)];
                        int row = mOwner->CActorParam_getArtsSet()->unk0;
                        idx = (s16)col + (s16)row * 8;
                        in->unk12 = idx;
                    }
                }
            } else {
                in->unk12 = in->entry.b9 - 0x11;
                idx = in->unk12;
                if (!(in->entry.flags & 0x800)) {
                    in->unk12 = -1;
                    for (int i = 0; i < 0x10; i++) {
                        if (getArtsSlotByFlatIdx(mOwner->CActorParam_getArtsSet(), (s16)i)
                            && mOwner->CActorParam_getArtsSet()->getArtsParamByIdx(i)->unk77 == idx) {
                            in->unk12 = i;
                            idx = in->unk12;
                            break;
                        }
                    }
                }
            }
            if (in->unk12 != -1 && getArtsSlotByFlatIdx(mOwner->CActorParam_getArtsSet(), (s16)idx)) {
                in->unk18 = mOwner->CActorParam_getArtsSet()->getArtsParamByIdx(idx);
            } else {
                in->unk1C = 9;
                return 0;
            }
        }

        u32 target = targetQuery(in);
        if (in->unk00 != 0 && in->unk00 != target) {
            in->unk00 = target;
            return 0;
        }
        in->unk00 = target;
        cf::CfObjectActor* obj = MapFx_ResolveOwner(findObjectById(in->unk00));
        if (obj == 0) {
            in->unk1C = 6;
            return 0;
        }
        CAttackParam* arts = in->unk18;
        if ((int)arts->unk5C != 4 && obj->CActorParam_isBattleLocked()) {
            in->unk1C = 6;
            return 0;
        }
        if (aiProbeStatus(mOwner, 0x18) || aiProbeStatus(mOwner, 0x805)
            || aiProbeStatus(mOwner, 0x13) || aiProbeStatus(mOwner, 0x12)
            || aiProbeStatus(mOwner, 0x800) || aiProbeStatus(mOwner, 0x1000)) {
            in->unk1C = 0xD;
            return 0;
        }
        if ((mOwner->unk64 & 4) != 0 && CBattleManager::getInstance()->mSuddenCommu.isStateActive()) {
            in->unk1C = 0xD;
            return 0;
        }
        if (mOwner->CBattleState_isStatusActive(0x117)
            && isBattleEventKind3(in->unk18->unk48))
            return 0;
        if (isBattleEventKind3(in->unk18->unk48)) {
            if (in->unk18->unk48 == mOwner->unk1528)
                return 1;
        } else if ((int)in->unk18->unk48 == 0xEB && mOwner->CBattleState_isStatusActive(0xEB)) {
            return 1;
        }
        if (mOwner->CBattleState_isStatusActive(0xCB)) {
            in->unk1C = 0xE;
            return 0;
        }
        if (in->unk14 > 0.0f) {
            in->unk1C = 1;
            return 0;
        }
        if (mOwner->CBattleState_isStatusActive(0xC)) {
            u32 f = in->unk18->unk78;
            if ((f & 0x40000000) && !(f & 0x80004000)) {
                in->unk1C = 0xA;
                return 0;
            }
        }
        if ((int)in->unk18->unk5C != 2) {
            if (!ArtsGateClear(in->unk18, mOwner, 0x20)) {
                in->unk1C = 4;
                return 0;
            }
            ml::CVec3 d = *obj->CfObject_getPosVector() - *mOwner->CfObject_getPosVector();
            f32 dist = PSVECMag(d);
            if (in->unk18->unk78 & 0x10000) {
                // Aim points: each actor's 0x64 position sample when it has
                // one, otherwise one unit above its position. Written out, not
                // an inline helper: retail reloads mOwner for its second call,
                // which an inline argument (held in a temp) cannot give.
                ml::CVec3 from;
                nw4r::math::MTX34* mf = mOwner->CfObject_getPosSample(0x64);
                from.set(mf ? ml::CVec3(mf->_03, mf->_13, mf->_23)
                            : *mOwner->CfObject_getPosVector() + ml::CVec3(0.0f, 1.0f, 0.0f));
                ml::CVec3 to;
                nw4r::math::MTX34* mt = obj->CfObject_getPosSample(0x64);
                to.set(mt ? ml::CVec3(mt->_03, mt->_13, mt->_23)
                          : *obj->CfObject_getPosVector() + ml::CVec3(0.0f, 1.0f, 0.0f));
                if (ScnRes_SegQueryForward_E348(&from, &to, 0x44A05, 0, 0)) {
                    ml::CVec3 hit;
                    ScnRes_CopyEntryHead(&hit, 0);
                    ml::CVec3 hitMid;
                    ScnRes_CopyEntryMid(&hitMid, 0);
                    ml::CVec3 h = hit - *mOwner->CfObject_getPosVector();
                    f32 len = PSVECMag(h);
                    f32 margin = 0.0f;
                    if (dist > len - margin) {
                        in->unk1C = 5;
                        return 0;
                    }
                }
                if (ColiQuerySegment(sEneColiProbe, to, from, 1, 0)) {
                    in->unk1C = 5;
                    return 0;
                }
            }
        }
        CAttackParam* p = in->unk18;
        if (!mOwner->CBattleState_isStatusActive(0x2F)
            && !((int)p->unk48 == 0xEB && mOwner->CBattleState_isStatusActive(0xEB))
            && !(in->entry.flags & 0x1000) && p->unk80 > 0.0f) {
            in->unk1C = 0xB;
            return 0;
        }
        if (!mOwner->CBattleState_isStatusActive(0x30) && 0.0f > mOwner->CActorParam_getHitCharge()) {
            in->unk1C = 7;
            return 0;
        }
        if (!mOwner->CBattleState_isStatusActive(0x31)) {
            s16 cost = p->unk34;
            if (cost > mOwner->CActorParam_getArtsGauge()) {
                in->unk1C = 8;
                return 0;
            }
            if ((in->unk18->unk78 & 0x40) && mOwner->CActorParam_getArtsGauge() < 10.0f) {
                in->unk1C = 8;
                return 0;
            }
        }
        if (in->entry.flags & 0x20) {
            if (mOwner->CBattleState_isStatusActive(0xF) || mOwner->CBattleState_isStatusActive(9)) {
                in->unk1C = 0xA;
                return 0;
            }
            f32 ratio = p->unk2C != 0.0f ? p->unk7C / p->unk2C : -1.0f;
            if (0.0f < ratio) {
                in->unk1C = 2;
                return 0;
            }
            in->entry.flags &= ~0x20;
        } else if (p->unk2C != 0.0f && !mOwner->CBattleState_isStatusActive(0x2E)) {
            in->entry.flags |= 0x20;
        }
        return 1;
    }

    case cf::CAIActionEntry::AI_ACTION_TYPE_5: case cf::CAIActionEntry::AI_ACTION_TYPE_6: case cf::CAIActionEntry::AI_ACTION_TYPE_7: case cf::CAIActionEntry::AI_ACTION_TYPE_8: case cf::CAIActionEntry::AI_ACTION_TYPE_9: case cf::CAIActionEntry::AI_ACTION_TYPE_10: case cf::CAIActionEntry::AI_ACTION_TYPE_11: case cf::CAIActionEntry::AI_ACTION_TYPE_12: {
        int col = in->entry.b9 - 5;
        if (!mOwner->CActorParam_getArtsSet()->getArtsSlotRC(2, col)) {
            in->unk1C = 9;
            return 0;
        }
        if (in->unk18 == 0) {
            in->unk12 = (s16)col + 0x10;
            in->unk18 = mOwner->CActorParam_getArtsSet()->getArtsParamRC2(2, col);
        }
        in->unk00 = targetQuery(in);
        cf::CfObjectActor* obj = MapFx_ResolveOwner(findObjectById(in->unk00));
        if (obj == 0) {
            in->unk1C = 6;
            return 0;
        }
        if ((int)in->unk18->unk5C != 4 && obj->CActorParam_isBattleLocked()) {
            in->unk1C = 6;
            return 0;
        }
        if (mOwner->CBattleState_isStatusActive(0xCC)) {
            in->unk1C = 0xF;
            return 0;
        }
        if (in->unk14 > 0.0f) {
            in->unk1C = 1;
            return 0;
        }
        if (!ArtsGateClear(in->unk18, mOwner, 0x20)) {
            in->unk1C = 4;
            return 0;
        }
        ml::CVec3 d = *obj->CfObject_getPosVector() - *mOwner->CfObject_getPosVector();
        PSVECMag(d);
        if (!mOwner->CBattleState_isStatusActive(0x31)) {
            s16 cost = in->unk18->unk34;
            if (cost > mOwner->CActorParam_getArtsGauge()) {
                in->unk1C = 8;
                return 0;
            }
        }
        return 1;
    }
    }
    return 0;
}

// Resolves the target object id for the queued action: sets flag 0x400 for
// most action classes, picks the candidate through queryHandle, then lets the
// selected arts record's target mode (unk5C 1/2/3) redirect it to the owner.
// A null result also sets reason code 6.
u32 cf::CAIAction::targetQuery(cf::CAIActionSlot* in) {
    u32 result;

    CfEnumListHolder holder;

    cf::CAttackParam* tgt = in->unk18;
    int cls; // action-class tag, compared as int
    if (tgt == 0 || (cls = tgt->unk3C) == cf::CAttackParam::ARTS_ATK_TYPE_3 ||
        cls == cf::CAttackParam::ARTS_ATK_TYPE_4) {
        // Action-class filter: bytes 0xCB..0xCD or the 0x3B sentinel also
        // request the 0x400 flag.
        u8 byteD = in->entry.b9;
        if ((u8)(byteD + 0xCB) <= 2 ||
            byteD == cf::CAIActionEntry::AI_ACTION_TYPE_59)
            in->entry.flags = in->entry.flags | 0x400;
    } else {
        in->entry.flags = in->entry.flags | 0x400;
    }

    if (in->entry.b2 == cf::CAIActionEntry::AI_ACTION_TARGET_PASSTHROUGH) {
        return in->unk00;
    }

    // CAIAction::queryHandle returns the primary handle; on success one of the three
    // sub-cases (1/2/3 by target unk5C) refines it.
    result = queryHandle(in);

    tgt = in->unk18;
    if (tgt != 0) {
        switch (tgt->unk5C) {
        case 1:
            if (result != 0) {
                cf::CfObjectActor* obj = MapFx_ResolveOwner(findObjectById((int)result));
                if (obj == 0) {
                    return 0;
                }
                // Cross-pair exclusion: owner bit 2 (0x2) blocks a candidate
                // with bit 4 (0x4) and vice versa; otherwise take the owner's
                // own object id (CObjectParam slot 0x4C on its CfObject base).
                cf::CfObject& self = *mOwner;
                u32 mf = self.unk64;
                if ((mf & 2) && (obj->unk64 & 4))
                    break;
                if ((mf & 4) && (obj->unk64 & 2))
                    break;
                result = self.CObjectParam_getSelfObjectId();
            }
            break;
        case 2: {
            u32 v = mOwner->getTargetId();
            if (result != v)
                result = v;
            break;
        }
        case 3:
            if (result != 0) {
                cf::CfObjectActor* obj = MapFx_ResolveOwner(findObjectById((int)result));
                if (obj == 0) {
                    return 0;
                }
                // Same-pair exclusion: matching bits suppress the fallback.
                u32 mf = mOwner->unk64;
                if ((mf & 2) && (obj->unk64 & 2))
                    break;
                if ((mf & 4) && (obj->unk64 & 4))
                    break;
                result = mOwner->getTargetId();
            }
            break;
        }
    }

    if (result == 0)
        in->unk1C = 6;
    return result;
}

static inline void aiListClear(cf::CfObjEnumList* list) {
    list->mObjList.mCount = 0;
    list->mObjInfoCount = 0;
}

// Builds the candidate list for an action's secondary target: entry.b4 picks
// the candidate set, entry.b3 filters it; returns the first surviving object
// id, or 0 (also 0 for sets 9/10 when the filter dropped anyone).
u32 cf::CAIAction::dispatchAct(const cf::CAIActionSlot* cmd) {
    s32 op = cmd->entry.b3;  // filter key
    s32 sel = cmd->entry.b4; // candidate-set key
    u32 result = 0;
    u32 countBefore;

    CfEnumListHolder holder;

    switch (sel) {
    case cf::CAIActionEntry::AI_ACTION_CANDIDATE_6: {
        if (mOwner->CBattleState_isStatusActive(0x11)) {
            holder.get()->appendObjectById(mOwner->CBattleState_findStatusEntry(0x11)->unk10);
        } else if (unkB18) {
            cf::CfObjectActor* v = MapFx_ResolveOwner(findObjectById((int)unkB18));
            if (v && v->CActorParam_isBattleLocked() == 0)
                holder.get()->appendObjectById((u32)unkB18);
            else
                unkB18 = 0;
        } else {
            cf::CfObjectActor* v = MapFx_ResolveOwner(findObjectById(mOwner->CObjectParam_getSelfObjectId()));
            if (v) {
                cf::CfObjectMove& move = *mOwner;
                if (move.unk64 & 0x2) {
                    if (!(v->unk64 & 0x2))
                        holder.get()->appendObjectById(move.CObjectParam_getSelfObjectId());
                } else if (!(v->unk64 & 0x4)) {
                    holder.get()->appendObjectById(move.CObjectParam_getSelfObjectId());
                }
            }
        }
        break;
    }

    case cf::CAIActionEntry::AI_ACTION_CANDIDATE_35:
        holder.get()->appendObjectById(cmd->unk00);
        break;

    case cf::CAIActionEntry::AI_ACTION_CANDIDATE_36: {
        cf::CfObjectActor* v = MapFx_ResolveOwner(findObjectById(cmd->unk00));
        if (v)
            holder.get()->appendObjectById(v->CObjectParam_getSelfObjectId());
        break;
    }

    case cf::CAIActionEntry::AI_ACTION_CANDIDATE_1:
    case cf::CAIActionEntry::AI_ACTION_CANDIDATE_10: {
        if (mOwner->CBattleState_isStatusActive(0x11)) {
            holder.get()->appendObjectById(mOwner->CBattleState_findStatusEntry(0x11)->unk10);
        } else if (unkB18) {
            cf::CfObjectActor* v = MapFx_ResolveOwner(findObjectById((int)unkB18));
            if (v && v->CActorParam_isBattleLocked() == 0)
                holder.get()->appendObjectById((u32)unkB18);
            else
                unkB18 = 0;
        } else {
            u32 filter = 0x80000000;
            if (mOwner->unk64 & 0x4)
                filter = 0x20;
            holder.get()->startEnumObjects(filter, 0x800);
            if (holder.get()->mObjList.mCount == 0)
                holder.get()->appendObjectById(mOwner->CObjectParam_getSelfObjectId());
        }
        break;
    }

    case cf::CAIActionEntry::AI_ACTION_CANDIDATE_2:
        holder.get()->appendObjectById(mOwner->getTargetId());
        break;

    case cf::CAIActionEntry::AI_ACTION_CANDIDATE_4:
        holder.get()->startEnumObjects(0x10, 0);
        break;

    case cf::CAIActionEntry::AI_ACTION_CANDIDATE_5: {
        cf::CfObjectActor* obj;
        {
            CfEnumListHolder h2;
            h2.get()->startEnumObjects(0x10, 0);
            if (h2.get()->mObjList.mCount != 0) {
                obj = static_cast<cf::CfObjectActor*>((cf::CfObjectMove*)h2.get()->getObjectAt(0));
                holder.get()->appendObjectById(obj->CObjectParam_getSelfObjectId());
            }
        }
        break;
    }

    case cf::CAIActionEntry::AI_ACTION_CANDIDATE_7:
    case cf::CAIActionEntry::AI_ACTION_CANDIDATE_9: {
        u32 filter = 0x20;
        if (mOwner->unk64 & 0x4)
            filter = 0x80000000;
        holder.get()->startEnumObjects(filter, 0);
        break;
    }

    case cf::CAIActionEntry::AI_ACTION_CANDIDATE_8: {
        u32 i;
        u32 filter = 0x20;
        if (mOwner->unk64 & 0x4)
            filter = 0x80000000;
        holder.get()->startEnumObjects(filter, 0);
        for (i = 0; i < holder.get()->mObjList.mCount; i++) {
            cf::CfObjEnumList::sObjInfo* slot = holder.get()->getEntryAt(i);
            cf::CfObjectActor* obj = slot ? MapFx_ResolveOwner(slot->object) : 0;
            if (obj && obj == mOwner) {
                slot->field_18 = slot->field_18 | 0x70;
                break;
            }
        }
        holder.get()->removeMarked();
        break;
    }

    case cf::CAIActionEntry::AI_ACTION_CANDIDATE_11: {
        u32 i;
        {
            CfEnumListHolder h2;
            {
                u32 filter = 0x20;
                if (mOwner->unk64 & 0x4)
                    filter = 0x80000000;
                h2.get()->startEnumObjects(filter, 0);
            }
            holder.get()->appendObjectById(mOwner->CObjectParam_getSelfObjectId());
            for (i = 0; i < h2.get()->mObjList.mCount; i++) {
                cf::CfObjectActor* base = static_cast<cf::CfObjectActor*>((cf::CfObjectMove*)h2.get()->getObjectAt(i));
                if (base != mOwner)
                    holder.get()->appendObjectById(base->CObjectParam_getSelfObjectId());
            }
        }
        break;
    }

    case cf::CAIActionEntry::AI_ACTION_CANDIDATE_12: {
        cf::CVisionSub* b = cf::CBattleManager::getInstance()->CBattleMan_FetchVisionObj();
        if (b != 0) {
            u32 val = b->field_00;
            if (val != 0)
                holder.get()->appendObjectById(val);
        }
        break;
    }

    case cf::CAIActionEntry::AI_ACTION_CANDIDATE_13: {
        cf::CVisionSub* b = cf::CBattleManager::getInstance()->CBattleMan_FetchVisionObj();
        if (b != 0) {
            u32 val = b->field_04;
            if (val != 0)
                holder.get()->appendObjectById(val);
        }
        break;
    }

    case cf::CAIActionEntry::AI_ACTION_CANDIDATE_14:
    case cf::CAIActionEntry::AI_ACTION_CANDIDATE_15:
    case cf::CAIActionEntry::AI_ACTION_CANDIDATE_16:
    case cf::CAIActionEntry::AI_ACTION_CANDIDATE_17:
    case cf::CAIActionEntry::AI_ACTION_CANDIDATE_18:
    case cf::CAIActionEntry::AI_ACTION_CANDIDATE_19:
    case cf::CAIActionEntry::AI_ACTION_CANDIDATE_20:
    case cf::CAIActionEntry::AI_ACTION_CANDIDATE_21: {
        getInstance();
        cf::CfObject* node = firstReslistB28();
        while (node != 0) {
            if (sel - 13 == node->unk8C_3) {
                holder.get()->appendObjectById(node->getTargetId());
                break;
            }
            getInstance();
            node = nextReslistB28(node);
        }
        break;
    }

    case cf::CAIActionEntry::AI_ACTION_CANDIDATE_34: {
        u32 filter = 0x80000000;
        if (mOwner->unk64 & 0x4)
            filter = 0x20;
        holder.get()->startEnumObjects(filter, 0x800);
        holder.get()->filterActorStatus(0x10000000, 0);
        break;
    }

    default:
        break;
    }

    // ---- .L_80153344 : common pre-dispatch check ------------------------
    if (holder.get()->mObjList.mCount == 0) {
        return 0;
    }
    countBefore = holder.get()->mObjList.mCount;

    // ---- second dispatch on op (byte 7), 0..178 -------------------------
    switch (op) {
    case cf::CAIActionEntry::AI_ACTION_FILTER_144:
    case cf::CAIActionEntry::AI_ACTION_FILTER_145:
    case cf::CAIActionEntry::AI_ACTION_FILTER_146:
    case cf::CAIActionEntry::AI_ACTION_FILTER_147:
    case cf::CAIActionEntry::AI_ACTION_FILTER_148:
    case cf::CAIActionEntry::AI_ACTION_FILTER_149:
    case cf::CAIActionEntry::AI_ACTION_FILTER_150:
    case cf::CAIActionEntry::AI_ACTION_FILTER_151: {
        u32 i;
        cf::CfObjEnumList* list = holder.get();
        if (list->mObjList.mCount != 0) {
            for (i = 0; i < holder.get()->mObjList.mCount; i++) {
                cf::CfObjEnumList::sObjInfo* slot = holder.get()->getEntryAt(i);
                cf::CfObjectActor* obj = slot ? MapFx_ResolveOwner(slot->object) : 0;
                if (!(obj && (obj->unk64 & 0x2) && (op - 143) == (s32)obj->unk8C_3))
                    slot->field_18 = slot->field_18 | 0x70;
            }
            holder.get()->removeMarked();
        }
        break;
    }

    case cf::CAIActionEntry::AI_ACTION_FILTER_152:
    case cf::CAIActionEntry::AI_ACTION_FILTER_153:
    case cf::CAIActionEntry::AI_ACTION_FILTER_154:
    case cf::CAIActionEntry::AI_ACTION_FILTER_155:
    case cf::CAIActionEntry::AI_ACTION_FILTER_156:
    case cf::CAIActionEntry::AI_ACTION_FILTER_157:
    case cf::CAIActionEntry::AI_ACTION_FILTER_158:
    case cf::CAIActionEntry::AI_ACTION_FILTER_159:
    case cf::CAIActionEntry::AI_ACTION_FILTER_160:
    case cf::CAIActionEntry::AI_ACTION_FILTER_161:
    case cf::CAIActionEntry::AI_ACTION_FILTER_162:
    case cf::CAIActionEntry::AI_ACTION_FILTER_163: {
        if (holder.get()->mObjList.mCount != 0) {
            cf::CfObjEnumList::sObjInfo* slot = holder.get()->getEntryAt(0);
            cf::CfObjectActor* obj = slot ? MapFx_ResolveOwner(slot->object) : 0;
            if (!(obj && (obj->unk64 & 0x4) &&
                  op - 151 == (s32)obj->CActorParam_getActorType()))
                aiListClear(holder.get());
        }
        break;
    }

    case cf::CAIActionEntry::AI_ACTION_FILTER_1:
        if (!mOwner->CBattleState_isStatusActive(0x11)) {
            aiListClear(holder.get());
            u32 id = (u32)mOwner->CActorParam_findMaxGaugeEntry();
            if (id == 0) {
                id = mOwner->CObjectParam_getSelfObjectId();
                cf::CfObjectActor* obj = MapFx_ResolveOwner(findObjectById(id));
                if ((obj != 0 && obj->CActorParam_isBattleLocked()) || obj == 0) {
                    if (mOwner->unk64 & 0x2)
                        id = ((cf::CObjectParam*)cf::CfGameManager::getPlayer(0))->CObjectParam_getSelfObjectId();
                }
            }
            holder.get()->appendObjectById(id);
        }
        break;

    case cf::CAIActionEntry::AI_ACTION_FILTER_2:
        if (!mOwner->CBattleState_isStatusActive(0x11)) {
            aiListClear(holder.get());
            u32 id = (u32)mOwner->CActorParam_findMinGaugeEntry();
            if (id == 0) {
                id = mOwner->CObjectParam_getSelfObjectId();
                cf::CfObjectActor* obj = MapFx_ResolveOwner(findObjectById(id));
                if ((obj != 0 && obj->CActorParam_isBattleLocked()) || obj == 0) {
                    if (mOwner->unk64 & 0x2)
                        id = ((cf::CObjectParam*)cf::CfGameManager::getPlayer(0))->CObjectParam_getSelfObjectId();
                }
            }
            holder.get()->appendObjectById(id);
        }
        break;

    case cf::CAIActionEntry::AI_ACTION_FILTER_19:
    case cf::CAIActionEntry::AI_ACTION_FILTER_20:
    case cf::CAIActionEntry::AI_ACTION_FILTER_21:
    case cf::CAIActionEntry::AI_ACTION_FILTER_22:
    case cf::CAIActionEntry::AI_ACTION_FILTER_23:
    case cf::CAIActionEntry::AI_ACTION_FILTER_24:
    case cf::CAIActionEntry::AI_ACTION_FILTER_25:
    case cf::CAIActionEntry::AI_ACTION_FILTER_26:
    case cf::CAIActionEntry::AI_ACTION_FILTER_27:
        holder.get()->filterValueAtLeast(0, (f32)(s32)(op - 18) / 10.0f);
        break;

    case cf::CAIActionEntry::AI_ACTION_FILTER_28:
    case cf::CAIActionEntry::AI_ACTION_FILTER_29:
    case cf::CAIActionEntry::AI_ACTION_FILTER_30:
    case cf::CAIActionEntry::AI_ACTION_FILTER_31:
    case cf::CAIActionEntry::AI_ACTION_FILTER_32:
    case cf::CAIActionEntry::AI_ACTION_FILTER_33:
    case cf::CAIActionEntry::AI_ACTION_FILTER_34:
    case cf::CAIActionEntry::AI_ACTION_FILTER_35:
    case cf::CAIActionEntry::AI_ACTION_FILTER_36:
        holder.get()->filterValueBelow(0, (f32)(s32)(op - 27) / 10.0f);
        holder.get()->filterActorStatus(0x1C, 2);
        break;

    case cf::CAIActionEntry::AI_ACTION_FILTER_37:
        holder.get()->filterValueAtLeast(0, 1.0f);
        break;

    case cf::CAIActionEntry::AI_ACTION_FILTER_38:
    case cf::CAIActionEntry::AI_ACTION_FILTER_39:
    case cf::CAIActionEntry::AI_ACTION_FILTER_40:
    case cf::CAIActionEntry::AI_ACTION_FILTER_41:
    case cf::CAIActionEntry::AI_ACTION_FILTER_42:
    case cf::CAIActionEntry::AI_ACTION_FILTER_43:
    case cf::CAIActionEntry::AI_ACTION_FILTER_44:
    case cf::CAIActionEntry::AI_ACTION_FILTER_45:
    case cf::CAIActionEntry::AI_ACTION_FILTER_46:
        holder.get()->filterValue2AtLeast(0, (f32)(s32)(op - 37) / 10.0f);
        break;

    case cf::CAIActionEntry::AI_ACTION_FILTER_47:
    case cf::CAIActionEntry::AI_ACTION_FILTER_48:
    case cf::CAIActionEntry::AI_ACTION_FILTER_49:
    case cf::CAIActionEntry::AI_ACTION_FILTER_50:
    case cf::CAIActionEntry::AI_ACTION_FILTER_51:
    case cf::CAIActionEntry::AI_ACTION_FILTER_52:
    case cf::CAIActionEntry::AI_ACTION_FILTER_53:
    case cf::CAIActionEntry::AI_ACTION_FILTER_54:
    case cf::CAIActionEntry::AI_ACTION_FILTER_55:
        holder.get()->filterValue2Below(0, (f32)(s32)(op - 46) / 10.0f);
        break;

    case cf::CAIActionEntry::AI_ACTION_FILTER_56:
        holder.get()->filterValue2AtLeast(0, 1.0f);
        break;

    case cf::CAIActionEntry::AI_ACTION_FILTER_57: {
        holder.get()->sortEntriesByDistance(mOwner->CfObject_getPosVector());
        break;
    }

    case cf::CAIActionEntry::AI_ACTION_FILTER_59:
        holder.get()->resortByActorValue();
        holder.get()->filterValueBelow(0, 0.2f);
        holder.get()->filterActorStatus(0x1C, 2);
        break;

    case cf::CAIActionEntry::AI_ACTION_FILTER_60:
        holder.get()->resortByActorValue();
        holder.get()->filterActorStatus(0x1C, 0);
        break;

    case cf::CAIActionEntry::AI_ACTION_FILTER_61: holder.get()->filterArtsGroup(1, 0); break;
    case cf::CAIActionEntry::AI_ACTION_FILTER_62: holder.get()->filterArtsGroup(2, 0); break;
    case cf::CAIActionEntry::AI_ACTION_FILTER_63: holder.get()->filterArtsGroup(3, 0); break;
    case cf::CAIActionEntry::AI_ACTION_FILTER_64: holder.get()->filterArtsGroup(4, 0); break;
    case cf::CAIActionEntry::AI_ACTION_FILTER_65: holder.get()->filterArtsGroup(5, 0); break;
    case cf::CAIActionEntry::AI_ACTION_FILTER_66: holder.get()->filterArtsGroup(6, 0); break;
    case cf::CAIActionEntry::AI_ACTION_FILTER_67: holder.get()->filterArtsGroup(7, 0); break;
    case cf::CAIActionEntry::AI_ACTION_FILTER_68: holder.get()->filterArtsGroup(8, 0); break;
    case cf::CAIActionEntry::AI_ACTION_FILTER_69: holder.get()->filterArtsGroup(9, 0); break;
    case cf::CAIActionEntry::AI_ACTION_FILTER_70: holder.get()->filterArtsGroup(10, 0); break;

    case cf::CAIActionEntry::AI_ACTION_FILTER_71:
        holder.get()->filterActorStatus(0x806, 0);
        break;

    case cf::CAIActionEntry::AI_ACTION_FILTER_72:
        holder.get()->filterBattleStatus(0xF, 0x9, 0);
        break;

    case cf::CAIActionEntry::AI_ACTION_FILTER_73:
        holder.get()->filterBattleStatus(0x10, 0);
        break;

    case cf::CAIActionEntry::AI_ACTION_FILTER_74:
    case cf::CAIActionEntry::AI_ACTION_FILTER_88:
        holder.get()->filterBattleStatus(0x132, 0);
        break;

    case cf::CAIActionEntry::AI_ACTION_FILTER_81:
        holder.get()->filterBattleStatus(0x131, 0);
        break;

    case cf::CAIActionEntry::AI_ACTION_FILTER_75:
    case cf::CAIActionEntry::AI_ACTION_FILTER_76:
    case cf::CAIActionEntry::AI_ACTION_FILTER_77:
    case cf::CAIActionEntry::AI_ACTION_FILTER_78:
    case cf::CAIActionEntry::AI_ACTION_FILTER_79:
    case cf::CAIActionEntry::AI_ACTION_FILTER_80:
        holder.get()->filterBattleStatus(op + 0xEE, 0);
        break;

    case cf::CAIActionEntry::AI_ACTION_FILTER_82:
    case cf::CAIActionEntry::AI_ACTION_FILTER_83:
    case cf::CAIActionEntry::AI_ACTION_FILTER_84:
    case cf::CAIActionEntry::AI_ACTION_FILTER_85:
    case cf::CAIActionEntry::AI_ACTION_FILTER_86:
    case cf::CAIActionEntry::AI_ACTION_FILTER_87:
        holder.get()->filterBattleStatus(op + 0xED, 0);
        break;

    case cf::CAIActionEntry::AI_ACTION_FILTER_89:
        holder.get()->filterBattleStatus(0xCE, 0);
        break;

    case cf::CAIActionEntry::AI_ACTION_FILTER_90:
        holder.get()->filterBattleStatus(0xCF, 0xD0, 0);
        break;

    case cf::CAIActionEntry::AI_ACTION_FILTER_91:
        holder.get()->filterBattleStatus(0xD1, 0);
        break;

    case cf::CAIActionEntry::AI_ACTION_FILTER_95:
        holder.get()->filterBattleStatus(0x34, 0);
        break;

    case cf::CAIActionEntry::AI_ACTION_FILTER_96:
        holder.get()->filterBattleStatus(0x36, 0);
        break;

    case cf::CAIActionEntry::AI_ACTION_FILTER_94:
        holder.get()->filterBattleStatus(0xF8, 0);
        break;

    case cf::CAIActionEntry::AI_ACTION_FILTER_97:
        holder.get()->filterBattleStatus(0x33, 0);
        break;

    case cf::CAIActionEntry::AI_ACTION_FILTER_98:
        holder.get()->filterBattleStatus(0xD7, 0);
        break;

    case cf::CAIActionEntry::AI_ACTION_FILTER_99:
        holder.get()->filterBattleStatus(0x58, 0);
        break;

    case cf::CAIActionEntry::AI_ACTION_FILTER_100:
        holder.get()->filterBattleStatus(0x52, 0);
        break;

    case cf::CAIActionEntry::AI_ACTION_FILTER_101:
        holder.get()->filterBattleStatus(0x59, 0);
        break;

    case cf::CAIActionEntry::AI_ACTION_FILTER_102:
        holder.get()->filterBattleStatus(0x53, 0);
        break;

    case cf::CAIActionEntry::AI_ACTION_FILTER_103:
        holder.get()->filterBattleStatus(0x5A, 0);
        break;

    case cf::CAIActionEntry::AI_ACTION_FILTER_104:
        holder.get()->filterBattleStatus(0x54, 0);
        break;

    case cf::CAIActionEntry::AI_ACTION_FILTER_105:
        holder.get()->filterBattleStatus(0x57, 0);
        break;

    case cf::CAIActionEntry::AI_ACTION_FILTER_106:
        holder.get()->filterBattleStatus(0x44, 0);
        break;

    case cf::CAIActionEntry::AI_ACTION_FILTER_107:
        holder.get()->filterBattleStatus(0x3C, 0);
        break;

    case cf::CAIActionEntry::AI_ACTION_FILTER_108:
        holder.get()->filterBattleStatus(0x45, 0);
        break;

    case cf::CAIActionEntry::AI_ACTION_FILTER_109:
        holder.get()->filterBattleStatus(0x3D, 0);
        break;

    case cf::CAIActionEntry::AI_ACTION_FILTER_110:
        holder.get()->filterBattleStatus(0x9, 0);
        break;

    case cf::CAIActionEntry::AI_ACTION_FILTER_111:
        holder.get()->filterBattleStatus(0xB, 0);
        break;

    case cf::CAIActionEntry::AI_ACTION_FILTER_112:
        holder.get()->filterBattleStatus(0xC, 0);
        break;

    case cf::CAIActionEntry::AI_ACTION_FILTER_116:
        holder.get()->filterBattleStatus(0x4, 0);
        break;

    case cf::CAIActionEntry::AI_ACTION_FILTER_117:
        holder.get()->filterBattleStatus(0x2, 0);
        break;

    case cf::CAIActionEntry::AI_ACTION_FILTER_118:
        holder.get()->filterBattleStatus(0x7, 0);
        break;

    case cf::CAIActionEntry::AI_ACTION_FILTER_119:
        holder.get()->filterBattleStatus(0x5, 0);
        break;

    case cf::CAIActionEntry::AI_ACTION_FILTER_120:
        holder.get()->filterBattleStatus(0x6, 0);
        break;

    case cf::CAIActionEntry::AI_ACTION_FILTER_121:
        holder.get()->filterBattleStatus(0x8, 0);
        break;

    case cf::CAIActionEntry::AI_ACTION_FILTER_123:
        holder.get()->filterBattleStatus(0x2A, 0);
        break;

    case cf::CAIActionEntry::AI_ACTION_FILTER_124:
        holder.get()->filterBattleStatus(0x2B, 0);
        break;

    case cf::CAIActionEntry::AI_ACTION_FILTER_125:
        holder.get()->filterBattleStatus(0x2C, 0);
        break;

    case cf::CAIActionEntry::AI_ACTION_FILTER_126:
        holder.get()->filterBattleStatus(0x2D, 0);
        break;

    case cf::CAIActionEntry::AI_ACTION_FILTER_127:
        holder.get()->filterBattleStatus(0x11, 0);
        break;

    case cf::CAIActionEntry::AI_ACTION_FILTER_128:
        holder.get()->filterBattleStatus(0x12, 0);
        break;

    case cf::CAIActionEntry::AI_ACTION_FILTER_129:
        holder.get()->filterBattleStatus(0x131, 2);
        break;

    case cf::CAIActionEntry::AI_ACTION_FILTER_130:
        holder.get()->filterBattleStatus(0x132, 2);
        break;

    case cf::CAIActionEntry::AI_ACTION_FILTER_131:
        holder.get()->filterBattleStatus(0x111, 0);
        break;

    case cf::CAIActionEntry::AI_ACTION_FILTER_132:
        holder.get()->filterBattleStatus(0x112, 0);
        break;

    case cf::CAIActionEntry::AI_ACTION_FILTER_133:
        holder.get()->filterBattleStatus(0x111, 2);
        break;

    case cf::CAIActionEntry::AI_ACTION_FILTER_134:
        holder.get()->filterBattleStatus(0x112, 2);
        break;

    case cf::CAIActionEntry::AI_ACTION_FILTER_176:
        holder.get()->filterBattleStatus(0x117, 2);
        break;

    case cf::CAIActionEntry::AI_ACTION_FILTER_177:
    case cf::CAIActionEntry::AI_ACTION_FILTER_178: {
        u32 i;
        for (i = 0; i < holder.get()->mObjList.mCount; i++) {
            cf::CfObjEnumList::sObjInfo* slot = holder.get()->getEntryAt(i);
            cf::CfObjectActor* obj = slot ? MapFx_ResolveOwner(slot->object) : 0;
            if (!obj) {
                slot->field_18 = slot->field_18 | 0x70;
            } else if (aiStatusActive(obj, 0x117)) {
                slot->field_18 = slot->field_18 | 0x70;
            } else if (aiStatusActive(obj, 0x6E)
                       || aiStatusActive(obj, 0x6F)
                       || aiStatusActive(obj, 0x70)
                       || aiStatusActive(obj, 0x71)) {
                if (op == cf::CAIActionEntry::AI_ACTION_FILTER_178) {
                    if (!(obj->unk3374 & 0x40000))
                        slot->field_18 = slot->field_18 | 0x70;
                } else if (obj->unk3374 & 0x40000) {
                    slot->field_18 = slot->field_18 | 0x70;
                }
            } else {
                slot->field_18 = slot->field_18 | 0x70;
            }
        }
        holder.get()->removeMarked();
        break;
    }

    case cf::CAIActionEntry::AI_ACTION_FILTER_135:
    case cf::CAIActionEntry::AI_ACTION_FILTER_136: {
        u32 i;
        for (i = 0; i < holder.get()->mObjList.mCount; i++) {
            cf::CfObjEnumList::sObjInfo* slot = holder.get()->getEntryAt(i);
            cf::CfObjectActor* obj = slot ? MapFx_ResolveOwner(slot->object) : 0;
            if (!obj) {
                slot->field_18 = slot->field_18 | 0x70;
            } else if (op == cf::CAIActionEntry::AI_ACTION_FILTER_135 && obj->unk1528 == 0) {
                slot->field_18 = slot->field_18 | 0x70;
            } else if (op == cf::CAIActionEntry::AI_ACTION_FILTER_136 && obj->unk1528 != 0) {
                slot->field_18 = slot->field_18 | 0x70;
            }
        }
        holder.get()->removeMarked();
        break;
    }

    case cf::CAIActionEntry::AI_ACTION_FILTER_137:
    case cf::CAIActionEntry::AI_ACTION_FILTER_138:
    case cf::CAIActionEntry::AI_ACTION_FILTER_173:
    case cf::CAIActionEntry::AI_ACTION_FILTER_174:
    case cf::CAIActionEntry::AI_ACTION_FILTER_175: {
        u32 i;
        for (i = 0; i < holder.get()->mObjList.mCount; i++) {
            cf::CfObjEnumList::sObjInfo* slot = holder.get()->getEntryAt(i);
            cf::CfObjectActor* obj = slot ? MapFx_ResolveOwner(slot->object) : 0;
            if (!obj || obj->CActorParam_isBattleLocked() != 0) {
                slot->field_18 = slot->field_18 | 0x70;
                continue;
            }
            switch (op) {
            case cf::CAIActionEntry::AI_ACTION_FILTER_174:
                if (obj->CActorParam_getStatusCount() <= 3)
                    slot->field_18 = slot->field_18 | 0x70;
                break;
            case cf::CAIActionEntry::AI_ACTION_FILTER_137:
                if (obj->CActorParam_getStatusCount() <= 2)
                    slot->field_18 = slot->field_18 | 0x70;
                break;
            case cf::CAIActionEntry::AI_ACTION_FILTER_173:
                if (obj->CActorParam_getStatusCount() != 2)
                    slot->field_18 = slot->field_18 | 0x70;
                break;
            case cf::CAIActionEntry::AI_ACTION_FILTER_138:
                if (obj->CActorParam_getStatusCount() >= 2)
                    slot->field_18 = slot->field_18 | 0x70;
                break;
            case cf::CAIActionEntry::AI_ACTION_FILTER_175:
                if (obj->CActorParam_getStatusCount() >= 1)
                    slot->field_18 = slot->field_18 | 0x70;
                break;
            }
        }
        holder.get()->removeMarked();
        break;
    }

    case cf::CAIActionEntry::AI_ACTION_FILTER_139:
        holder.get()->filterHasRival(mOwner->getTargetId(), 0);
        break;

    case cf::CAIActionEntry::AI_ACTION_FILTER_141:
        holder.get()->filterNotTargeting(mOwner->getTargetId(), 0);
        break;

    case cf::CAIActionEntry::AI_ACTION_FILTER_142:
        holder.get()->filterNotEngaged(mOwner->getTargetId(), 0);
        break;

    case cf::CAIActionEntry::AI_ACTION_FILTER_164:
    case cf::CAIActionEntry::AI_ACTION_FILTER_165:
    case cf::CAIActionEntry::AI_ACTION_FILTER_166:
    case cf::CAIActionEntry::AI_ACTION_FILTER_167:
    case cf::CAIActionEntry::AI_ACTION_FILTER_168:
    case cf::CAIActionEntry::AI_ACTION_FILTER_169:
    case cf::CAIActionEntry::AI_ACTION_FILTER_170:
    case cf::CAIActionEntry::AI_ACTION_FILTER_171: {
        if (findObjB28ById((s32)op - 163) != 0) {
            cf::CfObjectActor* actor = (cf::CfObjectActor*)findObjB28ById((s32)(op - 163));
            holder.get()->filterNotTargeting(actor->getTargetId(), 0);
        } else {
            aiListClear(holder.get());
        }
        break;
    }

    default:
        break;
    }

    // ---- .L_801541A4 : epilogue checks ---------------------------------
    if (sel >= cf::CAIActionEntry::AI_ACTION_CANDIDATE_9 &&
        sel <= cf::CAIActionEntry::AI_ACTION_CANDIDATE_10) {
        if (holder.get()->mObjList.mCount != countBefore) {
            return 0;
        }
    }
    if (holder.get()->mObjList.mCount != 0)
        result = holder.get()->findFirstCleanObjectId();
    return result;
}

// Same shape as dispatchAct for the primary target: entry.b2 picks the
// candidate set, entry.b1 filters it, and the two (condition, value) pairs in
// entry.b5..b8 apply distance/angle/level gates unless the vision owner is us.
u32 cf::CAIAction::queryHandle(cf::CAIActionSlot* q) {
    int b5  = q->entry.b1;   // 2nd switch key (0..178)
    int b6  = q->entry.b2;   // 1st switch key
    int b9  = q->entry.b5;
    int b10 = q->entry.b6;
    int b11 = q->entry.b7;
    int b12 = q->entry.b8;
    u32 result = 0;
    u32 savedCount = 0;

    CfEnumListHolder it;

    // ---- first switch: target class ---------------------------------------
    if (b6 == cf::CAIActionEntry::AI_ACTION_TARGET_ENEMY) {
        it.get()->appendObjectById(mOwner->getTargetId());
    } else if (b6 == cf::CAIActionEntry::AI_ACTION_TARGET_PARTY_A ||
               b6 == cf::CAIActionEntry::AI_ACTION_TARGET_PARTY_B) {
        u32 filter = 0x20;
        if (mOwner->unk64 & 0x4)
            filter = 0x80000000;
        it.get()->startEnumObjects(filter, 0);
    } else if (b6 == cf::CAIActionEntry::AI_ACTION_TARGET_ALLIES_EXCEPT_SELF) {
        // All allies except this actor.
        u32 filter = 0x20;
        if (mOwner->unk64 & 0x4)
            filter = 0x80000000;
        it.get()->startEnumObjects(filter, 0);
        for (u32 i = 0; i < it.get()->mObjList.mCount; i++) {
            cf::CfObjEnumList::sObjInfo* e = it.get()->getEntryAt(i);
            cf::CfObjectActor* obj = e ? MapFx_ResolveOwner(e->object) : 0;
            if (obj != 0 && obj == mOwner) {
                e->field_18 = e->field_18 | 0x70;
                break;
            }
        }
        it.get()->removeMarked();
    } else if (cf::CAIActionEntry::AI_ACTION_TARGET_NODE_TAG_FIRST <= b6 &&
               b6 <= cf::CAIActionEntry::AI_ACTION_TARGET_NODE_TAG_LAST) {
        // Scan the singleton node list (reslist at +0xB28) for tag b6-13.
        getInstance();
        cf::CfObject* node = firstReslistB28();
        while (node != 0) {
            if (b6 - 13 == node->unk8C_3) {
                it.get()->appendObjectById(node->getTargetId());
                break;
            }
            getInstance();
            node = nextReslistB28(node);
        }
    } else if (b6 == cf::CAIActionEntry::AI_ACTION_TARGET_VISION_B) {
        cf::CVisionSub* vision = cf::CBattleManager::getInstance()->CBattleMan_FetchVisionObj();
        if (vision != 0 && vision->field_04 != 0) {
            it.get()->appendObjectById(vision->field_04);
        }
    } else if (mOwner->CBattleState_isStatusActive(274)) {
        it.get()->appendObjectById(mOwner->CBattleState_findStatusEntry(274)->unk10);
    } else {
        switch (b6) {
        case cf::CAIActionEntry::AI_ACTION_TARGET_DEFAULT:
            if (mOwner->CBattleState_isStatusActive(17)) {
                it.get()->appendObjectById(mOwner->CBattleState_findStatusEntry(17)->unk10);
                break;
            }
            if (unkB18 != 0) {
                cf::CfObjectActor* obj = MapFx_ResolveOwner(findObjectById((int)unkB18));
                if (obj != 0 && !obj->CActorParam_isBattleLocked())
                    it.get()->appendObjectById(unkB18);
                else
                    unkB18 = 0;
                break;
            }
            {
                cf::CfObjectActor* obj = MapFx_ResolveOwner(findObjectById((int)mOwner->CObjectParam_getSelfObjectId()));
                if (obj != 0) {
                    if (!obj->CActorParam_isBattleLocked()) {
                        cf::CfObject& self = *mOwner;
                        if (self.unk64 & 0x2) {
                            if (!(obj->unk64 & 0x2))
                                it.get()->appendObjectById(self.CObjectParam_getSelfObjectId());
                        } else {
                            if (!(obj->unk64 & 0x4))
                                it.get()->appendObjectById(self.CObjectParam_getSelfObjectId());
                        }
                    } else {
                        u32 filter = 0x80000000;
                        if (mOwner->unk64 & 0x4)
                            filter = 0x20;
                        it.get()->startEnumObjects(filter, 0x800);
                    }
                } else {
                    u32 filter = 0x80000000;
                    if (mOwner->unk64 & 0x4)
                        filter = 0x20;
                    it.get()->startEnumObjects(filter, 0x800);
                }
            }
            break;

        case cf::CAIActionEntry::AI_ACTION_TARGET_OWN_SIDE:
        case cf::CAIActionEntry::AI_ACTION_TARGET_OWN_SIDE_FALLBACK:
            if (mOwner->CBattleState_isStatusActive(17)) {
                it.get()->appendObjectById(mOwner->CBattleState_findStatusEntry(17)->unk10);
                break;
            }
            if (unkB18 != 0) {
                cf::CfObjectActor* obj = MapFx_ResolveOwner(findObjectById((int)unkB18));
                if (obj != 0 && !obj->CActorParam_isBattleLocked())
                    it.get()->appendObjectById(unkB18);
                else
                    unkB18 = 0;
                break;
            }
            {
                u32 filter = 0x80000000;
                if (mOwner->unk64 & 0x4)
                    filter = 0x20;
                it.get()->startEnumObjects(filter, 0x800);
                if (it.get()->mObjList.mCount == 0)
                    it.get()->appendObjectById(mOwner->CObjectParam_getSelfObjectId());
            }
            break;

        case cf::CAIActionEntry::AI_ACTION_TARGET_ENUM16:
            it.get()->startEnumObjects(16, 0);
            break;

        case cf::CAIActionEntry::AI_ACTION_TARGET_ENUM16_FIRST: {
            // Target of the first object in category 16.
            CfEnumListHolder it2;
            it2.get()->startEnumObjects(16, 0);
            if (it2.get()->mObjList.mCount != 0) {
                cf::CfObjectActor* obj = static_cast<cf::CfObjectActor*>((cf::CfObject*)it2.get()->getObjectAt(0));
                it.get()->appendObjectById(obj->CObjectParam_getSelfObjectId());
            }
            break;
        }

        case cf::CAIActionEntry::AI_ACTION_TARGET_SIDE: {
            // This actor plus every other member of its side.
            CfEnumListHolder it3;
            u32 filter = 0x20;
            if (mOwner->unk64 & 0x4)
                filter = 0x80000000;
            it3.get()->startEnumObjects(filter, 0);
            it.get()->appendObjectById(mOwner->CObjectParam_getSelfObjectId());
            for (u32 i = 0; i < it3.get()->mObjList.mCount; i++) {
                cf::CfObjectActor* obj = static_cast<cf::CfObjectActor*>((cf::CfObject*)it3.get()->getObjectAt(i));
                if (obj != mOwner)
                    it.get()->appendObjectById(obj->CObjectParam_getSelfObjectId());
            }
            break;
        }

        case cf::CAIActionEntry::AI_ACTION_TARGET_VISION_A: {
            cf::CVisionSub* vision = cf::CBattleManager::getInstance()->CBattleMan_FetchVisionObj();
            if (vision != 0 && vision->field_00 != 0) {
                it.get()->appendObjectById(vision->field_00);
            }
            break;
        }

        case cf::CAIActionEntry::AI_ACTION_TARGET_FILTER_STATUS: {
            u32 filter = 0x80000000;
            if (mOwner->unk64 & 0x4)
                filter = 0x20;
            it.get()->startEnumObjects(filter, 0x800);
            it.get()->filterActorStatus(0x10000000, 0);
            break;
        }
        }
    }

    // ---- second switch setup (+0x66F0) ------------------------------------
    if (it.get()->mObjList.mCount == 0) {
        return 0;
    }
    savedCount = it.get()->mObjList.mCount;

        // ---- second switch (jumptable_eu_8052EEE0, 179 entries 0..178) ----
        switch (b5) {
        default:
            break;  // -> +0x7470 (no-op case; includes 0, 3..18, 58, 92, 93,
                    //    113..115, 122, 140, 143..162)

        case cf::CAIActionEntry::AI_ACTION_QUERY_1: {
            // +0x6744
            if (mOwner->CBattleState_isStatusActive(17)) break;
            if (unkB18 != 0) break;
            cf::CfObjEnumList* list = it.get();
            list->mObjList.mCount = 0;
            list->mObjInfoCount = 0;
            u32 id = (u32)mOwner->CActorParam_findMaxGaugeEntry();
            if (id == 0) {
                id = mOwner->CObjectParam_getSelfObjectId();
                cf::CfObjectActor* obj = MapFx_ResolveOwner(findObjectById(id));
                if ((obj != 0 && obj->CActorParam_isBattleLocked()) || obj == 0) {
                    if (mOwner->unk64 & 0x2) {
                        id = ((cf::CObjectParam*)cf::CfGameManager::getPlayer(0))->CObjectParam_getSelfObjectId();
                    }
                }
            }
            it.get()->appendObjectById(id);
            break;
        }

        case cf::CAIActionEntry::AI_ACTION_QUERY_2: {
            // +0x6828 (same as case 1 but vtable slot 0x2EC)
            if (mOwner->CBattleState_isStatusActive(17)) break;
            if (unkB18 != 0) break;
            cf::CfObjEnumList* list = it.get();
            list->mObjList.mCount = 0;
            list->mObjInfoCount = 0;
            u32 id = (u32)mOwner->CActorParam_findMinGaugeEntry();
            if (id == 0) {
                id = mOwner->CObjectParam_getSelfObjectId();
                cf::CfObjectActor* obj = MapFx_ResolveOwner(findObjectById(id));
                if ((obj != 0 && obj->CActorParam_isBattleLocked()) || obj == 0) {
                    if (mOwner->unk64 & 0x2) {
                        id = ((cf::CObjectParam*)cf::CfGameManager::getPlayer(0))->CObjectParam_getSelfObjectId();
                    }
                }
            }
            it.get()->appendObjectById(id);
            break;
        }

        case cf::CAIActionEntry::AI_ACTION_QUERY_19: case cf::CAIActionEntry::AI_ACTION_QUERY_20: case cf::CAIActionEntry::AI_ACTION_QUERY_21: case cf::CAIActionEntry::AI_ACTION_QUERY_22: case cf::CAIActionEntry::AI_ACTION_QUERY_23:
        case cf::CAIActionEntry::AI_ACTION_QUERY_24: case cf::CAIActionEntry::AI_ACTION_QUERY_25: case cf::CAIActionEntry::AI_ACTION_QUERY_26: case cf::CAIActionEntry::AI_ACTION_QUERY_27:
            // +0x690C
            it.get()->filterValueAtLeast(0, (f32)(b5 - 18) / 10.0f);
            break;

        case cf::CAIActionEntry::AI_ACTION_QUERY_28: case cf::CAIActionEntry::AI_ACTION_QUERY_29: case cf::CAIActionEntry::AI_ACTION_QUERY_30: case cf::CAIActionEntry::AI_ACTION_QUERY_31: case cf::CAIActionEntry::AI_ACTION_QUERY_32:
        case cf::CAIActionEntry::AI_ACTION_QUERY_33: case cf::CAIActionEntry::AI_ACTION_QUERY_34: case cf::CAIActionEntry::AI_ACTION_QUERY_35: case cf::CAIActionEntry::AI_ACTION_QUERY_36:
            // +0x6940
            it.get()->filterValueBelow(0, (f32)(b5 - 27) / 10.0f);
            it.get()->filterActorStatus(28, 2);
            break;

        case cf::CAIActionEntry::AI_ACTION_QUERY_37:
            // +0x6988
            it.get()->filterValueAtLeast(0, 1.0f);
            break;

        case cf::CAIActionEntry::AI_ACTION_QUERY_38: case cf::CAIActionEntry::AI_ACTION_QUERY_39: case cf::CAIActionEntry::AI_ACTION_QUERY_40: case cf::CAIActionEntry::AI_ACTION_QUERY_41: case cf::CAIActionEntry::AI_ACTION_QUERY_42: case cf::CAIActionEntry::AI_ACTION_QUERY_43:
        case cf::CAIActionEntry::AI_ACTION_QUERY_44: case cf::CAIActionEntry::AI_ACTION_QUERY_45: case cf::CAIActionEntry::AI_ACTION_QUERY_46:
            // +0x69A0
            it.get()->filterValue2AtLeast(0, (f32)(b5 - 37) / 10.0f);
            break;

        case cf::CAIActionEntry::AI_ACTION_QUERY_47: case cf::CAIActionEntry::AI_ACTION_QUERY_48: case cf::CAIActionEntry::AI_ACTION_QUERY_49: case cf::CAIActionEntry::AI_ACTION_QUERY_50: case cf::CAIActionEntry::AI_ACTION_QUERY_51: case cf::CAIActionEntry::AI_ACTION_QUERY_52:
        case cf::CAIActionEntry::AI_ACTION_QUERY_53: case cf::CAIActionEntry::AI_ACTION_QUERY_54: case cf::CAIActionEntry::AI_ACTION_QUERY_55:
            // +0x69D4
            it.get()->filterValue2Below(0, (f32)(b5 - 46) / 10.0f);
            break;

        case cf::CAIActionEntry::AI_ACTION_QUERY_56:
            // +0x6A08
            it.get()->filterValue2AtLeast(0, 1.0f);
            break;

        case cf::CAIActionEntry::AI_ACTION_QUERY_57: {
            // +0x6A20 : position-based action
            ml::CVec3* pos = mOwner->CfObject_getPosVector();
            it.get()->sortEntriesByDistance(pos);
            break;
        }

        case cf::CAIActionEntry::AI_ACTION_QUERY_59:
            // +0x6A4C
            it.get()->resortByActorValue();
            it.get()->filterValueBelow(0, 0.2f);
            it.get()->filterActorStatus(28, 2);
            break;

        case cf::CAIActionEntry::AI_ACTION_QUERY_60:
            // +0x6A84
            it.get()->resortByActorValue();
            it.get()->filterActorStatus(28, 0);
            break;

        case cf::CAIActionEntry::AI_ACTION_QUERY_61: it.get()->filterArtsGroup(1, 0); break;
        case cf::CAIActionEntry::AI_ACTION_QUERY_62: it.get()->filterArtsGroup(2, 0); break;
        case cf::CAIActionEntry::AI_ACTION_QUERY_63: it.get()->filterArtsGroup(3, 0); break;
        case cf::CAIActionEntry::AI_ACTION_QUERY_64: it.get()->filterArtsGroup(4, 0); break;
        case cf::CAIActionEntry::AI_ACTION_QUERY_65: it.get()->filterArtsGroup(5, 0); break;
        case cf::CAIActionEntry::AI_ACTION_QUERY_66: it.get()->filterArtsGroup(6, 0); break;
        case cf::CAIActionEntry::AI_ACTION_QUERY_67: it.get()->filterArtsGroup(7, 0); break;
        case cf::CAIActionEntry::AI_ACTION_QUERY_68: it.get()->filterArtsGroup(8, 0); break;
        case cf::CAIActionEntry::AI_ACTION_QUERY_69: it.get()->filterArtsGroup(9, 0); break;
        case cf::CAIActionEntry::AI_ACTION_QUERY_70: it.get()->filterArtsGroup(10, 0); break;

        case cf::CAIActionEntry::AI_ACTION_QUERY_71:
            // +0x6B98
            it.get()->filterActorStatus(2054, 0);
            break;

        case cf::CAIActionEntry::AI_ACTION_QUERY_72:
            // +0x6BB0
            it.get()->filterBattleStatus(15, 9, 0);
            break;

        case cf::CAIActionEntry::AI_ACTION_QUERY_73:  it.get()->filterBattleStatus(16, 0);  break;
        case cf::CAIActionEntry::AI_ACTION_QUERY_74: case cf::CAIActionEntry::AI_ACTION_QUERY_88: it.get()->filterBattleStatus(306, 0); break;
        case cf::CAIActionEntry::AI_ACTION_QUERY_81:  it.get()->filterBattleStatus(305, 0); break;
        case cf::CAIActionEntry::AI_ACTION_QUERY_75: case cf::CAIActionEntry::AI_ACTION_QUERY_76: case cf::CAIActionEntry::AI_ACTION_QUERY_77: case cf::CAIActionEntry::AI_ACTION_QUERY_78: case cf::CAIActionEntry::AI_ACTION_QUERY_79: case cf::CAIActionEntry::AI_ACTION_QUERY_80:
            // +0x6C14
            it.get()->filterBattleStatus(b5 + 238, 0);
            break;
        case cf::CAIActionEntry::AI_ACTION_QUERY_82: case cf::CAIActionEntry::AI_ACTION_QUERY_83: case cf::CAIActionEntry::AI_ACTION_QUERY_84: case cf::CAIActionEntry::AI_ACTION_QUERY_85: case cf::CAIActionEntry::AI_ACTION_QUERY_86: case cf::CAIActionEntry::AI_ACTION_QUERY_87:
            // +0x6C2C
            it.get()->filterBattleStatus(b5 + 237, 0);
            break;
        case cf::CAIActionEntry::AI_ACTION_QUERY_89:  it.get()->filterBattleStatus(206, 0); break;
        case cf::CAIActionEntry::AI_ACTION_QUERY_90:
            // +0x6C5C
            it.get()->filterBattleStatus(207, 208, 0);
            break;
        case cf::CAIActionEntry::AI_ACTION_QUERY_91:  it.get()->filterBattleStatus(209, 0); break;
        case cf::CAIActionEntry::AI_ACTION_QUERY_95:  it.get()->filterBattleStatus(52, 0);  break;
        case cf::CAIActionEntry::AI_ACTION_QUERY_96:  it.get()->filterBattleStatus(54, 0);  break;
        case cf::CAIActionEntry::AI_ACTION_QUERY_94:  it.get()->filterBattleStatus(248, 0); break;
        case cf::CAIActionEntry::AI_ACTION_QUERY_97:  it.get()->filterBattleStatus(51, 0);  break;
        case cf::CAIActionEntry::AI_ACTION_QUERY_98:  it.get()->filterBattleStatus(215, 0); break;
        case cf::CAIActionEntry::AI_ACTION_QUERY_99:  it.get()->filterBattleStatus(88, 0);  break;
        case cf::CAIActionEntry::AI_ACTION_QUERY_100: it.get()->filterBattleStatus(82, 0);  break;
        case cf::CAIActionEntry::AI_ACTION_QUERY_101: it.get()->filterBattleStatus(89, 0);  break;
        case cf::CAIActionEntry::AI_ACTION_QUERY_102: it.get()->filterBattleStatus(83, 0);  break;
        case cf::CAIActionEntry::AI_ACTION_QUERY_103: it.get()->filterBattleStatus(90, 0);  break;
        case cf::CAIActionEntry::AI_ACTION_QUERY_104: it.get()->filterBattleStatus(84, 0);  break;
        case cf::CAIActionEntry::AI_ACTION_QUERY_105: it.get()->filterBattleStatus(87, 0);  break;
        case cf::CAIActionEntry::AI_ACTION_QUERY_106: it.get()->filterBattleStatus(68, 0);  break;
        case cf::CAIActionEntry::AI_ACTION_QUERY_107: it.get()->filterBattleStatus(60, 0);  break;
        case cf::CAIActionEntry::AI_ACTION_QUERY_108: it.get()->filterBattleStatus(69, 0);  break;
        case cf::CAIActionEntry::AI_ACTION_QUERY_109: it.get()->filterBattleStatus(61, 0);  break;
        case cf::CAIActionEntry::AI_ACTION_QUERY_110: it.get()->filterBattleStatus(9, 0);   break;
        case cf::CAIActionEntry::AI_ACTION_QUERY_111: it.get()->filterBattleStatus(11, 0);  break;
        case cf::CAIActionEntry::AI_ACTION_QUERY_112: it.get()->filterBattleStatus(12, 0);  break;
        case cf::CAIActionEntry::AI_ACTION_QUERY_116: it.get()->filterBattleStatus(4, 0);   break;
        case cf::CAIActionEntry::AI_ACTION_QUERY_117: it.get()->filterBattleStatus(2, 0);   break;
        case cf::CAIActionEntry::AI_ACTION_QUERY_118: it.get()->filterBattleStatus(7, 0);   break;
        case cf::CAIActionEntry::AI_ACTION_QUERY_119: it.get()->filterBattleStatus(5, 0);   break;
        case cf::CAIActionEntry::AI_ACTION_QUERY_120: it.get()->filterBattleStatus(6, 0);   break;
        case cf::CAIActionEntry::AI_ACTION_QUERY_121: it.get()->filterBattleStatus(8, 0);   break;
        case cf::CAIActionEntry::AI_ACTION_QUERY_123: it.get()->filterBattleStatus(42, 0);  break;
        case cf::CAIActionEntry::AI_ACTION_QUERY_124: it.get()->filterBattleStatus(43, 0);  break;
        case cf::CAIActionEntry::AI_ACTION_QUERY_125: it.get()->filterBattleStatus(44, 0);  break;
        case cf::CAIActionEntry::AI_ACTION_QUERY_126: it.get()->filterBattleStatus(45, 0);  break;
        case cf::CAIActionEntry::AI_ACTION_QUERY_127: it.get()->filterBattleStatus(17, 0);  break;
        case cf::CAIActionEntry::AI_ACTION_QUERY_128: it.get()->filterBattleStatus(18, 0);  break;
        case cf::CAIActionEntry::AI_ACTION_QUERY_172: it.get()->filterBattleStatus(235, 0); break;
        case cf::CAIActionEntry::AI_ACTION_QUERY_129: it.get()->filterBattleStatus(305, 2); break;
        case cf::CAIActionEntry::AI_ACTION_QUERY_130: it.get()->filterBattleStatus(306, 2); break;
        case cf::CAIActionEntry::AI_ACTION_QUERY_131: it.get()->filterBattleStatus(273, 0); break;
        case cf::CAIActionEntry::AI_ACTION_QUERY_132: it.get()->filterBattleStatus(274, 0); break;
        case cf::CAIActionEntry::AI_ACTION_QUERY_133: it.get()->filterBattleStatus(273, 2); break;
        case cf::CAIActionEntry::AI_ACTION_QUERY_134: it.get()->filterBattleStatus(274, 2); break;
        case cf::CAIActionEntry::AI_ACTION_QUERY_176: it.get()->filterBattleStatus(279, 2); break;

        case cf::CAIActionEntry::AI_ACTION_QUERY_177: case cf::CAIActionEntry::AI_ACTION_QUERY_178:
            // Drop members under status 279, members without any of 110..113,
            // then filter on the 0x40000 flag (178) or flag/status 16 (177).
            for (u32 i = 0; i < it.get()->mObjList.mCount; i++) {
                cf::CfObjEnumList::sObjInfo* e = it.get()->getEntryAt(i);
                cf::CfObjectActor* obj = e ? MapFx_ResolveOwner(e->object) : 0;
                if (obj == 0) {
                    e->field_18 = e->field_18 | 0x70;
                } else if (aiStatusActive(obj, 279)) {
                    e->field_18 = e->field_18 | 0x70;
                } else if (aiStatusActive(obj, 110)
                           || aiStatusActive(obj, 111)
                           || aiStatusActive(obj, 112)
                           || aiStatusActive(obj, 113)) {
                    if (b5 == cf::CAIActionEntry::AI_ACTION_QUERY_178) {
                        if (!(obj->unk3374 & 0x40000))
                            e->field_18 = e->field_18 | 0x70;
                    } else if ((obj->unk3374 & 0x40000) || aiStatusActive(obj, 16)) {
                        e->field_18 = e->field_18 | 0x70;
                    }
                } else {
                    e->field_18 = e->field_18 | 0x70;
                }
            }
            it.get()->removeMarked();
            break;

        case cf::CAIActionEntry::AI_ACTION_QUERY_135: case cf::CAIActionEntry::AI_ACTION_QUERY_136:
            // Filter on the actor's +0x1530 word.
            for (u32 i = 0; i < it.get()->mObjList.mCount; i++) {
                cf::CfObjEnumList::sObjInfo* e = it.get()->getEntryAt(i);
                cf::CfObjectActor* obj = e ? MapFx_ResolveOwner(e->object) : 0;
                if (obj == 0) {
                    e->field_18 = e->field_18 | 0x70;
                } else if (b5 == cf::CAIActionEntry::AI_ACTION_QUERY_135 && obj->unk1528 == 0) {
                    e->field_18 = e->field_18 | 0x70;
                } else if (b5 == cf::CAIActionEntry::AI_ACTION_QUERY_136 && obj->unk1528 != 0) {
                    e->field_18 = e->field_18 | 0x70;
                }
            }
            it.get()->removeMarked();
            break;

        case cf::CAIActionEntry::AI_ACTION_QUERY_137: case cf::CAIActionEntry::AI_ACTION_QUERY_138: case cf::CAIActionEntry::AI_ACTION_QUERY_173: case cf::CAIActionEntry::AI_ACTION_QUERY_174: case cf::CAIActionEntry::AI_ACTION_QUERY_175:
            // Locked members only, filtered by their status count.
            for (u32 i = 0; i < it.get()->mObjList.mCount; i++) {
                cf::CfObjEnumList::sObjInfo* e = it.get()->getEntryAt(i);
                cf::CfObjectActor* obj = e ? MapFx_ResolveOwner(e->object) : 0;
                if (obj == 0 || obj->CActorParam_isBattleLocked()) {
                    e->field_18 = e->field_18 | 0x70;
                    continue;
                }
                switch (b5) {
                case cf::CAIActionEntry::AI_ACTION_QUERY_174:
                    if (obj->CActorParam_getStatusCount() <= 3)
                        e->field_18 = e->field_18 | 0x70;
                    break;
                case cf::CAIActionEntry::AI_ACTION_QUERY_137:
                    if (obj->CActorParam_getStatusCount() <= 2)
                        e->field_18 = e->field_18 | 0x70;
                    break;
                case cf::CAIActionEntry::AI_ACTION_QUERY_173:
                    if (obj->CActorParam_getStatusCount() != 2)
                        e->field_18 = e->field_18 | 0x70;
                    break;
                case cf::CAIActionEntry::AI_ACTION_QUERY_138:
                    if (obj->CActorParam_getStatusCount() >= 2)
                        e->field_18 = e->field_18 | 0x70;
                    break;
                case cf::CAIActionEntry::AI_ACTION_QUERY_175:
                    if (obj->CActorParam_getStatusCount() >= 1)
                        e->field_18 = e->field_18 | 0x70;
                    break;
                }
            }
            it.get()->removeMarked();
            break;

        case cf::CAIActionEntry::AI_ACTION_QUERY_139:
            // +0x73D4
            it.get()->filterHasRival(mOwner->getTargetId(), 0);
            break;

        case cf::CAIActionEntry::AI_ACTION_QUERY_141:
            // +0x73F0
            it.get()->filterNotTargeting(mOwner->getTargetId(), 0);
            break;

        case cf::CAIActionEntry::AI_ACTION_QUERY_142:
            // +0x740C
            it.get()->filterNotEngaged(mOwner->getTargetId(), 0);
            break;

        case cf::CAIActionEntry::AI_ACTION_QUERY_164: case cf::CAIActionEntry::AI_ACTION_QUERY_165: case cf::CAIActionEntry::AI_ACTION_QUERY_166: case cf::CAIActionEntry::AI_ACTION_QUERY_167:
        case cf::CAIActionEntry::AI_ACTION_QUERY_168: case cf::CAIActionEntry::AI_ACTION_QUERY_169: case cf::CAIActionEntry::AI_ACTION_QUERY_170: case cf::CAIActionEntry::AI_ACTION_QUERY_171:
            // Not targeting reserve-list member b5-163.
            if (findObjB28ById(b5 - 163) != 0) {
                it.get()->filterNotTargeting(((cf::CfObjectActor*)findObjB28ById(b5 - 163))->field_0x74, 0);
            } else {
                aiListClear(it.get());
            }
            break;
        }

    // ---- common tail (+0x7470) --------------------------------------------
    {
        cf::CVisionSub* vision = cf::CBattleManager::getInstance()->CBattleMan_FetchVisionObj();
        if (vision == 0 || vision->field_00 != mOwner->getTargetId()) {
            // Two (condition, threshold) pairs: {q9,q10} and {q11,q12}.
            int cond[2];
            int arg[2];
            cond[0] = b9;
            cond[1] = b11;
            arg[0] = b10;
            arg[1] = b12;
            for (int i = 0; i < 2; i++) {
                if (cond[i] == 0) continue;
                for (u32 j = 0; j < it.get()->mObjList.mCount; j++) {
                    cf::CfObjEnumList::sObjInfo* e = it.get()->getEntryAt(j);
                    cf::CfObjectActor* obj = e ? MapFx_ResolveOwner(e->object) : 0;
                    if (obj == 0) continue;
                    switch (cond[i]) {  // jumptable_eu_8052EDEC
                    case 17: case 18: case 19:
                        if (mOwner->getDistTo(obj) > (f32)arg[i]) {
                            e->field_18 |= 0x70;
                        } else {
                            int st = mOwner->getAngleState(obj);
                            if ((cond[i] == 17 && (u8)st != 1) || (cond[i] == 18 && (u8)st != 4) ||
                                (cond[i] == 19 && (u8)st != 2)) {
                                e->field_18 |= 0x70;
                            }
                        }
                        break;
                    case 21:
                        if (mOwner->getDistTo(obj) >= (f32)arg[i]) e->field_18 |= 0x70;
                        break;
                    case 20:
                        if (mOwner->getDistTo(obj) < (f32)arg[i]) e->field_18 |= 0x70;
                        break;
                    case 75:
                        {
                            f32 d = __fabs(mOwner->CfObject_getPosVector()->y - obj->CfObject_getPosVector()->y);
                            if (d >= (f32)arg[i]) e->field_18 |= 0x70;
                        }
                        break;
                    case 74:
                        {
                            f32 d = __fabs(mOwner->CfObject_getPosVector()->y - obj->CfObject_getPosVector()->y);
                            if (d < (f32)arg[i]) e->field_18 |= 0x70;
                        }
                        break;
                    case 22:
                        if ((u8)obj->getAngleState(mOwner) != 1) e->field_18 |= 0x70;
                        break;
                    case 23:
                        if ((u8)obj->getAngleState(mOwner) != 4) e->field_18 |= 0x70;
                        break;
                    case 24:
                        if ((u8)obj->getAngleState(mOwner) != 2) e->field_18 |= 0x70;
                        break;
                    case 25:
                        if (*(u16*)obj->CActorParam_getBattleHitFlags() & 1) e->field_18 |= 0x70;
                        break;
                    case 26:
                        if (*(u16*)obj->CActorParam_getBattleHitFlags() & 4) e->field_18 |= 0x70;
                        break;
                    case 27:
                        if (*(u16*)obj->CActorParam_getBattleHitFlags() & 2) e->field_18 |= 0x70;
                        break;
                    case 60:
                        if ((int)(obj->CActorParam_getActorLevel() - mOwner->CActorParam_getActorLevel()) < arg[i])
                            e->field_18 |= 0x70;
                        break;
                    case 61:
                        if ((int)(obj->CActorParam_getActorLevel() - mOwner->CActorParam_getActorLevel()) > arg[i])
                            e->field_18 |= 0x70;
                        break;
                    case 72:
                        if ((int)(mOwner->CActorParam_getActorLevel() - obj->CActorParam_getActorLevel()) < arg[i])
                            e->field_18 |= 0x70;
                        break;
                    case 73:
                        if ((int)(mOwner->CActorParam_getActorLevel() - obj->CActorParam_getActorLevel()) > arg[i])
                            e->field_18 |= 0x70;
                        break;
                    case 76:
                        if (!(obj->unk3374 & 0x40000)) e->field_18 |= 0x70;
                        break;
                    case 77:
                        if (obj->unk3374 & 0x40000) e->field_18 |= 0x70;
                        break;
                    }
                }
            }
            it.get()->removeMarked();
        }
    }

    // ---- finalization (+0x7A08) -------------------------------------------
    if (b6 == 9 || b6 == 10) {
        cf::CfObjEnumList* list = it.get();
        if (savedCount != list->mObjList.mCount) {
            return 0;
        }
    }
    {
        cf::CfObjEnumList* list = it.get();
        if (list->mObjList.mCount != 0) {
            result = it.get()->findFirstCleanObjectId();
        }
    }
    return result;
}



// Walks the AI config table (*gAIActionTable): finds the entry whose id
// matches (0x70/0x65 derived from the owner flags when sel == 0, else sel
// itself) and whose arts id matches (the owner's current arts id when
// sel == 0, else 0). The table's u16 fields are stored byte-swapped
// (little-endian export), so they go through aiSwap16 on load. On a hit the action ring is cleared,
// the art name is recorded (strlen -> mArtsNameLen, strcpy -> mArtsName), and the
// entry's 0xC-byte action sub-entries are installed via CAIAction::storeEntry.
// sel doubles as the lookup id throughout: retail keeps it in one
// callee-saved register, re-derived to 0x70/0x65/0x63 as the walk proceeds.
void cf::CAIAction::installArts(u32 sel, u32 want) {
    cf::CAIActionTable* table = gAIActionTable;
    u16 count = aiSwap16(table->count);
    const cf::CAIActionTableEntry* e = table->entries;
    const cf::CAIActionTableEntry* p;

    if (sel == 0) {
        // Faction default: owner bit 2 picks set 0x70, bit 4 picks set 0x65,
        // keyed by the owner's arts id.
        u32 flags = mOwner->unk64;
        if (flags & 0x2)
            sel = 0x70;
        else if (flags & 0x4)
            sel = 0x65;
        if (sel != 0) {
            int i = 0;
            CAIActionEntry* p = ring.entries;
            while (i < 0xA0) {
                std::memset(p, 0, sizeof(CAIActionEntry));
                p++;
                i++;
            }
            for (int k = 0; k < count; k++) {
                u16 arts = aiSwap16(e->artsId);
                if (e->id == sel && arts == mOwner->unk8C_3) {
                    char name[0x11];
                    std::memcpy(name, e->name, 0x10);
                    name[0x10] = 0;
                    mArtsNameLen = std::strlen(name);
                    std::strcpy(mArtsName, name);
                    int j;
                    const cf::CAIActionSubEntry* s = e->actions;
                    for (j = 0; j < e->actionCount; j++) {
                        storeEntry(j, s->b0, s->b2, s->b3, s->b5, s->b4, s->b6, s->b7, s->b8, s->b9,
                                   s->b10, s->b11, 0);
                        s++;
                    }
                    return;
                }
                e = (const cf::CAIActionTableEntry*)(e->actions + e->actionCount);
            }
        }
        // Fallback set 0x63 with no arts key.
        sel = 0x63;
        want = 0;
    }

    p = table->entries;
    for (int k = 0; k < count; k++) {
        u16 arts = aiSwap16(p->artsId);
        if (p->id == sel && arts == want) {
            char name[0x11];
            std::memcpy(name, p->name, 0x10);
            name[0x10] = 0;
            mArtsNameLen = std::strlen(name);
            std::strcpy(mArtsName, name);
            int j;
            const cf::CAIActionSubEntry* s = p->actions;
            for (j = 0; j < p->actionCount; j++) {
                storeEntry(j, s->b0, s->b2, s->b3, s->b5, s->b4, s->b6, s->b7, s->b8, s->b9,
                           s->b10, s->b11, 0);
                s++;
            }
            return;
        }
        p = (const cf::CAIActionTableEntry*)(p->actions + p->actionCount);
    }
}
