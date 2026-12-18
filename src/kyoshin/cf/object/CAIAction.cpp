#include "kyoshin/cf/CfBdat.hpp"
#include "kyoshin/cf/CtrlObjectParam.hpp"
#include <types.h>
#include "kyoshin/cf/CBattleManager.hpp"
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

// Retail float pools live in CMenuGetItem's sdata2; reference them as
// externs so this TU emits no local sdata2 (raw .data MATCH needs empty
// sdata2; the magic doubles dissolve via UNIT_RULES renames).

// Batch 2026-07-14e: aiaction-ctor owns CAIAction::CAIAction()
// Batch 2026-07-14f: aiaction-vfunc1 owns CAIAction_UnkVirtualFunc1 (Fv)

namespace cf {

CAIAction::CAIAction() {
    unkAFC = 1;
    ring.unk0 = 1;
    unkB00 = 0;
    unkB10 = 0;
    unkB14 = 0;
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
    unkB14 = owner;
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
    if ((ring.unk4 & 2) != 0)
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
    if (0x3F <= tag) {
        if (tag <= 0x48) {
        u32 v = tag - 0x3E;
        this->ring.unk0 = v;
        this->ring.unk4 = this->ring.unk4 | 1;
        this->unkAFC = v;
        this->ring.queue.clear();
        return;
    }}

    u16 flags = slot->entry.flags;
    if (flags & 2)
        slot->entry.flags = flags & 0xfffd;

    cf::CAIActionSlot* trailer = &this->trailer;
    *trailer = this->ring.queue[index];

    // If bit0 of ring.unk4 was pending and the entry's payload byte matches the
    // cached unkAFC value, drop the pending flag.
    if ((this->ring.unk4 & 1) && (int)this->unkAFC == trailer->entry.b0)
        this->ring.unk4 &= ~1;

    this->ring.queue.erase(index);


}
void cf::CAIAction::storeEntry(int index, int b0, int b1, int b2, int b3, int b4, int b5, int b6,
                               int b7, int b8, int b9, int b10, int flags) {
    entries[index].b0 = b0;
    entries[index].b1 = b1;
    entries[index].b2 = b2;
    entries[index].b3 = b3;
    entries[index].b4 = b4;
    entries[index].b5 = b5;
    entries[index].b6 = b6;
    entries[index].b7 = b7;
    entries[index].b8 = b8;
    entries[index].b9 = b9;
    entries[index].b10 = b10;
    entries[index].flags = flags;
    if (b5 == 11 || b7 == 11) entries[index].flags |= 1;
    if (b5 == 10 || b7 == 10) entries[index].flags |= 1;
    if (b5 == 7 || b7 == 7) entries[index].flags |= 2;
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
    const u8* ep = (const u8*)table->entries;
    char name[0x11];
    for (s32 i = 0; i < count; i++) {
        std::memcpy(name, ep + 4, 0x10);
        name[0x10] = 0;
        const u8* mid = ep + ep[0x14] * 0xC;
        ep = mid + 0x16;
    }
}
// memset the 160-element x 14-byte action table at +0x21C.
void cf::CAIAction::resetEntries() {
    u8* p = (u8*)entries;
    for (int i = 0; i < 160; i++) {
        memset(p, 0, sizeof(cf::CAIActionEntry));
        p = (u8*)p + sizeof(cf::CAIActionEntry);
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
    if (!aiProbeStatus(unkB14, 3) && !aiProbeStatus(unkB14, 0x1C) && !aiProbeStatus(unkB14, 0x805))
        unkB14->setAnimModeArgs(0x31, 0, -1, 1);
    cf::CfObjectActor* obj =
        MapFx_ResolveOwner(findObjectById(unkB14->CObjectParam_getSelfObjectId()));
    if (obj == unkB14 || unkB14->CfObjectActor_sharesMoveFlags(obj))
        unkB14->CObjectParam_signalActionEnd(0);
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
    if (ring.unk4 & 2)
        return 0;

    cf::CfObjectActor* actor = unkB14;
    cf::CAIActionSlot* cur = &actor->trailer;
    if (cur->entry.flags & 2) {
        *out = *cur;
        return 0;
    }

    if ((cur->entry.flags & 0x20) || aiProbeStatus(actor, 0x806)) {
        if (tagDispatch((CAIActionQuery*)cur)) {
            *out = *cur;
            return 1;
        }
        u32 id = cur->unk00;
        if (id != 0 && id != unkB14->CObjectParam_getSelfObjectId() &&
            id != unkB14->field_0x74 && (cur->entry.flags & 0x400)) {
            unkB14->mSubObj38->rebindHandler(id);
        }
        *out = *cur;
        if (cur->entry.b9 == 0 && unkB14->CActorParam_getBattleStats()->unk4 == 0) {
            rebootAction();
            clearRingBits0006();
        }
        if (cur->unk1C == 8) {
            rebootAction();
            clearRingBits0006();
        }
        return 0;
    }

    if (unkB14->checkStateFlags(0x200))
        return 0;
    if (unkB14->CBattleState_isStatusActive(0xF) || unkB14->CBattleState_isStatusActive(9))
        return 0;
    if (!CBattleManager::getInstance()->isChainActive() && aiProbeStatus(unkB14, 0x807))
        return 0;

    int pending = 0;
    CVisionSub* vision = CBattleManager::getInstance()->CBattleMan_FetchVisionObj();
    if (ring.queue.mSize != 0) {
        bool rebound = false;
        for (int i = 0; i < (int)ring.queue.mSize; i++) {
            cf::CAIActionSlot* s = &ring.queue[i];
            if ((s->entry.flags & 1) == 0)
                pending++;
            int hit = tagDispatch((CAIActionQuery*)s);
            if (s->unk14 <= 0.0f && hit) {
                u32 id = s->unk00;
                if (id != 0 && id != unkB14->CObjectParam_getSelfObjectId() &&
                    id != unkB14->field_0x74 && (s->entry.flags & 0x400)) {
                    s->entry.flags &= ~0x20;
                    if (!rebound)
                        unkB14->mSubObj38->rebindHandler(s->unk00);
                    rebound = true;
                    continue;
                }
                if (vision != 0 && vision->field_00 == unkB14->field_0x74) {
                    if (aiProbeStatus(unkB14, 0x806) || aiProbeStatus(unkB14, 0xA) ||
                        aiProbeStatus(unkB14, 0xB))
                        continue;
                }
                *out = *s;
                ringConsume(i);
                return 1;
            }

            u16 flags = s->entry.flags;
            if (!(flags & 2) || (flags & 4) || s->unk14 < -15.0f) {
                s32 kind = s->unk1C;
                if ((6 <= kind && kind <= 12) || ((flags & 4) && kind != 3)) {
                    ring.queue.erase(i);
                    i--;
                    continue;
                }
                if ((s->unk1C == 4 || s->unk1C == 13) && s->unk14 < -3.0f) {
                    ring.queue.erase(i);
                    ring.unk4 &= ~1;
                    i--;
                    continue;
                }
            }

            if (s->unk1C != 3) {
                u32 id = s->unk00;
                if (id != 0 && id != unkB14->CObjectParam_getSelfObjectId() &&
                    id != unkB14->field_0x74 && (s->entry.flags & 0x400) &&
                    !unkB14->checkStateFlags(4)) {
                    unkB14->mSubObj38->rebindHandler(s->unk00);
                }
            }
        }
        if (pending > 0)
            return 0;
    } else {
        cf::CfObjectActor* owner =
            MapFx_ResolveOwner(findObjectById(unkB14->CObjectParam_getSelfObjectId()));
        if (owner != 0 && owner->CfObjectActor_sharesMoveFlags(unkB14) &&
            !unkB14->checkStateFlags(4) && !aiProbeStatus(unkB14, 0x1F) &&
            !unkB14->checkStateFlags(0x800)) {
            unkB14->mSubObj38->rebindHandler(0);
        }
    }

    if (ring.unk4 & 4)
        return 0;
    if (unkB14->CBattleState_isStatusActive(0xF0))
        return 0;
    if (unkB14->CBattleState_isStatusActive(0xF1))
        return 0;
    if (!aiProbeStatus(unkB14, 6))
        return 0;

    if (unkB14->CBattleState_isStatusActive(0xB) && !aiProbeStatus(unkB14, 0x1C0)) {
        cf::CAIActionSlot slot;
        slot.entry.b9 = 0x30;
        slot.entry.b2 = 6;
        ringAppend(&slot);
        return 0;
    }

    cf::CAIActionEntry* e = entries;
    for (int i = 0; i < 160; i++, e++) {
        cf::CAIActionSlot slot;
        if (e->b0 == (int)ring.unk0 && judgeAction((const u8*)e, &slot)) {
            if (pending <= 0 || (slot.entry.flags & 1)) {
                u32 id = slot.unk00;
                if (slot.unk1C != 3 && id != 0 && id != unkB14->CObjectParam_getSelfObjectId() &&
                    (slot.entry.flags & 0x400)) {
                    unkB14->mSubObj38->rebindHandler(id);
                }
                ringAppend(&slot);
                if (!(e->flags & 1))
                    return 0;
            }
        }
    }
    return 0;
}



// CAIAction::judgeAction - evaluate one AI action entry for a party member and fill
// the 0x20-byte result slot. Returns 1 when the action is usable.
int cf::CAIAction::judgeAction(const u8* e, cf::CAIActionSlot* out) {
    using namespace cf;
    // Retail reloads unkB14 lazily in each branch (no prologue cache),
    // so the party pointer is expressed as an accessor, not a local.
#define party unkB14

    // Gate 1: weight bytes must be non-zero, then a rand()%100 roll vs weight.
    if (e[9] == 0 || e[10] == 0)
        return 0;
    if (rand() % 100 >= e[10])
        return 0;

    // Result power (out+0x14): virtual probe when either key is 14,
    // value/10 or raw value otherwise.
    if (e[5] == 0xE || e[7] == 0xE) {
        out->unk14 = ((cf::CActorParam*)party)->CActorParam_getArtsPower();
    } else if (e[5] == 0xB || e[5] == 0xD) {
        out->unk14 = (f32)(u32)e[6] / 10.0f;
    } else if (e[5] == 0xA || e[5] == 0xC) {
        out->unk14 = (f32)(u32)e[6];
    } else if (e[7] == 0xB || e[7] == 0xD) {
        out->unk14 = (f32)(u32)e[8] / 10.0f;
    } else if (e[7] == 0xA || e[7] == 0xC) {
        out->unk14 = (f32)(u32)e[8];
    }

    // Copy the entry into the result slot (bytes 4..15 + halfword at 0x10).
    out->entry.b0 = e[0]; out->entry.b1 = e[1]; out->entry.b2 = e[2]; out->entry.b3 = e[3];
    out->entry.b4 = e[4]; out->entry.b5 = e[5]; out->entry.b6 = e[6]; out->entry.b7 = e[7];
    out->entry.b8 = e[8]; out->entry.b9 = e[9]; out->entry.b10 = e[10];
    out->entry.flags = *(const u16*)(e + 0xC);

    // Two condition pairs: (kind, value) = (e5, e6) and (e7, e8).
    int a[2];
    int b[2];
    a[0] = e[5]; a[1] = e[7];
    b[0] = e[6]; b[1] = e[8];

    for (int i = 0; i < 2; i++) {
        int k = a[i];
        switch (k) {
        case 7:
            // State-tag probe must be accepted by the handler.
            if (!aiProbeStatus(unkB14, 0x8000000))
                return 0;
            break;
        case 9:
            if ((ring.unk4 & 1) == 0)
                return 0;
            break;
        case 1: case 2: case 3: {
            // Enumerated member count vs the pair value.
            CfEnumListHolder h;
            u32 sel = 0x20;
            if (unkB14->unk64 & 4)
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
            if (unkB14->unk64 & 4)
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
            if ((unkB14->ring.unk4 & 0x8) == 0)
                return 0;
            break;
        case 0x10:
            if ((unkB14->ring.unk4 & 0x8) != 0)
                return 0;
            break;
        case 0x1C: case 0x1D: case 0x1E: case 0x1F: case 0x20: case 0x21: case 0x22: case 0x23:
        case 0x24: case 0x25: case 0x26: case 0x27: case 0x28: case 0x29: case 0x2A: case 0x2B: {
            void* artsParam = lookupArtsParamById(((cf::CActorParam*)party)->CActorParam_getArtsSet(), k - 0x1C);
            if (canAIUseArts(artsParam, party, 0) == 0)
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
            cf::CtrlObjectParamEntry* ch = CtrlObjectParam_GetCharEntry(unkB14->unk8C_3);
            if (b[i] != (int)ch->getCurrentRowKey())
                return 0;
            break;
        }
        case 0x3F: {
            // Equipment category (BDAT column byte) of the character's weapon.
            cf::CtrlObjectParamEntry* ch = CtrlObjectParam_GetCharEntry(unkB14->unk8C_3);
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
                if (*(s32*)&((cf::CBattleManager*)cf::CBattleManager::getInstance())->unk194 < b[i] * 10)
                    return 0;
                break;
            case 0x41:
                if (*(s32*)&((cf::CBattleManager*)cf::CBattleManager::getInstance())->unk194 > b[i] * 10)
                    return 0;
                break;
            }
            break;
        case 0x42:
            if (unkB14->unkB18 != 0 || (unkB14->ring.unk4 & 0x10) != 0)
                return 0;
            break;
        case 0x43:
            if (unkB14->unkB18 == 0)
                return 0;
            break;
        case 0x44:
            if ((unkB14->ring.unk4 & 0x10) == 0)
                return 0;
            break;
        case 0x45: case 0x46: case 0x47: {
            // Enemy part row gate.
            if (!(unkB14->unk64 & 4))
                return 0;
            cf::CfObjectEne* obj = getEffOwner__(unkB14);
            void* elem = CPartsChange_FindActorById(CPartsChange_GetActorTable(), obj->field_0x45c0);
            if (elem == 0)
                return 0;
            s16 ev = ((CAIElemA4View*)elem)->fieldA2;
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
            if (((cf::CActorParam*)party)->CBattleState_isStatusActive(0x8D))
                acc = ((cf::CActorParam*)party)->CBattleState_findStatusEntry(0x8D)->unk10;
            if (((cf::CActorParam*)party)->CActorParam_getStatusTable() != 0) {
                s32 val;
                if (IdTable_GetSum(((cf::CActorParam*)party)->CActorParam_getStatusTable(), 0x57, &val))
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
    if (out->entry.b2 != 0) {
        u32 r = targetQuery((CAIActionQuery*)out);
        out->unk00 = r;
        if (r == 0)
            return 0;
    }
    if (e[3] != 0 && e[4] != 0) {
        if (dispatchAct(out) == 0)
            return 0;
    }

    // Final dispatch on the action class byte (result byte 0xD). Retail lowers
    // this compare tree with cmplwi, which Switch.c only emits for a selector
    // narrower than 4 bytes and unsigned; the front end always promotes the
    // selector to int, so every probed spelling gives cmpwi (open residual).
    switch (out->entry.b9) {
    case 0x3F: case 0x40: case 0x41: case 0x42: case 0x43:
    case 0x44: case 0x45: case 0x46: case 0x47: case 0x48:
        return 1;
    case 1:
        return 1;
    case 0x35: {
        cf::CfObjectActor* obj = MapFx_ResolveOwner(findObjectById((int)out->unk00));
        if (obj != 0 && !(obj->unk64 & 2))
            return 0;
        if (!(unkB14->unk64 & 2))
            return 0;
        if (*(s32*)&((cf::CBattleManager*)cf::CBattleManager::getInstance())->unk194 < 100)
            return 0;
        return !aiTouchBitClear(0x335f);
    }
    case 0x36: case 0x37: {
        cf::CfObjectActor* obj = MapFx_ResolveOwner(findObjectById((int)out->unk00));
        if (obj != 0 && !(obj->unk64 & 2))
            return 0;
        if (!(unkB14->unk64 & 2))
            return 0;
        if (aiProbeStatus(obj, 0x1A))
            return 0;
        return !aiTouchBitClear(0x335f);
    }
    case 0x3D: case 0x3E:
        if (unkB14->unk64 & 2)
            return 0;
        if (out->entry.b9 == 0x3D && ((cf::CActorParam*)party)->CBattleState_isStatusActive(0x111))
            return 0;
        if (out->entry.b9 == 0x3E && ((cf::CActorParam*)party)->CBattleState_isStatusActive(0x112))
            return 0;
        if (((cf::CActorParam*)party)->CBattleState_isStatusActive(0x117))
            return 0;
        return 1;
    case 0x38: case 0x3A: case 0x3B: case 0x3C:
        if (!(unkB14->unk64 & 2))
            return 0;
        if (out->entry.b9 == 0x3B) {
            cf::CfObjectActor* obj = MapFx_ResolveOwner(findObjectById((int)out->unk00));
            if (obj != 0 && aiProbeStatus(obj, 0x1A))
                return 0;
            if (aiTouchBitClear(0x335f))
                return 0;
        }
        return 1;
    case 0x27: case 0x28: case 0x29: case 0x2A: case 0x2B: case 0x2C: case 0x2D:
    case 0x2E: case 0x2F: case 0x30: case 0x31: case 0x32: case 0x33: case 0x34:
    case 0x53:
        if (!((cf::CActorParam*)party)->CBattleState_isStatusActive(6))
            return 1;
        break;
    case 0x49: case 0x4A: case 0x4B: case 0x4C: case 0x4D: case 0x4E: case 0x4F: case 0x50:
        return 1;
    case 0x51: case 0x52:
        return 1;
    case 2: case 3: case 0x54: case 0x55:
        if (((cf::CActorParam*)party)->CBattleState_isStatusActive(0xCA))
            return 0;
        out->unk12 = -1;
        return 1;
    case 0x56: case 0x57: case 0x58: {
        // Attack-slot pick with parameter fetch.
        if (((cf::CActorParam*)party)->CBattleState_isStatusActive(0xCA))
            return 0;
        int idx = out->entry.b9 - 0x56;
        if (((u16*)((cf::CActorParam*)party)->CActorParam_getArtsSlotIds())[(s16)idx] != 0) {
            out->unk18 = getAtkParam(((cf::CActorParam*)party)->CActorParam_getArtsSlotIds(), idx);
            out->unk12 = idx;
            return 1;
        }
        break;
    }
    case 4: {
        // Vision exclusion sweep + arts-slot lottery with power gates.
        cf::CVisionSub* vision = cf::CBattleManager::getInstance()->CBattleMan_FetchVisionObj();
        if (vision != 0 && !(unkB14->unk64 & 2)
            && vision->field_00 != unkB14->field_0x74 && !(vision->field_824 & 0x20000))
            return 0;

        // Sweep the enumerator: no tagged member may be busy.
        if (!(unkB14->unk64 & 2)) {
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

        if (((cf::CActorParam*)party)->CBattleState_isStatusActive(0xC))
            return 0;
        if (((cf::CActorParam*)party)->CBattleState_isStatusActive(0xCB))
            return 0;

        // Collect usable arts slot indices.
        u32 buf[8];
        int count = 0;
        for (int j = 0; j < 8; j++) {
            if (((cf::CActorParam*)party)->CActorParam_getArtsSet()->getArtsSlotAtCnt((s16)j)) {
                buf[count] = j;
                count++;
            }
        }
        if (count != 0) {
            // Weighted random pick over count*100 tickets.
            int idx = rand() % (count * 100) / 100;
            out->unk12 = buf[idx];
            if (out->unk18 == 0
                && ((cf::CActorParam*)party)->CActorParam_getArtsSet()->getArtsSlotAtCnt((s16)idx))
                out->unk18 = ((cf::CActorParam*)party)->CActorParam_getArtsSet()->getArtsParamByIdx(idx);

            cf::CArtsParam* param = (cf::CArtsParam*)out->unk18;
            if (param != 0) {
                if (((cf::CActorParam*)party)->CBattleState_isStatusActive(0x117) && isBattleEventKind3(param->unk48))
                    return 0;
                if (!((cf::CActorParam*)party)->CBattleState_isStatusActive(0x2F) && param->unk80 - out->unk14 > 0.0f)
                    return 0;
                if (!((cf::CActorParam*)party)->CBattleState_isStatusActive(0x30)
                    && 0.0f > ((cf::CActorParam*)party)->CActorParam_getHitCharge())
                    return 0;
                if (!((cf::CActorParam*)party)->CBattleState_isStatusActive(0x31)) {
                    s16 cost = param->unk34;
                    if (cost > ((cf::CActorParam*)party)->CActorParam_getArtsGauge())
                        return 0;
                }
                return 1;
            }
        }
        break;
    }
    case 0x11: case 0x12: case 0x13: case 0x14: case 0x15: case 0x16: case 0x17: case 0x18:
    case 0x19: case 0x1A: case 0x1B: case 0x1C: case 0x1D: case 0x1E: case 0x1F: case 0x20: {
        // Scan the arts list for a category match, then the full gate chain.
        if (((cf::CActorParam*)party)->CBattleState_isStatusActive(0xC))
            return 0;
        if (((cf::CActorParam*)party)->CBattleState_isStatusActive(0xCB))
            return 0;
        out->unk12 = -1;
        int want = out->entry.b9 - 0x11;
        int sel;
        for (int j = 0; j < 0x10; j++) {
            if (getArtsSlotByFlatIdx(((cf::CActorParam*)party)->CActorParam_getArtsSet(), (s16)j)) {
                if (want == ((cf::CActorParam*)party)->CActorParam_getArtsSet()->getArtsParamByIdx(j)->unk77) {
                    sel = out->unk12 = j;
                    break;
                }
            }
        }
        if (out->unk12 == -1)
            return 0;

        if (getArtsSlotByFlatIdx(((cf::CActorParam*)party)->CActorParam_getArtsSet(), (s16)sel)) {
            cf::CArtsParam* param = ((cf::CActorParam*)party)->CActorParam_getArtsSet()->getArtsParamByIdx(sel);
            if (((cf::CActorParam*)party)->CBattleState_isStatusActive(0x117) && isBattleEventKind3(param->unk48))
                return 0;
            if (ArtsGateClear(param, party, 0x200) == 0)
                return 0;
            if (!((cf::CActorParam*)party)->CBattleState_isStatusActive(0x2F)) {
                if (!(param->unk48 == 0xEB && ((cf::CActorParam*)party)->CBattleState_isStatusActive(0xEB))
                    && param->unk80 - out->unk14 > 0.0f)
                    return 0;
            }
            if (!((cf::CActorParam*)party)->CBattleState_isStatusActive(0x30)
                && 0.0f > ((cf::CActorParam*)party)->CActorParam_getHitCharge())
                return 0;
            if (!((cf::CActorParam*)party)->CBattleState_isStatusActive(0x31)) {
                s16 cost = param->unk34;
                if (cost > ((cf::CActorParam*)party)->CActorParam_getArtsGauge())
                    return 0;
            }

            // Vision exclusion, relaxed when either flag bit is set.
            cf::CVisionSub* vision = cf::CBattleManager::getInstance()->CBattleMan_FetchVisionObj();
            if (vision != 0 && !(unkB14->unk64 & 2)
                && !(param->unk78 & 0x8000)
                && vision->field_00 != unkB14->field_0x74 && !(vision->field_824 & 0x20000))
                return 0;
            return 1;
        }
        break;
    }
    case 5: {
        // State probe + arts row 2 parameter fetch.
        if (!aiProbeStatus(unkB14, 6))
            return 0;
        if (((cf::CActorParam*)party)->CBattleState_isStatusActive(0xCC))
            return 0;
        int idx = out->entry.b9 - 5;
        if (((cf::CActorParam*)party)->CActorParam_getArtsSet()->getArtsSlotRC(2, idx)) {
            ((cf::CActorParam*)party)->CActorParam_getArtsSet()->getArtsParamRC2(2, idx);
            return 1;
        }
        break;
    }
    }
    return 0;
#undef party
}
// Ticket draw over n weighted entries (100 tickets each).
static inline int aiLottery(int tickets) {
    return rand() % tickets / 100;
}

// Aim point of an object: its 0x64 position sample when it has one,
// otherwise one unit above its position.
static inline void aiAimPoint(ml::CVec3& out, cf::CfObjectActor* obj) {
    nw4r::math::MTX34* m = obj->CfObject_getPosSample(0x64);
    out.set(m ? ml::CVec3(m->_03, m->_13, m->_23) : ml::CVec3(*obj->CfObject_getPosVector() + ml::CVec3(0.0f, 1.0f, 0.0f)));
}

// Checks whether the queued action (class tag at byte 0xD) can run now,
// resolving its target and arts record on the way. Returns 1 when it can;
// otherwise returns 0 with the reason code in unk1C.
int cf::CAIAction::tagDispatch(CAIActionQuery* in) {
    in->unk1C = 0;
    if (aiProbeStatus(unkB14, 0x1000)
        || (unkB14->checkStateFlags(4) && (cf::CfObject*)unkB14 != CfGameManager::getPlayer(0))) {
        in->unk1C = 3;
        return 0;
    }

    switch (in->unk0D) {
    case 63: case 64: case 65: case 66: case 67:
    case 68: case 69: case 70: case 71: case 72:
        return 1;

    case 1:
        in->unk10 |= 0x400;
        in->unk00 = targetQuery(in);
        if (in->unk14 > 0.0f) {
            in->unk1C = 1;
            return 0;
        }
        return 1;

    case 81: case 82:
        return 1;

    case 53: {
        in->unk00 = targetQuery(in);
        cf::CfObjectActor* obj = MapFx_ResolveOwner(findObjectById(in->unk00));
        in->unk10 &= ~2;
        if (obj == 0 || (obj != 0 && !(obj->unk64 & 2))) {
            in->unk1C = 6;
            return 0;
        }
        if (!aiProbeStatus(unkB14, 6) && !aiProbeStatus(unkB14, 0x12)
            && !aiProbeStatus(unkB14, 0x13) && !aiProbeStatus(unkB14, 0x14)) {
            in->unk1C = 0xD;
            in->unk10 |= 2;
            return 0;
        }
        CfObjectImplPc* pc = dynamic_cast<CfObjectImplPc*>(unkB14->mSubObj38);
        int r = CfCmd_PickChain(&pc->mField368, pc->mActor, 1, obj);
        if (in->unk14 > -10.0f && r != 1) {
            in->unk1C = 4;
            in->unk10 |= 2;
            if ((cf::CfObject*)unkB14 == CfGameManager::getPlayer(0))
                in->unk10 |= 4;
            return 0;
        }
        in->unk00 = obj->field_0x74;
        return 1;
    }
    case 54: {
        in->unk00 = targetQuery(in);
        cf::CfObjectActor* obj = MapFx_ResolveOwner(findObjectById(in->unk00));
        in->unk10 &= ~2;
        if (obj == 0 || (obj != 0 && !(obj->unk64 & 2))) {
            in->unk1C = 6;
            return 0;
        }
        if (!aiProbeStatus(unkB14, 6) && !aiProbeStatus(unkB14, 0x12)
            && !aiProbeStatus(unkB14, 0x13) && !aiProbeStatus(unkB14, 0x14)) {
            in->unk1C = 0xD;
            in->unk10 |= 2;
            return 0;
        }
        CfObjectImplPc* pc = dynamic_cast<CfObjectImplPc*>(unkB14->mSubObj38);
        int r = CfCmd_PickChain(&pc->mField368, pc->mActor, 2, obj);
        if (in->unk14 > -10.0f && r != 2) {
            in->unk1C = 4;
            in->unk10 |= 2;
            if ((cf::CfObject*)unkB14 == CfGameManager::getPlayer(0))
                in->unk10 |= 4;
            return 0;
        }
        in->unk00 = obj->field_0x74;
        return 1;
    }
    case 55: {
        in->unk00 = targetQuery(in);
        cf::CfObjectActor* obj = MapFx_ResolveOwner(findObjectById(in->unk00));
        in->unk10 &= ~2;
        if (obj == 0 || (obj != 0 && !(obj->unk64 & 2))) {
            in->unk1C = 6;
            return 0;
        }
        if (!aiProbeStatus(unkB14, 6) && !aiProbeStatus(unkB14, 0x12)
            && !aiProbeStatus(unkB14, 0x13) && !aiProbeStatus(unkB14, 0x14)) {
            in->unk1C = 0xD;
            in->unk10 |= 2;
            return 0;
        }
        CfObjectImplPc* pc = dynamic_cast<CfObjectImplPc*>(unkB14->mSubObj38);
        int r = CfCmd_PickChain(&pc->mField368, pc->mActor, 3, obj);
        if (in->unk14 > -10.0f && r != 3) {
            in->unk1C = 4;
            in->unk10 |= 2;
            if ((cf::CfObject*)unkB14 == CfGameManager::getPlayer(0))
                in->unk10 |= 4;
            return 0;
        }
        in->unk00 = obj->field_0x74;
        return 1;
    }
    case 59: {
        in->unk00 = targetQuery(in);
        cf::CfObjectActor* obj = MapFx_ResolveOwner(findObjectById(in->unk00));
        in->unk10 &= ~2;
        if (obj == 0) {
            in->unk1C = 6;
            return 0;
        }
        CfObjectImplPc* pc = dynamic_cast<CfObjectImplPc*>(unkB14->mSubObj38);
        int r = CfCmd_PickChain(&pc->mField368, pc->mActor, 7, 0);
        if (in->unk14 > -10.0f && r != 7) {
            in->unk1C = 4;
            in->unk10 |= 2;
            if ((cf::CfObject*)unkB14 == CfGameManager::getPlayer(0))
                in->unk10 |= 4;
            return 0;
        }
        in->unk00 = obj->field_0x74;
        return 1;
    }
    case 60: {
        in->unk00 = targetQuery(in);
        cf::CfObjectActor* obj = MapFx_ResolveOwner(findObjectById(in->unk00));
        in->unk10 &= ~2;
        if (obj == 0) {
            in->unk1C = 6;
            return 0;
        }
        CfObjectImplPc* pc = dynamic_cast<CfObjectImplPc*>(unkB14->mSubObj38);
        int r = CfCmd_PickChain(&pc->mField368, pc->mActor, 8, 0);
        if (r != 8) {
            in->unk1C = 4;
            in->unk10 |= 2;
            if ((cf::CfObject*)unkB14 == CfGameManager::getPlayer(0))
                in->unk10 |= 4;
            return 0;
        }
        in->unk00 = obj->field_0x74;
        return 1;
    }
    case 56: {
        in->unk00 = targetQuery(in);
        cf::CfObjectActor* obj = MapFx_ResolveOwner(findObjectById(in->unk00));
        in->unk10 &= ~2;
        if (obj == 0) {
            in->unk1C = 6;
            return 0;
        }
        CfObjectImplPc* pc = dynamic_cast<CfObjectImplPc*>(unkB14->mSubObj38);
        int r = CfCmd_PickChain(&pc->mField368, pc->mActor, 4, 0);
        if (r != 4) {
            in->unk1C = 4;
            in->unk10 |= 2;
            if ((cf::CfObject*)unkB14 == CfGameManager::getPlayer(0))
                in->unk10 |= 4;
            return 0;
        }
        in->unk00 = obj->field_0x74;
        return 1;
    }

    case 39: case 40: case 41: case 42: case 43: case 44: case 45:
    case 46: case 47: case 48: case 49: case 50: case 51: case 52:
    case 83: {
        in->unk00 = targetQuery(in);
        cf::CfObjectActor* obj = MapFx_ResolveOwner(findObjectById(in->unk00));
        in->unk10 &= ~2;
        if (obj == 0) {
            in->unk1C = 6;
            return 0;
        }
        if (!aiProbeStatus(unkB14, 6)) {
            in->unk1C = 0xD;
            in->unk10 |= 2;
            return 0;
        }
        return 1;
    }

    case 61: case 62: {
        in->unk00 = targetQuery(in);
        cf::CfObjectActor* obj = MapFx_ResolveOwner(findObjectById(in->unk00));
        if (obj == 0) {
            in->unk1C = 6;
            return 0;
        }
        if (unkB14->CBattleState_isStatusActive(0x117)) {
            in->unk1C = 0xA;
            return 0;
        }
        return 1;
    }

    case 2: case 3: case 84: case 85: {
        in->unk10 |= 0x400;
        if (in->unk18 == 0) {
            s16 idx = in->unk12;
            if (idx == -1) {
                int buf[6];
                int* bp = buf;
                int n = 0;
                for (int i = 0; i < 6; i++) {
                    if (((u16*)unkB14->CActorParam_getArtsSlotIds())[(s16)i] != 0)
                        { *bp++ = i; n++; }
                }
                if (n != 0) {
                    in->unk12 = buf[aiLottery(n * 100)];
                    idx = in->unk12;
                }
            }
            if (((u16*)unkB14->CActorParam_getArtsSlotIds())[idx] != 0) {
                in->unk18 = (CAIQueryTarget*)getAtkParam(unkB14->CActorParam_getArtsSlotIds(), idx);
            } else {
                in->unk1C = 9;
                return 0;
            }
        }
        in->unk00 = targetQuery(in);
        cf::CfObjectActor* obj = MapFx_ResolveOwner(findObjectById(in->unk00));
        if (obj == 0 || obj->CActorParam_isBattleLocked() || obj->CfObjectActor_sharesMoveFlags(unkB14)) {
            in->unk1C = 6;
            return 0;
        }
        if (in->unk14 > 0.0f) {
            in->unk1C = 1;
            return 0;
        }
        if (unkB14->CBattleState_isStatusActive(0xCA)) {
            in->unk1C = 0xA;
            return 0;
        }
        if (unkB14->CBattleState_isStatusActive(7)) {
            int rate = unkB14->CActorParam_UnkVirtualFunc111();
            if (rand() % 100 < rate) {
                in->unk1C = 0xA;
                in->unk10 &= ~2;
                return 0;
            }
        }
        if (in->unk0D == 0x54) {
            if (!aiProbeStatus(unkB14, 6) && !aiProbeStatus(unkB14, 9)
                && !aiProbeStatus(unkB14, 0x12)) {
                in->unk1C = 0xD;
                return 0;
            }
        } else if (in->unk0D == 0x55) {
            if (!aiProbeStatus(unkB14, 6) && !aiProbeStatus(unkB14, 9)) {
                in->unk1C = 0xD;
                return 0;
            }
        } else {
            if (!aiProbeStatus(unkB14, 6) && !aiProbeStatus(unkB14, 0x12)) {
                in->unk1C = 0xD;
                return 0;
            }
            if (unkB14->CBattleState_isStatusActive(0xEB)) {
                in->unk1C = 0xD;
                return 0;
            }
        }
        ml::CVec3* self = unkB14->CfObject_getPosVector();
        ml::CVec3 d = *obj->CfObject_getPosVector() - *self;
        PSVECMag(d);
        f32 dir = 0.024543693f * nw4r::math::Atan2FIdx(d.x, d.z);
        f32 angle = dir - unkB14->CfObject_getMoveHeadAngle();
        while (ml::pi <= angle)
            angle -= ml::tau;
        while (angle < -ml::pi)
            angle += ml::tau;
        if (!ArtsGateClear(in->unk18, unkB14, 0x20)) {
            in->unk1C = 4;
            return 0;
        }
        return 1;
    }

    case 73: case 74: case 75: case 76:
    case 77: case 78: case 79: case 80: {
        in->unk12 = in->unk0D - 0x49;
        int id = in->unk12;
        if (!(in->unk10 & 0x800)) {
            for (int i = 0; i < 0x10; i++) {
                if (getArtsSlotByFlatIdx(unkB14->CActorParam_getArtsSet(), (s16)i)
                    && unkB14->CActorParam_getArtsSet()->getArtsParamByIdx(i)->unk77 == id) {
                    in->unk12 = i;
                    break;
                }
            }
        }
        return 1;
    }

    case 86: case 87: case 88: {
        if (in->unk18 == 0) {
            int idx = in->unk0D - 0x56;
            if (((u16*)unkB14->CActorParam_getArtsSlotIds())[(s16)idx] != 0) {
                in->unk18 = (CAIQueryTarget*)getAtkParam(unkB14->CActorParam_getArtsSlotIds(), idx);
            } else {
                in->unk1C = 9;
                return 0;
            }
            in->unk12 = idx;
        }
        in->unk00 = targetQuery(in);
        cf::CfObjectActor* obj = MapFx_ResolveOwner(findObjectById(in->unk00));
        if (obj == 0 || obj->CActorParam_isBattleLocked() || obj->CfObjectActor_sharesMoveFlags(unkB14)) {
            in->unk1C = 6;
            return 0;
        }
        if (in->unk14 > 0.0f) {
            in->unk1C = 1;
            return 0;
        }
        if (unkB14->CBattleState_isStatusActive(0xCA)) {
            in->unk1C = 0xA;
            return 0;
        }
        if (unkB14->CBattleState_isStatusActive(7)) {
            int rate = unkB14->CActorParam_UnkVirtualFunc111();
            if (rand() % 100 < rate) {
                in->unk1C = 0xA;
                in->unk10 &= ~2;
                return 0;
            }
        }
        ml::CVec3* self = unkB14->CfObject_getPosVector();
        ml::CVec3 d = *obj->CfObject_getPosVector() - *self;
        f32 dist = PSVECMag(d);
        f32 dir = 0.024543693f * nw4r::math::Atan2FIdx(d.x, d.z);
        f32 angle = dir - unkB14->CfObject_getMoveHeadAngle();
        while (ml::pi <= angle)
            angle -= ml::tau;
        while (angle < -ml::pi)
            angle += ml::tau;
        if (!aiProbeStatus(unkB14, 6) && !aiProbeStatus(unkB14, 0x12)) {
            in->unk1C = 0xD;
            return 0;
        }
        f32 radius = obj->mColi.field_0x24[3];
        if (dist > radius + *unkB14->CActorParam_UnkVirtualFunc75()) {
            int far = 1;
            if ((obj->mFlags68 & 0x20000000)
                && ColiCheckMoveGate(&obj->mColi, unkB14->CfObject_getPosVector(),
                                     *unkB14->CActorParam_UnkVirtualFunc75()))
                far = 0;
            if (far) {
                in->unk1C = 4;
                return 0;
            }
        }
        if (-(*(f32*)unkB14->CActorParam_getMoveRate() / 2.0f) > angle
            || angle >= *(f32*)unkB14->CActorParam_getMoveRate() / 2.0f) {
            in->unk1C = 5;
            return 0;
        }
        return 1;
    }

    case 4: case 13: case 14:
    case 17: case 18: case 19: case 20: case 21: case 22: case 23: case 24:
    case 25: case 26: case 27: case 28: case 29: case 30: case 31: case 32:
    case 89: case 90: {
        in->unk10 |= 0x400;
        if (in->unk18 == 0) {
            int idx;
            if (in->unk0D == 4) {
                idx = in->unk12;
                if (idx == -1) {
                    int buf[8];
                int* bp = buf;
                    int n = 0;
                    for (int i = 0; i < 8; i++) {
                        if (unkB14->CActorParam_getArtsSet()->getArtsSlotAtCnt((s16)i))
                            { *bp++ = i; n++; }
                    }
                    if (n != 0) {
                        int col = buf[aiLottery(n * 100)];
                        int row = unkB14->CActorParam_getArtsSet()->unk0;
                        idx = (s16)col + (s16)row * 8;
                        in->unk12 = idx;
                    }
                }
            } else if (in->unk0D == 0x59 || in->unk0D == 0x5A) {
                idx = in->unk12;
                if (idx >= 0) {
                    int buf[8];
                int* bp = buf;
                    int n = 0;
                    for (int i = 0; i < 8; i++) {
                        if (!unkB14->CActorParam_getArtsSet()->getArtsSlotAtCnt((s16)i))
                            continue;
                        CArtsParam* p = getArtsParamAtCnt(unkB14->CActorParam_getArtsSet(), i);
                        if (getArtsParamAtCnt(unkB14->CActorParam_getArtsSet(), i)->unk77 == idx)
                            continue;
                        if (p->unk80 > 0.0f)
                            continue;
                        if (!unkB14->CBattleState_isStatusActive(0x31)) {
                            s16 cost = p->unk34;
                            if (cost > unkB14->CActorParam_getArtsGauge()) {
                                in->unk1C = 8;
                                continue;
                            }
                            if ((p->unk78 & 0x40) && unkB14->CActorParam_getArtsGauge() < 10.0f) {
                                in->unk1C = 8;
                                continue;
                            }
                        }
                        if (in->unk0D != 0x5A || p->unk3C == 1 || p->unk3C == 2)
                            { *bp++ = i; n++; }
                    }
                    if (n != 0) {
                        int col = buf[aiLottery(n * 100)];
                        int row = unkB14->CActorParam_getArtsSet()->unk0;
                        idx = (s16)col + (s16)row * 8;
                        in->unk0D = 4;
                        in->unk12 = idx;
                    } else {
                        in->unk0D = idx + 0x11;
                        in->unk10 &= ~0x800;
                    }
                }
            } else if (in->unk0D == 0xD || in->unk0D == 0xE) {
                idx = in->unk12;
                if (idx == -1) {
                    int buf[8];
                int* bp = buf;
                    int n = 0;
                    for (int i = 0; i < 8; i++) {
                        if (!unkB14->CActorParam_getArtsSet()->getArtsSlotAtCnt((s16)i))
                            continue;
                        if (in->unk0D == 0xE && !unkB14->CBattleState_isStatusActive(0x2F)
                            && getArtsParamAtCnt(unkB14->CActorParam_getArtsSet(), i)->unk80 > 0.0f)
                            continue;
                        if (!unkB14->CBattleState_isStatusActive(0x31)
                            && getArtsParamAtCnt(unkB14->CActorParam_getArtsSet(), i)->unk34
                                   > unkB14->CActorParam_getArtsGauge())
                            continue;
                        if (getArtsParamAtCnt(unkB14->CActorParam_getArtsSet(), i)->unk3C == 1
                            || getArtsParamAtCnt(unkB14->CActorParam_getArtsSet(), i)->unk3C == 2)
                            { *bp++ = i; n++; }
                    }
                    if (n != 0) {
                        int col = buf[aiLottery(n * 100)];
                        int row = unkB14->CActorParam_getArtsSet()->unk0;
                        idx = (s16)col + (s16)row * 8;
                        in->unk12 = idx;
                    }
                }
            } else {
                in->unk12 = in->unk0D - 0x11;
                idx = in->unk12;
                if (!(in->unk10 & 0x800)) {
                    in->unk12 = -1;
                    for (int i = 0; i < 0x10; i++) {
                        if (getArtsSlotByFlatIdx(unkB14->CActorParam_getArtsSet(), (s16)i)
                            && unkB14->CActorParam_getArtsSet()->getArtsParamByIdx(i)->unk77 == idx) {
                            in->unk12 = i;
                            idx = in->unk12;
                            break;
                        }
                    }
                }
            }
            if (in->unk12 != -1 && getArtsSlotByFlatIdx(unkB14->CActorParam_getArtsSet(), (s16)idx)) {
                in->unk18 = (CAIQueryTarget*)unkB14->CActorParam_getArtsSet()->getArtsParamByIdx(idx);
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
        CArtsParam* arts = (CArtsParam*)in->unk18;
        if (arts->unk5C != 4 && obj->CActorParam_isBattleLocked()) {
            in->unk1C = 6;
            return 0;
        }
        if (aiProbeStatus(unkB14, 0x18) || aiProbeStatus(unkB14, 0x805)
            || aiProbeStatus(unkB14, 0x13) || aiProbeStatus(unkB14, 0x12)
            || aiProbeStatus(unkB14, 0x800) || aiProbeStatus(unkB14, 0x1000)) {
            in->unk1C = 0xD;
            return 0;
        }
        if ((unkB14->unk64 & 4) != 0 && CBattleManager::getInstance()->mSuddenCommu.isStateActive()) {
            in->unk1C = 0xD;
            return 0;
        }
        if (unkB14->CBattleState_isStatusActive(0x117)
            && isBattleEventKind3(((CArtsParam*)in->unk18)->unk48))
            return 0;
        if (isBattleEventKind3(((CArtsParam*)in->unk18)->unk48)) {
            if (unkB14->unk1528 == ((CArtsParam*)in->unk18)->unk48)
                return 1;
        } else if (((CArtsParam*)in->unk18)->unk48 == 0xEB && unkB14->CBattleState_isStatusActive(0xEB)) {
            return 1;
        }
        if (unkB14->CBattleState_isStatusActive(0xCB)) {
            in->unk1C = 0xE;
            return 0;
        }
        if (in->unk14 > 0.0f) {
            in->unk1C = 1;
            return 0;
        }
        if (unkB14->CBattleState_isStatusActive(0xC)) {
            u32 f = ((CArtsParam*)in->unk18)->unk78;
            if ((f & 0x40000000) && !(f & 0x80000000) && !(f & 0x4000)) {
                in->unk1C = 0xA;
                return 0;
            }
        }
        if (((CArtsParam*)in->unk18)->unk5C != 2) {
            if (!ArtsGateClear(in->unk18, unkB14, 0x20)) {
                in->unk1C = 4;
                return 0;
            }
            ml::CVec3* self = unkB14->CfObject_getPosVector();
            ml::CVec3 d = *obj->CfObject_getPosVector() - *self;
            f32 dist = PSVECMag(d);
            if (((CArtsParam*)in->unk18)->unk78 & 0x10000) {
                ml::CVec3 from;
                aiAimPoint(from, unkB14);
                ml::CVec3 to;
                aiAimPoint(to, obj);
                if (ScnRes_SegQueryForward_E348(&from, &to, 0x44A05, 0, 0)) {
                    ml::CVec3 hit;
                    ScnRes_CopyEntryHead(&hit, 0);
                    ml::CVec3 hitMid;
                    ScnRes_CopyEntryMid(&hitMid, 0);
                    ml::CVec3 h = hit - *unkB14->CfObject_getPosVector();
                    if (dist > PSVECMag(h) - 0.0f) {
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
        CArtsParam* p = (CArtsParam*)in->unk18;
        if (!unkB14->CBattleState_isStatusActive(0x2F)
            && !(p->unk48 == 0xEB && unkB14->CBattleState_isStatusActive(0xEB))
            && !(in->unk10 & 0x1000) && p->unk80 > 0.0f) {
            in->unk1C = 0xB;
            return 0;
        }
        if (!unkB14->CBattleState_isStatusActive(0x30) && 0.0f > unkB14->CActorParam_getHitCharge()) {
            in->unk1C = 7;
            return 0;
        }
        if (!unkB14->CBattleState_isStatusActive(0x31)) {
            if (p->unk34 > unkB14->CActorParam_getArtsGauge()) {
                in->unk1C = 8;
                return 0;
            }
            if ((((CArtsParam*)in->unk18)->unk78 & 0x40) && unkB14->CActorParam_getArtsGauge() < 10.0f) {
                in->unk1C = 8;
                return 0;
            }
        }
        if (in->unk10 & 0x20) {
            if (unkB14->CBattleState_isStatusActive(0xF) || unkB14->CBattleState_isStatusActive(9)) {
                in->unk1C = 0xA;
                return 0;
            }
            f32 ratio = p->unk2C != 0.0f ? p->unk7C / p->unk2C : -1.0f;
            if (0.0f < ratio) {
                in->unk1C = 2;
                return 0;
            }
            in->unk10 &= ~0x20;
        } else if (p->unk2C != 0.0f && !unkB14->CBattleState_isStatusActive(0x2E)) {
            in->unk10 |= 0x20;
        }
        return 1;
    }

    case 5: case 6: case 7: case 8: case 9: case 10: case 11: case 12: {
        int col = in->unk0D - 5;
        if (!unkB14->CActorParam_getArtsSet()->getArtsSlotRC(2, col)) {
            in->unk1C = 9;
            return 0;
        }
        if (in->unk18 == 0) {
            in->unk12 = (s16)col + 0x10;
            in->unk18 = (CAIQueryTarget*)unkB14->CActorParam_getArtsSet()->getArtsParamRC2(2, col);
        }
        in->unk00 = targetQuery(in);
        cf::CfObjectActor* obj = MapFx_ResolveOwner(findObjectById(in->unk00));
        if (obj == 0) {
            in->unk1C = 6;
            return 0;
        }
        if (((CArtsParam*)in->unk18)->unk5C != 4 && obj->CActorParam_isBattleLocked()) {
            in->unk1C = 6;
            return 0;
        }
        if (unkB14->CBattleState_isStatusActive(0xCC)) {
            in->unk1C = 0xF;
            return 0;
        }
        if (in->unk14 > 0.0f) {
            in->unk1C = 1;
            return 0;
        }
        if (!ArtsGateClear(in->unk18, unkB14, 0x20)) {
            in->unk1C = 4;
            return 0;
        }
        ml::CVec3* self = unkB14->CfObject_getPosVector();
        ml::CVec3 d = *obj->CfObject_getPosVector() - *self;
        PSVECMag(d);
        if (!unkB14->CBattleState_isStatusActive(0x31)
            && ((CArtsParam*)in->unk18)->unk34 > unkB14->CActorParam_getArtsGauge()) {
            in->unk1C = 8;
            return 0;
        }
        return 1;
    }
    }
    return 0;
}

// Returns the result of dispatching the query through the party's move
// vtable (or the cached battle handle at 0x3F10), with bit 0x400 in the
// query's flags set in two pre-dispatch paths.

u32 cf::CAIAction::targetQuery(CAIActionQuery* in) {
    u32 result;

    CfEnumListHolder holder;

    CAIQueryTarget* tgt = in->unk18;
    int cls; // action-class tag, compared as int
    if (tgt == 0 || (cls = tgt->unk3C) == 3 || cls == 4) {
        // Action-class filter: bytes 0xCB..0xCD or the 0x3B sentinel also
        // request the 0x400 flag.
        u8 byteD = in->unk0D;
        if ((u8)(byteD + 0xCB) <= 2 || byteD == 0x3B)
            in->unk10 = in->unk10 | 0x400;
    } else {
        in->unk10 = in->unk10 | 0x400;
    }

    if (in->unk06 == 0x25) {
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
                // Cross-pair exclusion: party bit 2 (0x2) blocks a candidate
                // with bit 4 (0x4) and vice versa; otherwise take the party's
                // own object id (CObjectParam slot 0x4C on its CfObject base).
                cf::CfObject& self = *unkB14;
                u32 mf = self.unk64;
                if ((mf & 2) && (obj->unk64 & 4))
                    break;
                if ((mf & 4) && (obj->unk64 & 2))
                    break;
                result = self.CObjectParam_getSelfObjectId();
            }
            break;
        case 2: {
            u32 v = unkB14->field_0x74;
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
                u32 mf = unkB14->unk64;
                if ((mf & 2) && (obj->unk64 & 2))
                    break;
                if ((mf & 4) && (obj->unk64 & 4))
                    break;
                result = unkB14->field_0x74;
            }
            break;
        }
    }

    if (result == 0)
        in->unk1C = 6;
    return result;
}

// Returns the dispatch result for the query (see CAIAction::targetQuery above; this
// comment block previously held an untyped draft implementation).


static inline void aiListClear(cf::CfObjEnumList* list) {
    list->mObjList.mCount = 0;
    list->mObjInfoCount = 0;
}

// moveBase = unkB14 + 0x3E9C; retail pattern is lwzu on the base+0x3E9C,
// so the vtable call always targets (base + 0x3E9C) even when base is 0.
static inline void* aiMoveBaseSelfId(cf::CfObjectActor* party) {
    return (void*)(uintptr_t)party->CObjectParam_getSelfObjectId();
}

u32 cf::CAIAction::dispatchAct(const void* cmd) {
    const void* c = cmd;

    s32 op = (s32)((const u8*)c)[7];  // dispatch key A -- the "command"
    s32 sel = (s32)((const u8*)c)[8]; // dispatch key B -- the "selector"
    u32 result = 0;
    u32 countBefore;

    CfEnumListHolder holder;

    switch (sel) {
    case 6: {
        if (unkB14->CBattleState_isStatusActive(0x11)) {
            void* o = unkB14->CBattleState_findStatusEntry(0x11);
            holder.get()->appendObjectById(*(u32*)((u8*)o + 0x10));
        } else if (unkB18) {
            cf::CfObjectActor* v = MapFx_ResolveOwner(findObjectById((int)unkB18));
            if (v && ((cf::CActorParam*)v)->CActorParam_isBattleLocked() == 0)
                holder.get()->appendObjectById((u32)unkB18);
            else
                unkB18 = 0;
        } else {
            cf::CfObjectActor* v = MapFx_ResolveOwner(findObjectById((int)(uintptr_t)aiMoveBaseSelfId(unkB14)));
            if (v) {
                cf::CfObjectMove& move = *unkB14;
                if (move.unk64 & 0x2) {
                    if (!(v->unk64 & 0x2))
                        holder.get()->appendObjectById((u32)(uintptr_t)move.CObjectParam_getSelfObjectId());
                } else if (!(v->unk64 & 0x4)) {
                    holder.get()->appendObjectById((u32)(uintptr_t)move.CObjectParam_getSelfObjectId());
                }
            }
        }
        break;
    }

    case 35:
        holder.get()->appendObjectById(*(u32*)((const u8*)c + 0x00));
        break;

    case 36: {
        cf::CfObjectActor* v = MapFx_ResolveOwner(findObjectById(*(u32*)((const u8*)c + 0x00)));
        if (v)
            holder.get()->appendObjectById((u32)(uintptr_t)aiMoveBaseSelfId(v));
        break;
    }

    case 1:
    case 10: {
        if (unkB14->CBattleState_isStatusActive(0x11)) {
            void* o = unkB14->CBattleState_findStatusEntry(0x11);
            holder.get()->appendObjectById(*(u32*)((u8*)o + 0x10));
        } else if (unkB18) {
            cf::CfObjectActor* v = MapFx_ResolveOwner(findObjectById((int)unkB18));
            if (v && ((cf::CActorParam*)v)->CActorParam_isBattleLocked() == 0)
                holder.get()->appendObjectById((u32)unkB18);
            else
                unkB18 = 0;
        } else {
            u32 filter = 0x80000000;
            if (unkB14->unk64 & 0x4)
                filter = 0x20;
            holder.get()->startEnumObjects(filter, 0x800);
            if (holder.get()->mObjList.mCount == 0)
                holder.get()->appendObjectById((u32)(uintptr_t)aiMoveBaseSelfId(unkB14));
        }
        break;
    }

    case 2:
        holder.get()->appendObjectById(unkB14->field_0x74);
        break;

    case 4:
        holder.get()->startEnumObjects(0x10, 0);
        break;

    case 5: {
        cf::CfObjectActor* obj;
        {
            CfEnumListHolder h2;
            h2.get()->startEnumObjects(0x10, 0);
            if (h2.get()->mObjList.mCount != 0) {
                obj = static_cast<cf::CfObjectActor*>((cf::CfObjectMove*)h2.get()->getObjectAt(0));
                // unconditional lwzu deref (retail null path quirk).
                holder.get()->appendObjectById((u32)(uintptr_t)aiMoveBaseSelfId(obj));
            }
        }
        break;
    }

    case 7:
    case 9: {
        u32 filter = 0x20;
        if (unkB14->unk64 & 0x4)
            filter = 0x80000000;
        holder.get()->startEnumObjects(filter, 0);
        break;
    }

    case 8: {
        u32 i;
        u32 filter = 0x20;
        if (unkB14->unk64 & 0x4)
            filter = 0x80000000;
        holder.get()->startEnumObjects(filter, 0);
        for (i = 0; i < holder.get()->mObjList.mCount; i++) {
            cf::CfObjEnumList::sObjInfo* slot = holder.get()->getEntryAt(i);
            void* obj = slot ? MapFx_ResolveOwner(slot->object) : 0;
            if (obj && obj == (void*)unkB14) {
                slot->field_18 = slot->field_18 | 0x70;
                break;
            }
        }
        holder.get()->removeMarked();
        break;
    }

    case 11: {
        u32 i;
        {
            CfEnumListHolder h2;
            {
                u32 filter = 0x20;
                if (unkB14->unk64 & 0x4)
                    filter = 0x80000000;
                h2.get()->startEnumObjects(filter, 0);
            }
            holder.get()->appendObjectById((u32)(uintptr_t)aiMoveBaseSelfId(unkB14));
            for (i = 0; i < h2.get()->mObjList.mCount; i++) {
                cf::CfObjectActor* base = static_cast<cf::CfObjectActor*>((cf::CfObjectMove*)h2.get()->getObjectAt(i));
                if (base != unkB14)
                    holder.get()->appendObjectById((u32)(uintptr_t)aiMoveBaseSelfId(base));
            }
        }
        break;
    }

    case 12: {
        cf::CVisionSub* b = cf::CBattleManager::getInstance()->CBattleMan_FetchVisionObj();
        if (b != 0) {
            u32 val = b->field_00;
            if (val != 0)
                holder.get()->appendObjectById(val);
        }
        break;
    }

    case 13: {
        cf::CVisionSub* b = cf::CBattleManager::getInstance()->CBattleMan_FetchVisionObj();
        if (b != 0) {
            u32 val = b->field_04;
            if (val != 0)
                holder.get()->appendObjectById(val);
        }
        break;
    }

    case 14:
    case 15:
    case 16:
    case 17:
    case 18:
    case 19:
    case 20:
    case 21: {
        getInstance();
        void* node = firstReslistB28();
        while (node != 0) {
            if (sel - 13 == *(u16*)((u8*)node + 0x8C)) {
                holder.get()->appendObjectById(*(u32*)((u8*)node + 0x74));
                break;
            }
            getInstance();
            node = nextReslistB28((cf::CfObject*)node);
        }
        break;
    }

    case 34: {
        u32 filter = 0x80000000;
        if (unkB14->unk64 & 0x4)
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
    case 144:
    case 145:
    case 146:
    case 147:
    case 148:
    case 149:
    case 150:
    case 151: {
        u32 i;
        cf::CfObjEnumList* list = holder.get();
        if (list->mObjList.mCount != 0) {
            for (i = 0; i < holder.get()->mObjList.mCount; i++) {
                cf::CfObjEnumList::sObjInfo* slot = holder.get()->getEntryAt(i);
                void* obj = slot ? MapFx_ResolveOwner(slot->object) : 0;
                if (!(obj && (((cf::CfObjectActor*)obj)->unk64 & 0x2) &&
                      (op - 143) == (s32)((cf::CfObjectActor*)obj)->unk8C_3))
                    slot->field_18 = slot->field_18 | 0x70;
            }
            holder.get()->removeMarked();
        }
        break;
    }

    case 152:
    case 153:
    case 154:
    case 155:
    case 156:
    case 157:
    case 158:
    case 159:
    case 160:
    case 161:
    case 162:
    case 163: {
        if (holder.get()->mObjList.mCount != 0) {
            cf::CfObjEnumList::sObjInfo* slot = holder.get()->getEntryAt(0);
            void* obj = slot ? MapFx_ResolveOwner(slot->object) : 0;
            if (!(obj && (((cf::CfObjectActor*)obj)->unk64 & 0x4) &&
                  op - 151 == (s32)((cf::CActorParam*)obj)->CActorParam_getActorType()))
                aiListClear(holder.get());
        }
        break;
    }

    case 1:
        if (!unkB14->CBattleState_isStatusActive(0x11)) {
            aiListClear(holder.get());
            u32 id = (u32)unkB14->CActorParam_findMaxGaugeEntry();
            if (id == 0) {
                id = unkB14->CObjectParam_getSelfObjectId();
                cf::CfObjectActor* obj = MapFx_ResolveOwner(findObjectById(id));
                if ((obj != 0 && ((cf::CActorParam*)obj)->CActorParam_isBattleLocked()) || obj == 0) {
                    if (unkB14->unk64 & 0x2)
                        id = ((cf::CObjectParam*)cf::CfGameManager::getPlayer(0))->CObjectParam_getSelfObjectId();
                }
            }
            holder.get()->appendObjectById(id);
        }
        break;

    case 2:
        if (!unkB14->CBattleState_isStatusActive(0x11)) {
            aiListClear(holder.get());
            u32 id = (u32)unkB14->CActorParam_findMinGaugeEntry();
            if (id == 0) {
                id = unkB14->CObjectParam_getSelfObjectId();
                cf::CfObjectActor* obj = MapFx_ResolveOwner(findObjectById(id));
                if ((obj != 0 && ((cf::CActorParam*)obj)->CActorParam_isBattleLocked()) || obj == 0) {
                    if (unkB14->unk64 & 0x2)
                        id = ((cf::CObjectParam*)cf::CfGameManager::getPlayer(0))->CObjectParam_getSelfObjectId();
                }
            }
            holder.get()->appendObjectById(id);
        }
        break;

    case 19:
    case 20:
    case 21:
    case 22:
    case 23:
    case 24:
    case 25:
    case 26:
    case 27:
        holder.get()->filterValueAtLeast(0, (f32)(s32)(op - 18) / 10.0f);
        break;

    case 28:
    case 29:
    case 30:
    case 31:
    case 32:
    case 33:
    case 34:
    case 35:
    case 36:
        holder.get()->filterValueBelow(0, (f32)(s32)(op - 27) / 10.0f);
        holder.get()->filterActorStatus(0x1C, 2);
        break;

    case 37:
        holder.get()->filterValueAtLeast(0, 1.0f);
        break;

    case 38:
    case 39:
    case 40:
    case 41:
    case 42:
    case 43:
    case 44:
    case 45:
    case 46:
        holder.get()->filterValue2AtLeast(0, (f32)(s32)(op - 37) / 10.0f);
        break;

    case 47:
    case 48:
    case 49:
    case 50:
    case 51:
    case 52:
    case 53:
    case 54:
    case 55:
        holder.get()->filterValue2Below(0, (f32)(s32)(op - 46) / 10.0f);
        break;

    case 56:
        holder.get()->filterValue2AtLeast(0, 1.0f);
        break;

    case 57: {
        holder.get()->sortEntriesByDistance(unkB14->CfObject_getPosVector());
        break;
    }

    case 59:
        holder.get()->resortByActorValue();
        holder.get()->filterValueBelow(0, 0.2f);
        holder.get()->filterActorStatus(0x1C, 2);
        break;

    case 60:
        holder.get()->resortByActorValue();
        holder.get()->filterActorStatus(0x1C, 0);
        break;

    case 61: holder.get()->filterArtsGroup(1, 0); break;
    case 62: holder.get()->filterArtsGroup(2, 0); break;
    case 63: holder.get()->filterArtsGroup(3, 0); break;
    case 64: holder.get()->filterArtsGroup(4, 0); break;
    case 65: holder.get()->filterArtsGroup(5, 0); break;
    case 66: holder.get()->filterArtsGroup(6, 0); break;
    case 67: holder.get()->filterArtsGroup(7, 0); break;
    case 68: holder.get()->filterArtsGroup(8, 0); break;
    case 69: holder.get()->filterArtsGroup(9, 0); break;
    case 70: holder.get()->filterArtsGroup(10, 0); break;

    case 71:
        holder.get()->filterActorStatus(0x806, 0);
        break;

    case 72:
        holder.get()->filterBattleStatus(0xF, 0x9, 0);
        break;

    case 73:
        holder.get()->filterBattleStatus(0x10, 0);
        break;

    case 74:
    case 88:
        holder.get()->filterBattleStatus(0x132, 0);
        break;

    case 81:
        holder.get()->filterBattleStatus(0x131, 0);
        break;

    case 75:
    case 76:
    case 77:
    case 78:
    case 79:
    case 80:
        holder.get()->filterBattleStatus(op + 0xEE, 0);
        break;

    case 82:
    case 83:
    case 84:
    case 85:
    case 86:
    case 87:
        holder.get()->filterBattleStatus(op + 0xED, 0);
        break;

    case 89:
        holder.get()->filterBattleStatus(0xCE, 0);
        break;

    case 90:
        holder.get()->filterBattleStatus(0xCF, 0xD0, 0);
        break;

    case 91:
        holder.get()->filterBattleStatus(0xD1, 0);
        break;

    case 95:
        holder.get()->filterBattleStatus(0x34, 0);
        break;

    case 96:
        holder.get()->filterBattleStatus(0x36, 0);
        break;

    case 94:
        holder.get()->filterBattleStatus(0xF8, 0);
        break;

    case 97:
        holder.get()->filterBattleStatus(0x33, 0);
        break;

    case 98:
        holder.get()->filterBattleStatus(0xD7, 0);
        break;

    case 99:
        holder.get()->filterBattleStatus(0x58, 0);
        break;

    case 100:
        holder.get()->filterBattleStatus(0x52, 0);
        break;

    case 101:
        holder.get()->filterBattleStatus(0x59, 0);
        break;

    case 102:
        holder.get()->filterBattleStatus(0x53, 0);
        break;

    case 103:
        holder.get()->filterBattleStatus(0x5A, 0);
        break;

    case 104:
        holder.get()->filterBattleStatus(0x54, 0);
        break;

    case 105:
        holder.get()->filterBattleStatus(0x57, 0);
        break;

    case 106:
        holder.get()->filterBattleStatus(0x44, 0);
        break;

    case 107:
        holder.get()->filterBattleStatus(0x3C, 0);
        break;

    case 108:
        holder.get()->filterBattleStatus(0x45, 0);
        break;

    case 109:
        holder.get()->filterBattleStatus(0x3D, 0);
        break;

    case 110:
        holder.get()->filterBattleStatus(0x9, 0);
        break;

    case 111:
        holder.get()->filterBattleStatus(0xB, 0);
        break;

    case 112:
        holder.get()->filterBattleStatus(0xC, 0);
        break;

    case 116:
        holder.get()->filterBattleStatus(0x4, 0);
        break;

    case 117:
        holder.get()->filterBattleStatus(0x2, 0);
        break;

    case 118:
        holder.get()->filterBattleStatus(0x7, 0);
        break;

    case 119:
        holder.get()->filterBattleStatus(0x5, 0);
        break;

    case 120:
        holder.get()->filterBattleStatus(0x6, 0);
        break;

    case 121:
        holder.get()->filterBattleStatus(0x8, 0);
        break;

    case 123:
        holder.get()->filterBattleStatus(0x2A, 0);
        break;

    case 124:
        holder.get()->filterBattleStatus(0x2B, 0);
        break;

    case 125:
        holder.get()->filterBattleStatus(0x2C, 0);
        break;

    case 126:
        holder.get()->filterBattleStatus(0x2D, 0);
        break;

    case 127:
        holder.get()->filterBattleStatus(0x11, 0);
        break;

    case 128:
        holder.get()->filterBattleStatus(0x12, 0);
        break;

    case 129:
        holder.get()->filterBattleStatus(0x131, 2);
        break;

    case 130:
        holder.get()->filterBattleStatus(0x132, 2);
        break;

    case 131:
        holder.get()->filterBattleStatus(0x111, 0);
        break;

    case 132:
        holder.get()->filterBattleStatus(0x112, 0);
        break;

    case 133:
        holder.get()->filterBattleStatus(0x111, 2);
        break;

    case 134:
        holder.get()->filterBattleStatus(0x112, 2);
        break;

    case 176:
        holder.get()->filterBattleStatus(0x117, 2);
        break;

    case 177:
    case 178: {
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
                if (op == 178) {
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

    case 135:
    case 136: {
        u32 i;
        for (i = 0; i < holder.get()->mObjList.mCount; i++) {
            cf::CfObjEnumList::sObjInfo* slot = holder.get()->getEntryAt(i);
            cf::CfObjectActor* obj = slot ? MapFx_ResolveOwner(slot->object) : 0;
            if (!obj) {
                slot->field_18 = slot->field_18 | 0x70;
            } else if (op == 135 && obj->unk1528 == 0) {
                slot->field_18 = slot->field_18 | 0x70;
            } else if (op == 136 && obj->unk1528 != 0) {
                slot->field_18 = slot->field_18 | 0x70;
            }
        }
        holder.get()->removeMarked();
        break;
    }

    case 137:
    case 138:
    case 173:
    case 174:
    case 175: {
        u32 i;
        for (i = 0; i < holder.get()->mObjList.mCount; i++) {
            cf::CfObjEnumList::sObjInfo* slot = holder.get()->getEntryAt(i);
            void* obj = slot ? MapFx_ResolveOwner(slot->object) : 0;
            if (!obj || ((cf::CActorParam*)obj)->CActorParam_isBattleLocked() != 0) {
                slot->field_18 = slot->field_18 | 0x70;
                continue;
            }
            if (op == 174)
                goto L174;
            if (op == 137)
                goto L137;
            if (op == 173)
                goto L173;
            if (op == 138)
                goto L138;
            if (op == 175)
                goto L175;
            goto next137;
        L174:
            if (((cf::CActorParam*)obj)->CActorParam_getStatusCount() <= 3)
                slot->field_18 = slot->field_18 | 0x70;
            goto next137;
        L137:
            if (((cf::CActorParam*)obj)->CActorParam_getStatusCount() <= 2)
                slot->field_18 = slot->field_18 | 0x70;
            goto next137;
        L173:
            if (((cf::CActorParam*)obj)->CActorParam_getStatusCount() != 2)
                slot->field_18 = slot->field_18 | 0x70;
            goto next137;
        L138:
            if (((cf::CActorParam*)obj)->CActorParam_getStatusCount() >= 2)
                slot->field_18 = slot->field_18 | 0x70;
            goto next137;
        L175:
            if (((cf::CActorParam*)obj)->CActorParam_getStatusCount() >= 1)
                slot->field_18 = slot->field_18 | 0x70;
        next137:
            ;
        }
        holder.get()->removeMarked();
        break;
    }

    case 139:
        holder.get()->filterHasRival(unkB14->field_0x74, 0);
        break;

    case 141:
        holder.get()->filterNotTargeting(unkB14->field_0x74, 0);
        break;

    case 142:
        holder.get()->filterNotEngaged(unkB14->field_0x74, 0);
        break;

    case 164:
    case 165:
    case 166:
    case 167:
    case 168:
    case 169:
    case 170:
    case 171: {
        if (findObjB28ById((s32)op - 163) != 0) {
            void* node = findObjB28ById((s32)(op - 163));
            holder.get()->filterNotTargeting(((cf::CfObjectActor*)node)->field_0x74, 0);
        } else {
            aiListClear(holder.get());
        }
        break;
    }

    default:
        break;
    }

    // ---- .L_801541A4 : epilogue checks ---------------------------------
    if (sel >= 9 && sel <= 10) {
        if (holder.get()->mObjList.mCount != countBefore) {
            return 0;
        }
    }
    if (holder.get()->mObjList.mCount != 0)
        result = holder.get()->findFirstCleanObjectId();
    return result;
}

u32 cf::CAIAction::queryHandle(CAIActionQuery* q) {
    const u8* qb = (const u8*)q;
    int b5  = qb[5];   // 2nd switch key (0..178)
    int b6  = qb[6];   // 1st switch key
    int b9  = qb[9];
    int b10 = qb[10];
    int b11 = qb[11];
    int b12 = qb[12];
    u32 result = 0;
    u32 savedCount = 0;

    CfEnumListHolder it;

    // ---- first switch: target class ---------------------------------------
    if (b6 == 2) {
        it.get()->appendObjectById(unkB14->field_0x74);
    } else if (b6 == 7 || b6 == 9) {
        u32 filter = 0x20;
        if (unkB14->unk64 & 0x4)
            filter = 0x80000000;
        it.get()->startEnumObjects(filter, 0);
    } else if (b6 == 8) {
        // All allies except this actor.
        u32 filter = 0x20;
        if (unkB14->unk64 & 0x4)
            filter = 0x80000000;
        it.get()->startEnumObjects(filter, 0);
        for (u32 i = 0; i < it.get()->mObjList.mCount; i++) {
            cf::CfObjEnumList::sObjInfo* e = it.get()->getEntryAt(i);
            void* obj = e ? MapFx_ResolveOwner(e->object) : 0;
            if (obj != 0 && obj == unkB14) {
                e->field_18 = e->field_18 | 0x70;
                break;
            }
        }
        it.get()->removeMarked();
    } else if (14 <= b6 && b6 <= 21) {
        // Scan the singleton node list (reslist at +0xB28) for tag b6-13.
        getInstance();
        void* node = firstReslistB28();
        while (node != 0) {
            if (b6 - 13 == *(u16*)((u8*)node + 0x8C)) {
                it.get()->appendObjectById(*(u32*)((u8*)node + 0x74));
                break;
            }
            getInstance();
            node = nextReslistB28((cf::CfObject*)node);
        }
    } else if (b6 == 13) {
        cf::CVisionSub* vision = cf::CBattleManager::getInstance()->CBattleMan_FetchVisionObj();
        if (vision != 0 && vision->field_04 != 0) {
            it.get()->appendObjectById(vision->field_04);
        }
    } else if (unkB14->CBattleState_isStatusActive(274)) {
        it.get()->appendObjectById(unkB14->CBattleState_findStatusEntry(274)->unk10);
    } else {
        switch (b6) {
        case 6:
            if (unkB14->CBattleState_isStatusActive(17)) {
                it.get()->appendObjectById(unkB14->CBattleState_findStatusEntry(17)->unk10);
                break;
            }
            if (unkB18 != 0) {
                cf::CfObjectActor* obj = MapFx_ResolveOwner(findObjectById((int)unkB18));
                if (obj != 0 && !((cf::CActorParam*)obj)->CActorParam_isBattleLocked())
                    it.get()->appendObjectById(unkB18);
                else
                    unkB18 = 0;
                break;
            }
            {
                cf::CfObjectActor* obj = MapFx_ResolveOwner(findObjectById((int)unkB14->CObjectParam_getSelfObjectId()));
                if (obj != 0) {
                    if (!((cf::CActorParam*)obj)->CActorParam_isBattleLocked()) {
                        cf::CfObject& self = *unkB14;
                        if (self.unk64 & 0x2) {
                            if (!(obj->unk64 & 0x2))
                                it.get()->appendObjectById(self.CObjectParam_getSelfObjectId());
                        } else {
                            if (!(obj->unk64 & 0x4))
                                it.get()->appendObjectById(self.CObjectParam_getSelfObjectId());
                        }
                    } else {
                        u32 filter = 0x80000000;
                        if (unkB14->unk64 & 0x4)
                            filter = 0x20;
                        it.get()->startEnumObjects(filter, 0x800);
                    }
                } else {
                    u32 filter = 0x80000000;
                    if (unkB14->unk64 & 0x4)
                        filter = 0x20;
                    it.get()->startEnumObjects(filter, 0x800);
                }
            }
            break;

        case 1:
        case 10:
            if (unkB14->CBattleState_isStatusActive(17)) {
                it.get()->appendObjectById(unkB14->CBattleState_findStatusEntry(17)->unk10);
                break;
            }
            if (unkB18 != 0) {
                cf::CfObjectActor* obj = MapFx_ResolveOwner(findObjectById((int)unkB18));
                if (obj != 0 && !((cf::CActorParam*)obj)->CActorParam_isBattleLocked())
                    it.get()->appendObjectById(unkB18);
                else
                    unkB18 = 0;
                break;
            }
            {
                u32 filter = 0x80000000;
                if (unkB14->unk64 & 0x4)
                    filter = 0x20;
                it.get()->startEnumObjects(filter, 0x800);
                if (it.get()->mObjList.mCount == 0)
                    it.get()->appendObjectById(unkB14->CObjectParam_getSelfObjectId());
            }
            break;

        case 4:
            it.get()->startEnumObjects(16, 0);
            break;

        case 5: {
            // Target of the first object in category 16.
            CfEnumListHolder it2;
            it2.get()->startEnumObjects(16, 0);
            if (it2.get()->mObjList.mCount != 0) {
                cf::CfObjectActor* obj = static_cast<cf::CfObjectActor*>((cf::CfObject*)it2.get()->getObjectAt(0));
                it.get()->appendObjectById(obj->CObjectParam_getSelfObjectId());
            }
            break;
        }

        case 11: {
            // This actor plus every other member of its side.
            CfEnumListHolder it3;
            u32 filter = 0x20;
            if (unkB14->unk64 & 0x4)
                filter = 0x80000000;
            it3.get()->startEnumObjects(filter, 0);
            it.get()->appendObjectById(unkB14->CObjectParam_getSelfObjectId());
            for (u32 i = 0; i < it3.get()->mObjList.mCount; i++) {
                cf::CfObjectActor* obj = static_cast<cf::CfObjectActor*>((cf::CfObject*)it3.get()->getObjectAt(i));
                if (obj != unkB14)
                    it.get()->appendObjectById(obj->CObjectParam_getSelfObjectId());
            }
            break;
        }

        case 12: {
            cf::CVisionSub* vision = cf::CBattleManager::getInstance()->CBattleMan_FetchVisionObj();
            if (vision != 0 && vision->field_00 != 0) {
                it.get()->appendObjectById(vision->field_00);
            }
            break;
        }

        case 34: {
            u32 filter = 0x80000000;
            if (unkB14->unk64 & 0x4)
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

        case 1: {
            // +0x6744
            if (unkB14->CBattleState_isStatusActive(17)) break;
            if (unkB18 != 0) break;
            cf::CfObjEnumList* list = it.get();
            list->mObjList.mCount = 0;
            list->mObjInfoCount = 0;
            u32 id = (u32)unkB14->CActorParam_findMaxGaugeEntry();
            if (id == 0) {
                id = unkB14->CObjectParam_getSelfObjectId();
                cf::CfObjectActor* obj = MapFx_ResolveOwner(findObjectById(id));
                if ((obj != 0 && ((cf::CActorParam*)obj)->CActorParam_isBattleLocked()) || obj == 0) {
                    if (unkB14->unk64 & 0x2) {
                        void* player = cf::CfGameManager::getPlayer(0);
                        id = (u32)(uintptr_t)((cf::CObjectParam*)player)->CObjectParam_getSelfObjectId();
                    }
                }
            }
            it.get()->appendObjectById(id);
            break;
        }

        case 2: {
            // +0x6828 (same as case 1 but vtable slot 0x2EC)
            if (unkB14->CBattleState_isStatusActive(17)) break;
            if (unkB18 != 0) break;
            cf::CfObjEnumList* list = it.get();
            list->mObjList.mCount = 0;
            list->mObjInfoCount = 0;
            u32 id = (u32)unkB14->CActorParam_findMinGaugeEntry();
            if (id == 0) {
                id = unkB14->CObjectParam_getSelfObjectId();
                cf::CfObjectActor* obj = MapFx_ResolveOwner(findObjectById(id));
                if ((obj != 0 && ((cf::CActorParam*)obj)->CActorParam_isBattleLocked()) || obj == 0) {
                    if (unkB14->unk64 & 0x2) {
                        void* player = cf::CfGameManager::getPlayer(0);
                        id = (u32)(uintptr_t)((cf::CObjectParam*)player)->CObjectParam_getSelfObjectId();
                    }
                }
            }
            it.get()->appendObjectById(id);
            break;
        }

        case 19: case 20: case 21: case 22: case 23:
        case 24: case 25: case 26: case 27:
            // +0x690C
            it.get()->filterValueAtLeast(0, (f32)(b5 - 18) / 10.0f);
            break;

        case 28: case 29: case 30: case 31: case 32:
        case 33: case 34: case 35: case 36:
            // +0x6940
            it.get()->filterValueBelow(0, (f32)(b5 - 27) / 10.0f);
            it.get()->filterActorStatus(28, 2);
            break;

        case 37:
            // +0x6988
            it.get()->filterValueAtLeast(0, 1.0f);
            break;

        case 38: case 39: case 40: case 41: case 42: case 43:
        case 44: case 45: case 46:
            // +0x69A0
            it.get()->filterValue2AtLeast(0, (f32)(b5 - 37) / 10.0f);
            break;

        case 47: case 48: case 49: case 50: case 51: case 52:
        case 53: case 54: case 55:
            // +0x69D4
            it.get()->filterValue2Below(0, (f32)(b5 - 46) / 10.0f);
            break;

        case 56:
            // +0x6A08
            it.get()->filterValue2AtLeast(0, 1.0f);
            break;

        case 57: {
            // +0x6A20 : position-based action
            ml::CVec3* pos = unkB14->CfObject_getPosVector();
            it.get()->sortEntriesByDistance(pos);
            break;
        }

        case 59:
            // +0x6A4C
            it.get()->resortByActorValue();
            it.get()->filterValueBelow(0, 0.2f);
            it.get()->filterActorStatus(28, 2);
            break;

        case 60:
            // +0x6A84
            it.get()->resortByActorValue();
            it.get()->filterActorStatus(28, 0);
            break;

        case 61: it.get()->filterArtsGroup(1, 0); break;
        case 62: it.get()->filterArtsGroup(2, 0); break;
        case 63: it.get()->filterArtsGroup(3, 0); break;
        case 64: it.get()->filterArtsGroup(4, 0); break;
        case 65: it.get()->filterArtsGroup(5, 0); break;
        case 66: it.get()->filterArtsGroup(6, 0); break;
        case 67: it.get()->filterArtsGroup(7, 0); break;
        case 68: it.get()->filterArtsGroup(8, 0); break;
        case 69: it.get()->filterArtsGroup(9, 0); break;
        case 70: it.get()->filterArtsGroup(10, 0); break;

        case 71:
            // +0x6B98
            it.get()->filterActorStatus(2054, 0);
            break;

        case 72:
            // +0x6BB0
            it.get()->filterBattleStatus(15, 9, 0);
            break;

        case 73:  it.get()->filterBattleStatus(16, 0);  break;
        case 74: case 88: it.get()->filterBattleStatus(306, 0); break;
        case 81:  it.get()->filterBattleStatus(305, 0); break;
        case 75: case 76: case 77: case 78: case 79: case 80:
            // +0x6C14
            it.get()->filterBattleStatus(b5 + 238, 0);
            break;
        case 82: case 83: case 84: case 85: case 86: case 87:
            // +0x6C2C
            it.get()->filterBattleStatus(b5 + 237, 0);
            break;
        case 89:  it.get()->filterBattleStatus(206, 0); break;
        case 90:
            // +0x6C5C
            it.get()->filterBattleStatus(207, 208, 0);
            break;
        case 91:  it.get()->filterBattleStatus(209, 0); break;
        case 95:  it.get()->filterBattleStatus(52, 0);  break;
        case 96:  it.get()->filterBattleStatus(54, 0);  break;
        case 94:  it.get()->filterBattleStatus(248, 0); break;
        case 97:  it.get()->filterBattleStatus(51, 0);  break;
        case 98:  it.get()->filterBattleStatus(215, 0); break;
        case 99:  it.get()->filterBattleStatus(88, 0);  break;
        case 100: it.get()->filterBattleStatus(82, 0);  break;
        case 101: it.get()->filterBattleStatus(89, 0);  break;
        case 102: it.get()->filterBattleStatus(83, 0);  break;
        case 103: it.get()->filterBattleStatus(90, 0);  break;
        case 104: it.get()->filterBattleStatus(84, 0);  break;
        case 105: it.get()->filterBattleStatus(87, 0);  break;
        case 106: it.get()->filterBattleStatus(68, 0);  break;
        case 107: it.get()->filterBattleStatus(60, 0);  break;
        case 108: it.get()->filterBattleStatus(69, 0);  break;
        case 109: it.get()->filterBattleStatus(61, 0);  break;
        case 110: it.get()->filterBattleStatus(9, 0);   break;
        case 111: it.get()->filterBattleStatus(11, 0);  break;
        case 112: it.get()->filterBattleStatus(12, 0);  break;
        case 116: it.get()->filterBattleStatus(4, 0);   break;
        case 117: it.get()->filterBattleStatus(2, 0);   break;
        case 118: it.get()->filterBattleStatus(7, 0);   break;
        case 119: it.get()->filterBattleStatus(5, 0);   break;
        case 120: it.get()->filterBattleStatus(6, 0);   break;
        case 121: it.get()->filterBattleStatus(8, 0);   break;
        case 123: it.get()->filterBattleStatus(42, 0);  break;
        case 124: it.get()->filterBattleStatus(43, 0);  break;
        case 125: it.get()->filterBattleStatus(44, 0);  break;
        case 126: it.get()->filterBattleStatus(45, 0);  break;
        case 127: it.get()->filterBattleStatus(17, 0);  break;
        case 128: it.get()->filterBattleStatus(18, 0);  break;
        case 172: it.get()->filterBattleStatus(235, 0); break;
        case 129: it.get()->filterBattleStatus(305, 2); break;
        case 130: it.get()->filterBattleStatus(306, 2); break;
        case 131: it.get()->filterBattleStatus(273, 0); break;
        case 132: it.get()->filterBattleStatus(274, 0); break;
        case 133: it.get()->filterBattleStatus(273, 2); break;
        case 134: it.get()->filterBattleStatus(274, 2); break;
        case 176: it.get()->filterBattleStatus(279, 2); break;

        case 177: case 178:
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
                    if (b5 == 178) {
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

        case 135: case 136:
            // Filter on the actor's +0x1530 word.
            for (u32 i = 0; i < it.get()->mObjList.mCount; i++) {
                cf::CfObjEnumList::sObjInfo* e = it.get()->getEntryAt(i);
                cf::CfObjectActor* obj = e ? MapFx_ResolveOwner(e->object) : 0;
                if (obj == 0) {
                    e->field_18 = e->field_18 | 0x70;
                } else if (b5 == 135 && obj->unk1528 == 0) {
                    e->field_18 = e->field_18 | 0x70;
                } else if (b5 == 136 && obj->unk1528 != 0) {
                    e->field_18 = e->field_18 | 0x70;
                }
            }
            it.get()->removeMarked();
            break;

        case 137: case 138: case 173: case 174: case 175:
            // Locked members only, filtered by their status count.
            for (u32 i = 0; i < it.get()->mObjList.mCount; i++) {
                cf::CfObjEnumList::sObjInfo* e = it.get()->getEntryAt(i);
                cf::CfObjectActor* obj = e ? MapFx_ResolveOwner(e->object) : 0;
                if (obj == 0 || ((cf::CActorParam*)obj)->CActorParam_isBattleLocked()) {
                    e->field_18 = e->field_18 | 0x70;
                    continue;
                }
                switch (b5) {
                case 174:
                    if (((cf::CActorParam*)obj)->CActorParam_getStatusCount() <= 3)
                        e->field_18 = e->field_18 | 0x70;
                    break;
                case 137:
                    if (((cf::CActorParam*)obj)->CActorParam_getStatusCount() <= 2)
                        e->field_18 = e->field_18 | 0x70;
                    break;
                case 173:
                    if (((cf::CActorParam*)obj)->CActorParam_getStatusCount() != 2)
                        e->field_18 = e->field_18 | 0x70;
                    break;
                case 138:
                    if (((cf::CActorParam*)obj)->CActorParam_getStatusCount() >= 2)
                        e->field_18 = e->field_18 | 0x70;
                    break;
                case 175:
                    if (((cf::CActorParam*)obj)->CActorParam_getStatusCount() >= 1)
                        e->field_18 = e->field_18 | 0x70;
                    break;
                }
            }
            it.get()->removeMarked();
            break;

        case 139:
            // +0x73D4
            it.get()->filterHasRival(unkB14->field_0x74, 0);
            break;

        case 141:
            // +0x73F0
            it.get()->filterNotTargeting(unkB14->field_0x74, 0);
            break;

        case 142:
            // +0x740C
            it.get()->filterNotEngaged(unkB14->field_0x74, 0);
            break;

        case 164: case 165: case 166: case 167:
        case 168: case 169: case 170: case 171:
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
        if (vision == 0 || vision->field_00 != unkB14->field_0x74) {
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
                        if (unkB14->getDistTo(obj) > (f32)arg[i]) {
                            e->field_18 |= 0x70;
                        } else {
                            int st = unkB14->getAngleState(obj);
                            if ((cond[i] == 17 && (u8)st != 1) || (cond[i] == 18 && (u8)st != 4) ||
                                (cond[i] == 19 && (u8)st != 2)) {
                                e->field_18 |= 0x70;
                            }
                        }
                        break;
                    case 21:
                        if (unkB14->getDistTo(obj) >= (f32)arg[i]) e->field_18 |= 0x70;
                        break;
                    case 20:
                        if (unkB14->getDistTo(obj) < (f32)arg[i]) e->field_18 |= 0x70;
                        break;
                    case 75:
                        {
                            f32 d = __fabs(unkB14->CfObject_getPosVector()->y - obj->CfObject_getPosVector()->y);
                            if (d >= (f32)arg[i]) e->field_18 |= 0x70;
                        }
                        break;
                    case 74:
                        {
                            f32 d = __fabs(unkB14->CfObject_getPosVector()->y - obj->CfObject_getPosVector()->y);
                            if (d < (f32)arg[i]) e->field_18 |= 0x70;
                        }
                        break;
                    case 22:
                        if ((u8)obj->getAngleState(unkB14) != 1) e->field_18 |= 0x70;
                        break;
                    case 23:
                        if ((u8)obj->getAngleState(unkB14) != 4) e->field_18 |= 0x70;
                        break;
                    case 24:
                        if ((u8)obj->getAngleState(unkB14) != 2) e->field_18 |= 0x70;
                        break;
                    case 25:
                        if (*(u16*)((cf::CActorParam*)obj)->CActorParam_getBattleHitFlags() & 1) e->field_18 |= 0x70;
                        break;
                    case 26:
                        if (*(u16*)((cf::CActorParam*)obj)->CActorParam_getBattleHitFlags() & 4) e->field_18 |= 0x70;
                        break;
                    case 27:
                        if (*(u16*)((cf::CActorParam*)obj)->CActorParam_getBattleHitFlags() & 2) e->field_18 |= 0x70;
                        break;
                    case 60:
                        if ((int)(((cf::CActorParam*)obj)->CActorParam_getActorLevel() - unkB14->CActorParam_getActorLevel()) < arg[i])
                            e->field_18 |= 0x70;
                        break;
                    case 61:
                        if ((int)(((cf::CActorParam*)obj)->CActorParam_getActorLevel() - unkB14->CActorParam_getActorLevel()) > arg[i])
                            e->field_18 |= 0x70;
                        break;
                    case 72:
                        if ((int)(unkB14->CActorParam_getActorLevel() - ((cf::CActorParam*)obj)->CActorParam_getActorLevel()) < arg[i])
                            e->field_18 |= 0x70;
                        break;
                    case 73:
                        if ((int)(unkB14->CActorParam_getActorLevel() - ((cf::CActorParam*)obj)->CActorParam_getActorLevel()) > arg[i])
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



// ---------------------------------------------------------------------------
// dispatchAct -- AI-action dispatcher (retail 0x80152D08, 0x151C bytes).
// Given a 0x20-byte action-query struct, builds a CfObjEnumList of event
// entries (switch on byte 8 = sel), filters it (switch on byte 7 = op),
// and returns the selected entry payload (findFirstCleanObjectId) or 0.
// ---------------------------------------------------------------------------

// Object view for indirect vtable calls (ring.queue.mEntries 0x00..0x328).

// CfObjEnumList fields accessed by this function.


// Move-subobject interface view used by aiRebootAction: slot 0x4C returns
// the battle handle, slot 0x50 sets/clears it.


// Resets the action ring (count/start/trailer), then queries the party's
// current state via three tagged probes (3 / 0x1c / 0x805); if none hits,
// queues action 0x31 and refreshes the battle-object handle.
// Walks the AI config table (*gAIActionTable): finds the entry whose id
// matches (0x70/0x65 derived from the party flags when sel == 0, else sel
// itself) and whose arts id matches (the party's current arts id when
// sel == 0, else 0). The table's u16 fields are stored byte-swapped
// (little-endian export), so they go through aiSwap16 on load. On a hit the action ring is cleared,
// the art name is recorded (strlen -> unkB10, strcpy -> unkB00), and the
// entry's 0xC-byte action sub-entries are installed via aiActionStoreIndexedBytes.
// sel doubles as the lookup id throughout: retail keeps it in one
// callee-saved register, re-derived to 0x70/0x65/0x63 as the walk proceeds.
void cf::CAIAction::installArts(u32 sel, u32 want) {
    cf::CAIActionTable* table = gAIActionTable;
    u16 count = aiSwap16(table->count);
    const cf::CAIActionTableEntry* e = table->entries;
    const cf::CAIActionTableEntry* p;

    if (sel == 0) {
        // Faction default: party bit 2 picks set 0x70, bit 4 picks set 0x65,
        // keyed by the party's arts id.
        u32 flags = unkB14->unk64;
        if (flags & 0x2)
            sel = 0x70;
        else if (flags & 0x4)
            sel = 0x65;
        if (sel != 0) {
            int i = 0;
            CAIActionEntry* p = entries;
            while (i < 0xA0) {
                std::memset(p, 0, sizeof(CAIActionEntry));
                p++;
                i++;
            }
            for (int k = 0; k < count; k++) {
                u16 arts = aiSwap16(e->artsId);
                if (e->id == sel && arts == unkB14->unk8C_3) {
                    char name[0x11];
                    std::memcpy(name, e->name, 0x10);
                    name[0x10] = 0;
                    unkB10 = std::strlen(name);
                    std::strcpy((char*)&unkB00, name);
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
            unkB10 = std::strlen(name);
            std::strcpy((char*)&unkB00, name);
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
