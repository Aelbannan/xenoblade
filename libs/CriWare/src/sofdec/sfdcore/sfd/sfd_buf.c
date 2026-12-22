// sfd_buf.c - CriWare Sofdec buffer management unit
// Manages ring buffers, video frame buffers, and audio ring buffers
// for the Sofdec video playback system.

#include <harness_catalog.h>
#include "libs/CriWare/src/sofdec/sfdcore/sfd/sfd_types.h"
#include "libs/CriWare/src/sofdec/sfdcore/sfd/sfd_buf.h"

// Absorbed from criware_data (retail bytes) - generated
__attribute__((aligned(8))) const void * sfbuf_sjrbf_uuid; // bss off 0x0 (scalar, spec 0x4)
const void * sfbuf_sjmem_uuid; // bss off 0x4 (scalar, spec 0x4)

/* External function declarations */
extern SJ SJRBF_Create(void *pool_mem, s32 buf_size, s32 xtr_size);
extern SJ SJMEM_Create(void *pool_mem, s32 size);
extern s32 SJRBF_GetFlowCnt(SJ sj, s32 id, s32 reset);
extern s32 SJMEM_GetBufSize(SJ sj);
extern s32 SFTRN_IsSetup(SfdHandle *self, s32 idx);
extern void SFPTS_InitPtsQue(SfdPtsQue *q);
extern void SFPTS_ResetPtsQue(SfdPtsQue *q);
extern s32 SFLIB_SetErr(SfdHandle *h, u32 err_code);
extern void SFLIB_LockCs(void *cs);
extern void SFLIB_UnlockCs(void *cs);
extern s32 SFTRN_CallTrtTrif(SfdHandle *self, s32 idx, s32 funcIdx, s32 *arg4, s32 arg5);

/* Forward declarations for internal functions */
s32 sfbuf_InitRingSj(SfdBuf *buf, u8 **adr, s32 *sizes, s32 idx, s32 extra);
void sfbuf_InitVfrmBuf(SfdHandle *hn, SfdBuf *buf, u8 **adr, s32 *sizes, s32 idx);
void sfbuf_InitAringBuf(SfdBuf *buf, u8 **adr, s32 *sizes, s32 idx);
s32 sfbuf_RingGetSub(SfdHandle *self, s32 idx, SfdRingInf *inf, s32 id);
s32 sfbuf_RingAddSub(SfdHandle *self, s32 idx, s32 size, s32 id);

/* Buffer constants */
#define SFBUF_MAX_IDX   8
#define SFBUF_STATE_ACTIVE 5
#define SFBUF_STATE_READY  4
#define SFBUF_ERR_BASE     0xFF000400

/*
 * SFBUF_Init - Initialize global buffer allocators
 *
 * Creates temporary SJRBF and SJMEM objects to obtain their
 * internal buffer handles, stores them in globals, then destroys
 * the temporary objects.
 */
void SFBUF_Init(void *work) {
    void *pool[2];
    SJ obj;

    /* Create ring buffer and get its handle */
    obj = SJRBF_Create(pool, 8, 0);
    sfbuf_sjrbf_uuid = obj->vtbl->GetUuid(obj);
    obj->vtbl->Destroy(obj);

    /* Create memory buffer and get its handle */
    obj = SJMEM_Create(pool, 8);
    sfbuf_sjmem_uuid = obj->vtbl->GetUuid(obj);
    obj->vtbl->Destroy(obj);
}

