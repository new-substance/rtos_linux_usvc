#include "misc.h"

#include "stdlib.h"      /* get intrinsic definitions */

/* for non visual studio probably need no long version, 32 bit only
 * i.e., _rotl and _rotr */
//#pragma intrinsic(_lrotl, _lrotr)

unsigned _rotr (unsigned val,int shift)
{
        register unsigned lobit;        /* non-zero means lo bit set */
        register unsigned num = val;    /* number to rotate */

        shift &= 0x1f;                  /* modulo 32 -- this will also make
                                           negative shifts work */
        while (shift--) {
                lobit = num & 1;        /* get high bit */
                num >>= 1;              /* shift right one bit */
                if (lobit)
                        num |= 0x80000000;  /* set hi bit if lo bit was set */
        }
        return num;
}


unsigned _rotl (unsigned val,int shift)
{
        register unsigned hibit;        /* non-zero means hi bit set */
        register unsigned num = val;    /* number to rotate */
        shift &= 0x1f;                  /* modulo 32 -- this will also make
                                           negative shifts work */
        while (shift--) {
                hibit = num & 0x80000000;  /* get high bit */
                num <<= 1;              /* shift left one bit */
                if (hibit)
                        num |= 1;       /* set lo bit if hi bit was set */
        }
        return num;
}

//这个函数就是将_rotl函数做再次封装
unsigned long _lrotl (unsigned long val,int shift)
{
        return( (unsigned long) _rotl((unsigned) val, shift) );
}

//对右移函数做再次封装
unsigned long _lrotr (unsigned long val,int shift)
{
        return( (unsigned long) _rotr((unsigned) val, shift) );
}

word32 rotlFixed(word32 x, word32 y)
{
	return y ? _lrotl(x, y) : x;
}

word32 rotrFixed(word32 x, word32 y)
{
	return y ? _lrotr(x, y) : x;
}

word32 ByteReverseWord32(word32 value)
{
//#ifdef PPC_INTRINSICS
//    /* PPC: load reverse indexed instruction */
//    return (word32)__lwbrx(&value,0);
//#elif defined(__ICCARM__)
//    return (word32)__REV(value);
//#elif defined(KEIL_INTRINSICS)
//    return (word32)__rev(value);
//#elif defined(__CCRX__)
//    return (word32)_builtin_revl(value);
//#elif defined(WOLF_ALLOW_BUILTIN) && \
//        defined(__GNUC_PREREQ) && __GNUC_PREREQ(4, 3)
//    return (word32)__builtin_bswap32(value);
//#elif defined(WOLFSSL_BYTESWAP32_ASM) && defined(__GNUC__) && \
//      defined(__aarch64__)
//    __asm__ volatile (
//        "REV32 %0, %0  \n"
//        : "+r" (value)
//        :
//    );
//    return value;
//#elif defined(WOLFSSL_BYTESWAP32_ASM) && defined(__GNUC__) && \
//      (defined(__thumb__) || defined(__arm__))
//    __asm__ volatile (
//        "REV %0, %0  \n"
//        : "+r" (value)
//        :
//    );
//    return value;
//#elif defined(FAST_ROTATE)
//    /* 5 instructions with rotate instruction, 9 without */
    return (rotrFixed(value, 8U) & 0xff00ff00) |
           (rotlFixed(value, 8U) & 0x00ff00ff);
//#else
//    /* 6 instructions with rotate instruction, 8 without */
//    value = ((value & 0xFF00FF00) >> 8) | ((value & 0x00FF00FF) << 8);
//    return rotlFixed(value, 16U);
//#endif
}


/* This routine performs a byte swap of words array of a given count. */
void ByteReverseWords(word32* out, const word32* in,
                                    word32 byteCount)
{
    word32 i;

#ifdef WOLFSSL_USE_ALIGN
    if ((((size_t)in & 0x3) == 0) &&
        (((size_t)out & 0x3) == 0))
#endif
    {
        word32 count = byteCount/(word32)sizeof(word32);
        for (i = 0; i < count; i++)
            out[i] = ByteReverseWord32(in[i]);
    }
#ifdef WOLFSSL_USE_ALIGN
    else {
        byte *in_bytes = (byte *)in;
        byte *out_bytes = (byte *)out;
        word32 scratch;

        byteCount &= ~0x3U;

        for (i = 0; i < byteCount; i += sizeof(word32)) {
            XMEMCPY(&scratch, in_bytes + i, sizeof(scratch));
            scratch = ByteReverseWord32(scratch);
            XMEMCPY(out_bytes + i, &scratch, sizeof(scratch));
        }
    }
#endif
}





void ForceZero(void* mem, word32 len)
{
    volatile byte* z = (volatile byte*)mem;

#if (defined(WOLFSSL_X86_64_BUILD) || defined(WOLFSSL_AARCH64_BUILD)) \
            && defined(WORD64_AVAILABLE)
    volatile word64* w;
    #ifndef WOLFSSL_UNALIGNED_64BIT_ACCESS
        word32 l = (sizeof(word64) - ((size_t)z & (sizeof(word64)-1))) &
                                                             (sizeof(word64)-1);

        if (len < l) l = len;
        len -= l;
        while (l--) *z++ = 0;
    #endif
        for (w = (volatile word64*)z;
             len >= sizeof(*w);
             len -= (word32)sizeof(*w))
        {
            *w++ = 0;
        }
    z = (volatile byte*)w;
#endif

    while (len--) *z++ = 0;
}
