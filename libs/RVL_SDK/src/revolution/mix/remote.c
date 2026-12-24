// Mixer: volumes of the remote speakers

#include <revolution/AX.h>
#include <revolution/MIX.h>
#include <revolution/mix/MIXInternal.h>

MIXRmtChannel* __MIXRmtChannel;
MIXRmtChannel __s_MIXRmtChannel[AX_VOICE_MAX];

void MIXRmtSetVolumes(AXVPB* vpb, u32 mask, s32 v0, s32 v1, s32 v2, s32 v3,
                      s32 v4, s32 v5, s32 v6, s32 v7)
{
    s32 idx = vpb->index;
    u32 bit = mask & 0xF;
    MIXRmtChannel* ch = __MIXRmtChannel + idx;
    u32 tmp;

    tmp = ch->flags | bit;
    ch->vol[0] = v0;
    ch->vol[1] = v1;
    ch->vol[2] = v2;
    ch->vol[3] = v3;
    ch->vol[4] = v4;
    ch->vol[5] = v5;
    ch->vol[6] = v6;
    ch->vol[7] = v7;
    ch->flags = tmp | MIX_RMT_FLAG_UPDATE;
}

void MIXRmtSetFader(AXVPB* vpb, s32 selector, s32 value)
{
    s32 idx = vpb->index;
    MIXRmtChannel* ch = __MIXRmtChannel + idx;

    switch (selector) {
    case 0:
        ch->vol[0] = value;
        break;
    case 1:
        ch->vol[1] = value;
        break;
    case 2:
        ch->vol[2] = value;
        break;
    case 3:
        ch->vol[3] = value;
        break;
    }
    ch->flags |= MIX_RMT_FLAG_UPDATE;
}

void __MIXRmtUpdateSettings(s32 idx, AXVPB* out)
{
    MIXRmtChannel* ch = __MIXRmtChannel + idx;
    u32 flags = ch->flags;

    if (!(flags & (MIX_RMT_FLAG_COPY_DEST | MIX_RMT_FLAG_UPDATE)))
        return;

    if (flags & MIX_RMT_FLAG_COPY_DEST) {
        ch->cur0 = ch->dst0;
        ch->cur1 = ch->dst1;
        ch->cur2 = ch->dst2;
        ch->cur3 = ch->dst3;
        ch->cur4 = ch->dst4;
        ch->cur5 = ch->dst5;
        ch->cur6 = ch->dst6;
        ch->cur7 = ch->dst7;
        ch->flags &= ~MIX_RMT_FLAG_COPY_DEST;
    }

    if (ch->flags & MIX_RMT_FLAG_UPDATE) {
        ch->dst0 = __MIXGetVolume(ch->vol[0]);
        ch->dst2 = __MIXGetVolume(ch->vol[1]);
        ch->dst4 = __MIXGetVolume(ch->vol[2]);
        ch->dst6 = __MIXGetVolume(ch->vol[3]);

        if (ch->flags & MIX_RMT_FLAG_AUX0)
            ch->dst1 = __MIXGetVolume(ch->vol[4]);
        else
            ch->dst1 = __MIXGetVolume(ch->vol[0] + ch->vol[4]);

        if (ch->flags & MIX_RMT_FLAG_AUX1)
            ch->dst3 = __MIXGetVolume(ch->vol[5]);
        else
            ch->dst3 = __MIXGetVolume(ch->vol[1] + ch->vol[5]);

        if (ch->flags & MIX_RMT_FLAG_AUX2)
            ch->dst5 = __MIXGetVolume(ch->vol[6]);
        else
            ch->dst5 = __MIXGetVolume(ch->vol[2] + ch->vol[6]);

        if (ch->flags & MIX_RMT_FLAG_AUX3)
            ch->dst7 = __MIXGetVolume(ch->vol[7]);
        else
            ch->dst7 = __MIXGetVolume(ch->vol[3] + ch->vol[7]);

        ch->flags = (ch->flags & ~MIX_RMT_FLAG_UPDATE) | MIX_RMT_FLAG_COPY_DEST;
    }

    // Phase 3: output interpolation data for DSP
    {
        u16 bm;
        u16 cur;
        s32 step;
        u16* q = (u16*)&out->pb.rmtMix;

        cur = ch->cur0;
        *q++ = cur;
        bm = 0;
        if (cur != 0) bm |= 1;
        step = (ch->dst0 - ch->cur0) / 18;
        *q++ = (u16)step;
        if ((u16)step != 0) bm |= 2;

        cur = ch->cur1;
        *q++ = cur;
        if (cur != 0) bm |= 4;
        step = (ch->dst1 - ch->cur1) / 18;
        *q++ = (u16)step;
        if ((u16)step != 0) bm |= 8;

        cur = ch->cur2;
        *q++ = cur;
        if (cur != 0) bm |= 0x10;
        step = (ch->dst2 - ch->cur2) / 18;
        *q++ = (u16)step;
        if ((u16)step != 0) bm |= 0x20;

        cur = ch->cur3;
        *q++ = cur;
        if (cur != 0) bm |= 0x40;
        step = (ch->dst3 - ch->cur3) / 18;
        *q++ = (u16)step;
        if ((u16)step != 0) bm |= 0x80;

        cur = ch->cur4;
        *q++ = cur;
        if (cur != 0) bm |= 0x100;
        step = (ch->dst4 - ch->cur4) / 18;
        *q++ = (u16)step;
        if ((u16)step != 0) bm |= 0x200;

        cur = ch->cur5;
        *q++ = cur;
        if (cur != 0) bm |= 0x400;
        step = (ch->dst5 - ch->cur5) / 18;
        *q++ = (u16)step;
        if ((u16)step != 0) bm |= 0x800;

        cur = ch->cur6;
        *q++ = cur;
        if (cur != 0) bm |= 0x1000;
        step = (ch->dst6 - ch->cur6) / 18;
        *q++ = (u16)step;
        if ((u16)step != 0) bm |= 0x2000;

        cur = ch->cur7;
        *q++ = cur;
        if (cur != 0) bm |= 0x4000;
        step = (ch->dst7 - ch->cur7) / 18;
        *q++ = (u16)step;
        if ((u16)step != 0) bm |= 0x8000;

        out->pb.rmtMixerCtrl = bm;
    }

    out->sync |= 0x03000000;
}

void __MIXRmtResetChannel(s32 idx)
{
    MIXRmtChannel* ch = __MIXRmtChannel + idx;

    ch->flags = 0;
    ch->vol[0] = 0;
    ch->vol[1] = 0;
    ch->vol[2] = 0;
    ch->vol[3] = 0;
    ch->vol[4] = -0x3C0;
    ch->vol[5] = -0x3C0;
    ch->vol[6] = -0x3C0;
    ch->vol[7] = -0x3C0;

    ch->cur7 = 0;
    ch->cur6 = 0;
    ch->cur5 = 0;
    ch->cur4 = 0;
    ch->cur3 = 0;
    ch->cur2 = 0;
    ch->cur1 = 0;
    ch->cur0 = 0;
}