/* Sets up all buffer slots of a player from its creation parameters */
s32 SFBUF_InitHn(SfdHandle *hn, SfdBuf *base, SfdCreateCfg *cfg) {
    u8 *cumulative[8];
    s32 *sizes = cfg->bufSiz;
    s32 extraSize;
    s32 r;
    s32 i;
    u8 *sum;

    /* The slots follow each other in the stream buffer */
    sum = cfg->stmBuf;
    cumulative[0] = sum;
    sum += sizes[0]; cumulative[1] = sum;
    sum += sizes[1]; cumulative[2] = sum;
    sum += sizes[2]; cumulative[3] = sum;
    sum += sizes[3]; cumulative[4] = sum;
    sum += sizes[4]; cumulative[5] = sum;
    sum += sizes[5]; cumulative[6] = sum;
    sum += sizes[6]; cumulative[7] = sum;

    extraSize = sizes[0] % cfg->packSiz;

    /* Initialize the three ring buffer slots, returning on first failure.
     * Slot 1 uses a fixed 0x800 extra size. */
    r = sfbuf_InitRingSj(base, cumulative, sizes, 0, extraSize);
    if (r != 0) return r;

    r = sfbuf_InitRingSj(base, cumulative, sizes, 1, 0x800);
    if (r != 0) return r;

    r = sfbuf_InitRingSj(base, cumulative, sizes, 2, 0);
    if (r != 0) return r;

    /* Video/audio buffer pairs for both transports */
    sfbuf_InitVfrmBuf(hn, base, cumulative, sizes, 3);
    sfbuf_InitAringBuf(base, cumulative, sizes, 4);
    sfbuf_InitVfrmBuf(hn, base, cumulative, sizes, 5);
    sfbuf_InitAringBuf(base, cumulative, sizes, 6);

    /* Set initial handle state: slot 7 is the user output channel record */
    base[7].state = 3;
    base[7].valid = 1;
    base[7].prepFlg = 0;
    base[7].termFlg = 0;
    base[7].inTrn = 9;
    base[7].outTrn = 9;
    for (i = 0; i < 3; i++) {
        base[7].u.uoch[i].sj = NULL;
        base[7].u.uoch[i].fn = NULL;
        base[7].u.uoch[i].usrFn = NULL;
        base[7].u.uoch[i].usrArg = NULL;
    }
    return 0;
}

/* Creates the ring buffer over size bytes; the last extra bytes repeat its
 * start. */
static s32 sfbuf_CreateRingSj(SfdSupplySj *sup, u8 *adr, s32 size, s32 extra) {
    sup->type = SFD_SJ_RBF;
    sup->base = adr;
    sup->size = size - extra;
    if (sup->size <= 0) {
        return SFLIB_SetErr(NULL, SFBUF_ERR_BASE + 0x0C);
    }
    sup->extra = extra;
    sup->field_0x14 = 0;
    sup->sj = SJRBF_Create(adr, sup->size, extra);
    if (sup->sj == NULL) {
        return SFLIB_SetErr(NULL, SFBUF_ERR_BASE + 0x0A);
    }
    return 0;
}

/*
 * sfbuf_InitRingSj - Initialize a single ring buffer slot
 *
 * Sets up the ring buffer at the given index with the specified
 * buffer size, extra size, and PTS queue initialization.
 */
s32 sfbuf_InitRingSj(SfdBuf *buf, u8 **adr, s32 *sizes, s32 idx, s32 extra) {
    s32 size = sizes[idx];
    s32 active;
    s32 state;
    s32 err;
    SfdSupplySj sup;
    u32 cs;
    SfdBuf *b;

    b = &buf[idx];
    if (size == 0) {
        /* Buffer not allocated - mark inactive */
        active = 0;
        state = SFBUF_STATE_READY;
    } else {
        active = 1;
        state = SFBUF_STATE_ACTIVE;
        err = sfbuf_CreateRingSj(&sup, adr[idx], size, extra);
        if (err != 0) {
            return err;
        }

        SFLIB_LockCs(&cs);
        b->valid = 1;
        b->u.ring.sup = sup;
        b->u.ring.dlmPos = NULL;
        b->u.ring.dlmEnd = NULL;
        b->u.ring.wTot = 0;
        b->u.ring.rTot = 0;
        SFLIB_UnlockCs(&cs);
        SFPTS_InitPtsQue(&b->u.ring.pts);
    }
    b->state = state;
    b->valid = active;
    b->prepFlg = 0;
    b->termFlg = 0;
    b->inTrn = 9;
    b->outTrn = 9;
    return 0;
}

/*
 * SFBUF_DestroySj - Destroy all active SJ buffer objects
 *
 * Iterates through the three primary buffer types (ring, vfrm, aring)
 * and destroys their associated SJ objects if they are in the active state.
 */
/* Destroys the SJ object of one buffer slot and clears it. Kept out of
 * SFBUF_DestroySj's dataflow so the record address stays materialized
 * across the virtual call. */
static void sfbuf_DestroySlot(SfdRingBuf *slot) {
    if (slot->sup.sj != NULL) {
        slot->sup.sj->vtbl->Destroy(slot->sup.sj);
        slot->sup.sj = NULL;
    }
}

