// zlib 1.2.3 adler32.c and inffast.c

#include "monolib/lib/UnkClass_80460C34.hpp"

#define BASE 65521UL /* largest prime smaller than 65536 */
#define NMAX 5552    /* largest n with 255n(n+1)/2 + (n+1)(BASE-1) < 2^32 */

#define DO1(buf, i) { adler += (buf)[i]; sum2 += adler; }
#define DO2(buf, i) DO1(buf, i); DO1(buf, i + 1);
#define DO4(buf, i) DO2(buf, i); DO2(buf, i + 2);
#define DO8(buf, i) DO4(buf, i); DO4(buf, i + 4);
#define DO16(buf)   DO8(buf, 0); DO8(buf, 8);

extern "C" uLong adler32(uLong adler, const Byte* buf, uInt len)
{
    uLong sum2;
    uInt n;

    /* split Adler-32 into component sums */
    sum2 = (adler >> 16) & 0xffff;
    adler &= 0xffff;

    /* in case user likes doing a byte at a time, keep it fast */
    if (len == 1) {
        adler += buf[0];
        if (adler >= BASE)
            adler -= BASE;
        sum2 += adler;
        if (sum2 >= BASE)
            sum2 -= BASE;
        return adler | (sum2 << 16);
    }

    /* initial Adler-32 value (deferred check for len == 1 speed) */
    if (buf == 0)
        return 1;

    /* in case short lengths are provided, keep it somewhat fast */
    if (len < 16) {
        while (len--) {
            adler += *buf++;
            sum2 += adler;
        }
        if (adler >= BASE)
            adler -= BASE;
        sum2 %= BASE;
        return adler | (sum2 << 16);
    }

    /* do length NMAX blocks -- requires just one modulo operation */
    while (len >= NMAX) {
        len -= NMAX;
        n = NMAX / 16; /* NMAX is divisible by 16 */
        do {
            DO16(buf); /* 16 sums unrolled */
            buf += 16;
        } while (--n);
        adler %= BASE;
        sum2 %= BASE;
    }

    /* do remaining bytes (less than NMAX, still just one modulo) */
    if (len) { /* avoid modulos if none remaining */
        while (len >= 16) {
            len -= 16;
            DO16(buf);
            buf += 16;
        }
        while (len--) {
            adler += *buf++;
            sum2 += adler;
        }
        adler %= BASE;
        sum2 %= BASE;
    }

    /* return recombined sums */
    return adler | (sum2 << 16);
}

#define OFF 1
#define PUP(a) (*++(a))

#define PULLBYTE()                       \
    do {                                     \
        hold += (uLong)PUP(in) << bits;    \
        bits += 8;                           \
    } while (0)

#define DROPBITS(n)                      \
    do {                                     \
        hold >>= (n);                        \
        bits -= (n);                         \
    } while (0)

/*
 * Decode compressed blocks until input runs low (less than 5 bytes in
 * hand) or output gets within 257 bytes of full, updating the stream
 * and decoder state in place. `start` is the caller's initial
 * avail_out, used to recover the output run base.
 */
