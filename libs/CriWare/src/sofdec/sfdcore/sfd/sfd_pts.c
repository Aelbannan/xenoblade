// Auto-scaffolded catalog TU for CriWare/src/sofdec/sfdcore/sfd/sfd_pts
// Replace stubs with high-level C/C++ during decomp.

#include <harness_catalog.h>
#include <string.h>
#include "libs/CriWare/src/sofdec/sfdcore/sfd/sfd_types.h"

s32 SFLIB_CheckHn(void* h);
s32 SFLIB_SetErr(void* h, u32 err_code);

// PTS queue descriptor lives in SfdBuf::pts (handle+0x13f0 + idx*0x74); the
// queue record the demuxer hands in is the same shape as SfdPtsEntry.

s32 sfpts_SearchPtsQue(SfdPtsQue* q, u8* target, u8* win_start, s32 win_len);

void SFPTS_InitPtsQue(SfdPtsQue* q) {
    q->entries = NULL;
    q->maxIdx = 0;
    q->count = 0;
    q->wr = 0;
    q->rd = 0;
}

void SFPTS_ResetPtsQue(SfdPtsQue* q) {
    q->count = 0;
    q->wr = 0;
    q->rd = 0;
}

s32 SFD_SetVideoPts(SfdHandle* self, void* pts, s32 size) {
    if (pts == 0 || size <= 0)
        return 0;
    if (SFLIB_CheckHn(self)) {
        return SFLIB_SetErr(0, 0xFF000165);
    }
    s32 count;
    u8* aligned;
    aligned = (u8*)(((u32)pts + 7) & ~7);
    count = size - (s32)(aligned - (u8*)pts);
    memset(aligned, 0, count);
    self->buf[1].u.ring.pts.entries = (SfdPtsEntry*)aligned;
    self->buf[1].u.ring.pts.maxIdx = count / 16;
    self->buf[1].u.ring.pts.count = 0;
    self->buf[1].u.ring.pts.wr = 0;
    self->buf[1].u.ring.pts.rd = 0;
    return 0;
}

/* Appends an entry; full tells the caller there is no room for another. */
static s32 sfpts_PutPtsQue(SfdPtsQue* q, SfdPtsEntry* ent, s32* full) {
    s32 wr;
    s32 next;
    SfdPtsEntry* e;

    if (q->count == q->maxIdx) {
        *full = 1;
        return -1;
    }
    wr = q->wr;
    e = &q->entries[wr];
    *e = *ent;
    next = (wr + 1 < q->maxIdx) ? wr + 1 : wr + 1 - q->maxIdx;
    q->count++;
    q->wr = next;
    if (q->count >= q->maxIdx) {
        *full = 1;
    } else {
        *full = 0;
    }
    return 0;
}

s32 SFPTS_WritePtsQue(SfdHandle* self, s32 idx, SfdPtsEntry* ent, s32* full) {
    SfdPtsQue* q;

    *full = 0;
    if (ent->pts < 0)
        return 0;
    q = &self->buf[idx].u.ring.pts;
    if (q->entries == NULL)
        return 0;
    if (sfpts_PutPtsQue(q, ent, full) == -1)
        return SFLIB_SetErr(self, 0xFF000421);
    return 0;
}

s32 SFPTS_ReadPtsQue(SfdHandle* self, s32 idx, u8* pos, SfdPtsEntry* out) {
    SfdRingBuf* ring;
    SfdPtsQue* q;
    u8* base;
    s32 size;

    out->pts = -1;
    ring = &self->buf[idx].u.ring;
    q = &ring->pts;
    base = ring->sup.base;
    size = ring->sup.size;
    if (q->entries == NULL)
        return 0;

    if (pos == NULL) {
        if (q->count != 0) {
            s32 next;

            *out = q->entries[q->rd];
            next = q->rd + 1;
            q->rd = (next < q->maxIdx) ? next : next - q->maxIdx;
            q->count--;
        }
    } else {
        /* a position in the mirrored tail belongs to the start of the ring */
        if (pos >= base + size)
            pos -= size;
        if (q->count != 0) {
            s32 found = sfpts_SearchPtsQue(q, pos, base, size);

            if (found != -1) {
                s32 rd = q->rd + found;

                rd = (rd < q->maxIdx) ? rd : rd - q->maxIdx;
                q->count -= found;
                q->rd = rd;
                *out = q->entries[rd];
            }
        }
    }
    return 0;
}

s32 sfpts_SearchPtsQue(SfdPtsQue* q, u8* target, u8* win_start, s32 win_len) {
    s32 start;
    s32 i;
    s32 maxIdx;
    u8* win_end;
    s32 count;
    win_end = win_start + win_len;
    count = q->count;
    maxIdx = q->maxIdx;
    start = q->rd;
    i = 0;

    for (; i < count; i++) {
        u8* entry_pos = q->entries[start].pos;
        s32 entry_size = q->entries[start].size;
        u8* entry_end = entry_pos + entry_size;

        if (entry_end <= win_end) {
            if (entry_pos <= target && target < entry_end)
                return i;
        } else {
            if (entry_pos <= target && target < win_end)
                goto found;
            if (win_start <= target && target < entry_end - win_len) {
            found:
                return i;
            }
        }

        start = (start + 1 < maxIdx) ? start + 1 : start + 1 - maxIdx;
    }
    return -1;
}

int SFPTS_IsPtsQueFull(SfdHandle* self, int idx) {
    if (self->buf[idx].u.ring.pts.entries == 0) return 0;
    return self->buf[idx].u.ring.pts.count >= self->buf[idx].u.ring.pts.maxIdx;
}
