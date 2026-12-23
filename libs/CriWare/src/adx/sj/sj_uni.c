#include <harness_catalog.h>
#include "libs/CriWare/src/adx/sj/sj.h"
#include "libs/CriWare/src/adx/sj/sj_crs.h"
#include "libs/CriWare/src/adx/std/cri_crw_std.h"

typedef struct SJUNI_CHUNK {
    struct SJUNI_CHUNK* next; /* +0x00 */
    u32 pad;                  /* +0x04 */
    SJCK ck;                  /* +0x08 */
} SJUNI_CHUNK; /* size 0x10 */

typedef struct {
    SJ_OBJ base;        /* +0x00 */
    s8 valid;             /* +0x04 */
    s8 index;             /* +0x05 */
    u8 pad06[2];          /* +0x06 */
    const void* uuid;     /* +0x08 */
    u8* pool_mem;         /* +0x0C */
    s32 num_chunks;       /* +0x10 */
    SJUNI_CHUNK* free_head; /* +0x14 */
    SJUNI_CHUNK* queue[4];  /* +0x18, +0x1C, +0x20, +0x24 */
    void (*err_func)(void* obj, s32 ec); /* +0x28 */
    void* err_arg;        /* +0x2C */
} SJUNI; /* size 0x30 */

void SJUNI_Destroy(SJ sj);
const void* SJUNI_GetUuid(SJ sj);
void SJUNI_EntryErrFunc(SJ sj, void (*func)(void* obj, s32 ec), void* obj);
void SJUNI_Reset(SJ sj);
s32 SJUNI_GetNumData(SJ sj, s32 id);
void SJUNI_GetChunk(SJ sj, s32 id, s32 nbyte, SJCK* ck);
void SJUNI_PutChunk(SJ sj, s32 id, SJCK* ck);
void SJUNI_UngetChunk(SJ sj, s32 id, SJCK* ck);
s32 SJUNI_IsGetChunk(SJ sj, s32 id, s32 nbyte, s32* rbyte);

const char sjuni_uuid[0x10] = {
    0x2E, 0x53, 0x4F, 0xA3, 0xAF, 0x97, 0x11, 0xD2, 0xA5, 0x27, 0x00, 0x60, 0x08, 0x94, 0x48, 0xBC
};

SJ_IF sjuni_vtbl = {
    { NULL, NULL, NULL },
    SJUNI_Destroy,
    SJUNI_GetUuid,
    SJUNI_Reset,
    SJUNI_GetChunk,
    SJUNI_UngetChunk,
    SJUNI_PutChunk,
    SJUNI_GetNumData,
    SJUNI_IsGetChunk,
    SJUNI_EntryErrFunc
};

u32 sjuni_init_cnt[2];
SJUNI sjuni_obj[0x40];

/* --- Internal forward declarations --- */
SJUNI* sjuni_Create(s32 index, u8* pool_mem, s32 pool_size);
void  sjuni_Reset(SJUNI* self);
s32   sjuni_GetNumData(SJUNI* self, s32 id);
void  sjuni_GetChunk(SJUNI* self, s32 id, s32 size, SJCK* out);
void  sjuni_PutChunk(SJUNI* self, s32 id, SJCK* chunk);
void  sjuni_UngetChunk(SJUNI* self, s32 id, SJCK* chunk);
s32   sjuni_IsGetChunk(SJUNI* self, s32 id, s32 size, s32* out);

/* The default error function */
void SJUNI_Error(void* obj, s32 ec) {
    SJERR_CallErr("SJUNI Error");
}

/* --- SJUNI_Init --- */
void SJUNI_Init(void) {
    SJCRS_Init();
    SJCRS_Lock();
    if (sjuni_init_cnt[0] == 0) {
        memset(sjuni_obj, 0, sizeof(sjuni_obj));
    }
    sjuni_init_cnt[0]++;
    SJCRS_Unlock();
}

/* --- SJUNI_Finish --- */
void SJUNI_Finish(void) {
    SJCRS_Lock();
    if (--sjuni_init_cnt[0] == 0) {
        memset(sjuni_obj, 0, sizeof(sjuni_obj));
    }
    SJCRS_Unlock();
    SJCRS_Finish();
}

