#include <harness_catalog.h>
#include "libs/CriWare/src/adx/sj/sj.h"
#include "libs/CriWare/src/adx/sj/sj_crs.h"
#include "libs/CriWare/src/adx/std/cri_crw_std.h"

typedef struct {
    SJ_OBJ base;     /* +0x00 */
    u32 valid;         /* +0x04 */
    const void* uuid;  /* +0x08 */
    s32 avail;         /* +0x0C */
    s32 offset;        /* +0x10 */
    u8* pool_mem;      /* +0x14 */
    s32 buf_size;      /* +0x18 */
    void (*err_func)(void* obj, s32 ec); /* +0x1C */
    void* err_arg;     /* +0x20 */
} SJMEM; /* size 0x24 */

void SJMEM_Destroy(SJ sj);
const void* SJMEM_GetUuid(SJ sj);
void SJMEM_EntryErrFunc(SJ sj, void (*func)(void* obj, s32 ec), void* obj);
void SJMEM_Reset(SJ sj);
s32 SJMEM_GetNumData(SJ sj, s32 id);
void SJMEM_GetChunk(SJ sj, s32 id, s32 nbyte, SJCK* ck);
void SJMEM_PutChunk(SJ sj, s32 id, SJCK* ck);
void SJMEM_UngetChunk(SJ sj, s32 id, SJCK* ck);
s32 SJMEM_IsGetChunk(SJ sj, s32 id, s32 nbyte, s32* rbyte);

const char sjmem_uuid[0x10] = {
    0xDD, 0x9E, 0xEE, 0x41, 0x16, 0x79, 0x11, 0xD2, 0x93, 0x6C, 0x00, 0x60, 0x08, 0x94, 0x48, 0xBC
};

SJ_IF sjmem_vtbl = {
    { NULL, NULL, NULL },
    SJMEM_Destroy,
    SJMEM_GetUuid,
    SJMEM_Reset,
    SJMEM_GetChunk,
    SJMEM_UngetChunk,
    SJMEM_PutChunk,
    SJMEM_GetNumData,
    SJMEM_IsGetChunk,
    SJMEM_EntryErrFunc
};

u32 sjmem_init_cnt[2];
SJMEM sjmem_obj[0x20];

/* --- Internal functions (forward declarations) --- */
SJMEM* sjmem_Create(u8* pool_mem, s32 size);
void  sjmem_GetChunk(SJMEM* self, s32 id, s32 size, SJCK* out);
void  sjmem_PutChunk(SJMEM* self, s32 id, SJCK* chunk);
void  sjmem_UngetChunk(SJMEM* self, s32 id, SJCK* chunk);
s32   sjmem_IsGetChunk(SJMEM* self, s32 id, s32 size, s32* out);

/* The default error function */
void SJMEM_Error(void* obj, s32 ec) {
    SJERR_CallErr("SJMEM Error");
}

/* --- SJMEM_Init --- */
void SJMEM_Init(void) {
    SJCRS_Init();
    SJCRS_Lock();
    if (sjmem_init_cnt[0] == 0) {
        memset(sjmem_obj, 0, sizeof(sjmem_obj));
    }
    sjmem_init_cnt[0]++;
    SJCRS_Unlock();
}

/* --- SJMEM_Finish --- */
void SJMEM_Finish(void) {
    SJCRS_Lock();
    if (--sjmem_init_cnt[0] == 0) {
        memset(sjmem_obj, 0, sizeof(sjmem_obj));
    }
    SJCRS_Unlock();
    SJCRS_Finish();
}

/* --- SJMEM_Create --- */
SJ SJMEM_Create(u8* pool_mem, s32 size) {
    SJ r;
    SJCRS_Lock();
    r = (SJ)sjmem_Create(pool_mem, size);
    SJCRS_Unlock();
    return r;
}

/* --- sjmem_Create (internal, 0x1B4) --- */
SJMEM* sjmem_Create(u8* pool_mem, s32 size) {
    const char* suffix;
    SJMEM* self;
    char buf_invalid[64];
    char buf_null[64];
    SJMEM* p = sjmem_obj;
    s32 i;

    /* scan the fixed table of 0x20 slots for a free (valid == 0) entry */
    for (i = 0; i < 0x20; i++) {
        if (p->valid == 0) break;
        p++;
    }
    if (i == 0x20) return NULL;

    {
        self = &sjmem_obj[i];
        self->valid = 1;
        self->base.vtbl = &sjmem_vtbl;
        self->pool_mem = pool_mem;
        self->buf_size = size;
        self->uuid = sjmem_uuid;
        self->err_func = SJMEM_Error;
        self->err_arg = self;

        /* defensive NULL/validity re-checks with formatted error messages */
        if (self == NULL) {
            suffix = " : NULL pointer is passed.";
            CRICRW_Strcpy(buf_null, 0x40, "E2004090237");
            CRICRW_Strcat(buf_null, 0x40, suffix);
            SJERR_CallErr(buf_null);
        } else if (self->valid == 0) {
            suffix = " : Specified handle is invalid.";
            CRICRW_Strcpy(buf_invalid, 0x40, "E2004090238");
            CRICRW_Strcat(buf_invalid, 0x40, suffix);
            SJERR_CallErr(buf_invalid);
        } else {
            self->avail = self->buf_size;
            self->offset = 0;
        }
        return self;
    }
}

