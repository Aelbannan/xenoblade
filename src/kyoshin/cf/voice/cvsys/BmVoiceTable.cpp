// Voices of the battle events: the table and the functions that draw from it. File name is a guess.
// Taken for a file of its own: the players in CVS_THREAD_BATTLE_MAIN.cpp call all of these, also the
// small ones that the compiler would inline within one file, and only this part uses the table.
#include "kyoshin/harness_catalog.hpp"
#include "kyoshin/cf/object/CfObjectActor.hpp"
#include "kyoshin/cf/CActParamAnimGame.hpp"
#include "kyoshin/action/CActParamAnimForeign.hpp"
#include "kyoshin/cf/voice/cvsys/HpVoiceApi.hpp"
#include "kyoshin/cf/object/CActorParam.hpp"
#include "monolib/math/Random.hpp"

// The voices of one battle event. Each pool ends with its size or before a number below 1.
// name-guess
struct VoiceIdListEntry {
    s32 id;             // 0x00 event, 0 ends the table
    s16 start[1];       // 0x04
    s16 attack[2];      // 0x06
    s16 special[1];     // 0x0A
    s16 poolB[1];       // 0x0C
    s16 weapon[8][2];   // 0x0E by the kind of the current move
    s16 ratio[4];       // 0x2E below 90, 80, 50 and 20 percent
    s16 gated[1];       // 0x36
    s16 poolC[1];       // 0x38
    s16 _3A;            // 0x3A
};