/* --- SJUNI_Create --- */
SJ SJUNI_Create(s32 index, u8* pool_mem, s32 pool_size) {
    SJ r;
    SJCRS_Lock();
    r = (SJ)sjuni_Create(index, pool_mem, pool_size);
    SJCRS_Unlock();
    return r;
}

/* --- sjuni_Create (internal) --- */
SJUNI* sjuni_Create(s32 index, u8* pool_mem, s32 pool_size) {
    SJUNI* p = sjuni_obj;
    SJUNI* self;
    s32 i;

    for (i = 0; i < 0x40; i++) {
        if (p->valid == 0) break;
        p++;
    }
    if (i == 0x40) return NULL;

    self = &sjuni_obj[i];
    self->valid = 1;
    self->base.vtbl = &sjuni_vtbl;
    self->index = (s8)index;
    self->uuid = sjuni_uuid;
    self->pool_mem = pool_mem;
    self->num_chunks = pool_size / 16;
    self->err_func = SJUNI_Error;
    self->err_arg = self;
    sjuni_Reset(self);
    return self;
}

/* --- SJUNI_Destroy --- */
void SJUNI_Destroy(SJ sj) {
    SJUNI* self = (SJUNI*)sj;
    char buf2[64];
    char buf1[64];
    SJCRS_Lock();
    if (self == NULL) {
        const char* suffix = " : NULL pointer is passed.";
        CRICRW_Strcpy(buf1, 0x40, "E2004090261");
        CRICRW_Strcat(buf1, 0x40, suffix);
        SJERR_CallErr(buf1);
    } else if (self->valid == 0) {
        const char* suffix = " : Specified handle is invalid.";
        CRICRW_Strcpy(buf2, 0x40, "E2004090262");
        CRICRW_Strcat(buf2, 0x40, suffix);
        SJERR_CallErr(buf2);
    } else {
        memset(self, 0, sizeof(*self));
        self->valid = 0;
    }
    SJCRS_Unlock();
}

/* --- SJUNI_GetUuid --- */
const void* SJUNI_GetUuid(SJ sj) {
    SJUNI* self = (SJUNI*)sj;
    const void* r;
    char buf2[64];
    char buf1[64];
    SJCRS_Lock();
    if (self == NULL) {
        const char* suffix = " : NULL pointer is passed.";
        CRICRW_Strcpy(buf1, 0x40, "E2004090263");
        CRICRW_Strcat(buf1, 0x40, suffix);
        SJERR_CallErr(buf1);
        r = NULL;
    } else if (self->valid == 0) {
        const char* suffix = " : Specified handle is invalid.";
        CRICRW_Strcpy(buf2, 0x40, "E2004090264");
        CRICRW_Strcat(buf2, 0x40, suffix);
        SJERR_CallErr(buf2);
        r = NULL;
    } else {
        r = self->uuid;
    }
    SJCRS_Unlock();
    return r;
}

/* --- SJUNI_EntryErrFunc --- */
void SJUNI_EntryErrFunc(SJ sj, void (*func)(void* obj, s32 ec), void* obj) {
    SJUNI* self = (SJUNI*)sj;
    char buf2[64];
    char buf1[64];
    SJCRS_Lock();
    if (self == NULL) {
        const char* suffix = " : NULL pointer is passed.";
        CRICRW_Strcpy(buf1, 0x40, "E2004090265");
        CRICRW_Strcat(buf1, 0x40, suffix);
        SJERR_CallErr(buf1);
    } else if (self->valid == 0) {
        const char* suffix = " : Specified handle is invalid.";
        CRICRW_Strcpy(buf2, 0x40, "E2004090266");
        CRICRW_Strcat(buf2, 0x40, suffix);
        SJERR_CallErr(buf2);
    } else {
        self->err_func = func;
        self->err_arg = obj;
    }
    SJCRS_Unlock();
}

/* --- SJUNI_Reset --- */
void SJUNI_Reset(SJ sj) {
    SJCRS_Lock();
    sjuni_Reset((SJUNI*)sj);
    SJCRS_Unlock();
}