/* The supply record address is kept in its own local: retail materialises the
 * slot base once and indexes the SJ object off it. */
void SFBUF_DestroySj(SfdHandle *self) {
    SfdBuf *slots = self->buf;
    SfdRingBuf *rec = &slots[0].u.ring;

    /* Ring buffer */
    if (slots[0].state == SFBUF_STATE_ACTIVE) {
        sfbuf_DestroySlot(rec);
    }

    /* Vfrm buffer */
    rec = &slots[1].u.ring;
    if (slots[1].state == SFBUF_STATE_ACTIVE) {
        sfbuf_DestroySlot(rec);
    }

    /* Aring buffer */
    rec = &slots[2].u.ring;
    if (slots[2].state == SFBUF_STATE_ACTIVE) {
        sfbuf_DestroySlot(rec);
    }
}

/*
 * sfbuf_InitVfrmBuf - Initialize video frame buffer
 *
 * Sets up a video frame buffer at the given index with the specified
 * sizes and pointers. Initializes the VFRM frame queue structure.
 */
void sfbuf_InitVfrmBuf(SfdHandle *hn, SfdBuf *buf, u8 **adr, s32 *sizes, s32 idx) {
    SfdVfrm *vfrm = hn->vfrm;
    SfdBuf *b = &buf[idx];
    s32 valid = (sizes[idx] != 0);
    s32 i;

    b->state = 1;
    b->valid = valid;
    b->prepFlg = 0;
    b->termFlg = 0;
    b->inTrn = 9;
    b->outTrn = 9;
    b->u.vfrm.memPtr = adr[idx];
    b->u.vfrm.size = sizes[idx];
    b->u.vfrm.field_0x08 = 0;
    b->u.vfrm.field_0x0c = 0;
    b->u.vfrm.vfrm = vfrm;
    for (i = 0; i < 16; i++) {
        b->u.vfrm.vfrm[i].state = 0;
    }
}

/*
 * sfbuf_InitAringBuf - Initialize audio ring buffer
 *
 * Sets up an audio ring buffer at the given index with the specified
 * sizes and pointers. Clears all ring control fields.
 */
void sfbuf_InitAringBuf(SfdBuf *buf, u8 **adr, s32 *sizes, s32 idx) {
    SfdBuf *b = &buf[idx];
    s32 valid = (sizes[idx] != 0);
    s32 i;

    b->state = 2;
    b->valid = valid;
    b->prepFlg = 0;
    b->termFlg = 0;
    b->inTrn = 9;
    b->outTrn = 9;
    b->u.aring.memPtr = adr[idx];
    b->u.aring.size = sizes[idx];
    for (i = 0; i < 10; i++) {
        b->u.aring.field_0x08[i] = 0;
    }
}

/* Checks what the application passed to SFBUF_SetSupplySj(). */
static s32 sfbuf_ChkSupplySj(SfdSupplySj *sup) {
    if (sup->sj == NULL) {
        return -1;
    }
    if (sup->type == SFD_SJ_RBF) {
        if (sup->base == NULL) {
            return -1;
        }
        if (sup->size <= 0) {
            return -1;
        }
        if (sup->field_0x14 > 0) {
            return -1;
        }
    }
    return 0;
}

/* Ring buffer the first set-up transport reads from. */
static s32 sfbuf_GetSupplyIdx(SfdHandle *self) {
    s32 idx;

    if (SFTRN_IsSetup(self, 1)) {
        idx = 0;
    } else if (SFTRN_IsSetup(self, 2)) {
        idx = 1;
    } else {
        s32 isSetup = SFTRN_IsSetup(self, 3);

        idx = 0;
        if (isSetup) {
            idx = 2;
        }
    }
    return idx;
}

/*
 * SFBUF_SetSupplySj - Install the stream joint supplied by the application
 *
 * @return 0 on success, error code on failure
 */