// name-guess: 22 events, ended by id 0.
VoiceIdListEntry bmVoiceIdTable[24] = {
    { 268, { 211 }, { 201, 202 }, { 203 }, { -1 },
      { { 205, 206 }, { 205, 206 }, { 205, 206 }, { 205, 206 }, { 205, 206 }, { 205, 206 }, { -1, -1 }, { -1, -1 } },
      { -1, -1, -1, -1 }, { -1 }, { -1 }, 0 },
    { 416, { 211 }, { 201, 202 }, { 203 }, { -1 },
      { { 206, -1 }, { 207, -1 }, { 205, -1 }, { 208, -1 }, { 209, -1 }, { -1, -1 }, { -1, -1 }, { -1, -1 } },
      { 212, 213, -1, -1 }, { 214 }, { -1 }, 0 },
    { 417, { 211 }, { 201, 202 }, { 203 }, { 203 },
      { { 205, -1 }, { 206, -1 }, { 205, -1 }, { 208, -1 }, { 207, -1 }, { 207, -1 }, { 213, -1 }, { -1, -1 } },
      { -1, -1, 212, 204 }, { -1 }, { -1 }, 0 },
    { 905, { 211 }, { 201, 202 }, { 203 }, { 204 },
      { { 206, 208 }, { 206, 208 }, { 207, -1 }, { 205, -1 }, { 209, -1 }, { 210, -1 }, { -1, -1 }, { -1, -1 } },
      { -1, -1, 212, 213 }, { -1 }, { -1 }, 0 },
    { 1205, { 211 }, { 201, 202 }, { 203 }, { 204 },
      { { 206, 208 }, { 205, -1 }, { 208, -1 }, { 207, -1 }, { 206, -1 }, { -1, -1 }, { -1, -1 }, { -1, -1 } },
      { -1, 213, 214, 215 }, { 212 }, { -1 }, 0 },
    { 1436, { 211 }, { 201, 202 }, { 203 }, { 204 },
      { { 206, 207 }, { 208, -1 }, { 205, 208 }, { 206, -1 }, { 208, 205 }, { 209, -1 }, { 205, -1 }, { -1, -1 } },
      { -1, -1, 212, 213 }, { -1 }, { -1 }, 0 },
    { 1535, { 211 }, { 201, 202 }, { 203 }, { 204 },
      { { 209, 207 }, { 205, 208 }, { 206, -1 }, { 209, 211 }, { 212, -1 }, { 209, -1 }, { -1, -1 }, { -1, -1 } },
      { -1, -1, 214, 215 }, { -1 }, { -1 }, 0 },
    { 1622, { 211 }, { 201, 202 }, { 203 }, { -1 },
      { { 207, -1 }, { 205, -1 }, { 205, -1 }, { 206, -1 }, { 205, -1 }, { -1, -1 }, { -1, -1 }, { -1, -1 } },
      { -1, -1, -1, -1 }, { -1 }, { -1 }, 0 },
    { 1914, { 211 }, { 201, 202 }, { 203 }, { -1 },
      { { 205, -1 }, { 206, -1 }, { 205, -1 }, { 206, -1 }, { 205, 206 }, { 205, -1 }, { -1, -1 }, { -1, -1 } },
      { -1, -1, -1, -1 }, { -1 }, { -1 }, 0 },
    { 2115, { 211 }, { 201, 202 }, { 203 }, { -1 },
      { { 209, 207 }, { 208, 205 }, { 205, 208 }, { 206, -1 }, { 205, -1 }, { 209, 207 }, { -1, -1 }, { -1, -1 } },
      { -1, -1, -1, -1 }, { -1 }, { -1 }, 0 },
    { 2116, { 212 }, { 201, 202 }, { 203 }, { 204 },
      { { 209, 207 }, { 208, 205 }, { 205, 208 }, { 206, -1 }, { 205, -1 }, { 209, 207 }, { -1, -1 }, { -1, -1 } },
      { -1, -1, 213, -1 }, { -1 }, { -1 }, 0 },
    { 2117, { 211 }, { 201, 202 }, { 203 }, { 204 },
      { { 208, -1 }, { 209, -1 }, { 205, 206 }, { 207, -1 }, { 208, -1 }, { 208, -1 }, { -1, -1 }, { -1, -1 } },
      { -1, -1, 212, 213 }, { -1 }, { -1 }, 0 },
    { 2123, { 211 }, { 201, 202 }, { 203 }, { -1 },
      { { 209, -1 }, { 207, 208 }, { 206, -1 }, { 207, 205 }, { 205, 209 }, { 205, -1 }, { -1, -1 }, { -1, -1 } },
      { 212, -1, -1, -1 }, { -1 }, { -1 }, 0 },
    { 2501, { 207 }, { 201, 202 }, { 203 }, { 204 },
      { { 208, 205 }, { 208, 205 }, { 208, 205 }, { 205, 206 }, { 205, -1 }, { 207, -1 }, { 207, -1 }, { -1, -1 } },
      { -1, -1, 213, 212 }, { -1 }, { 204 }, 0 },
    { 2505, { 211 }, { 201, 202 }, { 203 }, { -1 },
      { { 208, -1 }, { 208, -1 }, { 206, -1 }, { 205, 207 }, { 205, 207 }, { 206, -1 }, { 206, -1 }, { -1, -1 } },
      { 212, -1, -1, -1 }, { -1 }, { -1 }, 0 },
    { 2309, { 211 }, { 201, 202 }, { 203 }, { 204 },
      { { 207, -1 }, { 205, -1 }, { 207, -1 }, { 209, 206 }, { 210, -1 }, { 208, -1 }, { -1, -1 }, { -1, -1 } },
      { -1, 213, 214, 215 }, { -1 }, { -1 }, 0 },
    { 1316, { 211 }, { 201, 202 }, { 203 }, { -1 },
      { { 205, 206 }, { 205, 206 }, { 205, 206 }, { 205, 206 }, { 205, 206 }, { 208, -1 }, { 207, -1 }, { 209, -1 } },
      { -1, 213, -1, -1 }, { -1 }, { -1 }, 0 },
    { 1317, { 212 }, { 201, 202 }, { 203 }, { 204 },
      { { 209, -1 }, { 206, 205 }, { 208, 207 }, { 207, 206 }, { 210, -1 }, { 207, -1 }, { 208, -1 }, { 209, -1 } },
      { -1, 213, 214, 215 }, { -1 }, { -1 }, 0 },
    { 2411, { 211 }, { 201, 202 }, { 203 }, { -1 },
      { { 207, -1 }, { -1, -1 }, { -1, -1 }, { 206, -1 }, { -1, -1 }, { -1, -1 }, { 205, -1 }, { -1, -1 } },
      { -1, -1, -1, 213 }, { -1 }, { 212 }, 0 },
    { 2407, { 214 }, { 201, 202 }, { 203 }, { -1 },
      { { 205, 206 }, { 205, 208 }, { 209, -1 }, { 206, -1 }, { 205, 208 }, { 209, -1 }, { 208, 206 }, { 210, 207 } },
      { -1, -1, -1, -1 }, { -1 }, { -1 }, 0 },
    { 2408, { 211 }, { 201, 202 }, { 203 }, { 204 },
      { { 205, 206 }, { 205, 208 }, { 209, -1 }, { 206, -1 }, { 205, 208 }, { 209, -1 }, { 208, 206 }, { 210, 207 } },
      { -1, 212, 213, 214 }, { -1 }, { -1 }, 0 },
    { 1619, { -1 }, { 201, 202 }, { 203 }, { -1 },
      { { 211, 213 }, { 211, 213 }, { 204, -1 }, { 216, 213 }, { -1, -1 }, { -1, -1 }, { -1, -1 }, { -1, -1 } },
      { 216, 215, -1, -1 }, { -1 }, { 216 }, 0 },
    { 0, { 0 }, { 0, 0 }, { 0 }, { 0 },
      { { 0, 0 }, { 0, 0 }, { 0, 0 }, { 0, 0 }, { 0, 0 }, { 0, 0 }, { 0, 0 }, { 0, 0 } },
      { 0, 0, 0, 0 }, { 0 }, { 0 }, 0 },
    { 0, { 0 }, { 0, 0 }, { 0 }, { 0 },
      { { 0, 0 }, { 0, 0 }, { 0, 0 }, { 0, 0 }, { 0, 0 }, { 0, 0 }, { 0, 0 }, { 0, 0 } },
      { 0, 0, 0, 0 }, { 0 }, { 0 }, 0 },
};