/* --- sjuni_Reset (internal) --- */
void sjuni_Reset(SJUNI* self) {
    if (self == NULL) {
        char buf[64];
        const char* suffix = " : NULL pointer is passed.";
        CRICRW_Strcpy(buf, 0x40, "E2004090267");
        CRICRW_Strcat(buf, 0x40, suffix);
        SJERR_CallErr(buf);
    } else if (self->valid == 0) {
        char buf[64];
        const char* suffix = " : Specified handle is invalid.";
        CRICRW_Strcpy(buf, 0x40, "E2004090268");
        CRICRW_Strcat(buf, 0x40, suffix);
        SJERR_CallErr(buf);
    } else {
        SJUNI_CHUNK* p;
        s32 i;
        SJUNI_CHUNK* chunks;
        chunks = (SJUNI_CHUNK*)self->pool_mem;
        self->free_head = chunks;
        p = chunks;
        for (i = 0; i < self->num_chunks - 1; i++) {
            p->next = &chunks[i + 1];
            p->ck.data = NULL;
            p->ck.len = 0;
            p++;
        }
        chunks[i].next = NULL;
        chunks[i].ck.data = NULL;
        chunks[i].ck.len = 0;
        self->queue[0] = NULL;
        self->queue[1] = NULL;
        self->queue[2] = NULL;
        self->queue[3] = NULL;
    }
}

/* --- SJUNI_GetNumData --- */
s32 SJUNI_GetNumData(SJ sj, s32 id) {
    s32 r;
    SJCRS_Lock();
    r = sjuni_GetNumData((SJUNI*)sj, id);
    SJCRS_Unlock();
    return r;
}

/* --- sjuni_GetNumData (internal) --- */
s32 sjuni_GetNumData(SJUNI* self, s32 id) {
    if (self == NULL) {
        char buf[64];
        const char* suffix = " : NULL pointer is passed.";
        CRICRW_Strcpy(buf, 0x40, "E2004090269");
        CRICRW_Strcat(buf, 0x40, suffix);
        SJERR_CallErr(buf);
        return 0;
    }
    if (self->valid == 0) {
        char buf[64];
        const char* suffix = " : Specified handle is invalid.";
        CRICRW_Strcpy(buf, 0x40, "E2004090270");
        CRICRW_Strcat(buf, 0x40, suffix);
        SJERR_CallErr(buf);
        return 0;
    }
    if ((u32)id > 3) {
        if (self->err_func) self->err_func(self->err_arg, -3);
        return 0;
    }
    {
        s32 total = 0;
        SJUNI_CHUNK* cur = self->queue[id];
        while (cur != NULL) {
            total += cur->ck.len;
            cur = cur->next;
        }
        return total;
    }
}

/* --- SJUNI_GetChunk --- */
void SJUNI_GetChunk(SJ sj, s32 id, s32 size, SJCK* out) {
    SJCRS_Lock();
    sjuni_GetChunk((SJUNI*)sj, id, size, out);
    SJCRS_Unlock();
}

/* --- sjuni_GetChunk (internal) --- */
void sjuni_GetChunk(SJUNI* self, s32 id, s32 size, SJCK* out) {
    if (self == NULL) {
        char buf[64];
        const char* suffix = " : NULL pointer is passed.";
        CRICRW_Strcpy(buf, 0x40, "E2004090271");
        CRICRW_Strcat(buf, 0x40, suffix);
        SJERR_CallErr(buf);
    } else if (self->valid == 0) {
        char buf[64];
        const char* suffix = " : Specified handle is invalid.";
        CRICRW_Strcpy(buf, 0x40, "E2004090272");
        CRICRW_Strcat(buf, 0x40, suffix);
        SJERR_CallErr(buf);
    } else if ((u32)id > 3) {
        if (self->err_func) self->err_func(self->err_arg, -3);
        out->data = NULL;
        out->len = 0;
    } else {
        SJUNI_CHUNK* chunk;
        chunk = self->queue[id];
        if (chunk == NULL) {
            out->data = NULL;
            out->len = 0;
        } else {
            SJCK info;
            SJCK remainder;
            info = chunk->ck;
            if (info.len <= size) {
                *out = info;
                self->queue[id] = chunk->next;
                chunk->next = self->free_head;
                self->free_head = chunk;
            } else if (self->index == 1) {
                SJ_SplitChunk(&info, size, &info, &remainder);
                *out = info;
                chunk->ck = remainder;
            } else {
                out->data = NULL;
                out->len = 0;
            }
        }
    }
}

