/**
 * @file ecc.h
 * @author your name (you@domain.com)
 * @brief 
 * @version 0.1
 * @date 2024-06-04
 * 
 * @copyright Copyright (c) 2024
 * 
 */

#ifndef CRYPTO_ECC_H
#define CRYPTO_ECC_H

typedef unsigned int size_t;

//
//#include <wolfssl/wolfcrypt/wolfmath.h>
//#include <wolfssl/wolfcrypt/random.h>

// #ifdef HAVE_X963_KDF
//     #include <wolfssl/wolfcrypt/hash.h>
// #endif


// #if defined(WOLFSSL_ATECC508A) || defined(WOLFSSL_ATECC608A)
//     #include <wolfssl/wolfcrypt/port/atmel/atmel.h>
// #endif /* WOLFSSL_ATECC508A */

// #if defined(WOLFSSL_CRYPTOCELL)
//     #include <wolfssl/wolfcrypt/port/arm/cryptoCell.h>
// #endif

// #ifdef WOLFSSL_SILABS_SE_ACCEL
//     #include <wolfssl/wolfcrypt/port/silabs/silabs_ecc.h>
// #endif

// #if defined(WOLFSSL_KCAPI_ECC)
//     #include <wolfssl/wolfcrypt/port/kcapi/kcapi_ecc.h>
// #endif

// #ifdef WOLFSSL_SE050
//     #include <wolfssl/wolfcrypt/port/nxp/se050_port.h>
// #endif
 
// #if defined(WOLFSSL_XILINX_CRYPT_VERSAL)
//     #include <wolfssl/wolfcrypt/port/xilinx/xil-versal-glue.h>
// #endif

#define HAVE_ECC
// #define WOLFSSL_SP_MATH
#define WOLFSSL_HAVE_SP_ECC
#define HAVE_ALL_CURVES
#define ECC_MIN_KEY_SZ 224

#include "sp_int.h"