/* --- SJMEM_Destroy --- */
void SJMEM_Destroy(SJ sj) {
    char buf2[64];
    char buf1[64];
    SJMEM* self = (SJMEM*)sj;
    SJCRS_Lock();
    if (self == NULL) {
        const char* suffix = " : NULL pointer is passed.";
        CRICRW_Strcpy(buf1, 0x40, "E2004090231");
        CRICRW_Strcat(buf1, 0x40, suffix);
        SJERR_CallErr(buf1);
    } else if (self->valid == 0) {
        const char* suffix = " : Specified handle is invalid.";
        CRICRW_Strcpy(buf2, 0x40, "E2004090232");
        CRICRW_Strcat(buf2, 0x40, suffix);
        SJERR_CallErr(buf2);
    } else {
        memset(self, 0, sizeof(*self));
        self->valid = 0;
    }
    SJCRS_Unlock();
}

/* --- SJMEM_GetUuid --- */
const void* SJMEM_GetUuid(SJ sj) {
    char buf2[64];
    char buf1[64];
    SJMEM* self = (SJMEM*)sj;
    const void* r;
    SJCRS_Lock();
    if (self == NULL) {
        const char* suffix = " : NULL pointer is passed.";
        CRICRW_Strcpy(buf1, 0x40, "E2004090233");
        CRICRW_Strcat(buf1, 0x40, suffix);
        SJERR_CallErr(buf1);
        r = NULL;
    } else if (self->valid == 0) {
        const char* suffix = " : Specified handle is invalid.";
        CRICRW_Strcpy(buf2, 0x40, "E2004090234");
        CRICRW_Strcat(buf2, 0x40, suffix);
        SJERR_CallErr(buf2);
        r = NULL;
    } else {
        r = self->uuid;
    }
    SJCRS_Unlock();
    return r;
}

/* --- SJMEM_EntryErrFunc --- */
void SJMEM_EntryErrFunc(SJ sj, void (*func)(void* obj, s32 ec), void* obj) {
    char buf2[64];
    char buf1[64];
    SJMEM* self = (SJMEM*)sj;
    SJCRS_Lock();
    if (self == NULL) {
        const char* suffix = " : NULL pointer is passed.";
        CRICRW_Strcpy(buf1, 0x40, "E2004090235");
        CRICRW_Strcat(buf1, 0x40, suffix);
        SJERR_CallErr(buf1);
    } else if (self->valid == 0) {
        const char* suffix = " : Specified handle is invalid.";
        CRICRW_Strcpy(buf2, 0x40, "E2004090236");
        CRICRW_Strcat(buf2, 0x40, suffix);
        SJERR_CallErr(buf2);
    } else {
        self->err_func = func;
        self->err_arg = obj;
    }
    SJCRS_Unlock();
}

/* --- SJMEM_Reset --- */
void SJMEM_Reset(SJ sj) {
    char buf2[64];
    char buf1[64];
    SJMEM* self = (SJMEM*)sj;
    SJCRS_Lock();
    if (self == NULL) {
        const char* suffix = " : NULL pointer is passed.";
        CRICRW_Strcpy(buf1, 0x40, "E2004090237");
        CRICRW_Strcat(buf1, 0x40, suffix);
        SJERR_CallErr(buf1);
    } else if (self->valid == 0) {
        const char* suffix = " : Specified handle is invalid.";
        CRICRW_Strcpy(buf2, 0x40, "E2004090238");
        CRICRW_Strcat(buf2, 0x40, suffix);
        SJERR_CallErr(buf2);
    } else {
        self->avail = self->buf_size;
        self->offset = 0;
    }
    SJCRS_Unlock();
}