/* --- SJUNI_PutChunk --- */
void SJUNI_PutChunk(SJ sj, s32 id, SJCK* chunk) {
    SJCRS_Lock();
    sjuni_PutChunk((SJUNI*)sj, id, chunk);
    SJCRS_Unlock();
}

/* --- sjuni_PutChunk (internal) --- */
#pragma push
#pragma opt_propagation off
void sjuni_PutChunk(SJUNI* self, s32 id, SJCK* chunk) {
    if (self == NULL) {
        char buf[64];
        const char* suffix = " : NULL pointer is passed.";
        CRICRW_Strcpy(buf, 0x40, "E2004090273");
        CRICRW_Strcat(buf, 0x40, suffix);
        SJERR_CallErr(buf);
        goto exit;
    }
    if (self->valid == 0) {
        char buf[64];
        const char* suffix = " : Specified handle is invalid.";
        CRICRW_Strcpy(buf, 0x40, "E2004090274");
        CRICRW_Strcat(buf, 0x40, suffix);
        SJERR_CallErr(buf);
        goto exit;
    }
    if ((u32)id > 3) {
        if (self->err_func) self->err_func(self->err_arg, -3);
        goto exit;
    }
    if (chunk->len > 0 && chunk->data != NULL) goto body;
    goto exit;
exit:
    return;
body:;
    {
        SJUNI_CHUNK* prev = NULL;
        SJUNI_CHUNK** tail = &self->queue[id];
        while (*tail != NULL) {
            prev = *tail;
            tail = &(*tail)->next;
        }
        if (self->index == 1 && prev != NULL &&
            prev->ck.data + prev->ck.len == chunk->data) {
            prev->ck.len += chunk->len;
            goto exit;
        }
        {
            SJUNI_CHUNK* free_chunk = self->free_head;
            if (free_chunk == NULL) {
                if (self->err_func) self->err_func(self->err_arg, -3);
            } else {
                s32 sz;
                u8* p;
                self->free_head = free_chunk->next;
                free_chunk->next = NULL;
                sz = chunk->len;
                p = chunk->data;
                free_chunk->ck.data = p;
                free_chunk->ck.len = sz;
                *tail = free_chunk;
            }
        }
    }
}
#pragma pop

/* --- SJUNI_UngetChunk --- */
void SJUNI_UngetChunk(SJ sj, s32 id, SJCK* chunk) {
    SJCRS_Lock();
    sjuni_UngetChunk((SJUNI*)sj, id, chunk);
    SJCRS_Unlock();
}

/* --- sjuni_UngetChunk (internal) --- */
#pragma push
#pragma opt_propagation off
void sjuni_UngetChunk(SJUNI* self, s32 id, SJCK* chunk) {
    if (self == NULL) {
        char buf[64];
        const char* suffix = " : NULL pointer is passed.";
        CRICRW_Strcpy(buf, 0x40, "E2004090275");
        CRICRW_Strcat(buf, 0x40, suffix);
        SJERR_CallErr(buf);
        goto exit;
    }
    if (self->valid == 0) {
        char buf[64];
        const char* suffix = " : Specified handle is invalid.";
        CRICRW_Strcpy(buf, 0x40, "E2004090276");
        CRICRW_Strcat(buf, 0x40, suffix);
        SJERR_CallErr(buf);
        goto exit;
    }
    if ((u32)id > 3) {
        if (self->err_func) self->err_func(self->err_arg, -3);
        goto exit;
    }
    if (chunk->len > 0 && chunk->data != NULL) goto body;
    goto exit;
exit:
    return;
body:;
    {
        SJUNI_CHUNK** queue_ptr = &self->queue[id];
        SJUNI_CHUNK* head = *queue_ptr;
        if (self->index != 1 || head == NULL ||
            chunk->data + chunk->len != head->ck.data)
            goto freepath;
        head->ck.data = chunk->data;
        head->ck.len += chunk->len;
        goto exit;
    freepath:;
        {
            SJUNI_CHUNK* free_chunk = self->free_head;
            if (free_chunk == NULL) {
                if (self->err_func) self->err_func(self->err_arg, -3);
            } else {
                s32 sz;
                u8* p;
                self->free_head = free_chunk->next;
                free_chunk->next = NULL;
                p = chunk->data;
                sz = chunk->len;
                free_chunk->ck.data = p;
                free_chunk->ck.len = sz;
                free_chunk->next = *queue_ptr;
                *queue_ptr = free_chunk;
            }
        }
    }
}
#pragma pop