// The entry for the event of an actor, or null.
static __inline VoiceIdListEntry* bmFindEntry(cf::CfObjectActor* owner) {
    int cur;
    VoiceIdListEntry* p = bmVoiceIdTable;
    while ((cur = p->id) != 0) {
        if (cur == (s32)owner->mDataIndex)
            return p;
        p++;
    }
    return NULL;
}

// Draws one of the leading voices of a pool. name-guess
static inline int bmDrawVoice(const s16* pool, int size) {
    int i;
    for (i = 0; i < size && pool[i] > 0; i++) {
    }
    int n = i < 1 ? 1 : i;
    return pool[ml::math::mtRand(n)];
}

// Draws the opening voice of the current event; -1 when there is none.
int BmVoice_FindPoolA(cf::CfObjectActor* owner) {
    VoiceIdListEntry* e = bmFindEntry(owner);
    if (e == NULL)
        return -1;
    return bmDrawVoice(e->start, 1);
}

// Draws a voice for the current event. The pool depends on the state of `handle` and
// on `id`.
int BmVoice_FindGated(cf::CfObjectActor* thread,
                             cf::CfObjectActor* handle, int id) {
    VoiceIdListEntry* e = bmFindEntry(thread);
    if (e == NULL)
        return -1;

    // A party member in state 1 whose current motion is 0x10 to 0x17.
    int gated;
    if (!(handle->mKindFlags & cf::CfObject::KIND_PC)) {
        gated = 0;
    } else if (HpVoice_MapSubState(handle) != 1) {
        gated = 0;
    } else {
        int st = handle->mTarget[0]->owner08->mActionNo;
        if (st < 0x10 || 0x17 < st)
            gated = 0;
        else
            gated = 1;
    }

    if (gated != 0) {
        s16 pick = bmDrawVoice(e->gated, 1);
        if (pick > 0)
            return pick;
    }

    if (id != 0) {
        return bmDrawVoice(e->special, 1);
    }

    return bmDrawVoice(e->attack, 2);
}

// Draws a voice from pool B of the current event.
int BmVoice_FindPoolB(cf::CfObjectActor* owner) {
    VoiceIdListEntry* e = bmFindEntry(owner);
    if (e == NULL)
        return -1;
    return bmDrawVoice(e->poolB, 1);
}

// Draws a voice from the pool that belongs to the weapon of the actor's current move;
// -1 when its target is not in a fitting state (0x10..0x18).
int BmVoice_FindEquip(cf::CfObjectActor* owner) {
    VoiceIdListEntry* p = bmFindEntry(owner);
    if (p == NULL)
        return -1;

    cf::CActParamAnimGame* target = owner->mTarget[0];
    if (target == NULL)
        return -1;
    CActInput* inner = target->owner08;
    int state = inner->mActionNo;
    if (!(0x10 <= state && state <= 0x18))
        return -1;

    cf::CAttackParam* equip = owner->getSelectedMove()->mArts;
    if (equip == NULL)
        return -1;

    return bmDrawVoice(p->weapon[equip->mIdx], 2);
}

// The voice for how much of the gauge is left after a change by `arg`: one per
// threshold that is crossed.
int BmVoice_FindRatio(cf::CfObjectActor* owner, int arg) {
    VoiceIdListEntry* p = bmFindEntry(owner);
    if (p == NULL)
        return -1;

    cf::CActorParam* vtv = owner;
    float num = vtv->getMaxHp();
    float den = vtv->getHp();
    float ratio = ((float)arg + den) / num;
    // The share before the change: only thresholds between the two count.
    float c = vtv->getHpRatio();

    int idx;
    if (ratio < 0.2f && 0.2f <= c)
        idx = 3;
    else if (ratio < 0.5f && 0.5f <= c)
        idx = 2;
    else if (ratio < 0.8f && 0.8f <= c)
        idx = 1;
    else if (ratio < 0.9f && 0.9f <= c)
        idx = 0;
    else
        idx = -1;

    if (idx < 0)
        return -1;
    if (4 <= idx)
        return -1;
    return p->ratio[idx];
}

// Draws a voice from pool C of the current event.
int BmVoice_FindPoolC(cf::CfObjectActor* owner) {
    VoiceIdListEntry* e = bmFindEntry(owner);
    if (e == NULL)
        return -1;
    return bmDrawVoice(e->poolC, 1);
}

// Whether the actor may speak and the table has an entry for its event.
int BmVoice_HasEntry(cf::CfObjectActor* owner) {
    if (!(owner->mKindFlags & cf::CfObject::KIND_ENE))
        return 0;
    return bmFindEntry(owner) != NULL;
}