s32 SFBUF_SetSupplySj(SfdHandle *self, SfdSupplySj *sup) {
    s32 valid;
    SfdBuf *b;
    SfdRingBuf *ring;
    u32 cs;

    if (sfbuf_ChkSupplySj(sup) != 0) {
        return SFLIB_SetErr(self, SFBUF_ERR_BASE + 0x08);
    }
    b = &self->buf[sfbuf_GetSupplyIdx(self)];
    ring = &b->u.ring;
    if (b->state != SFBUF_STATE_READY) {
        return SFLIB_SetErr(self, SFBUF_ERR_BASE + 0x09);
    }
    valid = (sup->sj != NULL);
    SFLIB_LockCs(&cs);
    b->valid = valid;
    ring->sup = *sup;
    ring->dlmPos = NULL;
    ring->dlmEnd = NULL;
    ring->wTot = 0;
    ring->rTot = 0;
    SFLIB_UnlockCs(&cs);
    SFPTS_ResetPtsQue(&ring->pts);
    return 0;
}

/*
 * fn_803C1CAC - Check transport setup status and supply availability
 *
 * Checks if any transport (video/audio/subtitle) is set up and has
 * a valid supply buffer configured.
 *
 * @param self  Buffer handle
 * @return 1 if supply available, 0 otherwise
 */
s32 fn_803C1CAC(SfdHandle *self) {
    SfdBuf *b = &self->buf[sfbuf_GetSupplyIdx(self)];

    if (b->valid == 0 || b->u.ring.sup.sj == NULL) {
        return 0;
    }
    return 1;
}

/*
 * SFBUF_SetUoch - Set UOCH (user operation channel) data
 *
 * Copies a 4-field UOCH structure into the buffer's UOCH slot.
 *
 * @param self    Buffer handle
 * @param idx     Buffer index
 * @param sub_idx Sub-index (UOCH slot)
 * @param src     Source UOCH data (4 x u32)
 */
void SFBUF_SetUoch(SfdHandle *self, s32 idx, s32 sub_idx, SfdUoch *src) {
    self->buf[idx].u.uoch[sub_idx] = *src;
}

/*
 * SFBUF_GetUoch - Get UOCH (user operation channel) data
 *
 * Reads a 4-field UOCH structure from the buffer's UOCH slot.
 */
void SFBUF_GetUoch(SfdHandle *self, s32 idx, s32 sub_idx, SfdUoch *dst) {
    *dst = self->buf[idx].u.uoch[sub_idx];
}

/* Looks at everything on one line of a stream joint without taking it: two
 * pieces when it wraps around. */
static void sfbuf_PeekChunk(SJ sj, s32 id, SJCK *ck, SJCK *ck2) {
    s32 num = sj->vtbl->GetNumData(sj, id);

    sj->vtbl->GetChunk(sj, id, 0x7FFFFFFF, ck);
    if (ck->len < num) {
        sj->vtbl->GetChunk(sj, id, 0x7FFFFFFF, ck2);
        sj->vtbl->UngetChunk(sj, id, ck2);
    } else {
        ck2->data = NULL;
        ck2->len = 0;
    }
    sj->vtbl->UngetChunk(sj, id, ck);
}

/*
 * SFBUF_RingGetWrite - Get write access to ring buffer
 */
s32 SFBUF_RingGetWrite(SfdHandle *self, s32 idx, SfdRingInf *inf) {
    return sfbuf_RingGetSub(self, idx, inf, SJ_FREE);
}

/*
 * SFBUF_RingGetRead - Get read access to ring buffer
 */
s32 SFBUF_RingGetRead(SfdHandle *self, s32 idx, SfdRingInf *inf) {
    return sfbuf_RingGetSub(self, idx, inf, SJ_DATA);
}

/*
 * sfbuf_RingGetSub - Describe the readable or writable part of a ring buffer
 */
s32 sfbuf_RingGetSub(SfdHandle *self, s32 idx, SfdRingInf *inf, s32 id) {
    SfdBuf *b = &self->buf[idx];
    SJ sj;
    SJCK ck;
    SJCK ck2;

    inf->ck[0].data = NULL;
    inf->ck[0].len = 0;
    inf->ck[1].data = NULL;
    inf->ck[1].len = 0;
    inf->field_0x10[0] = 0;
    inf->field_0x10[1] = 0;
    inf->field_0x10[2] = 0;
    sj = b->u.ring.sup.sj;
    if (b->valid == 0 || sj == NULL) {
        return 0;
    }
    sfbuf_PeekChunk(sj, id, &ck, &ck2);
    inf->ck[0].data = ck.data;
    inf->ck[0].len = ck.len;
    inf->ck[1].data = ck2.data;
    inf->ck[1].len = ck2.len;
    return 0;
}

