// sfx_alp.c - alpha tables of the SFX conversions

#include <harness_catalog.h>
#include "libs/CriWare/src/sofdec/sfx/sfx_types.h"

void* memset(void* s, int c, size_t n);

typedef struct SFXAlphaGlobals {
    s32 usedCount;            /* 0x000 */
    s32 slotCount;            /* 0x004 */
    SFXAlphaState states[8];  /* 0x008 */
} SFXAlphaGlobals;            /* 0x128 */

SFXAlphaGlobals sfxa_work;

void SFXA_Init(void) {
    memset(&sfxa_work, 0, sizeof(sfxa_work));
    sfxa_work.slotCount = 8;
}

static SFXAlphaState* sfxa_SearchFreeSlot(void) {
    SFXAlphaState* state = sfxa_work.states;
    s32 num = sfxa_work.slotCount;
    s32 i;

    for (i = 0; i < num; i++) {
        if (state->used == 0) {
            return state;
        }
        state++;
    }
    return NULL;
}

SFXAlphaState* SFXA_Create(void) {
    SFXAlphaState* self = sfxa_SearchFreeSlot();

    if (self == NULL) {
        return self;
    }
    self->arg0 = 0;
    self->arg1 = 0x1f;
    self->arg2 = 0x64;
    self->needsUpdate = 1;
    self->alp0 = 0;
    self->alp1 = 0x7f;
    self->alp2 = 0xff;
    sfxa_work.usedCount++;
    self->used = 1;
    return self;
}

void SFXA_Destroy(SFXAlphaState* self) {
    if (self == NULL) {
        return;
    }
    self->used = 0;
    sfxa_work.usedCount--;
}

void SFXA_MakeAlpLumiTbl(SFXAlphaState* self, s32 frmNo, u8* tbl) {
    void (*fn)(s32 arg0, s32 arg1, s32 arg2, u8* tbl) = self->makeLumiTable;
    s32 arg0 = self->arg0;
    s32 arg1 = self->arg1;
    s32 arg2 = self->arg2;

    if (fn != NULL) {
        fn(arg0, arg1, arg2, tbl);
    }
    self->needsUpdate = 0;
}

void SFXA_MakeAlp3110Tbl(SFXAlphaState* self, s32 frmNo, u8* tbl) {
    s32 alp0 = self->alp0;
    s32 alp1 = self->alp1;
    s32 alp2 = self->alp2;
    void (*fn)(u8* tbl, s32 alp0, s32 alp1, s32 alp2) = self->makeAlp3110Table;

    if (fn != NULL) {
        fn(tbl, alp0, alp1, alp2);
    }
}

void SFXA_MakeAlp3211Tbl(SFXAlphaState* self, s32 frmNo, u8* tbl) {
    s32 alp0 = self->alp0;
    s32 alp1 = self->alp1;
    s32 alp2 = self->alp2;
    void (*fn)(u8* tbl, s32 alp0, s32 alp1, s32 alp2) = self->makeAlp3211Table;

    if (fn != NULL) {
        fn(tbl, alp0, alp1, alp2);
    }
}

s32 SFXA_IsNeedUpdateLumiTbl(SFXAlphaState* self) {
    return self->needsUpdate;
}