#ifdef __cplusplus
    extern "C" {
#endif




/* Use this as the key->idx if a custom ecc_set is used for key->dp */
#define ECC_CUSTOM_IDX    (-1)


/* Determine max ECC bits based on enabled curves */
#if defined(HAVE_ECC521) || defined(HAVE_ALL_CURVES)
    #define MAX_ECC_BITS_NEEDED    521
#elif defined(HAVE_ECC512)
    #define MAX_ECC_BITS_NEEDED    512
#elif defined(HAVE_ECC384)
    #define MAX_ECC_BITS_NEEDED    384
#elif defined(HAVE_ECC320)
    #define MAX_ECC_BITS_NEEDED    320
#elif !defined(NO_ECC256) || defined(WOLFSSL_SM2)
    #define MAX_ECC_BITS_NEEDED    256
#elif defined(HAVE_ECC239)
    #define MAX_ECC_BITS_NEEDED    239
#elif defined(HAVE_ECC224)
    #define MAX_ECC_BITS_NEEDED    224
#elif defined(HAVE_ECC192)
    #define MAX_ECC_BITS_NEEDED    192
#elif defined(HAVE_ECC160)
    #define MAX_ECC_BITS_NEEDED    160
#elif defined(HAVE_ECC128)
    #define MAX_ECC_BITS_NEEDED    128
#elif defined(HAVE_ECC112)
    #define MAX_ECC_BITS_NEEDED    112
#endif

#ifndef MAX_ECC_BITS
    #define MAX_ECC_BITS MAX_ECC_BITS_NEEDED
#else
    #if MAX_ECC_BITS_NEEDED > MAX_ECC_BITS
        #error configured MAX_ECC_BITS is less than required by enabled curves.
    #endif
#endif


/* calculate max ECC bytes */
#if ((MAX_ECC_BITS * 2) % 8) == 0
    #define MAX_ECC_BYTES     (MAX_ECC_BITS / 8)
#else
    /* add byte if not aligned */
    #define MAX_ECC_BYTES     ((MAX_ECC_BITS / 8) + 1)
#endif

#ifndef ECC_MAX_PAD_SZ
    /* ECC maximum padding size (when MSB is set extra byte required for R and S) */
    #define ECC_MAX_PAD_SZ 2
#endif

enum {
    ECC_PUBLICKEY       = 1,
    ECC_PRIVATEKEY      = 2,
    ECC_PRIVATEKEY_ONLY = 3,
    ECC_MAXNAME     = 16,   /* MAX CURVE NAME LENGTH */
    SIG_HEADER_SZ   =  7,   /* ECC signature header size (30 81 87 02 42 [R] 02 42 [S]) */
    ECC_BUFSIZE     = 257,  /* for exported keys temp buffer */
    ECC_MINSIZE     = ECC_MIN_KEY_SZ/8,   /* MIN Private Key size */
    ECC_MAXSIZE     = 66,   /* MAX Private Key size */
    ECC_MAXSIZE_GEN = 74,   /* MAX Buffer size required when generating ECC keys*/
    ECC_MAX_OID_LEN = 16,
    ECC_MAX_SIG_SIZE= ((MAX_ECC_BYTES * 2) + ECC_MAX_PAD_SZ + SIG_HEADER_SZ),

    /* point compression type */
    ECC_POINT_COMP_EVEN = 0x02,
    ECC_POINT_COMP_ODD = 0x03,
    ECC_POINT_UNCOMP = 0x04,

    /* Shamir's dual add constants */
    SHAMIR_PRECOMP_SZ = 16

//    WOLF_ENUM_DUMMY_LAST_ELEMENT(ECC)
};

/* Curve Types */
typedef enum ecc_curve_id {
    ECC_CURVE_INVALID = -1,
    ECC_CURVE_DEF = 0, /* NIST or SECP */

    /* NIST Prime Curves */
    ECC_SECP192R1,
    ECC_PRIME192V2,
    ECC_PRIME192V3,
    ECC_PRIME239V1,
    ECC_PRIME239V2,
    ECC_PRIME239V3,
    ECC_SECP256R1,

    /* SECP Curves */
    ECC_SECP112R1,
    ECC_SECP112R2,
    ECC_SECP128R1,
    ECC_SECP128R2,
    ECC_SECP160R1,
    ECC_SECP160R2,
    ECC_SECP224R1,
    ECC_SECP384R1,
    ECC_SECP521R1,

    /* SM2 */
    ECC_SM2P256V1,

    /* Twisted Edwards Curves */
    ECC_CURVE_MAX
} ecc_curve_id;

typedef byte   ecc_oid_t;
    /* OID encoded with ASN scheme:
        first element = (oid[0] * 40) + oid[1]
        if any element > 127 then MSB 0x80 indicates additional byte */


/* ECC set type defined a GF(p) curve */
typedef struct ecc_set_type {
    int size;             /* The size of the curve in octets */
    int id;               /* id of this curve */
    const char* name;     /* name of this curve */
    const char* prime;    /* prime that defines the field, curve is in (hex) */
    const char* Af;       /* fields A param (hex) */
    const char* Bf;       /* fields B param (hex) */
    const char* order;    /* order of the curve (hex) */
    const char* Gx;       /* x coordinate of the base point on curve (hex) */
    const char* Gy;       /* y coordinate of the base point on curve (hex) */
    const ecc_oid_t* oid;
    unsigned int      oidSz;
    unsigned int      oidSum;    /* sum of encoded OID bytes */
    int         cofactor;
} ecc_set_type;


#ifndef WC_ECCKEY_TYPE_DEFINED
    typedef struct ecc_key ecc_key;
    #define WC_ECCKEY_TYPE_DEFINED
#endif


/* A point on an ECC curve, stored in Jacobian format such that (x,y,z) =>
   (x/z^2, y/z^3, 1) when interpreted as affine */
typedef struct {
    mp_int x[1];        /* The x coordinate */
    mp_int y[1];        /* The y coordinate */
    mp_int z[1];        /* The z coordinate */
#if defined(WOLFSSL_SMALL_STACK_CACHE) && !defined(WOLFSSL_ECC_NO_SMALL_STACK)
    ecc_key* key;
#endif
} ecc_point;

struct crypto_ec_point
{
    mp_int x[1];        /* The x coordinate */
    mp_int y[1];        /* The y coordinate */
    mp_int z[1];        /* The z coordinate */
#if defined(WOLFSSL_SMALL_STACK_CACHE) && !defined(WOLFSSL_ECC_NO_SMALL_STACK)
    ecc_key* key;
#endif
};

/* ECC Flags */
enum {
    WC_ECC_FLAG_NONE     = 0x00,
    WC_ECC_FLAG_COFACTOR = 0x01,
    WC_ECC_FLAG_DEC_SIGN = 0x02
};

/* ECC non-blocking */
#ifdef WC_ECC_NONBLOCK
    typedef struct ecc_nb_ctx {
    #if defined(WOLFSSL_HAVE_SP_ECC) && defined(WOLFSSL_SP_NONBLOCK)
        sp_ecc_ctx_t sp_ctx;
    #else
        /* build configuration not supported */
        #error ECC non-blocking only supports SP (--enable-sp=nonblock)
    #endif
    } ecc_nb_ctx_t;
#endif /* WC_ECC_NONBLOCK */


/* An ECC Key */
struct ecc_key {
    int type;           /* Public or Private */
    int idx;            /* Index into the ecc_sets[] for the parameters of
                           this curve if -1, this key is using user supplied
                           curve in dp */
    int    state;
    unsigned int flags;
    const ecc_set_type* dp;     /* domain parameters, either points to NIST
                                   curves (idx >= 0) or user supplied */
    void* heap;         /* heap hint */
    ecc_point pubkey;   /* public key */
    mp_int    k[1];     /* private key */


// #if defined(WOLFSSL_SMALL_STACK_CACHE) && !defined(WOLFSSL_ECC_NO_SMALL_STACK)
//     mp_int* t1;
//     mp_int* t2;
// #endif

// #ifdef ECC_TIMING_RESISTANT
//     WC_RNG* rng;
// #endif
// #ifdef WC_ECC_NONBLOCK
//     ecc_nb_ctx_t* nb_ctx;
// #endif
};

#define wc_ecc_key_get_priv(key) ((key)->k)
#define WOLFSSL_HAVE_ECC_KEY_GET_PRIV


// ecc_key* wc_ecc_key_new(void* heap);
 void wc_ecc_key_free(ecc_key* key);


/* ECC predefined curve sets  */
extern const ecc_set_type ecc_sets[];
extern const size_t ecc_sets_count;


const char* wc_ecc_get_name(int curve_id);

int ecc_mul2add(ecc_point* A, mp_int* kA,
                ecc_point* B, mp_int* kB,
                ecc_point* C, mp_int* a, mp_int* modulus, void* heap);

int ecc_map(ecc_point* P, mp_int* modulus, mp_digit mp);
int ecc_map_ex(ecc_point* P, mp_int* modulus, mp_digit mp, int ct);
int ecc_projective_add_point(ecc_point* P, ecc_point* Q, ecc_point* R,
                                     mp_int* a, mp_int* modulus, mp_digit mp);
int ecc_projective_dbl_point(ecc_point* P, ecc_point* R, mp_int* a,
                                     mp_int* modulus, mp_digit mp);

int ecc_projective_add_point_safe(ecc_point* A, ecc_point* B,
    ecc_point* R, mp_int* a, mp_int* modulus, mp_digit mp, int* infinity);
int ecc_projective_dbl_point_safe(ecc_point* P, ecc_point* R, mp_int* a,
    mp_int* modulus, mp_digit mp);


//int wc_ecc_make_key(WC_RNG* rng, int keysize, ecc_key* key);
//
//int wc_ecc_make_key_ex(WC_RNG* rng, int keysize, ecc_key* key, int curve_id);
//
//int wc_ecc_make_key_ex2(WC_RNG* rng, int keysize, ecc_key* key, int curve_id,
//                        int flags);

int wc_ecc_make_pub(ecc_key* key, ecc_point* pubOut);

//int wc_ecc_make_pub_ex(ecc_key* key, ecc_point* pubOut, WC_RNG* rng);

//int wc_ecc_check_key(ecc_key* key);

int wc_ecc_is_point(ecc_point* ecp, mp_int* a, mp_int* b, mp_int* prime);

int wc_ecc_get_generator(ecc_point* ecp, int curve_idx);

#ifdef HAVE_ECC_DHE

int wc_ecc_shared_secret(ecc_key* private_key, ecc_key* public_key, byte* out,
                      unsigned int* outlen);


int wc_ecc_shared_secret_ex(ecc_key* private_key, ecc_point* point,
                             byte* out, unsigned int *outlen);

/* Internal API for blocking ECDHE call */

int wc_ecc_shared_secret_gen_sync(ecc_key* private_key,
    ecc_point* point, byte* out, unsigned int* outlen);


#endif /* HAVE_ECC_DHE */

#ifdef HAVE_ECC_VERIFY

int wc_ecc_verify_hash(const byte* sig, unsigned int siglen, const byte* hash,
                    unsigned int hashlen, int* res, ecc_key* key);

int wc_ecc_verify_hash_ex(mp_int *r, mp_int *s, const byte* hash,
                          unsigned int hashlen, int* res, ecc_key* key);
#endif /* HAVE_ECC_VERIFY */


int wc_ecc_init(ecc_key* key);

int wc_ecc_init_ex(ecc_key* key, void* heap, int devId);

int wc_ecc_free(ecc_key* key);

int wc_ecc_set_flags(ecc_key* key, unsigned int flags);

//int wc_ecc_set_rng(ecc_key* key, WC_RNG* rng);


int wc_ecc_set_curve(ecc_key* key, int keysize, int curve_id);


int wc_ecc_is_valid_idx(int n);

int wc_ecc_get_curve_idx(int curve_id);

int wc_ecc_get_curve_id(int curve_idx);
#define wc_ecc_get_curve_name_from_id wc_ecc_get_name

int wc_ecc_get_curve_size_from_id(int curve_id);


//int wc_ecc_get_curve_idx_from_name(const char* curveName);

//int wc_ecc_get_curve_size_from_name(const char* curveName);

//int wc_ecc_get_curve_id_from_name(const char* curveName);

int wc_ecc_get_curve_id_from_params(int fieldSize,
        const byte* prime, unsigned int primeSz, const byte* Af, unsigned int AfSz,
        const byte* Bf, unsigned int BfSz, const byte* order, unsigned int orderSz,
        const byte* Gx, unsigned int GxSz, const byte* Gy, unsigned int GySz, int cofactor);

int wc_ecc_get_curve_id_from_dp_params(const ecc_set_type* dp);


int wc_ecc_get_curve_id_from_oid(const byte* oid, unsigned int len);

 const ecc_set_type* wc_ecc_get_curve_params(int curve_idx);


ecc_point* wc_ecc_new_point(void);

ecc_point* wc_ecc_new_point_h(void* h);

void wc_ecc_del_point(ecc_point* p);

void wc_ecc_del_point_h(ecc_point* p, void* h);

void wc_ecc_forcezero_point(ecc_point* p);

int wc_ecc_copy_point(const ecc_point* p, ecc_point *r);

int wc_ecc_cmp_point(ecc_point* a, ecc_point *b);

int wc_ecc_point_is_at_infinity(ecc_point *p);

int wc_ecc_point_is_on_curve(ecc_point *p, int curve_idx);

// #if !defined(WOLFSSL_ATECC508A) && !defined(WOLFSSL_ATECC608A)

int wc_ecc_mulmod(const mp_int* k, ecc_point *G, ecc_point *R,
                  mp_int* a, mp_int* modulus, int map);
//ECC_API
int wc_ecc_mulmod_ex(const mp_int* k, ecc_point *G, ecc_point *R,
                  mp_int* a, mp_int* modulus, int map, void* heap);
//ECC_API
//int wc_ecc_mulmod_ex2(const mp_int* k, ecc_point *G, ecc_point *R, mp_int* a,
//                      mp_int* modulus, mp_int* order, WC_RNG* rng, int map,
//                      void* heap);
// #endif /* !WOLFSSL_ATECC508A */


#ifdef HAVE_ECC_KEY_EXPORT
/* ASN key helpers */

int wc_ecc_export_x963(ecc_key* key, byte* out, unsigned int* outLen);

int wc_ecc_export_x963_ex(ecc_key* key, byte* out, unsigned int* outLen,
                          int compressed);
    /* extended functionality with compressed option */
#endif /* HAVE_ECC_KEY_EXPORT */

#ifdef HAVE_ECC_KEY_IMPORT

int wc_ecc_import_x963(const byte* in, unsigned int inLen, ecc_key* key);

int wc_ecc_import_x963_ex(const byte* in, unsigned int inLen, ecc_key* key,
                          int curve_id);

int wc_ecc_import_private_key(const byte* priv, unsigned int privSz, const byte* pub,
                           unsigned int pubSz, ecc_key* key);

int wc_ecc_import_private_key_ex(const byte* priv, unsigned int privSz,
                const byte* pub, unsigned int pubSz, ecc_key* key, int curve_id);

int wc_ecc_rs_to_sig(const char* r, const char* s, byte* out, unsigned int* outlen);

int wc_ecc_rs_raw_to_sig(const byte* r, unsigned int rSz, const byte* s, unsigned int sSz,
    byte* out, unsigned int* outlen);

int wc_ecc_sig_to_rs(const byte* sig, unsigned int sigLen, byte* r, unsigned int* rLen,
                   byte* s, unsigned int* sLen);

int wc_ecc_import_raw(ecc_key* key, const char* qx, const char* qy,
                   const char* d, const char* curveName);

int wc_ecc_import_raw_ex(ecc_key* key, const char* qx, const char* qy,
                   const char* d, int curve_id);

int wc_ecc_import_unsigned(ecc_key* key, const byte* qx, const byte* qy,
                   const byte* d, int curve_id);
#endif /* HAVE_ECC_KEY_IMPORT */

#ifdef HAVE_ECC_KEY_EXPORT

int wc_ecc_export_ex(ecc_key* key, byte* qx, unsigned int* qxLen,
                     byte* qy, unsigned int* qyLen, byte* d, unsigned int* dLen,
                     int encType);

int wc_ecc_export_private_only(ecc_key* key, byte* out, unsigned int* outLen);

int wc_ecc_export_public_raw(ecc_key* key, byte* qx, unsigned int* qxLen,
                             byte* qy, unsigned int* qyLen);

int wc_ecc_export_private_raw(ecc_key* key, byte* qx, unsigned int* qxLen,
                              byte* qy, unsigned int* qyLen, byte* d, unsigned int* dLen);
#endif /* HAVE_ECC_KEY_EXPORT */

#ifdef HAVE_ECC_KEY_EXPORT

int wc_ecc_export_point_der_ex(const int curve_idx, ecc_point* point, byte* out,
                               unsigned int* outLen, int compressed);

int wc_ecc_export_point_der(const int curve_idx, ecc_point* point,
                            byte* out, unsigned int* outLen);
WOLFSSL_LOCAL
int wc_ecc_export_point_der_compressed(const int curve_idx, ecc_point* point,
                                       byte* out, unsigned int* outLen);
#endif /* HAVE_ECC_KEY_EXPORT */


#ifdef HAVE_ECC_KEY_IMPORT

int wc_ecc_import_point_der_ex(const byte* in, unsigned int inLen,
                               const int curve_idx, ecc_point* point,
                               int shortKeySize);

int wc_ecc_import_point_der(const byte* in, unsigned int inLen, const int curve_idx,
                            ecc_point* point);
#endif /* HAVE_ECC_KEY_IMPORT */

/* size helper */

int wc_ecc_size(ecc_key* key);

//int wc_ecc_sig_size_calc(int sz);

//int wc_ecc_sig_size(const ecc_key* key);


int wc_ecc_get_oid(unsigned int oidSum, const byte** oid, unsigned int* oidSz);

//int wc_ecc_gen_k(WC_RNG* rng, int size, mp_int* k, mp_int* order);


int ecc_map(ecc_point* P, mp_int* modulus, mp_digit mp);
int ecc_map_ex(ecc_point* P, mp_int* modulus, mp_digit mp, int ct);



#ifdef WC_ECC_NONBLOCK
     int wc_ecc_set_nonblock(ecc_key *key, ecc_nb_ctx_t* ctx);
#endif

#ifdef __cplusplus
    }    /* extern "C" */
#endif


#endif /* WOLF_CRYPT_ECC_H */