/* The recorded DLM no longer points at live data once it was read. */
static void sfbuf_UpdateDlm(SfdRingBuf *ring) {
    SJCK ck;
    SJCK ck2;
    u8 *pos;

    sfbuf_PeekChunk(ring->sup.sj, SJ_DATA, &ck, &ck2);
    pos = ring->dlmPos;
    if (pos >= ck.data && pos < ck.data + ck.len) {
        return;
    }
    if (pos >= ck2.data && pos < ck2.data + ck2.len) {
        return;
    }
    ring->dlmPos = NULL;
    ring->dlmEnd = NULL;
}

/*
 * SFBUF_RingAddWrite - Add data to ring buffer (write mode)
 */
s32 SFBUF_RingAddWrite(SfdHandle *self, s32 idx, s32 size, s32 arg3) {
    return sfbuf_RingAddSub(self, idx, size, 0);
}

/*
 * SFBUF_RingAddRead - Add data to ring buffer (read mode)
 */
s32 SFBUF_RingAddRead(SfdHandle *self, s32 idx, s32 size) {
    return sfbuf_RingAddSub(self, idx, size, 1);
}

/* Hands up to nbyte bytes over to the other line. */
static void sfbuf_MoveChunk(SJ sj, s32 id, s32 nbyte, SJCK *ck) {
    s32 dst = (id == SJ_FREE) ? SJ_DATA : SJ_FREE;

    sj->vtbl->GetChunk(sj, id, nbyte, ck);
    sj->vtbl->PutChunk(sj, dst, ck);
}

/*
 * sfbuf_RingAddSub - Move size bytes from one line of a ring buffer to the other
 *
 * @return 0 on success, error code on failure
 */
s32 sfbuf_RingAddSub(SfdHandle *self, s32 idx, s32 size, s32 id) {
    s32 ret = 0;
    SfdBuf *b = &self->buf[idx];
    SfdRingBuf *ring = &b->u.ring;
    SJ sj = ring->sup.sj;
    SJCK ck;

    if (size == 0) {
        return 0;
    }
    if (b->valid == 0 || sj == NULL) {
        return 0;
    }
    sfbuf_MoveChunk(sj, id, size, &ck);
    if (ck.len < size) {
        SJCK ck2;
        s32 rest = size - ck.len;

        sfbuf_MoveChunk(sj, id, rest, &ck2);
        if (ck2.len < rest) {
            ret = SFLIB_SetErr(self, SFBUF_ERR_BASE + 0x0B);
        }
    }
    if (id == SJ_DATA && idx == 1) {
        sfbuf_UpdateDlm(ring);
    }
    if (id == SJ_DATA) {
        if (ring->rTot >= 0) {
            ring->rTot += size;
        }
    } else {
        if (ring->wTot >= 0) {
            ring->wTot += size;
        }
    }
    self->field_0x0050 = 1;
    return ret;
}

/*
 * SFBUF_RingGetDlm - Get DLM (decode latency marker) values
 *
 * Thread-safe read of the DLM pointer and size from the ring buffer.
 *
 * @param self  Buffer handle
 * @param idx   Buffer index
 * @param dlm   Output: DLM pointer
 * @param end   Output: end of the searched data
 */
void SFBUF_RingGetDlm(SfdHandle *self, s32 idx, u8 **dlm, u8 **end) {
    SfdBuf *b = &self->buf[idx];
    u32 cs;

    SFLIB_LockCs(&cs);
    *dlm = b->u.ring.dlmPos;
    *end = b->u.ring.dlmEnd;
    SFLIB_UnlockCs(&cs);
}

/*
 * SFBUF_RingSetDlm - Set DLM (decode latency marker) values
 *
 * Thread-safe write of the DLM pointer and size to the ring buffer.
 *
 * @param self  Buffer handle
 * @param idx   Buffer index
 * @param dlm   DLM pointer value
 * @param end   End of the searched data
 */
void SFBUF_RingSetDlm(SfdHandle *self, s32 idx, u8 *dlm, u8 *end) {
    SfdBuf *b = &self->buf[idx];
    u32 cs;

    SFLIB_LockCs(&cs);
    b->u.ring.dlmPos = dlm;
    b->u.ring.dlmEnd = end;
    SFLIB_UnlockCs(&cs);
}

