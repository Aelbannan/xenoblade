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

// Picks the next AI action for the owning actor into `out`; returns 1 when an
// action is ready to run. A held trailer (flag 0x20, or the 0x806 state)
// is re-dispatched first. Otherwise the queued ring entries are scanned:
// a ready entry (timer run down and its tag dispatch accepted) is consumed,
// stale ones are dropped, and when nothing is pending the 160-entry action
// table is judged and the hits are appended to the ring.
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
        if (cur->entry.b9 == 0 && unkB14->CActorParam_getBattleStats()->unk4 == 0)
            rebootAction();
        if (cur->unk1C == 8)
            rebootAction();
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
                u32 kind = s->unk1C;
                if (kind - 6 <= 6 || ((flags & 4) && kind != 3)) {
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

    // Two gate pairs: (a0,b0)=(e5,e6), (a1,b1)=(e7,e8); dispatch on a[i].
    u32 a[2];
    u32 b[2];
    a[0] = e[5]; b[0] = e[6];
    a[1] = e[7]; b[1] = e[8];

    for (int i = 0; i < 2; i++) {
        int k = (int)a[i];
        if (k < 0 || k > 0x4F)
            continue;
        switch (k) {
        case 7: {
            // State-tag probe must be accepted by the handler.
            u32 v;
            u32* p = (u32*)unkB14->CActorState::unk4->getStateData();
            v = *p;
            if (testActorStatus(p, &v, 0x800) == 0)
                return 0;
            break;
        }
        case 9:
            if ((ring.unk4 & 1) == 0)
                return 0;
            break;
        case 4: case 5: case 6: {
            // Enumerator limit gate (selector 0x20 normally / 0x8000 on flag).
            bool fail;
            {
                CfEnumListHolder h;
                u32 sel = (unkB14->unk64 & 4) ? 0x8000 : 0x20;
                h.get()->startEnumObjects(sel, 0x800);
                cf::CfObjEnumList* it = h.get();
                if (k == 4)
                    fail = (b[i] != it->mObjList.mCount);
                else if (k == 5)
                    fail = (it->mObjList.mCount < b[i]);
                else
                    fail = (it->mObjList.mCount > b[i]);
            }
            if (fail)
                return 0;
            break;
        }
        case 1: case 2: case 3: {
            // Same gate with inverted selector and keys 1..3.
            bool fail;
            {
                CfEnumListHolder h;
                u32 sel = (unkB14->unk64 & 4) ? 0x20 : 0x8000;
                h.get()->startEnumObjects(sel, 0x800);
                cf::CfObjEnumList* it = h.get();
                if (k == 1)
                    fail = (b[i] != it->mObjList.mCount);
                else if (k == 2)
                    fail = (it->mObjList.mCount < b[i]);
                else
                    fail = (it->mObjList.mCount > b[i]);
            }
            if (fail)
                return 0;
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
        case 0x1C: case 0x19 + 4: { // 0x1C..0x27
            if (k > 0x27)
                break;
            void* artsSet = ((cf::CActorParam*)party)->CActorParam_getArtsSet();
            void* artsParam = lookupArtsParamById(artsSet, k - 0x1C);
            if (canAIUseArts(artsParam, party, 0) == 0)
                return 0;
            break;
        }
        case 0x28: case 0x29: case 0x2A: {
            // Count active sub-gates and compare against the pair value.
            int cnt = 0;
            if (isPcEffectSlotActive(0))
                cnt++;
            if (isPcEffectSlotActive(1))
                cnt++;
            if (isPcEffectSlotActive(2))
                cnt++;
            bool fail;
            if (k == 0x28)
                fail = (cnt != (int)b[i]);
            else if (k == 0x29)
                fail = (cnt < (int)b[i]);
            else
                fail = (cnt > (int)b[i]);
            if (fail)
                return 0;
            break;
        }
        case 0x2B: case 44: case 45: case 46: case 47: case 48: case 49:
        case 50: case 51: case 52: case 53: case 54: case 55:
            // World-state id must equal key-46.
            if ((u16)getReloadParam0() != (u32)(k - 0x2E))
                return 0;
            break;
        case 0x3E: {
            // Character category must match.
            cf::CtrlObjectParamEntry* ch = CtrlObjectParam_GetCharEntry(unkB14->unk8C_3);
            if (ch->getCurrentRowKey() != b[i])
                return 0;
            break;
        }
        case 0x3F: {
            // BDAT column byte-3 comparison via the select table.
            cf::CtrlObjectParamEntry* ch = CtrlObjectParam_GetCharEntry(unkB14->unk8C_3);
            u16 v = ch->field_02[4];
            if (CItem_getNameIdFromFam(v)) {
                u32 col = getBdatStringColumnValue((void*)::cf::CfBdat::spItmEquipListFileData,
                                                    (const char*)&lbl_eu_80501968[1]);
                if ((u32)(u8)col - 3 != b[i])
                    return 0;
            }
            break;
        }
        case 0x40: case 0x41: {
            // Turn-counter window; inner dispatch keyed on 0x40/0x41 only.
            if (k == 0x40) {
                if (*(s32*)&((cf::CBattleManager*)cf::CBattleManager::getInstance())->unk194
                    < (s32)b[i] * 10)
                    return 0;
            } else if (k == 0x41) {
                if (*(s32*)&((cf::CBattleManager*)cf::CBattleManager::getInstance())->unk194
                    > (s32)b[i] * 10)
                    return 0;
            }
            break;
        }
        case 0x42:
            if (unkB14->unkB18 != 0)
                return 0;
            if ((unkB14->ring.unk4 & 0x10) != 0)
                return 0;
            break;
        case 0x43:
            if (unkB14->unkB18 != 0)
                return 0;
            break;
        case 0x44:
            if ((unkB14->ring.unk4 & 0x10) != 0)
                return 0;
            break;
        case 0x45: case 0x46: case 0x47: {
            // Element-row gate; inner dispatch keyed on 0x45/46/47 only.
            if (!(unkB14->unk64 & 4))
                return 0;
            cf::CfObjectEne* obj = getEffOwner__(unkB14);
            void* elem = CPartsChange_FindActorById(CPartsChange_GetActorTable(),
                                       obj->field_0x45c0);
            if (elem == 0)
                return 0;
            s16 ev = ((CAIElemA4View*)elem)->fieldA2;
            if (k == 0x45) {
                if (ev != (s16)b[i])
                    return 0;
            } else if (k == 0x46) {
                if (ev < (s16)b[i])
                    return 0;
            } else if (k == 0x47) {
                if (ev > (s16)b[i])
                    return 0;
            }
            break;
        }
        case 0x4E: case 0x4F: {
            // Attack-slot accumulator window; inner keys 0x4E/0x4F only.
            u32 acc = 0;
            if (((cf::CActorParam*)party)->CBattleState_isStatusActive(0x8D))
                acc = *(u32*)((cf::CActorParam*)party)->CBattleState_findStatusEntry(0x8D);
            s32 probe = (s32)(uintptr_t)((cf::CActorParam*)party)->CActorParam_getStatusTable();
            if (probe != 0) {
                s32 val;
                if (IdTable_GetSum(((cf::CActorParam*)party)->CActorParam_getStatusTable(), 0x57, &val))
                    acc += (u32)val;
            }
            if (k == 0x4E) {
                if (acc >= b[i])
                    return 0;
            } else if (k == 0x4F) {
                if (acc <= b[i])
                    return 0;
            }
            break;
        }
        default:
            break;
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

    // Final dispatch on the action class byte (result byte 0xD).
    u8 d = out->entry.b9;
    if (d == 1)
        return 1;
    if ((6 <= d && d <= 0x10) || (0x21 <= d && d <= 0x26) || (0x36 <= d && d <= 0x39)
        || d == 0 || d >= 0x59)
        return 0;

    if (d == 4) {
        // Vision exclusion sweep + arts-slot lottery with power gates.
        cf::CBattleManager* bm = (cf::CBattleManager*)cf::CBattleManager::getInstance();
        cf::CVisionSub* vision = bm->CBattleMan_FetchVisionObj();
        if (vision != 0 && !(unkB14->unk64 & 2)
            && vision->field_00 != unkB14->field_0x74 && !(vision->field_824 & 0x20000))
            return 0;

        // Sweep the enumerator: every tagged member must pass the move probe.
        if (!(unkB14->unk64 & 2)) {
            CfEnumListHolder h;
            h.get()->startEnumObjects(0x20, 0x800);
            for (u32 i = 0; i < h.get()->mObjList.mCount; i++) {
                cf::CfObjectActor* obj = MapFx_ResolveOwner(h.get()->getObjectAt(i));
                if (obj == 0)
                    continue;
                u32 v;
                u32* p = (u32*)obj->CActorState::unk4->getStateData();
                v = *p;
                if (testActorStatus(p, &v, 0x1F) != 0) {
                    return 0;
                }
                void* mo = (u8*)obj + 0x3E9C;
                s32 mv = ((s32(*)(void*, u32)) *(void**)((u8*)mo + 0xC)) (mo, 0x800);
                if (mv != 0) {
                    return 0;
                }
            }
        }

        if (((cf::CActorParam*)party)->CBattleState_isStatusActive(0xC) != 0)
            return 0;
        if (((cf::CActorParam*)party)->CBattleState_isStatusActive(0xCB) != 0)
            return 0;

        // Collect usable arts slot indices.
        u32 buf[8];
        u32 count = 0;
        for (u32 j = 0; j < 8; j++) {
            cf::CArtsSet* set = ((cf::CActorParam*)party)->CActorParam_getArtsSet();
            if (set->getArtsSlotAtCnt(j)) {
                buf[count] = j;
                count++;
            }
        }
        if (count == 0)
            return 0;

        // Weighted random pick over count*100 tickets.
        int idx = (int)(rand() % (count * 100) / 100);
        out->unk12 = (s16)buf[idx];
        if (out->unk18 == 0) {
            cf::CArtsSet* set = ((cf::CActorParam*)party)->CActorParam_getArtsSet();
            if (set->getArtsSlotAtCnt(idx)) {
                out->unk18 = ((cf::CActorParam*)party)->CActorParam_getArtsSet()->getArtsParamByIdx(idx);
            }
        }

        cf::CArtsParam* param = (cf::CArtsParam*)out->unk18;
        if (param == 0)
            return 0;
        if (((cf::CActorParam*)party)->CBattleState_isStatusActive(0x117) != 0 && isBattleEventKind3(param->unk48) != 0)
            return 0;
        if (((cf::CActorParam*)party)->CBattleState_isStatusActive(0x2F) == 0 && param->unk80 - out->unk14 > 0.0f)
            return 0;
        if (((cf::CActorParam*)party)->CBattleState_isStatusActive(0x30) == 0 && !(((cf::CActorParam*)party)->CActorParam_getHitCharge() >= 0.0f))
            return 0;
        if (((cf::CActorParam*)party)->CBattleState_isStatusActive(0x31) == 0
            && !((f64)(s16)param->unk34 <= (f64)((cf::CActorParam*)party)->CActorParam_getArtsGauge()))
            return 0;
        return 1;
    }

    if (d == 5) {
        // State probe + arts-slot-2 parameter fetch.
        u32 v;
        u32* p = (u32*)unkB14->CActorState::unk4->getStateData();
        v = *p;
        if (testActorStatus(p, &v, 6) == 0)
            return 0;
        if (((cf::CActorParam*)party)->CBattleState_isStatusActive(0xCC) != 0)
            return 0;
        int idx = d - 5; // always 0 here
        cf::CArtsSet* set = ((cf::CActorParam*)party)->CActorParam_getArtsSet();
        if (set->getArtsSlotRC(2, idx) == 0)
            return 0;
        ((cf::CActorParam*)party)->CActorParam_getArtsSet()->getArtsParamRC2(idx, 2);
        return 1;
    }

    if (d == 2 || d == 3 || d == 0x54 || d == 0x55) {
        // 0xCA list check + result slot reset.
        if (((cf::CActorParam*)party)->CBattleState_isStatusActive(0xCA) != 0)
            return 0;
        out->unk12 = -1;
        return 1;
    }

    if (d >= 0x11 && d <= 0x20) {
        // Scan arts list for a category match, then full gate chain.
        if (((cf::CActorParam*)party)->CBattleState_isStatusActive(0xC) != 0)
            return 0;
        if (((cf::CActorParam*)party)->CBattleState_isStatusActive(0xCB) != 0)
            return 0;
        out->unk12 = -1;
        int want = d - 0x11;
        int sel = -1;
        for (int j = 0; j < 0x10; j++) {
            cf::CArtsSet* set = ((cf::CActorParam*)party)->CActorParam_getArtsSet();
            if (getArtsSlotByFlatIdx(set, j)) {
                cf::CArtsParam* p = ((cf::CActorParam*)party)->CActorParam_getArtsSet()->getArtsParamByIdx(j);
                if (p->unk77 == want) {
                    out->unk12 = (s16)j;
                    sel = j;
                    break;
                }
            }
        }
        if (out->unk12 == -1)
            return 0;

        if (!getArtsSlotByFlatIdx(((cf::CActorParam*)party)->CActorParam_getArtsSet(), sel))
            return 0;
        cf::CArtsParam* param = ((cf::CActorParam*)party)->CActorParam_getArtsSet()->getArtsParamByIdx(sel);
        if (((cf::CActorParam*)party)->CBattleState_isStatusActive(0x117) != 0 && isBattleEventKind3(param->unk48) != 0)
            return 0;
        if (ArtsGateClear(param, party, 0x200) == 0)
            return 0;
        if (((cf::CActorParam*)party)->CBattleState_isStatusActive(0x2F) == 0) {
            if (!(param->unk48 == 0xEB && ((cf::CActorParam*)party)->CBattleState_isStatusActive(0xEB) != 0)
                && param->unk80 - out->unk14 > 0.0f)
                return 0;
        }
        if (((cf::CActorParam*)party)->CBattleState_isStatusActive(0x30) == 0 && !(((cf::CActorParam*)party)->CActorParam_getHitCharge() >= 0.0f))
            return 0;
        if (((cf::CActorParam*)party)->CBattleState_isStatusActive(0x31) == 0
            && !((f64)(s16)param->unk34 <= (f64)((cf::CActorParam*)party)->CActorParam_getArtsGauge()))
            return 0;

        // Vision exclusion, relaxed when either flag bit is set.
        cf::CBattleManager* bm = (cf::CBattleManager*)cf::CBattleManager::getInstance();
        cf::CVisionSub* vision = bm->CBattleMan_FetchVisionObj();
        if (vision != 0 && !(unkB14->unk64 & 2)
            && !(param->unk78 & 0x8000)
            && vision->field_00 != unkB14->field_0x74 && !(vision->field_824 & 0x20000))
            return 0;
        return 1;
    }

    if ((d >= 0x27 && d <= 0x34) || d == 0x53)
        return ((cf::CActorParam*)party)->CBattleState_isStatusActive(6) == 0;

    if (d == 0x35) {
        // Pair-flag + unlock + turn-count gate chain.
        cf::CfObjectActor* obj = MapFx_ResolveOwner(findObjectById((int)out->unk00));
        if (obj != 0 && !(((cf::CfObjectActor*)obj)->unk64 & 2))
            return 0;
        if (!(unkB14->unk64 & 2))
            return 0;
        if (*(s32*)&((cf::CBattleManager*)cf::CBattleManager::getInstance())->unk194 < 0x64)
            return 0;
        return CtrlRemote_TouchBitByArg(0x335f) != 0;
    }

    if (d >= 0x3A && d <= 0x3C) {
        // Pair flag gate; key 0x3B adds a target-tag probe and requires the
        // 0x335f unlock to be CLEAR.
        if (!(unkB14->unk64 & 2))
            return 0;
        if (d != 0x3B)
            return 1;
        cf::CfObjectActor* obj = MapFx_ResolveOwner(findObjectById((int)out->unk00));
        if (obj != 0) {
            u32 v;
            u32* p = (u32*)obj->CActorState::unk4->getStateData();
            v = *p;
            if (testActorStatus(p, &v, 0x1A) != 0)
                return 0;
        }
        return CtrlRemote_TouchBitByArg(0x335f) == 0;
    }

    if (d == 0x3D || d == 0x3E) {
        // Chained list checks (0x111 only on 0x3D, 0x112 only on 0x3E).
        if (!(unkB14->unk64 & 2))
            return 0;
        if (d == 0x3D && ((cf::CActorParam*)party)->CBattleState_isStatusActive(0x111) != 0)
            return 0;
        if (d == 0x3E && ((cf::CActorParam*)party)->CBattleState_isStatusActive(0x112) != 0)
            return 0;
        return ((cf::CActorParam*)party)->CBattleState_isStatusActive(0x117) == 0;
    }

    if (d >= 0x56 && d <= 0x58) {
        // Attack-slot pick with parameter fetch.
        if (((cf::CActorParam*)party)->CBattleState_isStatusActive(0xCA) == 0)
            return 0;
        int idx = d - 0x56;
        void* set = ((cf::CActorParam*)party)->CActorParam_getArtsSlotIds();
        if (*(u16*)((u8*)set + idx * 2) == 0)
            return 0;
        out->unk18 = getAtkParam(((cf::CActorParam*)party)->CActorParam_getArtsSlotIds(), idx);
        out->unk12 = (s16)idx;
        return 1;
    }

    return 1; // 0x3F..0x52
}
// Aim point of an object: its 0x64 position sample when it has one,
// otherwise one unit above its position.
// Ticket draw over n weighted entries (100 tickets each).
static inline int aiLottery(int tickets) {
    return rand() % tickets / 100;
}

static inline ml::CVec3 aiAimPoint(cf::CfObject* obj) {
    nw4r::math::MTX34* m = obj->CfObject_getPosSample(0x64);
    if (m != 0)
        return ml::CVec3(m->_03, m->_13, m->_23);
    return *obj->CfObject_getPosVector() + ml::CVec3(0.0f, 1.0f, 0.0f);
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
        if (obj == 0 || !(obj->unk64 & 2)) {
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
        if (obj == 0 || !(obj->unk64 & 2)) {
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
        if (obj == 0 || !(obj->unk64 & 2)) {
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
        if (dist > obj->mColi.field_0x24[3] + *unkB14->CActorParam_UnkVirtualFunc75()) {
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
        if (-(*(f32*)unkB14->CActorParam_getMoveRate() * 0.5f) > angle
            || angle >= *(f32*)unkB14->CActorParam_getMoveRate() * 0.5f) {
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
                        idx = (s16)col + (s16)unkB14->CActorParam_getArtsSet()->unk0 * 8;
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
                            if (p->unk34 > unkB14->CActorParam_getArtsGauge()) {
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
                        in->unk0D = 4;
                        idx = (s16)col + (s16)unkB14->CActorParam_getArtsSet()->unk0 * 8;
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
                        idx = (s16)col + (s16)unkB14->CActorParam_getArtsSet()->unk0 * 8;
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
                ml::CVec3 from = aiAimPoint(unkB14);
                ml::CVec3 to = aiAimPoint(obj);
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
    if (tgt != 0 && tgt->unk3C != 3 && tgt->unk3C != 4) {
        in->unk10 = in->unk10 | 0x400;
    } else {
        // Action-class filter: bytes 0xCB..0xCD or the 0x3B sentinel also
        // request the 0x400 flag.
        u8 byteD = in->unk0D;
        u8 sum = byteD + 0xCB;
        if (sum <= 2 || byteD == 0x3B)
            in->unk10 = in->unk10 | 0x400;
    }

    if (in->unk06 == 0x25) {
        result = in->unk00;
        return result;
    }

    // CAIAction::queryHandle returns the primary handle; on success one of the three
    // sub-cases (1/2/3 by target unk5C) refines it.
    result = queryHandle(in);

    tgt = in->unk18;
    if (tgt != 0) {
        s16 which = tgt->unk5C;
        if (which == 1) {
            if (result != 0) {
                cf::CfObjectActor* obj = MapFx_ResolveOwner(findObjectById((int)result));
                if (obj == 0) {
                    return 0;
                }
                // Cross-pair exclusion: party bit 2 (0x2) blocks when the
                // candidate has bit 4 (0x4), and vice versa; otherwise take
                // the move object's own vtable slot 0x4C result.
                cf::CfObjectActor* party = unkB14;
                u32 mf = party->unk64;
                u32 of = obj->unk64;
                if (!((mf & 2) && (of & 4)) && !((mf & 4) && (of & 2))) {
                    result = party->CObjectParam_getSelfObjectId();
                }
            }
        } else if (which == 2) {
            cf::CfObjectActor* party = unkB14;
            u32 v = party->field_0x74;
            if (result != v)
                result = v;
        } else if (which == 3) {
            if (result != 0) {
                cf::CfObjectActor* obj = MapFx_ResolveOwner(findObjectById((int)result));
                if (obj == 0) {
                    return 0;
                }
                // Same-pair exclusion: matching bits suppress the fallback.
                cf::CfObjectActor* party = unkB14;
                u32 mf = party->unk64;
                u32 of = obj->unk64;
                if (!((mf & 2) && (of & 2)) && !((mf & 4) && (of & 4))) {
                    result = party->field_0x74;
                }
            }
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
static f32 mlAbs(f32 x) { return x < 0.0f ? -x : x; }

// moveBase = unkB14 + 0x3E9C; retail pattern is lwzu on the base+0x3E9C,
// so the vtable call always targets (base + 0x3E9C) even when base is 0.
static inline void* aiMoveBaseSelfId(cf::CfObjectActor* party) {
    return (void*)(uintptr_t)party->CObjectParam_getSelfObjectId();
}

u32 cf::CAIAction::dispatchAct(const void* cmd) {
    const void* c = cmd;

    s32 op = (s32)((const u8*)c)[7];  // dispatch key A -- the "command"
    s32 sel = (s32)((const u8*)c)[8]; // dispatch key B -- the "selector"
    u32 countBefore;
    u32 result = 0;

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
            if (!(unkB14->unk64 & 0x4))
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
        s32 want = (s32)sel - 13;
        while (node) {
            if (want == (s32)(u16)*(u16*)((u8*)node + 0x8C)) {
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
        if (!(unkB14->unk64 & 0x4))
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
                  ((cf::CActorParam*)obj)->CActorParam_getActorType() == (s32)(op - 151)))
                aiListClear(holder.get());
        }
        break;
    }

    case 1: {
        void* obj;
        if (!unkB14->CBattleState_isStatusActive(0x11)) {
            aiListClear(holder.get());
            obj = unkB14->CActorParam_findMaxGaugeEntry();
            if (obj == 0) {
                obj = aiMoveBaseSelfId(unkB14);
                cf::CfObjectActor* v = MapFx_ResolveOwner(findObjectById((int)(uintptr_t)obj));
                if (v == 0)
                    goto fallback1;
                if (((cf::CActorParam*)v)->CActorParam_isBattleLocked() != 0)
                    goto fallback1;
                if (v != 0)
                    goto done1;
            fallback1:
                if (unkB14->unk64 & 0x2)
                    obj = (void*)(uintptr_t)((cf::CObjectParam*)cf::CfGameManager::getPlayer(0))->CObjectParam_getSelfObjectId();
            }
        done1:
            holder.get()->appendObjectById((u32)(uintptr_t)obj);
        }
        break;
    }

    case 2: {
        void* obj;
        if (!unkB14->CBattleState_isStatusActive(0x11)) {
            aiListClear(holder.get());
            obj = unkB14->CActorParam_findMinGaugeEntry();
            if (obj == 0) {
                obj = aiMoveBaseSelfId(unkB14);
                cf::CfObjectActor* v = MapFx_ResolveOwner(findObjectById((int)(uintptr_t)obj));
                if (v == 0)
                    goto fallback2;
                if (((cf::CActorParam*)v)->CActorParam_isBattleLocked() != 0)
                    goto fallback2;
                if (v != 0)
                    goto done2;
            fallback2:
                if (unkB14->unk64 & 0x2)
                    obj = (void*)(uintptr_t)((cf::CObjectParam*)cf::CfGameManager::getPlayer(0))->CObjectParam_getSelfObjectId();
            }
        done2:
            holder.get()->appendObjectById((u32)(uintptr_t)obj);
        }
        break;
    }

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
            void* obj = slot ? MapFx_ResolveOwner(slot->object) : 0;
            if (!obj)
                slot->field_18 = slot->field_18 | 0x70;
            else if (((cf::CActorParam*)obj)->CBattleState_isStatusActive(0x117))
                slot->field_18 = slot->field_18 | 0x70;
            else if (((cf::CBattleState*)(&((u8*)obj)[8]))->CBattleState_isStatusActive(0x6E))
                goto final177;
            else if (((cf::CBattleState*)((u8*)((unsigned long)obj + 8)))->CBattleState_isStatusActive(0x6F))
                goto final177;
            else if (((cf::CBattleState*)((u8*)((unsigned int)obj + 8)))->CBattleState_isStatusActive(0x70))
                goto final177;
            else if (((cf::CBattleState*)((u8*)obj + 0x8))->CBattleState_isStatusActive(0x71))
                goto final177;
            else
                slot->field_18 = slot->field_18 | 0x70;
        final177:
            if (op == 178) {
                if (!(*(u32*)((u8*)obj + 0x3374) & 0x40000))
                    slot->field_18 = slot->field_18 | 0x70;
            } else if (*(u32*)((u8*)obj + 0x3374) & 0x40000) {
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
            void* obj = slot ? MapFx_ResolveOwner(slot->object) : 0;
            if (!obj) {
                slot->field_18 = slot->field_18 | 0x70;
            } else if (op == 135) {
                if (*(u32*)((u8*)obj + 0x1530) == 0)
                    slot->field_18 = slot->field_18 | 0x70;
            } else if (op == 136) {
                if (*(u32*)((u8*)obj + 0x1530) != 0)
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
    u8 b5  = qb[5];   // 2nd switch key (0..178)
    u8 b6  = qb[6];   // 1st switch key
    u8 b9  = qb[9];
    u8 b10 = qb[10];
    u8 b11 = qb[11];
    u8 b12 = qb[12];
    u32 result = 0;
    u32 savedCount = 0;

    CfEnumListHolder it;

    // ---- first switch: action class ---------------------------------------
    if (b6 == 2) {
        // +0x605C
        it.get()->appendObjectById(unkB14->field_0x74);
    } else if (b6 == 7 || b6 == 9) {
        // +0x6084
        u32 filter = (unkB14->unk64 & 0x4) ? 0x80000000 : 32;
        it.get()->startEnumObjects(filter, 0);
    } else if (b6 == 8) {
        // +0x60BC : filter, then mark the entry whose object is this, commit.
        u32 filter = (unkB14->unk64 & 0x4) ? 0x80000000 : 32;
        cf::CfObjEnumList* list = it.get();
        list->startEnumObjects(filter, 0);
        for (u32 i = 0; i < list->mObjList.mCount; i++) {
            cf::CfObjEnumList::sObjInfo* e = list->getEntryAt(i);
            void* obj = e ? MapFx_ResolveOwner(e->object) : 0;
            if (obj == 0) continue;
            if (obj != unkB14) continue;
            e->field_18 = e->field_18 | 0x70;
            break;
        }
        it.get()->removeMarked();
    } else if (b6 >= 14 && b6 <= 21) {
        // +0x6178 : scan singleton node list (reslist at +0xB28) for tag b6-13
        getInstance();                       // singleton acquire (retail discards result)
        void* node = firstReslistB28();
        while (node != 0) {
            if (*(u16*)((u8*)node + 0x8C) == (u16)(b6 - 13)) {
                it.get()->appendObjectById(*(u32*)((u8*)node + 0x74));
                break;
            }
            getInstance();
            node = nextReslistB28((cf::CfObject*)node);
        }
    } else if (b6 == 13) {
        // +0x61D0 : battle vision object's field +4
        cf::CVisionSub* vision = cf::CBattleManager::getInstance()->CBattleMan_FetchVisionObj();
        if (vision != 0 && vision->field_04 != 0) {
            it.get()->appendObjectById(vision->field_04);
        }
    } else {
        // +0x6200 default
        if (unkB14->CBattleState_isStatusActive(274)) {
            void* tag = unkB14->CBattleState_findStatusEntry(274);
            it.get()->appendObjectById(*(u32*)((u8*)tag + 0x10));
        } else if (b6 <= 34) {
            // ---- sub-switch (jumptable_eu_8052F1AC, 35 entries 0..34) ----
            switch (b6) {
            case 0: case 2: case 3: case 7: case 8: case 9:
            case 13: case 14: case 15: case 16: case 17: case 18:
            case 19: case 20: case 21: case 22: case 23: case 24:
            case 25: case 26: case 27: case 28: case 29: case 30:
            case 31: case 32: case 33:
                break;  // -> +0x66F0 (no-op case)

            case 1:
            case 10: {
                // +0x6410
                if (unkB14->CBattleState_isStatusActive(17)) {
                    void* tag = unkB14->CBattleState_findStatusEntry(17);
                    it.get()->appendObjectById(*(u32*)((u8*)tag + 0x10));
                    break;
                }
                if (unkB18 != 0) {
                    cf::CfObjectActor* obj = MapFx_ResolveOwner(findObjectById((int)unkB18));
                    if (obj != 0 && ((cf::CActorParam*)obj)->CActorParam_isBattleLocked() == 0) {
                        it.get()->appendObjectById(unkB18);
                    } else {
                        unkB18 = 0;
                    }
                    break;
                }
                // +0x64A4
                {
                    u32 filter = (unkB14->unk64 & 0x4) ? 32 : 0x80000000;
                    cf::CfObjEnumList* list = it.get();
                    list->startEnumObjects(filter, 0x800);
                    if (list->mObjList.mCount != 0) {
                        void* id = (void*)(uintptr_t)unkB14->CObjectParam_getSelfObjectId();
                        it.get()->appendObjectById((u32)(uintptr_t)id);
                    }
                }
                break;
            }

            case 4:
                // +0x6510
                it.get()->startEnumObjects(16, 0);
                break;

            case 5: {
                // +0x6528 : secondary holder; filter; add move target of first
                //           entry's second word.
                {
                    CfEnumListHolder it2;
                    cf::CfObjEnumList* l2 = it2.get();
                    l2->startEnumObjects(16, 0);
                    if (l2->mObjList.mCount != 0) {
                        void* base = l2->getObjectAt(0);   // entries[0][1]
                        if (base) base = (u8*)base - 0x3E9C;
                        u32 id = (u32)(uintptr_t)((cf::CObjectParam*)((u8*)base + 0x3E9C))->CObjectParam_getSelfObjectId();
                        it.get()->appendObjectById(id);
                    }
                }
                break;
            }

            case 6: {
                // +0x6260
                if (unkB14->CBattleState_isStatusActive(17)) {
                    void* tag = unkB14->CBattleState_findStatusEntry(17);
                    it.get()->appendObjectById(*(u32*)((u8*)tag + 0x10));
                    break;
                }
                if (unkB18 != 0) {
                    cf::CfObjectActor* obj = MapFx_ResolveOwner(findObjectById((int)unkB18));
                    if (obj != 0 && ((cf::CActorParam*)obj)->CActorParam_isBattleLocked() == 0) {
                        it.get()->appendObjectById(unkB18);
                    } else {
                        unkB18 = 0;
                    }
                    break;
                }
                // +0x62F4 battle-object dance
                {
                    u32 id = (u32)(uintptr_t)unkB14->CObjectParam_getSelfObjectId();
                    cf::CfObjectActor* obj = MapFx_ResolveOwner(findObjectById((int)id));
                    if (obj == 0 || ((cf::CActorParam*)obj)->CActorParam_isBattleLocked() != 0) {
                        u32 filter = (unkB14->unk64 & 0x4) ? 32 : 0x80000000;
                        it.get()->startEnumObjects(filter, 0x800);
                        break;
                    }
                    if (unkB14->unk64 & 0x2) {
                        if (obj->unk64 & 0x2) break;
                        u32 id2 = (u32)(uintptr_t)unkB14->CObjectParam_getSelfObjectId();
                        it.get()->appendObjectById(id2);
                        break;
                    }
                    if (obj->unk64 & 0x4) break;
                    u32 id3 = (u32)(uintptr_t)unkB14->CObjectParam_getSelfObjectId();
                    it.get()->appendObjectById(id3);
                }
                break;
            }

            case 11: {
                // +0x65A8 : filter + add move targets of every list-3 entry
                {
                    CfEnumListHolder it3;
                    cf::CfObjEnumList* l3 = it3.get();
                    u32 filter = (unkB14->unk64 & 0x4) ? 0x80000000 : 32;
                    l3->startEnumObjects(filter, 0);
                    u32 id0 = (u32)(uintptr_t)unkB14->CObjectParam_getSelfObjectId();
                    it.get()->appendObjectById(id0);
                    for (u32 i = 0; i < l3->mObjList.mCount; i++) {
                        void* base = l3->getObjectAt(i);
                        if (base) base = (u8*)base - 0x3E9C;
                        if (base != unkB14) {
                            u32 id = (u32)(uintptr_t)((cf::CObjectParam*)((u8*)base + 0x3E9C))->CObjectParam_getSelfObjectId();
                            it.get()->appendObjectById(id);
                        }
                    }
                }
                break;
            }

            case 12: {
                // +0x6680
                cf::CVisionSub* vision = cf::CBattleManager::getInstance()->CBattleMan_FetchVisionObj();
                if (vision != 0 && vision->field_00 != 0) {
                    it.get()->appendObjectById(vision->field_00);
                }
                break;
            }

            case 34:
                // +0x66B0 : filter + queue "0x1000" action
                {
                    u32 filter = (unkB14->unk64 & 0x4) ? 32 : 0x80000000;
                    cf::CfObjEnumList* list = it.get();
                    list->startEnumObjects(filter, 0x800);
                    it.get()->filterActorStatus(0x1000, 0);
                }
                break;
            }
        }
    }

    // ---- second switch setup (+0x66F0) ------------------------------------
    {
        cf::CfObjEnumList* list = it.get();
        if (list->mObjList.mCount == 0) {
            return 0;
        }
        savedCount = list->mObjList.mCount;   // retail keeps it in r22
    }

    if (b5 <= 178) {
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
            void* battleObj = unkB14->CActorParam_findMaxGaugeEntry();
            u32 id = 0;
            if (battleObj != 0) {
                id = (u32)(uintptr_t)unkB14->CObjectParam_getSelfObjectId();
                cf::CfObjectActor* obj = MapFx_ResolveOwner(findObjectById((int)id));
                if (obj == 0 || ((cf::CActorParam*)obj)->CActorParam_isBattleLocked() != 0) {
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
            void* battleObj = unkB14->CActorParam_findMinGaugeEntry();
            u32 id = 0;
            if (battleObj != 0) {
                id = (u32)(uintptr_t)unkB14->CObjectParam_getSelfObjectId();
                cf::CfObjectActor* obj = MapFx_ResolveOwner(findObjectById((int)id));
                if (obj == 0 || ((cf::CActorParam*)obj)->CActorParam_isBattleLocked() != 0) {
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
        case 74:  it.get()->filterBattleStatus(306, 0); break;
        case 75: case 76: case 77: case 78: case 79: case 80:
            // +0x6C14
            it.get()->filterBattleStatus(b5 + 238, 0);
            break;
        case 81:  it.get()->filterBattleStatus(305, 0); break;
        case 82: case 83: case 84: case 85: case 86: case 87:
            // +0x6C2C
            it.get()->filterBattleStatus(b5 + 237, 0);
            break;
        case 88:  it.get()->filterBattleStatus(306, 0); break;
        case 89:  it.get()->filterBattleStatus(206, 0); break;
        case 90:
            // +0x6C5C
            it.get()->filterBattleStatus(207, 208, 0);
            break;
        case 91:  it.get()->filterBattleStatus(209, 0); break;
        case 94:  it.get()->filterBattleStatus(248, 0); break;
        case 95:  it.get()->filterBattleStatus(52, 0);  break;
        case 96:  it.get()->filterBattleStatus(54, 0);  break;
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
        case 129: it.get()->filterBattleStatus(305, 2); break;
        case 130: it.get()->filterBattleStatus(306, 2); break;
        case 131: it.get()->filterBattleStatus(273, 0); break;
        case 132: it.get()->filterBattleStatus(274, 0); break;
        case 133: it.get()->filterBattleStatus(273, 2); break;
        case 134: it.get()->filterBattleStatus(274, 2); break;
        case 171: it.get()->filterBattleStatus(235, 0); break;
        case 175: it.get()->filterBattleStatus(279, 2); break;

        case 135: case 136: {
            // +0x7184 : mark entries by obj->unk1528
            cf::CfObjEnumList* list = it.get();
            for (u32 i = 0; i < list->mObjList.mCount; i++) {
                cf::CfObjEnumList::sObjInfo* e = list->getEntryAt(i);
                cf::CfObjectActor* obj = e ? MapFx_ResolveOwner(e->object) : 0;
                if (obj == 0) {
                    if (e) e->field_18 = e->field_18 | 0x70;
                    continue;
                }
                if (b5 == 135) {
                    if (obj->unk1528 == 0) e->field_18 = e->field_18 | 0x70;
                } else {  // 136
                    if (obj->unk1528 != 0) e->field_18 = e->field_18 | 0x70;
                }
            }
            it.get()->removeMarked();
            break;
        }

        case 137: case 138: case 172: case 173: case 174: {
            // +0x723C : mark entries by obj state (vt[0x308]) and liveness
            cf::CfObjEnumList* list = it.get();
            for (u32 i = 0; i < list->mObjList.mCount; i++) {
                cf::CfObjEnumList::sObjInfo* e = list->getEntryAt(i);
                cf::CfObjectActor* obj = e ? MapFx_ResolveOwner(e->object) : 0;
                if (obj == 0 || ((cf::CActorParam*)obj)->CActorParam_isBattleLocked() == 0) {
                    if (e) e->field_18 = e->field_18 | 0x70;
                    continue;
                }
                int state = (int)(uintptr_t)((cf::CActorParam*)obj)->CActorParam_getStatusCount();
                if (b5 == 174) { if (state <= 3) e->field_18 = e->field_18 | 0x70; }
                else if (b5 == 137) { if (state <= 2) e->field_18 = e->field_18 | 0x70; }
                else if (b5 == 173) { if (state != 2) e->field_18 = e->field_18 | 0x70; }
                else if (b5 == 138) { if (state >= 2) e->field_18 = e->field_18 | 0x70; }
                else if (b5 == 175) { if (state >= 1) e->field_18 = e->field_18 | 0x70; }
            }
            it.get()->removeMarked();
            break;
        }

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

        case 163: case 164: case 165: case 166: case 167:
        case 168: case 169: case 170: {
            // +0x7428
            cf::CfObjectActor* obj = (cf::CfObjectActor*)findObjB28ById((int)b5 - 163);
            if (obj != 0) {
                it.get()->filterNotTargeting(obj->field_0x74, 0);
            } else {
                cf::CfObjEnumList* list = it.get();
                list->mObjList.mCount = 0;
                list->mObjInfoCount = 0;
            }
            break;
        }

        case 176: case 177: case 178: {
            // +0x7038 : mark entries by tags 279/110..113 and unk3374
            cf::CfObjEnumList* list = it.get();
            for (u32 i = 0; i < list->mObjList.mCount; i++) {
                cf::CfObjEnumList::sObjInfo* e = list->getEntryAt(i);
                cf::CfObjectActor* obj = e ? MapFx_ResolveOwner(e->object) : 0;
                if (obj == 0) {
                    if (e) e->field_18 = e->field_18 | 0x70;
                    continue;
                }
                if (((cf::CActorParam*)obj)->CBattleState_isStatusActive(279)) { e->field_18 = e->field_18 | 0x70; continue; }
                if (((cf::CActorParam*)obj)->CBattleState_isStatusActive(110) &&
                    ((cf::CActorParam*)obj)->CBattleState_isStatusActive(111) &&
                    ((cf::CActorParam*)obj)->CBattleState_isStatusActive(112)) {
                    if (((cf::CActorParam*)obj)->CBattleState_isStatusActive(113)) { e->field_18 = e->field_18 | 0x70; continue; }
                }
                if (b5 == 178) {
                    if (!(obj->unk3374 & 0x1000)) e->field_18 = e->field_18 | 0x70;
                } else {  // 176, 177
                    if (!(obj->unk3374 & 0x1000)) {
                        e->field_18 = e->field_18 | 0x70;
                    } else if (((cf::CActorParam*)obj)->CBattleState_isStatusActive(16)) {
                        e->field_18 = e->field_18 | 0x70;
                    }
                }
            }
            it.get()->removeMarked();
            break;
        }
    }

    // ---- common tail (+0x7470) --------------------------------------------
    {
        cf::CVisionSub* vision = cf::CBattleManager::getInstance()->CBattleMan_FetchVisionObj();
        if (vision != 0 && vision->field_00 != unkB14->field_0x74) {
            // Retail packs the four q bytes into two u32 word-pairs in a
            // stack array {q9,q11} / {q10,q12} and iterates the pair twice:
            //   pair A: word = q[9]  (b9),  other/threshold = q[10] (b10)
            //   pair B: word = q[11] (b11), other/threshold = q[12] (b12)
            cf::CfObjEnumList* list = it.get();
            for (u32 pair = 0; pair < 2; pair++) {
                u32 word = (pair == 0) ? b9 : b11;
                u32 other = (pair == 0) ? b10 : b12;
                if (word == 0) continue;
                for (u32 i = 0; i < list->mObjList.mCount; i++) {
                    cf::CfObjEnumList::sObjInfo* e = list->getEntryAt(i);
                    cf::CfObjectActor* obj = e ? MapFx_ResolveOwner(e->object) : 0;
                    if (obj == 0) continue;
                    if (word - 17 > 60) continue;
                    switch (word) {  // jumptable_eu_8052EDEC, words 17..77
                    case 17: case 18: case 19: {
                        // +0x7528
                        cf::CfObject* target = obj;
                        f32 dist = unkB14->getDistTo(target);
                        if (dist <= (f32)other) {
                            int st = unkB14->getAngleState(target);
                            if (word == 17) { if ((st & 0xFF) != 1) e->field_18 = e->field_18 | 0x70; }
                            else if (word == 18) { if ((st & 0xFF) != 4) e->field_18 = e->field_18 | 0x70; }
                            else { if ((st & 0xFF) != 2) e->field_18 = e->field_18 | 0x70; }
                        } else {
                            e->field_18 = e->field_18 | 0x70;
                        }
                        break;
                    }
                    case 20: {
                        // +0x7620
                        f32 dist = unkB14->getDistTo(obj);
                        if (dist < (f32)other) e->field_18 = e->field_18 | 0x70;
                        break;
                    }
                    case 21: {
                        // +0x75D8
                        f32 dist = unkB14->getDistTo(obj);
                        if (dist >= (f32)other) e->field_18 = e->field_18 | 0x70;
                        break;
                    }
                    case 22: {
                        // +0x7740 (args swapped: state of obj vs this)
                        int st = obj->getAngleState(unkB14);
                        if ((st & 0xFF) != 1) e->field_18 = e->field_18 | 0x70;
                        break;
                    }
                    case 23: {
                        int st = obj->getAngleState(unkB14);
                        if ((st & 0xFF) != 4) e->field_18 = e->field_18 | 0x70;
                        break;
                    }
                    case 24: {
                        int st = obj->getAngleState(unkB14);
                        if ((st & 0xFF) != 2) e->field_18 = e->field_18 | 0x70;
                        break;
                    }
                    case 25: {
                        // +0x77DC : vt[0x328] returns struct; u16 flag bits
                        void* st = ((cf::CActorParam*)obj)->CActorParam_getBattleHitFlags();
                        if (*(u16*)st & 1) e->field_18 = e->field_18 | 0x70;
                        break;
                    }
                    case 26: {
                        void* st = ((cf::CActorParam*)obj)->CActorParam_getBattleHitFlags();
                        if (*(u16*)st & 4) e->field_18 = e->field_18 | 0x70;
                        break;
                    }
                    case 27: {
                        void* st = ((cf::CActorParam*)obj)->CActorParam_getBattleHitFlags();
                        if (*(u16*)st & 2) e->field_18 = e->field_18 | 0x70;
                        break;
                    }
                    case 60: {
                        // +0x786C : vt[0x108] value difference
                        int mine = (int)(uintptr_t)unkB14->CActorParam_getActorLevel();
                        int theirs = (int)(uintptr_t)((cf::CActorParam*)obj)->CActorParam_getActorLevel();
                        if (theirs - mine < (int)other) e->field_18 = e->field_18 | 0x70;
                        break;
                    }
                    case 61: {
                        int mine = (int)(uintptr_t)unkB14->CActorParam_getActorLevel();
                        int theirs = (int)(uintptr_t)((cf::CActorParam*)obj)->CActorParam_getActorLevel();
                        if (theirs - mine > (int)other) e->field_18 = e->field_18 | 0x70;
                        break;
                    }
                    case 72: {
                        // +0x7904 : reversed difference
                        int mine = (int)(uintptr_t)unkB14->CActorParam_getActorLevel();
                        int theirs = (int)(uintptr_t)((cf::CActorParam*)obj)->CActorParam_getActorLevel();
                        if (mine - theirs < (int)other) e->field_18 = e->field_18 | 0x70;
                        break;
                    }
                    case 73: {
                        int mine = (int)(uintptr_t)unkB14->CActorParam_getActorLevel();
                        int theirs = (int)(uintptr_t)((cf::CActorParam*)obj)->CActorParam_getActorLevel();
                        if (mine - theirs > (int)other) e->field_18 = e->field_18 | 0x70;
                        break;
                    }
                    case 74: {
                        // +0x76D4 : |selfVert - objVert| >= threshold
                        // Retail: fabs(f1,f0); frsp f1,f1  -> fabsf(). Use
                        // ml::math::abs (NW4R FAbs) per MWCC_CASES
                        // (fabs+frsp pair), NOT libc fabsf.
                        void* selfPos = unkB14->CfObject_getPosVector();
                        void* objPos  = ((cf::CfObjectActor*)obj)->CfObject_getPosVector();
                        f32 dz = *(f32*)((u8*)selfPos + 4) - *(f32*)((u8*)objPos + 4);
                        if (mlAbs(dz) >= (f32)other) e->field_18 = e->field_18 | 0x70;
                        break;
                    }
                    case 75: {
                        void* selfPos = unkB14->CfObject_getPosVector();
                        void* objPos  = ((cf::CfObjectActor*)obj)->CfObject_getPosVector();
                        f32 dz = *(f32*)((u8*)selfPos + 4) - *(f32*)((u8*)objPos + 4);
                        if (mlAbs(dz) < (f32)other) e->field_18 = e->field_18 | 0x70;
                        break;
                    }
                    case 76:
                        // +0x799C
                        if (!(obj->unk3374 & 0x1000)) e->field_18 = e->field_18 | 0x70;
                        break;
                    case 77:
                        if (obj->unk3374 & 0x1000) e->field_18 = e->field_18 | 0x70;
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
}}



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
// Walks the AI config table (*gAIActionTable): finds the entry whose id
// matches (0x70/0x65 derived from the party flags when sel == 0, else sel
// itself) and whose arts id matches (the party's current arts id when
// sel == 0, else 0). The table's u16 fields are stored byte-swapped
// (little-endian export), so they go through aiSwap16 on load. On a hit the action ring is cleared,
// the art name is recorded (strlen -> unkB10, strcpy -> unkB00), and the
// entry's 0xC-byte action sub-entries are installed via aiActionStoreIndexedBytes.
// sel doubles as the lookup id throughout: retail keeps it in one
// callee-saved register, re-derived to 0x70/0x65/0x63 as the walk proceeds.
void cf::CAIAction::installArts(u32 sel, u32 unused) {
    cf::CAIActionTable* table = gAIActionTable;
    u32 want;
    u32 raw = table->count;
    u16 count = aiSwap16(raw);
    const u8* cur = (const u8*)table + 2;

    if (sel == 0) {
        u32 flags = unkB14->unk64;
        if (flags & 0x2)
            sel = 0x70;
        else if (flags & 0x4)
            sel = 0x65;
        if (sel != 0) {
            // Declared index-first: MWCC hands the pointer the lower
            // callee-saved register this way (retail r25=ptr, r26=idx).
            u32 i = 0;
            u8* p = (u8*)entries;
            while (i < 0xA0) {
                std::memset(p, 0, 0xE);
                p += 0xE;
                i++;
            }
            // Countdown form: MWCC converts the unused-counter loop to
            // mtctr/bdnz with an initial zero guard.
            u32 k = 0;
            while (k < count) {
                const cf::CAIActionTableEntry* e = (const cf::CAIActionTableEntry*)cur;
                if (e->id == sel &&
                    (u32)aiSwap16(e->artsId) ==
                        (u32)unkB14->unk8C_3) {
                    char name[0x11];
                    std::memcpy(name, e->name, 0x10);
                    sel = 0;
                    name[0x10] = (u8)sel;
                    unkB10 = (u32)std::strlen(name);
                    std::strcpy((char*)&unkB00, name);
                    {
                        const cf::CAIActionSubEntry* s = e->actions;
                        for (s32 j = 0; j < e->actionCount; j++) {
                            storeEntry(j, s->b0, s->b2, s->b3,
                                          s->b5, s->b4, s->b6, s->b7, s->b8, s->b9,
                                          s->b10, s->b11, (int)sel);
                            s++;
                        }
                    }
                    return;
                }
                cur += 0x16 + e->actionCount * 0xC;
                i++;
            }
        }
        sel = 0x63;
        want = 0;
    }

    {
        // Derived via the entries member (same address as table+2, but a
        // distinct expression so MWCC keeps the base pointer live like retail).
        const cf::CAIActionTableEntry* p =
            (const cf::CAIActionTableEntry*)table->entries;
        u32 i = 0;
        while (i < count) {
            if (p->id == sel &&
                (u32)aiSwap16(p->artsId) ==
                    (u32)want) {
                char name[0x11];
                std::memcpy(name, p->name, 0x10);
                sel = 0;
                name[0x10] = (u8)sel;
                unkB10 = (u32)std::strlen(name);
                std::strcpy((char*)&unkB00, name);
                {
                    const cf::CAIActionSubEntry* s = p->actions;
                    for (s32 j = 0; j < p->actionCount; j++) {
                        storeEntry(j, s->b0, s->b2, s->b3,
                                      s->b5, s->b4, s->b6, s->b7, s->b8, s->b9,
                                      s->b10, s->b11, (int)sel);
                        s++;
                    }
                }
                return;
            }
            p = (const cf::CAIActionTableEntry*)(p->actions + p->actionCount);
            i++;
        }
    }
}
