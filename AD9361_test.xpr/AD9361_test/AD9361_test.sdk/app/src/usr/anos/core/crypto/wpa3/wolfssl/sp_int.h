/**
 * @file sp_int.h
 * @author your name (you@domain.com)
 * @brief This library provides single precision (SP) integer math functions.
 * @version 0.1
 * @date 2024-06-02
 * 
 * @copyright Copyright (c) 2024
 * 
 */

#ifndef CRYPTO_SP_INT_H
#define CRYPTO_SP_INT_H

// #include "random.h"

// #include  <wolfssl/wolfcrypt/settings.h>
// #include  <wolfssl/wolfcrypt/hash.h>
// #include <wolfssl/wolfcrypt/random.h>
// /* Include the maths operations that are not implementation specific. */
// #include <wolfssl/wolfcrypt/wolfmath.h>

#ifdef __cplusplus
extern "C" {
#endif


#define CRYPTO_SP_MATH
#define CRYPTO_SP_MATH_ALL
#define CRYPTO_SP_INT_NEGATIVE
#define HAVE_ECC
// #define HAVE_COMP_KEY

#define NULL                ((void*)0)

#define SP_UCHAR_BITS       8
typedef unsigned char       sp_uint8;
typedef signed char         sp_int8;

#define SP_USHORT_BITS      16
typedef unsigned short      sp_uint16;
typedef signed  short       sp_int16;

#define SP_UINT_BITS        32
typedef unsigned int        sp_uint32;
typedef signed  int         sp_int32;

#define SP_ULONG_BITS       32

#define SP_ULLONG_BITS      64
typedef unsigned long long  sp_uint64;
typedef signed long long    sp_int64;
typedef unsigned char       byte;

#ifdef CRYPTO_SP_DIV_32
#define CRYPTO_SP_DIV_WORD_HALF
#endif

/* Determine the number of bits to use in each word. */
#define SP_WORD_BITSIZE    32     /* defined(CRYPTO_SP_ARM32_ASM) || defined(CRYPTO_SP_ARM32) */
/* Number of bytes in each word. */
#define SP_WORD_BYTESIZE  (SP_WORD_BITSIZE / 8)

typedef sp_uint32   sp_int_digit;
typedef sp_int32    sp_int_sdigit;
typedef sp_uint64   sp_int_word;
typedef sp_int64    sp_int_sword;

#define SP_MASK     0xffffffffU

/* Define an SP digit. */
typedef sp_uint32   sp_digit;

/* Number of bits in a half a word.  */
#define SP_HALF_SIZE    (SP_WORD_BITSIZE / 2)
/* Maximum value that can be held in a half a word.  */
#define SP_HALF_MAX     (((sp_digit)1 << SP_HALF_SIZE) - 1)
/* Maximum value that can be held in a word.  */
#define SP_DIGIT_MAX    SP_MASK
/* Number of bits to shift to divide by word size. */
#define SP_WORD_SHIFT   5

/* Mask of word size. */
#define SP_WORD_MASK    (SP_WORD_BITSIZE - 1)

/* For debugging only - format string for different digit sizes. */
#define SP_PRINT_FMT       "%08x"

/* Non-blocking ECC operation context. */
typedef struct sp_ecc_ctx {
    #ifdef CRYPTO_SP_521
    byte data[66*80]; /* stack data */
    #elif defined(CRYPTO_SP_384)
    byte data[48*80]; /* stack data */
    #else
    byte data[32*80]; /* stack data */
    #endif
} sp_ecc_ctx_t;


/* Not use SP_RSA or DH but are using SP ECC. */
#if defined(CRYPTO_SP_521)
    /* P521 is the largest supported ECC algorithm curve. */
    #define SP_INT_BITS     521
#elif defined(CRYPTO_SP_384)
    /* No generic support - largest curve P384. */
    #define SP_INT_BITS     384
#else
    /* No generic support - largest curve P256. */
    #define SP_INT_BITS     256
#endif

#ifndef SP_INT_DIGITS
    /* Calculate number of digits to have in an sp_int_t based on maximum size of
     * numbers in bits that will be used.
     * Double the size to hold multiplication result.
     * Add one to accommodate extra digit used by sp_mul(), sp_mulmod(),
     * sp_sqr(), sp_sqrmod() and sp_mont_red().
     */
    #define SP_INT_DIGITS   (((SP_INT_BITS + SP_WORD_BITSIZE - 1) / SP_WORD_BITSIZE) * 2 + 1)
#endif

#ifndef SP_INT_MAX_BITS
    /* Convert number digits to number of bits. */
    #define SP_INT_MAX_BITS     (SP_INT_DIGITS * SP_WORD_BITSIZE)
#endif

#define DO_NOTHING              do {} while (0)
#define sp_print(a, s)          DO_NOTHING
#define sp_print_digit(a, s)    DO_NOTHING
#define sp_print_int(a, s)      DO_NOTHING


/**
 * A result of NO.
 * e.g. Is prime? NO.
 */
#define MP_NO           0
/**
 * A result of YES.
 * e.g. Is prime? YES.
 */
#define MP_YES          1

#ifdef CRYPTO_SP_INT_NEGATIVE
/** Number is 0/positive. */
#define MP_ZPOS         0
/** Number is negative. */
#define MP_NEG          1
#endif

/** Radix is base 10 or decimal. */
#define MP_RADIX_DEC    10
/** Radix is base 16 or hexadecimal. */
#define MP_RADIX_HEX    16

/** Result of comparison is that the first number is greater than second. */
#define MP_GT           1
/** Result of comparison is they are equal. */
#define MP_EQ           0
/** Result of comparison is that the first number is less than second. */
#define MP_LT           (-1)

/* ERROR VALUES */
/* Error value on success. */
#define MP_OKAY          0
/* Error value when dynamic memory allocation fails. */
#define MP_MEM          (-2)
/* Error value when value passed is not able to be used. */
#define MP_INVAL          (-3)
/** Error value when non-blocking operation is returning after partial
 * completion.
 */
// #define FP_WOULDBLOCK   (-4)
// /* Unused error. Defined for backward compatibility. */
// #define MP_NOT_INF      (-5)
// /* Unused error. Defined for backward compatibility. */
// #define MP_RANGE        MP_NOT_INF

/* Number of bits in each word/digit. */
#define DIGIT_BIT       SP_WORD_BITSIZE
/* Mask of all used bits in word/digit. */
#define MP_MASK         SP_MASK

/**
 * SP integer.
 *
 * dp at end so user can allocate a smaller amount and set size.
 */
typedef struct sp_int_t 
{
    /* Number of words that contain data. 鍖呭惈鏁版嵁鐨勫瓧鏁般�� */
    sp_uint32 used;
    /* Maximum number of words in data. 鏁版嵁涓殑鏈�澶у瓧鏁般�� */
    sp_uint32 size;
#ifdef CRYPTO_SP_INT_NEGATIVE
    /* Indicates whether number is 0/positive or negative. number鏄�0/姝ｈ繕鏄礋銆� */
    sp_uint32 sign;
#endif
    /** Data of number.  */
    sp_int_digit dp[SP_INT_DIGITS];
} sp_int_t;

struct crypto_bignum
{
    /* Number of words that contain data. 鍖呭惈鏁版嵁鐨勫瓧鏁般�� */
    sp_uint32 used;
    /* Maximum number of words in data. 鏁版嵁涓殑鏈�澶у瓧鏁般�� */
    sp_uint32 size;
#ifdef CRYPTO_SP_INT_NEGATIVE
    /* Indicates whether number is 0/positive or negative. number鏄�0/姝ｈ繕鏄礋銆� */
    sp_uint32 sign;
#endif
    /** Data of number.  */
    sp_int_digit dp[SP_INT_DIGITS];
};

typedef struct sp_int_minimal_t 
{
    sp_uint32 used;
    sp_uint32 size;
#ifdef CRYPTO_SP_INT_NEGATIVE
    sp_uint32 sign;
#endif
    /** First digit of number.  */
    sp_int_digit dp[1];
} sp_int_minimal_t;

/* Multi-precision integer type is SP integer type. */
typedef sp_int_t       mp_int;
/* Multi-precision integer digit type is SP integer digit type.
 * Type is unsigned.
 */
typedef sp_int_digit mp_digit;


/*
 * Function prototypes.
 */

/**
 * @brief Initialize the multi-precision number to be zero.
 *
 * @param  [out]  a  SP integer.
 *
 * @return  MP_OKAY on success.
 * @return  MP_INVAL when a is NULL.
 */
int sp_init(sp_int_t* a);

/**
 * @brief Initialize the multi-precision number to be zero with a given max size.
 *
 * @param  [out]  a     SP integer.
 * @param  [in]   size  Number of words to say are available.
 *
 * @return  MP_OKAY on success.
 * @return  MP_INVAL when a is NULL.
 */
int sp_init_size(sp_int_t* a, sp_uint32 size);

/**
 * @brief Initialize up to six multi-precision numbers to be zero.
 *
 * @param  [out]  n1  SP integer.
 * @param  [out]  n2  SP integer.
 * @param  [out]  n3  SP integer.
 * @param  [out]  n4  SP integer.
 * @param  [out]  n5  SP integer.
 * @param  [out]  n6  SP integer.
 *
 * @return  MP_OKAY on success.
 */
int sp_init_multi(sp_int_t* n1, sp_int_t* n2, sp_int_t* n3, sp_int_t* n4, sp_int_t* n5, sp_int_t* n6);

/** 
 * @brief Free the memory allocated in the multi-precision number.
 *
 * @param  [in]  a  SP integer.
 */
void sp_free(sp_int_t* a);

/**
 * @brief Grow multi-precision number to be able to hold l digits.
 * 
 * This function does nothing as the number of digits is fixed.
 *
 * @param  [in,out]  a  SP integer.
 * @param  [in]      l  Number of digits to grow to.
 *
 * @return  MP_OKAY on success
 * @return  MP_MEM if the number of digits requested is more than available.
 */
int sp_grow(sp_int_t* a, int l);

/**
 * @brief Set the multi-precision number to zero.
 *
 * @param  [out]  a  SP integer to set to zero.
 */
void sp_zero(sp_int_t* a);

/** 
 * @brief Clear the data from the multi-precision number, set to zero and free.
 *
 * @param  [out]  a  SP integer.
 */
void sp_clear(sp_int_t* a);

/** 
 * @brief Ensure the data in the multi-precision number is zeroed.
 *
 * Use when security sensitive data needs to be wiped.
 *
 * @param  [in]  a  SP integer.
 */
void sp_forcezero(sp_int_t* a);

/** 
 * @brief Initializes dst and copies in value from src.
 *
 * @param  [out]  dst  SP integer - destination.
 * @param  [in]   src  SP integer - source.
 *
 * @return  MP_OKAY on success.
 * @return  MP_INVAL when src or dst is NULL.
 */
int sp_init_copy (sp_int_t* dst, const sp_int_t* src);

/** 
 * @brief Copy value of multi-precision number a into r.
 *
 * @param  [in]   a  SP integer - source.
 * @param  [out]  r  SP integer - destination.
 *
 * @return  MP_OKAY on success.
 */
int sp_copy(const sp_int_t* a, sp_int_t* r);

/** 
 * @brief Exchange the values in a and b.
 *
 * Avoid using this API as three copy operations are performed.
 *
 * @param  [in,out]  a  SP integer to swap.
 * @param  [in,out]  b  SP integer to swap.
 *
 * @return  MP_OKAY on success.
 * @return  MP_INVAL when a or b is NULL.
 * @return  MP_MEM when dynamic memory allocation fails.
 */
int sp_exch(sp_int_t* a, sp_int_t* b);

/** 
 * @brief Conditional swap of SP int values in constant time.
 *
 * @param [in]  a     First SP int to conditionally swap.
 * @param [in]  b     Second SP int to conditionally swap.
 * @param [in]  cnt   Count of words to copy.
 * @param [in]  swap  When value is 1 then swap.
 * @return  MP_OKAY on success.
 * @return  MP_MEM when dynamic memory allocation fails.
 */
int sp_cond_swap_ct(sp_int_t* a, sp_int_t* b, int cnt, int swap);

/** 
 * @brief Conditional swap of SP int values in constant time.
 *
 * @param [in]  a     First SP int to conditionally swap.
 * @param [in]  b     Second SP int to conditionally swap.
 * @param [in]  cnt   Count of words to copy.
 * @param [in]  swap  When value is 1 then swap.
 * @param [in]  t     Temporary SP int to use in swap.
 * @return  MP_OKAY on success.
 * @return  MP_MEM when dynamic memory allocation fails.
 */
int sp_cond_swap_ct_ex(sp_int_t* a, sp_int_t* b, int cnt, int swap, sp_int_t* t);

/** 
 * @brief Compare absolute value of two multi-precision numbers.
 *
 * Pointers are compared such that NULL is less than not NULL.
 *
 * @param [in] a  SP integer.
 * @param [in] b  SP integer.
 *
 * @return  MP_GT when a is greater than b.
 * @return  MP_LT when a is less than b.
 * @return  MP_EQ when a equals b.
 */
int sp_cmp_mag(const sp_int_t* a, const sp_int_t* b);

/** 
 * @brief Compare two multi-precision numbers.
 *
 * Pointers are compared such that NULL is less than not NULL.
 *
 * @param [in] a  SP integer.
 * @param [in] b  SP integer.
 *
 * @return  MP_GT when a is greater than b.
 * @return  MP_LT when a is less than b.
 * @return  MP_EQ when a is equals b.
 */
int sp_cmp(const sp_int_t* a, const sp_int_t* b);

/** 
 * @brief Compare two multi-precision numbers in constant time.
 *
 * Pointers are compared such that NULL is less than not NULL.
 * Assumes a and b are positive.
 * Assumes a and b have n digits set at sometime.
 *
 * @param [in] a  SP integer.
 * @param [in] b  SP integer.
 * @param [in] n  Number of digits to compare.
 *
 * @return  MP_GT when a is greater than b.
 * @return  MP_LT when a is less than b.
 * @return  MP_EQ when a is equals b.
 */
int sp_cmp_ct(const sp_int_t* a, const sp_int_t* b, sp_uint32 n);

/** 
 * @brief Check if a bit is set
 *
 * When a is NULL, result is 0.
 *
 * @param  [in]  a  SP integer.
 * @param  [in]  b  Bit position to check.
 *
 * @return  0 when bit is not set.
 * @return  1 when bit is set.
 */
int sp_is_bit_set(const sp_int_t* a, sp_uint32 b);

/** 
 * @brief Count the number of bits in the multi-precision number.
 *
 * When a is NULL, result is 0.
 *
 * @param  [in]  a  SP integer.
 *
 * @return  Number of bits in the SP integer value.
 */
int sp_count_bits(const sp_int_t* a);

/** 
 * @brief Count the number of least significant zero bits.
 *
 * When a is not NULL, result is 0.
 *
 * @param  [in]   a  SP integer to use.
 *
 * @return  Number of least significant zero bits.
 */
int sp_cnt_lsb(const sp_int_t* a);

/**
 * @brief Determine if the most significant byte of the encoded multi-precision number
 * has the top bit set.
 *
 * When a is NULL, result is 0.
 *
 * @param  [in]  a  SP integer.
 *
 * @return  1 when the top bit of top byte is set.
 * @return  0 when the top bit of top byte is not set.
 */
int sp_leading_bit(const sp_int_t* a);

/** 
 * @brief Set one bit of a: a |= 1 << i
 * The field 'used' is updated in a.
 *
 * @param  [in,out]  a  SP integer to set bit into.
 * @param  [in]      i  Index of bit to set.
 *
 * @return  MP_OKAY on success.
 * @return  MP_INVAL when a is NULL, index is negative or index is too large.
 */
int sp_set_bit(sp_int_t* a, int i);

/** 
 * @brief Exponentiate 2 to the power of e: a = 2^e
 * This is done by setting the 'e'th bit.
 *
 * @param  [out]  a  SP integer to hold result.
 * @param  [in]   e  Exponent.
 *
 * @return  MP_OKAY on success.
 * @return  MP_INVAL when a is NULL, e is negative or 2^exponent is too large.
 */
int sp_2expt(sp_int_t* a, int e);

/** 
 * @brief Set the multi-precision number to be the value of the digit.
 *
 * @param  [out]  a  SP integer to become number.
 * @param  [in]   d  Digit to be set.
 *
 * @return  MP_OKAY on success.
 * @return  MP_INVAL when a is NULL.
 */
int sp_set(sp_int_t* a, sp_int_digit d);

/** 
 * @brief Set a number into the multi-precision number.
 *
 * Number may be larger than the size of a digit.
 *
 * @param  [out]  a  SP integer to set.
 * @param  [in]   n  Long value to set.
 *
 * @return  MP_OKAY on success.
 * @return  MP_INVAL when a is NULL.
 */
int sp_set_int(sp_int_t* a, unsigned long n);

/** 
 * @brief Compare a one digit number with a multi-precision number.
 *
 * When a is NULL, MP_LT is returned.
 *
 * @param  [in]  a  SP integer to compare.
 * @param  [in]  d  Digit to compare with.
 *
 * @return  MP_GT when a is greater than d.
 * @return  MP_LT when a is less than d.
 * @return  MP_EQ when a is equals d.
 */
int sp_cmp_d(const sp_int_t* a, sp_int_digit d);

/** 
 * @brief Add a one digit number to the multi-precision number.
 *
 * @param  [in]   a  SP integer be added to.
 * @param  [in]   d  Digit to add.
 * @param  [out]  r  SP integer to store result in.
 *
 * @return  MP_OKAY on success.
 * @return  MP_INVAL when result is too large for fixed size dp array.
 */
int sp_add_d(const sp_int_t* a, sp_int_digit d, sp_int_t* r);

/** 
 * @brief Sub a one digit number from the multi-precision number.
 *
 * @param  [in]   a  SP integer be subtracted from.
 * @param  [in]   d  Digit to subtract.
 * @param  [out]  r  SP integer to store result in.
 *
 * @return  MP_OKAY on success.
 * @return  MP_INVAL when a or r is NULL.
 */
int sp_sub_d(const sp_int_t* a, sp_int_digit d, sp_int_t* r);

/** 
 * @brief Multiply a by digit n and put result into r. r = a * n
 *
 * @param  [in]   a  SP integer to multiply.
 * @param  [in]   n  Digit to multiply by.
 * @param  [out]  r  SP integer to hold result.
 *
 * @return  MP_OKAY on success.
 * @return  MP_INVAL when a or b is NULL, or a has maximum number of digits used.
 */
int sp_mul_d(const sp_int_t* a, sp_int_digit d, sp_int_t* r);

/** 
 * @brief Divide a multi-precision number by a digit size number and calculate
 * remainder.
 *   r = a / d; rem = a % d
 *
 * @param  [in]   a    SP integer to be divided.
 * @param  [in]   d    Digit to divide by.
 * @param  [out]  r    SP integer that is the quotient. May be NULL.
 * @param  [out]  rem  Digit that is the remainder. May be NULL.
 *
 * @return  MP_OKAY on success.
 * @return  MP_INVAL when a is NULL or d is 0.
 */
int sp_div_d(const sp_int_t* a, sp_int_digit d, sp_int_t* r, sp_int_digit* rem);

/** 
 * @brief Calculate a modulo the digit d into r: r = a mod d
 *
 * @param  [in]   a  SP integer to reduce.
 * @param  [in]   d  Digit to that is the modulus.
 * @param  [out]  r  Digit that is the result.
 *
 * @return  MP_OKAY on success.
 * @return  MP_INVAL when a is NULL or d is 0.
 */
int sp_mod_d(const sp_int_t* a, sp_int_digit d, sp_int_digit* r);

/** 
 * @brief Divides a by 2 mod m and stores in r: r = (a / 2) mod m
 *
 * r = a / 2 (mod m) - constant time (a < m and positive)
 *
 * @param  [in]   a  SP integer to divide.
 * @param  [in]   m  SP integer that is modulus.
 * @param  [out]  r  SP integer to hold result.
 *
 * @return  MP_OKAY on success.
 * @return  MP_INVAL when a, m or r is NULL.
 */
int sp_div_2_mod_ct(const sp_int_t* a, const sp_int_t* m, sp_int_t* r);

/** 
 * @brief Divides a by 2 and stores in r: r = a >> 1
 *
 * @param  [in]   a  SP integer to divide.
 * @param  [out]  r  SP integer to hold result.
 *
 * @return  MP_OKAY on success.
 * @return  MP_INVAL when a or r is NULL.
 */
int sp_div_2(const sp_int_t* a, sp_int_t* r);

/** 
 * @brief Add b to a into r: r = a + b
 *
 * @param  [in]   a  SP integer to add to.
 * @param  [in]   b  SP integer to add.
 * @param  [out]  r  SP integer to store result in.
 *
 * @return  MP_OKAY on success.
 * @return  MP_INVAL when a, b, or r is NULL.
 */
int sp_add(const sp_int_t* a, const sp_int_t* b, sp_int_t* r);

/** 
 * @brief Subtract b from a into r: r = a - b
 *
 * a must be greater than b unless CRYPTO_SP_INT_NEGATIVE is defined.
 *
 * @param  [in]   a  SP integer to subtract from.
 * @param  [in]   b  SP integer to subtract.
 * @param  [out]  r  SP integer to store result in.
 *
 * @return  MP_OKAY on success.
 * @return  MP_INVAL when a, b, or r is NULL.
 */
int sp_sub(const sp_int_t* a, const sp_int_t* b, sp_int_t* r);

/** 
 * @brief Add two value and reduce: r = (a + b) % m
 *
 * @param  [in]   a  SP integer to add.
 * @param  [in]   b  SP integer to add with.
 * @param  [in]   m  SP integer that is the modulus.
 * @param  [out]  r  SP integer to hold result.
 *
 * @return  MP_OKAY on success.
 * @return  MP_INVAL when a, b, m or r is NULL.
 * @return  MP_MEM when dynamic memory allocation fails.
 */
int sp_addmod(const sp_int_t* a, const sp_int_t* b, const sp_int_t* m, sp_int_t* r);

/** 
 * @brief Sub b from a and reduce: r = (a - b) % m
 * Result is always positive.
 *
 * @param  [in]   a  SP integer to subtract from
 * @param  [in]   b  SP integer to subtract.
 * @param  [in]   m  SP integer that is the modulus.
 * @param  [out]  r  SP integer to hold result.
 *
 * @return  MP_OKAY on success.
 * @return  MP_INVAL when a, b, m or r is NULL.
 * @return  MP_MEM when dynamic memory allocation fails.
 */
int sp_submod(const sp_int_t* a, const sp_int_t* b, const sp_int_t* m, sp_int_t* r);

/** 
 * @brief Sub b from a modulo m: r = (a - b) % m
 * Result is always positive.
 *
 * r = a - b (mod m) - constant time (a < m and b < m, a, b and m are positive)
 *
 * Assumes a, b, m and r are not NULL.
 * m and r must not be the same pointer.
 *
 * @param  [in]   a  SP integer to subtract from
 * @param  [in]   b  SP integer to subtract.
 * @param  [in]   m  SP integer that is the modulus.
 * @param  [out]  r  SP integer to hold result.
 *
 * @return  MP_OKAY on success.
 */
int sp_submod_ct(const sp_int_t* a, const sp_int_t* b, const sp_int_t* m, sp_int_t* r);

/** 
 * @brief Add two value and reduce: r = (a + b) % m
 *
 * r = a + b (mod m) - constant time (a < m and b < m, a, b and m are positive)
 *
 * Assumes a, b, m and r are not NULL.
 * m and r must not be the same pointer.
 *
 * @param  [in]   a  SP integer to add.
 * @param  [in]   b  SP integer to add with.
 * @param  [in]   m  SP integer that is the modulus.
 * @param  [out]  r  SP integer to hold result.
 *
 * @return  MP_OKAY on success.
 */
int sp_addmod_ct(const sp_int_t* a, const sp_int_t* b, const sp_int_t* m, sp_int_t* r);

/** 
 * @brief Left shift the multi-precision number by a number of digits.
 *
 * @param  [in,out]  a  SP integer to shift.
 * @param  [in]      s  Number of digits to shift.
 *
 * @return  MP_OKAY on success.
 * @return  MP_INVAL when a is NULL, s is negative or the result is too big.
 */
int sp_lshd(sp_int_t* a, int s);

/** 
 * @brief Shift a right by c digits: a = a >> (n * SP_WORD_BITSIZE)
 *
 * @param  [in, out] a  SP integer to shift.
 * @param  [in]      c  Number of digits to shift.
 */
void sp_rshd(sp_int_t* a, int c);

/** 
 * @brief Shift a right by n bits into r: r = a >> n
 *
 * @param  [in]   a  SP integer to shift.
 * @param  [in]   n  Number of bits to shift.
 * @param  [out]  r  SP integer to store result in.
 */
int sp_rshb(const sp_int_t* a, int n, sp_int_t* r);

/** 
 * @brief Divide a by d and return the quotient in r and the remainder in rem.
 *   r = a / d; rem = a % d
 *
 * @param  [in]   a    SP integer to be divided.
 * @param  [in]   d    SP integer to divide by.
 * @param  [out]  r    SP integer that is the quotient.
 * @param  [out]  rem  SP integer that is the remainder.
 *
 * @return  MP_OKAY on success.
 * @return  MP_INVAL when a or d is NULL, r and rem are NULL, or d is 0.
 * @return  MP_MEM when dynamic memory allocation fails.
 */
int sp_div(const sp_int_t* a, const sp_int_t* d, sp_int_t* r, sp_int_t* rem);

/** 
 * @brief Calculate the remainder of dividing a by m: r = a mod m.
 *
 * @param  [in]   a  SP integer to reduce.
 * @param  [in]   m  SP integer that is the modulus.
 * @param  [out]  r  SP integer to store result in.
 *
 * @return  MP_OKAY on success.
 * @return  MP_INVAL when a, m or r is NULL or m is 0.
 * @return  MP_MEM when dynamic memory allocation fails.
 */
int sp_mod(const sp_int_t* a, const sp_int_t* m, sp_int_t* r);

/** 
 * @brief Multiply a by b and store in r: r = a * b
 *
 * @param  [in]   a  SP integer to multiply.
 * @param  [in]   b  SP integer to multiply.
 * @param  [out]  r  SP integer result.
 *
 * @return  MP_OKAY on success.
 * @return  MP_INVAL when a, b or is NULL; or the result will be too big for fixed
 *          data length.
 * @return  MP_MEM when dynamic memory allocation fails.
 */
int sp_mul(const sp_int_t* a, const sp_int_t* b, sp_int_t* r);

/** 
 * @brief Multiply a by b mod m and store in r: r = (a * b) mod m
 *
 * @param  [in]   a  SP integer to multiply.
 * @param  [in]   b  SP integer to multiply.
 * @param  [in]   m  SP integer that is the modulus.
 * @param  [out]  r  SP integer result.
 *
 * @return  MP_OKAY on success.
 * @return  MP_INVAL when a, b, m or r is NULL; m is 0; or a * b is too big for
 *          fixed data length.
 * @return  MP_MEM when dynamic memory allocation fails.
 */
int sp_mulmod(const sp_int_t* a, const sp_int_t* b, const sp_int_t* m, sp_int_t* r);

/** 
 * @brief Calculates the multiplicative inverse in the field.
 * Right-shift Algorithm or Extended Euclidean Algorithm. NOT constant time.
 *
 * r*a = x*m + 1
 *
 * @param  [in]   a  SP integer to find inverse of.
 * @param  [in]   m  SP integer this is the modulus.
 * @param  [out]  r  SP integer to hold result. r cannot be m.
 *
 * @return  MP_OKAY on success.
 * @return  MP_INVAL when a, m or r is NULL; a or m is zero; a and m are even or
 *          m is negative.
 * @return  MP_MEM when dynamic memory allocation fails.
 */
int sp_invmod(const sp_int_t* a, const sp_int_t* m, sp_int_t* r);

/** 
 * @brief Calculates the multiplicative inverse in the field - constant time.
 *
 * Modulus (m) must be a prime and greater than 2.
 * For prime m, inv = a ^ (m-2) mod m as 1 = a ^ (m-1) mod m.
 *
 * @param  [in]   a   SP integer, Montgomery form, to find inverse of.
 * @param  [in]   m   SP integer this is the modulus.
 * @param  [out]  r   SP integer to hold result.
 * @param  [in]   mp  SP integer digit that is the bottom digit of inv(-m).
 *
 * @return  MP_OKAY on success.
 * @return  MP_INVAL when a, m or r is NULL; a is 0 or m is less than 3.
 * @return  MP_MEM when dynamic memory allocation fails.
 */
int sp_invmod_mont_ct(const sp_int_t* a, const sp_int_t* m, sp_int_t* r, sp_int_digit mp);

/** 
 * @brief Exponentiates b to the power of e modulo m into r: r = b ^ e mod m
 *
 * Error returned when parameters r == e or r == m and base >= modulus.
 *
 * @param  [in]   b       SP integer that is the base.
 * @param  [in]   e       SP integer that is the exponent.
 * @param  [in]   digits  Number of digits in exponent to use. May be greater
 *                        than count of digits in e.
 * @param  [in]   m       SP integer that is the modulus.
 * @param  [out]  r       SP integer to hold result.
 *
 * @return  MP_OKAY on success.
 * @return  MP_INVAL when b, e, m or r is NULL, digits is negative, or m <= 0 or
 *          e is negative.
 * @return  MP_MEM when dynamic memory allocation fails.
 */
int sp_exptmod_ex(const sp_int_t* b, const sp_int_t* e, int digits, const sp_int_t* m, sp_int_t* r);

/** 
 * @brief Exponentiates b to the power of e modulo m into r: r = b ^ e mod m
 *
 * @param  [in]   b  SP integer that is the base.
 * @param  [in]   e  SP integer that is the exponent.
 * @param  [in]   m  SP integer that is the modulus.
 * @param  [out]  r  SP integer to hold result.
 *
 * @return  MP_OKAY on success.
 * @return  MP_INVAL when b, e, m or r is NULL; or m <= 0 or e is negative.
 * @return  MP_MEM when dynamic memory allocation fails.
 */
int sp_exptmod(const sp_int_t* b, const sp_int_t* e, const sp_int_t* m, sp_int_t* r);

/** 
 * @brief Exponentiates b to the power of e modulo m into r: r = b ^ e mod m
 * Non-constant time implementation.
 *
 * @param  [in]   b  SP integer that is the base.
 * @param  [in]   e  SP integer that is the exponent.
 * @param  [in]   m  SP integer that is the modulus.
 * @param  [out]  r  SP integer to hold result.
 *
 * @return  MP_OKAY on success.
 * @return  MP_INVAL when b, e, m or r is NULL; or m <= 0 or e is negative.
 * @return  MP_MEM when dynamic memory allocation fails.
 */
int sp_exptmod_nct(const sp_int_t* b, const sp_int_t* e, const sp_int_t* m, sp_int_t* r);

/** 
 * @brief Divide by 2^e: r = a >> e and rem = bits shifted out
 *
 * @param  [in]   a    SP integer to divide.
 * @param  [in]   e    Exponent bits (dividing by 2^e).
 * @param  [in]   m    SP integer that is the modulus.
 * @param  [out]  r    SP integer to hold result.
 * @param  [out]  rem  SP integer to hold remainder.
 *
 * @return  MP_OKAY on success.
 * @return  MP_INVAL when a is NULL or e is negative.
 */
int sp_div_2d(const sp_int_t* a, int e, sp_int_t* r, sp_int_t* rem);

/** 
 * @brief Multiply by 2^e: r = a << e
 *
 * @param  [in]   a  SP integer to multiply.
 * @param  [in]   e  Multiplier bits (multiplier equals 2^e).
 * @param  [out]  r  SP integer to hold result.
 *
 * @return  MP_OKAY on success.
 * @return  MP_INVAL when a or r is NULL, e is negative, or result is too big for
 *          result size.
 */
int sp_mul_2d(const sp_int_t* a, int e, sp_int_t* r);

/** 
 * @brief The bottom e bits: r = a & ((1 << e) - 1)
 *
 * @param  [in]   a  SP integer to reduce.
 * @param  [in]   e  Modulus bits (modulus equals 2^e).
 * @param  [out]  r  SP integer to hold result.
 *
 * @return  MP_OKAY on success.
 * @return  MP_INVAL when a or r is NULL, e is negative or e is too large for
 *          result.
 */
int sp_mod_2d(const sp_int_t* a, int e, sp_int_t* r);

/** 
 * @brief Square a and store in r. r = a * a
 *
 * @param  [in]   a  SP integer to square.
 * @param  [out]  r  SP integer result.
 *
 * @return  MP_OKAY on success.
 * @return  MP_INVAL when a or r is NULL, or the result will be too big for fixed
 *          data length.
 * @return  MP_MEM when dynamic memory allocation fails.
 */
int sp_sqr(const sp_int_t* a, sp_int_t* r);

/** 
 * @brief Square a mod m and store in r: r = (a * a) mod m
 *
 * @param  [in]   a  SP integer to square.
 * @param  [in]   m  SP integer that is the modulus.
 * @param  [out]  r  SP integer result.
 *
 * @return  MP_OKAY on success.
 * @return  MP_INVAL when a, m or r is NULL; or m is 0; or a squared is too big
 *          for fixed data length.
 * @return  MP_MEM when dynamic memory allocation fails.
 */
int sp_sqrmod(const sp_int_t* a, const sp_int_t* m, sp_int_t* r);

/** 
 * @brief Reduce a number in Montgomery form.
 *
 * @param  [in,out]  a   SP integer to Montgomery reduce.
 * @param  [in]      m   SP integer that is the modulus.
 * @param  [in]      mp  SP integer digit that is the bottom digit of inv(-m).
 * @param  [in]      ct  Indicates operation must be constant time.
 *
 * @return  MP_OKAY on success.
 * @return  MP_INVAL when a or m is NULL or m is zero.
 */
int sp_mont_red_ex(sp_int_t* a, const sp_int_t* m, sp_int_digit mp, int ct);


#define sp_mont_red(a, m, mp)               sp_mont_red_ex(a, m, mp, 0)

/** 
 * @brief Calculate the bottom digit of the inverse of negative m.
 * (rho * m) mod 2^n = -1, where n is the number of bits in a digit.
 *
 * Used when performing Montgomery Reduction.
 *
 * @param  [in]   m   SP integer that is the modulus.
 * @param  [out]  mp  SP integer digit that is the bottom digit of inv(-m).
 *
 * @return  MP_OKAY on success.
 * @return  MP_INVAL when m or rho is NULL.
 */
int sp_mont_setup(const sp_int_t* m, sp_int_digit* rho);

/** 
 * @brief Calculate the normalization value of m.
 *   norm = 2^k - m, where k is the number of bits in m
 *
 * @param  [out]  norm   SP integer that normalises numbers into Montgomery
 *                       form.
 * @param  [in]   m      SP integer that is the modulus.
 *
 * @return  MP_OKAY on success.
 * @return  MP_INVAL when norm or m is NULL, or number of bits in m is maximual.
 */
int sp_mont_norm(sp_int_t* norm, const sp_int_t* m);

/** 
 * @brief Calculate the number of 8-bit values required to represent the
 * multi-precision number.
 *
 * When a is NULL, return s 0.
 *
 * @param  [in]  a  SP integer.
 *
 * @return  The count of 8-bit values.
 * @return  0 when a is NULL.
 */
int sp_unsigned_bin_size(const sp_int_t* a);

/** 
 * @brief Convert a number as an array of bytes in big-endian format to a
 * multi-precision number.
 *
 * @param  [out]  a     SP integer.
 * @param  [in]   in    Array of bytes.
 * @param  [in]   inSz  Number of data bytes in array.
 *
 * @return  MP_OKAY on success.
 * @return  MP_INVAL when the number is too big to fit in an SP.
 */
int sp_read_unsigned_bin(sp_int_t* a, const byte* in, sp_uint32 inSz);

/** 
 * @brief Convert the multi-precision number to an array of bytes in big-endian format.
 *
 * The array must be large enough for encoded number - use mp_unsigned_bin_size
 * to calculate the number of bytes required.
 *
 * @param  [in]   a    SP integer.
 * @param  [out]  out  Array to put encoding into.
 *
 * @return  MP_OKAY on success.
 * @return  MP_INVAL when a or out is NULL.
 */
int sp_to_unsigned_bin(const sp_int_t* a, byte* out);

/** 
 * @brief Convert the multi-precision number to an array of bytes in big-endian format.
 *
 * The array must be large enough for encoded number - use mp_unsigned_bin_size
 * to calculate the number of bytes required.
 * Front-pads the output array with zeros to make number the size of the array.
 *
 * @param  [in]   a      SP integer.
 * @param  [out]  out    Array to put encoding into.
 * @param  [in]   outSz  Size of the array in bytes.
 *
 * @return  MP_OKAY on success.
 * @return  MP_INVAL when a or out is NULL.
 */
int sp_to_unsigned_bin_len(const sp_int_t* a, byte* out, int outSz);

/** 
 * @brief Convert the multi-precision number to an array of bytes in big-endian format.
 *
 * Constant-time implementation.
 *
 * The array must be large enough for encoded number - use mp_unsigned_bin_size
 * to calculate the number of bytes required.
 * Front-pads the output array with zeros to make number the size of the array.
 *
 * @param  [in]   a      SP integer.
 * @param  [out]  out    Array to put encoding into.
 * @param  [in]   outSz  Size of the array in bytes.
 *
 * @return  MP_OKAY on success.
 * @return  MP_INVAL when a or out is NULL.
 */
int sp_to_unsigned_bin_len_ct(const sp_int_t* a, byte* out, int outSz);

/** 
 * @brief Store the number in big-endian format in array at an offset.
 * The array must be large enough for encoded number - use mp_unsigned_bin_size
 * to calculate the number of bytes required.
 *
 * @param  [in]   o    Offset into array o start encoding.
 * @param  [in]   a    SP integer.
 * @param  [out]  out  Array to put encoding into.
 *
 * @return  Index of next byte after data.
 * @return  MP_INVAL when a or out is NULL.
 */
int sp_to_unsigned_bin_at_pos(int o, const sp_int_t* a, unsigned char* out);

/** 
 * @brief Convert a number as string in big-endian format to a big number.
 * Only supports base-16 (hexadecimal) and base-10 (decimal).
 *
 * Negative values supported when CRYPTO_SP_INT_NEGATIVE is defined.
 *
 * @param  [out]  a      SP integer.
 * @param  [in]   in     NUL terminated string.
 * @param  [in]   radix  Number of values in a digit.
 *
 * @return  MP_OKAY on success.
 * @return  MP_INVAL when a or in is NULL, radix not supported, value is negative,
 *          or a character is not valid.
 */
int sp_read_radix(sp_int_t* a, const char* in, int radix);

/** 
 * @brief Put the big-endian, hex string encoding of a into str.
 *
 * Assumes str is large enough for result.
 * Use sp_radix_size() to calculate required length.
 *
 * @param  [in]   a    SP integer to convert.
 * @param  [out]  str  String to hold hex string result.
 *
 * @return  MP_OKAY on success.
 * @return  MP_INVAL when a or str is NULL.
 */
int sp_tohex(const sp_int_t* a, char* str);

/** 
 * @brief Put the big-endian, decimal string encoding of a into str.
 *
 * Assumes str is large enough for result.
 * Use sp_radix_size() to calculate required length.
 *
 * @param  [in]   a    SP integer to convert.
 * @param  [out]  str  String to hold hex string result.
 *
 * @return  MP_OKAY on success.
 * @return  MP_INVAL when a or str is NULL.
 * @return  MP_MEM when dynamic memory allocation fails.
 */
int sp_todecimal(const sp_int_t* a, char* str);

/** 
 * @brief Put the string version, big-endian, of a in str using the given radix.
 *
 * @param  [in]   a      SP integer to convert.
 * @param  [out]  str    String to hold hex string result.
 * @param  [in]   radix  Base of character.
 *                       Valid values: MP_RADIX_HEX, MP_RADIX_DEC.
 *
 * @return  MP_OKAY on success.
 * @return  MP_INVAL when a or str is NULL, or radix not supported.
 */
int sp_toradix(const sp_int_t* a, char* str, int radix);

/** 
 * @brief Calculate the length of the string version, big-endian, of a using the given
 * radix.
 *
 * @param  [in]   a      SP integer to convert.
 * @param  [in]   radix  Base of character.
 *                       Valid values: MP_RADIX_HEX, MP_RADIX_DEC.
 * @param  [out]  size   The number of characters in encoding.
 *
 * @return  MP_OKAY on success.
 * @return  MP_INVAL when a or size is NULL, or radix not supported.
 */
int sp_radix_size(const sp_int_t* a, int radix, int* size);

// /** 
//  * @brief Generate a random prime for RSA only.
//  *
//  * @param  [out]  r     SP integer to hold result.
//  * @param  [in]   len   Number of bytes in prime. Use -ve to indicate the two
//  *                      lowest bits must be set.
//  * @param  [in]   rng   Random number generator.
//  * @param  [in]   heap  Heap hint. Unused.
//  *
//  * @return  MP_OKAY on success
//  * @return  MP_INVAL when r or rng is NULL, length is not supported or random
//  *          number generator fails.
//  */
// int sp_rand_prime(sp_int_t* r, int len, WC_RNG* rng, void* heap);

/** 
 * @brief Check whether a is prime.
 * Checks against a number of small primes and does t iterations of
 * Miller-Rabin.
 *
 * @param  [in]   a       SP integer to check.
 * @param  [in]   trials  Number of trials of Miller-Rabin test to perform.
 * @param  [out]  result  MP_YES when number is prime.
 *                        MP_NO otherwise.
 *
 * @return  MP_OKAY on success.
 * @return  MP_INVAL when a or result is NULL, or trials is out of range.
 * @return  MP_MEM when dynamic memory allocation fails.
 */
int sp_prime_is_prime(const sp_int_t* a, int t, int* result);

// /** 
//  * @brief Check whether a is prime.
//  * Checks against a number of small primes and does t iterations of
//  * Miller-Rabin.
//  *
//  * @param  [in]   a       SP integer to check.
//  * @param  [in]   trials  Number of iterations of Miller-Rabin test to perform.
//  * @param  [out]  result  MP_YES when number is prime.
//  *                        MP_NO otherwise.
//  * @param  [in]   rng     Random number generator for Miller-Rabin testing.
//  *
//  * @return  MP_OKAY on success.
//  * @return  MP_INVAL when a, result or rng is NULL.
//  * @return  MP_MEM when dynamic memory allocation fails.
//  */
// int sp_prime_is_prime_ex(const sp_int_t* a, int t, int* result, WC_RNG* rng);

/** 
 * @brief Calculates the Greatest Common Denominator (GCD) of a and b into r.
 *
 * Find the largest number that divides both a and b without remainder.
 * r <= a, r <= b, a % r == 0, b % r == 0
 *
 * a and b are positive integers.
 *
 * @param  [in]   a  SP integer of first operand.
 * @param  [in]   b  SP integer of second operand.
 * @param  [out]  r  SP integer to hold result.
 *
 * @return  MP_OKAY on success.
 * @return  MP_INVAL when a, b or r is NULL or too large.
 * @return  MP_MEM when dynamic memory allocation fails.
 */
int sp_gcd(const sp_int_t* a, const sp_int_t* b, sp_int_t* r);

/** 
 * @brief Calculates the Lowest Common Multiple (LCM) of a and b and stores in r.
 * Smallest number divisible by both numbers.
 *
 * a and b are positive integers.
 *
 * @param  [in]   a  SP integer of first operand.
 * @param  [in]   b  SP integer of second operand.
 * @param  [out]  r  SP integer to hold result.
 *
 * @return  MP_OKAY on success.
 * @return  MP_INVAL when a, b or r is NULL; or a or b is zero.
 * @return  MP_MEM when dynamic memory allocation fails.
 */
int sp_lcm(const sp_int_t* a, const sp_int_t* b, sp_int_t* r);

/** 
 * @brief Add an MP to check.
 *
 * @param [in] name  Name of address to check.
 * @param [in] sp    sp_int_t that needs to be checked.
 */
void sp_memzero_add(const char* name, sp_int_t* sp);

/** 
 * @brief Check the memory in the data pointer for memory that must be zero.
 *
 * @param [in] sp    sp_int_t that needs to be checked.
 */
void sp_memzero_check(sp_int_t* sp);


/**
 * @brief Returns whether multi-precision number is odd
 * 
 * Assumes a is not NULL.
 * 
 * @param  [in]  a  SP integer to check.
 * @return 1 when odd.
 * @return 0 when even.
 */
#define sp_isodd(a)      (((a)->used != 0) && ((a)->dp[0] & 1))

/** 
 * @brief Returns whether multi-precision number is even
 *
 * Assumes a is not NULL.
 *
 * @param  [in]  a  SP integer to check.
 * @return 1 when even.
 * @return 0 when odd.
 */
#define sp_iseven(a)     (((a)->used != 0) && (((a)->dp[0] & 1) == 0))

/** 
 * @brief Returns whether multi-precision number has the value zero.
 *
 * Assumes a is not NULL.
 *
 * @param  [in]  a  SP integer to check.
 * @return 1 when zero.
 * @return 0 when not zero.
 */
#define sp_iszero(a)     ((a)->used == 0)


#ifndef CRYPTO_SP_INT_NEGATIVE
/** 
 * @brief Returns whether multi-precision number has the value one.
 *
 * Assumes a is not NULL.
 *
 * @param  [in]  a  SP integer to check.
 * @return 1 when one.
 * @return 0 when not one.
 */
#define sp_isone(a)      (((a)->used == 1) && ((a)->dp[0] == 1))

/** 
 * @brief Returns whether multi-precision number has the value 'd'.
 *
 * Assumes a is not NULL.
 *
 * @param  [in]  a  SP integer to check.
 * @param  [in]  d  SP integer digit.
 * @return 1 when one.
 * @return 0 when not one.
 */
#define sp_isword(a, d)  \
    ((((d) == 0) && sp_iszero(a)) || (((a)->used == 1) && ((a)->dp[0] == (d))))

/** 
 * @brief Calculate the absolute value of the multi-precision number.
 *
 * Negative support not compiled in so just copies.
 *
 * @param  [in]   a  SP integer to calculate absolute value of.
 * @param  [out]  r  SP integer to hold result.
 *
 * @return  MP_OKAY on success.
 * @return  MP_INVAL when a or r is NULL.
 */
#define sp_abs(a, b)     sp_copy(a, b)

/** 
 * @brief Returns whether multi-precision number is negative.
 *
 * Negative support not compiled in so always returns 0 (false).
 *
 * @param  [in]  a  SP integer to check.
 * @param  [in]  d  SP integer digit.
 * @return 0 indicating not negative always.
 */
#define sp_isneg(a)      (0)

/** 
 * @brief Sets the multi-precision number negative.
 *
 * Negative support not compiled in, so does nothing. */
#define sp_setneg(a)    DO_NOTHING

#else
/** 
 * @brief Returns whether multi-precision number has the value of positive one.
 *
 * Assumes a is not NULL.
 *
 * @param  [in]  a  SP integer to check.
 * @return 1 when one.
 * @return 0 when not one.
 */
#define sp_isone(a)      \
    (((a)->used == 1) && ((a)->dp[0] == 1) && ((a)->sign == MP_ZPOS))

/** 
 * @brief Returns whether multi-precision number has the value 'd'.
 *
 * Assumes a is not NULL.
 *
 * @param  [in]  a  SP integer to check.
 * @param  [in]  d  SP integer digit.
 * @return 1 when one.
 * @return 0 when not one.
 */
#define sp_isword(a, d)                                                     \
    ((((d) == 0) && sp_iszero(a)) ||                                        \
     (((a)->used == 1) && ((a)->dp[0] == (d)) && ((a)->sign == MP_ZPOS)))

/** 
 * @brief the absolute value of the multi-precision number.
 *
 * @param  [in]   a  SP integer to calculate absolute value of.
 * @param  [out]  r  SP integer to hold result.
 *
 * @return  MP_OKAY on success.
 * @return  MP_INVAL when a or r is NULL.
 */
int sp_abs(const sp_int_t* a, sp_int_t* r);

/** 
 * @brief Returns whether multi-precision number is negative.
 *
 * Assumes a is not NULL.
 *
 * @param  [in]  a  SP integer to check.
 * @param  [in]  d  SP integer digit.
 * @return 1 when negative.
 * @return 0 when not negative.
 */
#define sp_isneg(a)      ((a)->sign == MP_NEG)
/* Sets the multi-precision number negative. */
#define sp_setneg(a)     ((a)->sign = MP_NEG)
#endif


/* Number of bits used based on used field only. */
#define sp_bitsused(a)   ((a)->used * SP_WORD_BITSIZE)

/** 
 * @brief Updates the used count to exclude leading zeros.
 *
 * Assumes a is not NULL.
 *
 * @param  [in]  a  SP integer to update.
 */
#define sp_clamp(a)                                               \
    do {                                                          \
        int ii;                                                   \
        for (ii = (int)(a)->used - 1; ii >= 0 && (a)->dp[ii] == 0; ii--) { \
        }                                                        \
        (a)->used = (sp_uint32)ii + 1;                         \
    } while (0)



/* Map mp functions to SP math versions. */
/* Different name or signature. */
#define mp_mul_2(a, r)                      sp_mul_2d(a, 1, r)
#define mp_div_3(a, r, rem)                 sp_div_d(a, 3, r, rem)
#define mp_rshb(A,x)                        sp_rshb(A,x,A)
#define mp_is_bit_set(a,b)                  sp_is_bit_set(a,(sp_uint32)(b))
#define mp_montgomery_reduce(a, m, mp)      sp_mont_red_ex(a, m, mp, 0)
#define mp_montgomery_reduce_ct(a, m, mp)   sp_mont_red_ex(a, m, mp, 1)
#define mp_montgomery_setup                 sp_mont_setup
#define mp_montgomery_calc_normalization    sp_mont_norm

/* Macros mappings. */
#define mp_isodd                            sp_isodd
#define mp_iseven                           sp_iseven
#define mp_iszero                           sp_iszero
#define mp_isone                            sp_isone
#define mp_isword                           sp_isword
#define mp_abs                              sp_abs
#define mp_isneg                            sp_isneg
#define mp_setneg                           sp_setneg
#define mp_bitsused                         sp_bitsused
#define mp_clamp                            sp_clamp

/* One to one mappings. */
#define mp_init                             sp_init
#define mp_init_size                        sp_init_size
#define mp_init_multi                       sp_init_multi
#define mp_free                             sp_free
#define mp_grow                             sp_grow
#define mp_zero                             sp_zero
#define mp_clear                            sp_clear
#define mp_forcezero                        sp_forcezero
#define mp_copy                             sp_copy
#define mp_init_copy                        sp_init_copy
#define mp_exch                             sp_exch
#define mp_cond_swap_ct                     sp_cond_swap_ct
#define mp_cond_swap_ct_ex                  sp_cond_swap_ct_ex
#define mp_cmp_mag                          sp_cmp_mag
#define mp_cmp                              sp_cmp
#define mp_cmp_ct                           sp_cmp_ct
#define mp_count_bits                       sp_count_bits
#define mp_cnt_lsb                          sp_cnt_lsb
#define mp_leading_bit                      sp_leading_bit
#define mp_set_bit                          sp_set_bit
#define mp_2expt                            sp_2expt
#define mp_set                              sp_set
#define mp_set_int                          sp_set_int
#define mp_cmp_d                            sp_cmp_d
#define mp_add_d                            sp_add_d
#define mp_sub_d                            sp_sub_d
#define mp_mul_d                            sp_mul_d
#define mp_div_d                            sp_div_d
#define mp_mod_d                            sp_mod_d
#define mp_div_2_mod_ct                     sp_div_2_mod_ct
#define mp_div_2                            sp_div_2
#define mp_add                              sp_add
#define mp_sub                              sp_sub
#define mp_addmod                           sp_addmod
#define mp_submod                           sp_submod
#define mp_addmod_ct                        sp_addmod_ct
#define mp_submod_ct                        sp_submod_ct
#define mp_lshd                             sp_lshd
#define mp_rshd                             sp_rshd
#define mp_div                              sp_div
#define mp_mod                              sp_mod
#define mp_mul                              sp_mul
#define mp_mulmod                           sp_mulmod
#define mp_invmod                           sp_invmod
#define mp_invmod_mont_ct                   sp_invmod_mont_ct
#define mp_exptmod_ex                       sp_exptmod_ex
#define mp_exptmod                          sp_exptmod
#define mp_exptmod_nct                      sp_exptmod_nct
#define mp_div_2d                           sp_div_2d
#define mp_mod_2d                           sp_mod_2d
#define mp_mul_2d                           sp_mul_2d
#define mp_sqr                              sp_sqr
#define mp_sqrmod                           sp_sqrmod

#define mp_unsigned_bin_size                sp_unsigned_bin_size
#define mp_read_unsigned_bin                sp_read_unsigned_bin
#define mp_to_unsigned_bin                  sp_to_unsigned_bin
#define mp_to_unsigned_bin_len              sp_to_unsigned_bin_len
#define mp_to_unsigned_bin_len_ct           sp_to_unsigned_bin_len_ct
#define mp_to_unsigned_bin_at_pos           sp_to_unsigned_bin_at_pos
#define mp_read_radix                       sp_read_radix
#define mp_tohex                            sp_tohex
#define mp_todecimal                        sp_todecimal
#define mp_toradix                          sp_toradix
#define mp_radix_size                       sp_radix_size

// #define mp_rand_prime                       sp_rand_prime
#define mp_prime_is_prime                   sp_prime_is_prime
// #define mp_prime_is_prime_ex                sp_prime_is_prime_ex
#define mp_gcd                              sp_gcd
#define mp_lcm                              sp_lcm

#define mp_memzero_add                      sp_memzero_add
#define mp_memzero_check                    sp_memzero_check


/**
 * @brief The number of bytes to a sp_int_t with 'cnt' digits.
 * Must have at least one digit.
 */
#define MP_INT_SIZEOF(cnt)                                              \
    (sizeof(sp_int_minimal_t) + (((cnt) <= 1) ? 0 : ((cnt) - 1)) * sizeof(sp_int_digit))
/* The address of the next sp_int_t after one with 'cnt' digits. */
#define MP_INT_NEXT(t, cnt) \
    (sp_int_t*)(((byte*)(t)) + MP_INT_SIZEOF(cnt))


/* Calculate the number of words required to support a number of bits. */
#define MP_BITS_CNT(bits)                                       \
        ((((bits) + SP_WORD_BITSIZE - 1) / SP_WORD_BITSIZE) * 2 + 1)

/*
 * Static allocation of mp_int.
 */
/* Declare a dynamically allocated mp_int. */
#define DECL_MP_INT_SIZE_DYN(name, bits, max)                   \
    unsigned char name##d[MP_INT_SIZEOF(MP_BITS_CNT(max))];     \
    sp_int_t* (name) = (sp_int_t*)name##d

// #define DECL_MP_INT_SIZE_DYN(name, bits, max)                   \
//     unsigned char name##d[MP_INT_SIZEOF(MP_BITS_CNT(bits))];    \
//     sp_int_t* (name) = (sp_int_t*)name##d


/* Declare a statically allocated mp_int. */
#define DECL_MP_INT_SIZE(name, bits)                            \
    unsigned char name##d[MP_INT_SIZEOF(MP_BITS_CNT(bits))];    \
    sp_int_t* (name) = (sp_int_t*)name##d
// /* Zero out mp_int of minimal size. */
// #define NEW_MP_INT_SIZE(name, bits, heap, type) \
//     XMEMSET(name, 0, MP_INT_SIZEOF(MP_BITS_CNT(bits)))
// /* Dispose of static mp_int. */
// #define FREE_MP_INT_SIZE(name, heap, type) DO_NOTHING
/* Type to force compiler to not complain about size. */
// #define MP_INT_SIZE     sp_int_minimal_t

/* Initialize an mp_int to a specific size. */
#define INIT_MP_INT_SIZE(name, bits) \
    mp_init_size(name, MP_BITS_CNT(bits))




 /* Zero out mp_int of minimal size. */
 #define NEW_MP_INT_SIZE(name, bits, heap, type) \
     memset(name, 0, MP_INT_SIZEOF(MP_BITS_CNT(bits)))


 /* Dispose of static mp_int. */
 #define FREE_MP_INT_SIZE(name, heap, type) WC_DO_NOTHING



#ifdef __cplusplus
} /* extern "C" */
#endif

#endif /* WOLF_CRYPT_SP_H */