/*
 * SFBUF_GetRingBufSiz - Get ring buffer size
 *
 * @param self  Buffer handle
 * @param idx   Buffer index
 * @return Buffer size in bytes
 */
s32 SFBUF_GetRingBufSiz(SfdHandle *self, s32 idx) {
    return self->buf[idx].u.ring.sup.size;
}

/*
 * SFBUF_GetRTot - Get read total counter
 *
 * @param self  Buffer handle
 * @param idx   Buffer index
 * @return Read total
 */
s32 SFBUF_GetRTot(SfdHandle *self, s32 idx) {
    return self->buf[idx].u.ring.rTot;
}

/*
 * SFBUF_GetWTot - Get write total counter (thread-safe)
 *
 * Computes the write total by combining the stored write total
 * with the current ring buffer write position when needed.
 *
 * @param self  Buffer handle
 * @param idx   Buffer index
 * @return Write total (clamped to 0x7FFFFFFF)
 */
s32 SFBUF_GetWTot(SfdHandle *self, s32 idx) {
    SfdBuf *b = &self->buf[idx];
    u32 cs;
    s32 wtot;
    s32 rtot;

    SFLIB_LockCs(&cs);

    wtot = b->u.ring.wTot;
    rtot = b->u.ring.rTot;

    if (wtot == 0 && rtot != 0) {
        SJ sj = b->u.ring.sup.sj;
        wtot = rtot + sj->vtbl->GetNumData(sj, SJ_DATA);
    }

    if (wtot < 0) {
        wtot = 0x7FFFFFFF;
    }

    SFLIB_UnlockCs(&cs);

    return wtot;
}

/*
 * SFBUF_RingGetSj - Get ring buffer SJ (supply) object
 *
 * @param self  Buffer handle
 * @param idx   Buffer index
 * @param out   Output: pointer to store SJ object
 * @return 0 on success, error code on failure
 */
s32 SFBUF_RingGetSj(SfdHandle *self, s32 idx, SJ *out) {
    SfdBuf *b = &self->buf[idx];

    *out = NULL;

    /* Check if buffer is active */
    if (b->valid == 0) {
        return SFLIB_SetErr(self, SFBUF_ERR_BASE + 0x01);
    }

    /* Return the SJ object */
    *out = b->u.ring.sup.sj;
    return 0;
}

/*
 * SFBUF_AddRtotSj - Add to read total counter
 *
 * Increments the read total for the specified buffer.
 * Skips the update if the counter is negative (disabled).
 *
 * @param self    Buffer handle
 * @param idx     Buffer index
 * @param addend  Value to add to read total
 */
void SFBUF_AddRtotSj(SfdHandle *self, s32 idx, s32 addend) {
    s32 *ptr = &self->buf[idx].u.ring.rTot;
    if (*ptr < 0) return;
    *ptr += addend;
}

/*
 * SFBUF_VfrmGetRead - Get video frame read data
 *
 * If the buffer is not active, delegates to the transport
 * layer to handle the video frame read.
 *
 * @param self  Buffer handle
 * @param idx   Buffer index
 * @param out   Output data pointer
 * @param size  Requested size
 * @return Result from transport layer, or 0 if active
 */
int SFBUF_VfrmGetRead(SfdHandle *self, s32 idx, s32 *out, s32 size) {
    SfdBuf *b = &self->buf[idx];

    if (b->valid == 0) {
        return SFTRN_CallTrtTrif(self, b->inTrn, 0x0B, out, size);
    }
    return 0;
}

/*
 * SFBUF_VfrmAddRead - Add to video frame read counter
 *
 * Updates the video frame read position and marks buffer as updated.
 * Delegates to transport layer if buffer is not active.
 *
 * @param self  Buffer handle
 * @param idx   Buffer index
 * @param size  Data size to add
 * @param flags Additional flags
 */
int SFBUF_VfrmAddRead(SfdHandle *self, s32 idx, s32 size, s32 flags) {
    SfdBuf *b = &self->buf[idx];
    s32 savedFlags = flags;
    s32 result = 0;

    if (b->valid == 0) {
        result = SFTRN_CallTrtTrif(self, b->inTrn, 0x0C,
                                   (s32 *)size, savedFlags);
    }

    self->field_0x0050 = 1;
    return result;
}