/* --- SJMEM_GetNumData --- */
s32 SJMEM_GetNumData(SJ sj, s32 id) {
    char buf2[64];
    char buf1[64];
    SJMEM* self = (SJMEM*)sj;
    s32 r;
    SJCRS_Lock();
    if (self == NULL) {
        const char* suffix = " : NULL pointer is passed.";
        CRICRW_Strcpy(buf1, 0x40, "E2004090239");
        CRICRW_Strcat(buf1, 0x40, suffix);
        SJERR_CallErr(buf1);
        r = 0;
    } else if (self->valid == 0) {
        const char* suffix = " : Specified handle is invalid.";
        CRICRW_Strcpy(buf2, 0x40, "E2004090240");
        CRICRW_Strcat(buf2, 0x40, suffix);
        SJERR_CallErr(buf2);
        r = 0;
    } else if (id == 1) {
        r = self->avail;
    } else if (id == 0) {
        r = 0;
    } else {
        if (self->err_func) self->err_func(self->err_arg, -3);
        r = 0;
    }
    SJCRS_Unlock();
    return r;
}

/* --- SJMEM_GetChunk --- */
void SJMEM_GetChunk(SJ sj, s32 id, s32 size, SJCK* out) {
    SJCRS_Lock();
    sjmem_GetChunk((SJMEM*)sj, id, size, out);
    SJCRS_Unlock();
}

/* --- sjmem_GetChunk (internal, 0x134) --- */
void sjmem_GetChunk(SJMEM* self, s32 id, s32 size, SJCK* out) {
    if (self == NULL) {
        char buf[64];
        const char* suffix = " : NULL pointer is passed.";
        CRICRW_Strcpy(buf, 0x40, "E2004090241");
        CRICRW_Strcat(buf, 0x40, suffix);
        SJERR_CallErr(buf);
    } else if (self->valid == 0) {
        char buf[64];
        const char* suffix = " : Specified handle is invalid.";
        CRICRW_Strcpy(buf, 0x40, "E2004090242");
        CRICRW_Strcat(buf, 0x40, suffix);
        SJERR_CallErr(buf);
    } else if (id == 0) {
        out->len = 0;
        out->data = NULL;
    } else if (id == 1) {
        if (self->avail < size) size = self->avail;
        out->len = size;
        out->data = self->pool_mem + self->offset;
        self->offset += size;
        self->avail -= out->len;
    } else {
        out->len = 0;
        out->data = NULL;
        if (self->err_func) self->err_func(self->err_arg, -3);
    }
}

/* --- SJMEM_PutChunk --- */
void SJMEM_PutChunk(SJ sj, s32 id, SJCK* chunk) {
    SJCRS_Lock();
    sjmem_PutChunk((SJMEM*)sj, id, chunk);
    SJCRS_Unlock();
}

/* --- sjmem_PutChunk (internal, 0xFC) --- */
void sjmem_PutChunk(SJMEM* self, s32 id, SJCK* chunk) {
    if (self == NULL) {
        char buf[64];
        const char* suffix = " : NULL pointer is passed.";
        CRICRW_Strcpy(buf, 0x40, "E2004090243");
        CRICRW_Strcat(buf, 0x40, suffix);
        SJERR_CallErr(buf);
        goto end;
    }
    if (self->valid == 0) {
        char buf[64];
        const char* suffix = " : Specified handle is invalid.";
        CRICRW_Strcpy(buf, 0x40, "E2004090244");
        CRICRW_Strcat(buf, 0x40, suffix);
        SJERR_CallErr(buf);
        goto end;
    }
    if (chunk->len > 0 && chunk->data != NULL) goto body;
    goto exit;
exit:
    return;
body:
    if (id == 0) {
        /* no-op */
        return;
    }
    if (id == 1) {
        /* no-op */
        return;
    }
    chunk->len = 0;
    chunk->data = NULL;
    if (self->err_func) self->err_func(self->err_arg, -3);
end:
    return;
}

/* --- SJMEM_UngetChunk --- */
void SJMEM_UngetChunk(SJ sj, s32 id, SJCK* chunk) {
    SJCRS_Lock();
    sjmem_UngetChunk((SJMEM*)sj, id, chunk);
    SJCRS_Unlock();
}

