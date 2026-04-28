#include "types.h"
#include "sha256.h"


#define WOLFSSL_ALIGN(x) /* null expansion */
#define ALIGN16  WOLFSSL_ALIGN(16)

#define WC_HMAC_INNER_HASH_KEYED_SW     1
#define WC_HMAC_INNER_HASH_KEYED_DEV    2

///* wc_Sha256 digest */
//struct wc_Sha256 {
//#ifdef FREESCALE_LTC_SHA
//    ltc_hash_ctx_t ctx;
//#elif defined(WOLFSSL_SE050) && defined(WOLFSSL_SE050_HASH)
//    SE050_HASH_Context se050Ctx;
//#elif defined(STM32_HASH_SHA2)
//    STM32_HASH_Context stmCtx;
//#elif defined(WOLFSSL_SILABS_SE_ACCEL)
//    wc_silabs_sha_t silabsCtx;
//#elif defined(WOLFSSL_IMXRT_DCP)
//    dcp_handle_t handle;
//    dcp_hash_ctx_t ctx;
//#elif defined(WOLFSSL_PSOC6_CRYPTO)
//    cy_stc_crypto_sha_state_t hash_state;
//    cy_en_crypto_sha_mode_t sha_mode;
//    cy_stc_crypto_v2_sha256_buffers_t sha_buffers;
//#elif defined(WOLFSSL_HAVE_PSA) && !defined(WOLFSSL_PSA_NO_HASH)
//    psa_hash_operation_t psa_ctx;
//#else
//    /* alignment on digest and buffer speeds up ARMv8 crypto operations */
//    ALIGN16 word32  digest[WC_SHA256_DIGEST_SIZE / sizeof(word32)];
//    ALIGN16 word32  buffer[WC_SHA256_BLOCK_SIZE  / sizeof(word32)];
//    word32  buffLen;   /* in bytes          */
//    word32  loLen;     /* length in bytes   */
//    word32  hiLen;     /* length in bytes   */
//    void*   heap;
//#endif
//#ifdef WOLFSSL_PIC32MZ_HASH
//    hashUpdCache cache; /* cache for updates */
//#endif
//#ifdef WOLFSSL_ASYNC_CRYPT
//    WC_ASYNC_DEV asyncDev;
//#endif /* WOLFSSL_ASYNC_CRYPT */
//#ifdef WOLFSSL_SMALL_STACK_CACHE
//    word32* W;
//#endif /* !FREESCALE_LTC_SHA && !STM32_HASH_SHA2 */
//#ifdef WOLFSSL_DEVCRYPTO_HASH
//    WC_CRYPTODEV ctx;
//#endif
//#if defined(WOLFSSL_DEVCRYPTO_HASH) || defined(WOLFSSL_HASH_KEEP)
//    byte*  msg;
//    word32 used;
//    word32 len;
//#endif
//#if defined(WOLFSSL_ESP32_CRYPT) && \
//   !defined(NO_WOLFSSL_ESP32_CRYPT_HASH) && \
//  (!defined(NO_WOLFSSL_ESP32_CRYPT_HASH_SHA256) || \
//   !defined(NO_WOLFSSL_ESP32_CRYPT_HASH_SHA224))
//    WC_ESP32SHA ctx;
//#endif
//#ifdef WOLFSSL_MAXQ10XX_CRYPTO
//    maxq_sha256_t maxq_ctx;
//#endif
//#ifdef WOLFSSL_CRYPTOCELL
//    CRYS_HASHUserContext_t ctx;
//#endif
//#ifdef WOLFSSL_KCAPI_HASH
//    wolfssl_KCAPI_Hash kcapi;
//#endif
//#ifdef WOLF_CRYPTO_CB
//    int    devId;
//    void*  devCtx; /* generic crypto callback context */
//#endif
//#ifdef WOLFSSL_IMXRT1170_CAAM
//    caam_hash_ctx_t ctx;
//    caam_handle_t hndl;
//#endif
//#ifdef HAVE_ARIA
//    MC_HSESSION hSession;
//#endif
//#ifdef WOLFSSL_HASH_FLAGS
//    word32 flags; /* enum wc_HashFlags in hash.h */
//#endif
//};
//
//typedef struct wc_Sha256 wc_Sha256;