/*
 * SFBUF_SetPrepFlg - Set preparation flag
 *
 * @param self  Buffer handle
 * @param idx   Buffer index (8 = skip)
 * @param val   Flag value
 */
void SFBUF_SetPrepFlg(SfdHandle *self, s32 idx, u32 val) {
    if (idx == SFBUF_MAX_IDX) return;
    self->buf[idx].prepFlg = val;
}

/*
 * SFBUF_GetPrepFlg - Get preparation flag
 *
 * @param self  Buffer handle
 * @param idx   Buffer index (8 = return 0)
 * @return Flag value
 */
int SFBUF_GetPrepFlg(SfdHandle *self, s32 idx) {
    if (idx == SFBUF_MAX_IDX) return 0;
    return self->buf[idx].prepFlg;
}

/*
 * SFBUF_SetTermFlg - Set termination flag
 *
 * @param self  Buffer handle
 * @param idx   Buffer index (8 = skip)
 * @param val   Flag value
 */
void SFBUF_SetTermFlg(SfdHandle *self, s32 idx, u32 val) {
    if (idx == SFBUF_MAX_IDX) return;
    self->buf[idx].termFlg = val;
}

/*
 * SFBUF_GetTermFlg - Get termination flag
 *
 * @param self  Buffer handle
 * @param idx   Buffer index (8 = return 1)
 * @return Flag value
 */
int SFBUF_GetTermFlg(SfdHandle *self, s32 idx) {
    if (idx == SFBUF_MAX_IDX) return 1;
    return self->buf[idx].termFlg;
}

/*
 * SFBUF_RingGetDataSiz - Get total data size in ring buffer
 *
 * Retrieves the current read buffer information and returns
 * the sum of both data segments (for circular buffer wrap).
 *
 * @param self  Buffer handle
 * @param idx   Buffer index
 * @return Total data size available
 */
s32 SFBUF_RingGetDataSiz(SfdHandle *self, s32 idx) {
    SfdRingInf inf;
    sfbuf_RingGetSub(self, idx, &inf, SJ_DATA);
    return inf.ck[0].len + inf.ck[1].len;
}

/*
 * SFBUF_GetFlowCnt - Get flow control counters
 *
 * Queries the flow control state from the appropriate buffer
 * object (ring buffer or memory buffer) and stores the results.
 *
 * @param sj        Stream joint
 * @param readCnt   Output: read flow count
 * @param writeCnt  Output: write flow count
 */
void SFBUF_GetFlowCnt(SJ sj, u32 *readCnt, u32 *writeCnt) {
    u32 *w = writeCnt;
    u32 *r = readCnt;
    int flag;

    /* Identify the buffer object by its UUID (virtual slot 0x10) and
     * query flow counters through the matching concrete API. */
    flag = (sj->vtbl->GetUuid(sj) == sfbuf_sjrbf_uuid);
    if (flag) {
        *r = SJRBF_GetFlowCnt(sj, 1, 1);
        *w = SJRBF_GetFlowCnt(sj, 0, 1);
    } else {
        flag = (sj->vtbl->GetUuid(sj) == sfbuf_sjmem_uuid);
        if (flag) {
            *r = SJMEM_GetBufSize(sj);
            *w = *r - sj->vtbl->GetNumData(sj, SJ_DATA);
        } else {
            *r = 0;
            *w = 0;
        }
    }
}

/*
 * SFBUF_UpdateFlowCnt - Update flow control counter
 *
 * Advances the 64-bit "supplied bytes" counter: the low word is re-synced to
 * the library count x, and the high word accumulates one carry per wrap. The
 * carry is the bit of the previous low word that differs from x. Retail builds
 * this as a *signed* 64-bit add whose high half is then discarded (the two
 * dead `srawi` sign-extensions in front of the addc are that add's remains),
 * which is why the definition returns u64: only the carry crosses into the
 * high word, but the ABI result is a two-word value. */
u64 SFBUF_UpdateFlowCnt(u32 hi, u32 lo, u32 x) {
    s64 carry = (s32)((lo << __cntlzw(lo ^ x)) >> 31);
    u64 v = (u64)(s32)hi + (u64)carry;
    return (v << 32) | x;
}