/* --- SJUNI_IsGetChunk --- */
s32 SJUNI_IsGetChunk(SJ sj, s32 id, s32 size, s32* out) {
    s32 r;
    SJCRS_Lock();
    r = sjuni_IsGetChunk((SJUNI*)sj, id, size, out);
    SJCRS_Unlock();
    return r;
}

/* --- sjuni_IsGetChunk (internal) --- */
s32 sjuni_IsGetChunk(SJUNI* self, s32 id, s32 size, s32* out) {
    if (self == NULL) {
        char buf[64];
        const char* suffix = " : NULL pointer is passed.";
        CRICRW_Strcpy(buf, 0x40, "E2004090277");
        CRICRW_Strcat(buf, 0x40, suffix);
        SJERR_CallErr(buf);
        return 0;
    }
    if (self->valid == 0) {
        char buf[64];
        const char* suffix = " : Specified handle is invalid.";
        CRICRW_Strcpy(buf, 0x40, "E2004090278");
        CRICRW_Strcat(buf, 0x40, suffix);
        SJERR_CallErr(buf);
        return 0;
    }
    *out = 0;
    if ((u32)id > 3) {
        if (self->err_func) self->err_func(self->err_arg, -3);
        return 0;
    }
    {
        SJUNI_CHUNK* head = self->queue[id];
        if (head == NULL) return 0;
        {
            SJCK ck;
            SJCK* ckp = &ck;
            ckp->data = head->ck.data;
            ckp->len = head->ck.len;
            *out = ckp->len;
            if (self->index == 1) {
                return (ckp->len >= size) ? 1 : 0;
            } else {
                return (ckp->len == size) ? 1 : 0;
            }
        }
    }
}

/* --- SJUNI_GetNumChunk --- */
s32 SJUNI_GetNumChunk(SJ sj, s32 id) {
    SJUNI* self = (SJUNI*)sj;
    s32 r;
    char buf2[64];
    char buf1[64];
    SJCRS_Lock();
    if (self == NULL) {
        const char* suffix = " : NULL pointer is passed.";
        CRICRW_Strcpy(buf1, 0x40, "E2004090279");
        CRICRW_Strcat(buf1, 0x40, suffix);
        SJERR_CallErr(buf1);
        r = 0;
    } else if (self->valid == 0) {
        const char* suffix = " : Specified handle is invalid.";
        CRICRW_Strcpy(buf2, 0x40, "E2004090280");
        CRICRW_Strcat(buf2, 0x40, suffix);
        SJERR_CallErr(buf2);
        r = 0;
    } else {
        s32 count = 0;
        SJUNI_CHUNK* cur = self->queue[id];
        while (cur != NULL) {
            cur = cur->next;
            count++;
        }
        r = count;
    }
    SJCRS_Unlock();
    return r;
}

// name-guess: retail error-code pool ends with E2004090281/E2004090282; these
// validation functions were dead-stripped from the linked game but their
// literals remain in this TU's string table.
void SJUNI_CheckPoolParams(SJ sj, s32 id) {
    SJUNI* self = (SJUNI*)sj;
    char buf[64];
    if (self == NULL) {
        CRICRW_Strcpy(buf, 0x40, "E2004090281");
        CRICRW_Strcat(buf, 0x40, " : NULL pointer is passed.");
        SJERR_CallErr(buf);
    } else if (self->valid == 0 || (u32)id > 3) {
        CRICRW_Strcpy(buf, 0x40, "E2004090282");
        CRICRW_Strcat(buf, 0x40, " : Specified handle is invalid.");
        SJERR_CallErr(buf);
    }
}

void SJUNI_CheckPoolParamsEx(SJ sj) {
    SJUNI_CheckPoolParams(sj, 0);
}