extern "C" void inflate_fast(z_stream* strm, uInt start)
{
    inflate_state* state;
    Byte* in;
    Byte* last;
    Byte* out;
    Byte* beg;
    Byte* end;
    uInt wsize;
    uInt whave;
    uInt write;
    Byte* window;
    uLong hold;
    uInt bits;
    const code* lcode;
    const code* dcode;
    uInt lmask;
    uInt dmask;
    code here;
    uInt op;
    uInt len;
    uInt dist;
    Byte* from;

    /* copy state to local variables */
    state = strm->state;
    in = strm->next_in - OFF;
    last = in + (strm->avail_in - 5);
    out = strm->next_out - OFF;
    beg = out - (start - strm->avail_out);
    end = out + (strm->avail_out - 257);
    wsize = state->wsize;
    whave = state->whave;
    write = state->write;
    window = state->window;
    hold = state->hold;
    bits = state->bits;
    lcode = state->lencode;
    dcode = state->distcode;
    lmask = (1U << state->lenbits) - 1;
    dmask = (1U << state->distbits) - 1;

    /* decode literals and length/distance pairs */
    do {
        if (bits < 15) {
            PULLBYTE();
            PULLBYTE();
        }
        here = lcode[hold & lmask];
    dolen:
        op = here.bits;
        DROPBITS(op);
        op = here.op;
        if (op == 0) {
            /* literal */
            PUP(out) = (Byte)here.val;
        }
        else if (op & 16) {
            /* length base */
            len = here.val;
            op &= 15; /* number of extra bits */
            if (op) {
                if (bits < op) {
                    PULLBYTE();
                }
                len += hold & ((1U << op) - 1);
                DROPBITS(op);
            }
            if (bits < 15) {
                PULLBYTE();
                PULLBYTE();
            }
            here = dcode[hold & dmask];
        dodist:
            op = here.bits;
            DROPBITS(op);
            op = here.op;
            if (op & 16) {
                /* distance base */
                dist = here.val;
                op &= 15; /* number of distance bits */
                if (bits < op) {
                    PULLBYTE();
                    if (bits < op) {
                        PULLBYTE();
                    }
                }
                dist += hold & ((1U << op) - 1);
                DROPBITS(op);
                op = (uInt)(out - beg); /* max distance in output */
                if (dist > op) {
                    /* see if copy from window */
                    op = dist - op; /* distance back in window */
                    if (op > whave) {
                        strm->msg = "invalid distance too far back";
                        state->mode = BAD;
                        break;
                    }
                    from = window - OFF;
                    if (write == 0) {
                        /* very common case */
                        from += wsize - op;
                        if (op < len) {
                            /* some from window */
                            len -= op;
                            do {
                                PUP(out) = PUP(from);
                            } while (--op);
                            from = out - dist; /* rest from output */
                        }
                    }
                    else if (write < op) {
                        /* wrap around window */
                        from += wsize + write - op;
                        op -= write;
                        if (op < len) {
                            /* some from end of window */
                            len -= op;
                            do {
                                PUP(out) = PUP(from);
                            } while (--op);
                            from = window - OFF;
                            if (write < len) {
                                /* some from start of window */
                                op = write;
                                len -= op;
                                do {
                                    PUP(out) = PUP(from);
                                } while (--op);
                                from = out - dist; /* rest from output */
                            }
                        }
                    }
                    else {
                        /* contiguous in window */
                        from += write - op;
                        if (op < len) {
                            /* some from window */
                            len -= op;
                            do {
                                PUP(out) = PUP(from);
                            } while (--op);
                            from = out - dist; /* rest from output */
                        }
                    }
                    while (len > 2) {
                        PUP(out) = PUP(from);
                        PUP(out) = PUP(from);
                        PUP(out) = PUP(from);
                        len -= 3;
                    }
                    if (len) {
                        PUP(out) = PUP(from);
                        if (len > 1)
                            PUP(out) = PUP(from);
                    }
                }
                else {
                    /* copy direct from output */
                    from = out - dist;
                    do {
                        /* minimum length is three */
                        PUP(out) = PUP(from);
                        PUP(out) = PUP(from);
                        PUP(out) = PUP(from);
                        len -= 3;
                    } while (len > 2);
                    if (len) {
                        PUP(out) = PUP(from);
                        if (len > 1)
                            PUP(out) = PUP(from);
                    }
                }
            }
            else if ((op & 64) == 0) {
                /* 2nd level distance code */
                here = dcode[here.val + (hold & ((1U << op) - 1))];
                goto dodist;
            }
            else {
                strm->msg = "invalid distance code";
                state->mode = BAD;
                break;
            }
        }
        else if ((op & 64) == 0) {
            /* 2nd level length code */
            here = lcode[here.val + (hold & ((1U << op) - 1))];
            goto dolen;
        }
        else if (op & 32) {
            /* end of block */
            state->mode = TYPE;
            break;
        }
        else {
            strm->msg = "invalid literal/length code";
            state->mode = BAD;
            break;
        }
    } while (in < last && out < end);

    /* return unused bytes (on entry, bits < 8, so in won't go too far back) */
    len = bits >> 3;
    in -= len;
    bits -= len << 3;
    hold &= (1U << bits) - 1;

    /* update state and return */
    strm->next_in = in + OFF;
    strm->next_out = out + OFF;
    strm->avail_in = (uInt)(in < last ? 5 + (last - in) : 5 - (in - last));
    strm->avail_out = (uInt)(out < end ? 257 + (end - out) : 257 - (out - end));
    state->hold = hold;
    state->bits = bits;
}