/* hmac hash union */
typedef union {
//#ifndef NO_MD5
//    wc_Md5 md5;
//#endif
//#ifndef NO_SHA
//    wc_Sha sha;
//#endif
#ifdef WOLFSSL_SHA224
    wc_Sha224 sha224;
#endif
#ifndef NO_SHA256
    wc_Sha256 sha256;
#endif
#ifdef WOLFSSL_SHA384
    wc_Sha384 sha384;
#endif
#ifdef WOLFSSL_SHA512
    wc_Sha512 sha512;
#endif
#ifdef WOLFSSL_SHA3
    wc_Sha3 sha3;
#endif
#ifdef WOLFSSL_SM3
    wc_Sm3 sm3;
#endif
} wc_HmacHash;

#define WC_MAX_BLOCK_SIZE  WC_SHA256_BLOCK_SIZE
/* Select the largest available hash for the buffer size. */
#define WC_HMAC_BLOCK_SIZE WC_MAX_BLOCK_SIZE

#define WC_MAX_DIGEST_SIZE WC_SHA256_DIGEST_SIZE
/* Hmac digest */
struct Hmac {
    wc_HmacHash hash;
    word32  ipad[WC_HMAC_BLOCK_SIZE  / sizeof(word32)];  /* same block size all*/
    word32  opad[WC_HMAC_BLOCK_SIZE  / sizeof(word32)];
    word32  innerHash[WC_MAX_DIGEST_SIZE / sizeof(word32)];
    void*   heap;                 /* heap hint */
    byte    macType;              /* md5 sha or sha256 */
    byte    innerHashKeyed;       /* keyed flag */
#ifdef WOLFSSL_KCAPI_HMAC
    struct kcapi_handle* handle;
#endif
#ifdef WOLFSSL_ASYNC_CRYPT
    WC_ASYNC_DEV asyncDev;
#endif /* WOLFSSL_ASYNC_CRYPT */
#if defined(WOLFSSL_DEVCRYPTO) && defined(WOLFSSL_DEVCRYPTO_HMAC)
    WC_CRYPTODEV ctx;
#endif
#ifdef WOLF_CRYPTO_CB
    int     devId;
    void*   devCtx;
    const byte* keyRaw;
#endif
#ifdef WOLF_PRIVATE_KEY_ID
    byte    id[HMAC_MAX_ID_LEN];
    int     idLen;
    char    label[HMAC_MAX_LABEL_LEN];
    int     labelLen;
#endif
#if defined(WOLFSSL_ASYNC_CRYPT) || defined(WOLF_CRYPTO_CB)
    word16  keyLen;          /* hmac key length (key in ipad) */
#endif
};
typedef struct Hmac Hmac;

enum {
    HMAC_FIPS_MIN_KEY = 14,   /* 112 bit key length minimum */

    IPAD    = 0x36,
    OPAD    = 0x5C,

/* If any hash is not enabled, add the ID here. */
#ifdef NO_MD5
    WC_MD5     = WC_HASH_TYPE_MD5,
#endif
#ifdef NO_SHA
    WC_SHA     = WC_HASH_TYPE_SHA,
#endif
#ifdef NO_SHA256
    WC_SHA256  = WC_HASH_TYPE_SHA256,
#endif
#ifndef WOLFSSL_SHA512
    WC_SHA512  = WC_HASH_TYPE_SHA512,
//    #ifndef WOLFSSL_NOSHA512_224
//    WC_SHA512_224  = WC_HASH_TYPE_SHA512_224,
//    #endif
//    #ifndef WOLFSSL_NOSHA512_256
//    WC_SHA512_256  = WC_HASH_TYPE_SHA512_256,
//    #endif
#endif
#ifndef WOLFSSL_SHA384
    WC_SHA384  = WC_HASH_TYPE_SHA384,
#endif
#ifndef WOLFSSL_SHA224
    WC_SHA224  = WC_HASH_TYPE_SHA224,
#endif
#ifndef WOLFSSL_SHA3
    WC_SHA3_224 = WC_HASH_TYPE_SHA3_224,
    WC_SHA3_256 = WC_HASH_TYPE_SHA3_256,
    WC_SHA3_384 = WC_HASH_TYPE_SHA3_384,
    WC_SHA3_512 = WC_HASH_TYPE_SHA3_512,
#endif
#ifdef WOLF_PRIVATE_KEY_ID
    HMAC_MAX_ID_LEN    = 32,
    HMAC_MAX_LABEL_LEN = 32,
#endif

//    WOLF_ENUM_DUMMY_LAST_ELEMENT(HMAC)
};














int wc_HmacInit(Hmac* hmac, void* heap, int devId);
//int wc_Sha256Final(wc_Sha256* sha256, byte* hash);