/* --- sjmem_UngetChunk (internal, 0x18C) --- */
void sjmem_UngetChunk(SJMEM* self, s32 id, SJCK* chunk) {
    char buf_null[64];
    char buf_valid[64];
    if (self == NULL) {
        const char* suffix = " : NULL pointer is passed.";
        CRICRW_Strcpy(buf_null, 0x40, "E2004090245");
        CRICRW_Strcat(buf_null, 0x40, suffix);
        SJERR_CallErr(buf_null);
        goto end;
    }
    if (self->valid == 0) {
        const char* suffix = " : Specified handle is invalid.";
        CRICRW_Strcpy(buf_valid, 0x40, "E2004090246");
        CRICRW_Strcat(buf_valid, 0x40, suffix);
        SJERR_CallErr(buf_valid);
        goto end;
    }
    /* unget only applies to a live chunk */
    if (chunk->len > 0 && chunk->data != NULL) goto body;
    goto exit;
exit:
    return;
body:
    if (id == 0) {
        if (self->err_func) self->err_func(self->err_arg, -3);
        return;
    }
    if (id == 1) {
        /* rewind offset by chunk size (clamped at 0), return the
         * consumed bytes to avail (clamped at buf_size) */
        s32 new_offset = (self->offset - chunk->len);
        s32 new_avail;
        s32 clamped = (new_offset > 0) ? new_offset : 0;
        self->offset = clamped;
        new_avail = self->avail + chunk->len;
        if (self->buf_size < new_avail) new_avail = self->buf_size;
        self->avail = new_avail;
        if (clamped != (chunk->data - self->pool_mem)) {
            if (self->err_func) self->err_func(self->err_arg, -3);
        }
        return;
    }
    chunk->len = 0;
    chunk->data = NULL;
    if (self->err_func) self->err_func(self->err_arg, -3);
end:
    return;
}

/* --- SJMEM_IsGetChunk --- */
s32 SJMEM_IsGetChunk(SJ sj, s32 id, s32 size, s32* out) {
    s32 r;
    SJCRS_Lock();
    r = sjmem_IsGetChunk((SJMEM*)sj, id, size, out);
    SJCRS_Unlock();
    return r;
}

/* --- sjmem_IsGetChunk (internal, 0x128) --- */
s32 sjmem_IsGetChunk(SJMEM* self, s32 id, s32 size, s32* out) {
    s32 result;
    if (self == NULL) {
        char buf[64];
        const char* suffix = " : NULL pointer is passed.";
        CRICRW_Strcpy(buf, 0x40, "E2004090247");
        CRICRW_Strcat(buf, 0x40, suffix);
        SJERR_CallErr(buf);
        return 0;
    }
    if (self->valid == 0) {
        char buf[64];
        const char* suffix = " : Specified handle is invalid.";
        CRICRW_Strcpy(buf, 0x40, "E2004090248");
        CRICRW_Strcat(buf, 0x40, suffix);
        SJERR_CallErr(buf);
        return 0;
    }
    if (id == 0) {
        result = 0;
    } else if (id == 1) {
        result = size;
        if (self->avail < size) result = self->avail;
    } else {
        result = 0;
        if (self->err_func) self->err_func(self->err_arg, -3);
    }
    *out = result;
    return (result == size);
}

// name-guess: CRI's SJ API pairs SJMEM_GetBufPtr with SJMEM_GetBufSize. Retail keeps
// E2004090249/E2004090250 between sjmem_IsGetChunk's and SJMEM_GetBufSize's codes
// with no linked reference: the game never called it, so it was dead-stripped.
/* --- SJMEM_GetBufPtr --- */
u8* SJMEM_GetBufPtr(SJ sj) {
    char buf2[64];
    char buf1[64];
    SJMEM* self = (SJMEM*)sj;
    u8* r;
    SJCRS_Lock();
    if (self == NULL) {
        const char* suffix = " : NULL pointer is passed.";
        CRICRW_Strcpy(buf1, 0x40, "E2004090249");
        CRICRW_Strcat(buf1, 0x40, suffix);
        SJERR_CallErr(buf1);
        r = NULL;
    } else if (self->valid == 0) {
        const char* suffix = " : Specified handle is invalid.";
        CRICRW_Strcpy(buf2, 0x40, "E2004090250");
        CRICRW_Strcat(buf2, 0x40, suffix);
        SJERR_CallErr(buf2);
        r = NULL;
    } else {
        r = self->pool_mem;
    }
    SJCRS_Unlock();
    return r;
}

/* --- SJMEM_GetBufSize --- */
s32 SJMEM_GetBufSize(SJ sj) {
    char buf2[64];
    char buf1[64];
    SJMEM* self = (SJMEM*)sj;
    s32 r;
    SJCRS_Lock();
    if (self == NULL) {
        const char* suffix = " : NULL pointer is passed.";
        CRICRW_Strcpy(buf1, 0x40, "E2004090251");
        CRICRW_Strcat(buf1, 0x40, suffix);
        SJERR_CallErr(buf1);
        r = 0;
    } else if (self->valid == 0) {
        const char* suffix = " : Specified handle is invalid.";
        CRICRW_Strcpy(buf2, 0x40, "E2004090252");
        CRICRW_Strcat(buf2, 0x40, suffix);
        SJERR_CallErr(buf2);
        r = 0;
    } else {
        r = self->buf_size;
    }
    SJCRS_Unlock();
    return r;
}
