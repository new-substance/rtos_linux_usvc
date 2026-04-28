//#include "random.h"
//#include "types.h"
////#include "os.h"
//
//#define RNG_SECURITY_STRENGTH (256)
//#define ENTROPY_SCALE_FACTOR (1)
//#define SEED_SZ        (RNG_SECURITY_STRENGTH*ENTROPY_SCALE_FACTOR/8)
//#define SEED_BLOCK_SZ 4
//
///* The maximum seed size will be the seed size plus a seed block for the
// * test, and an additional half of the seed size. This additional half
// * is in case the user does not supply a nonce. A nonce will be obtained
// * from the NDRNG. */
//#define MAX_SEED_SZ    (SEED_SZ + SEED_SZ/2 + SEED_BLOCK_SZ)
//
//
///* Internal return codes */
//#define DRBG_SUCCESS      0
//#define DRBG_FAILURE      1
//#define DRBG_NEED_RESEED  2
//#define DRBG_CONT_FAILURE 3
//#define DRBG_NO_SEED_CB   4
//
///* RNG health states */
//#define DRBG_NOT_INIT     0
//#define DRBG_OK           1
//#define DRBG_FAILED       2
//#define DRBG_CONT_FAILED  3
//
//
//
//static int _InitRng(WC_RNG* rng, byte* nonce, word32 nonceSz,
//                    void* heap, int devId)
//{
//    int ret = 0;
//#ifdef HAVE_HASHDRBG
//    word32 seedSz = SEED_SZ + SEED_BLOCK_SZ;
//#endif
//
//    (void)nonce;
//    (void)nonceSz;
//
//    if (rng == NULL)
//        return BAD_FUNC_ARG;
//    if (nonce == NULL && nonceSz != 0)
//        return BAD_FUNC_ARG;
//
//#ifdef WOLFSSL_HEAP_TEST
//    rng->heap = (void*)WOLFSSL_HEAP_TEST;
//    (void)heap;
//#else
//    rng->heap = heap;
//#endif
//#if defined(WOLFSSL_ASYNC_CRYPT) || defined(WOLF_CRYPTO_CB)
//    rng->devId = devId;
//    #if defined(WOLF_CRYPTO_CB)
//        rng->seed.devId = devId;
//    #endif
//#else
//    (void)devId;
//#endif
//
//#ifdef HAVE_HASHDRBG
//    /* init the DBRG to known values */
//    rng->drbg = NULL;
//    rng->status = DRBG_NOT_INIT;
//#endif
//
//#if defined(HAVE_INTEL_RDSEED) || defined(HAVE_INTEL_RDRAND) || \
//    defined(HAVE_AMD_RDSEED)
//    /* init the intel RD seed and/or rand */
//    wc_InitRng_IntelRD();
//#endif
//
//    /* configure async RNG source if available */
//#ifdef WOLFSSL_ASYNC_CRYPT
//    ret = wolfAsync_DevCtxInit(&rng->asyncDev, WOLFSSL_ASYNC_MARKER_RNG,
//                                                        rng->heap, rng->devId);
//    if (ret != 0) {
//    #ifdef HAVE_HASHDRBG
//        rng->status = DRBG_OK;
//    #endif
//        return ret;
//    }
//#endif
//
//#ifdef HAVE_INTEL_RDRAND
//    /* if CPU supports RDRAND, use it directly and by-pass DRBG init */
//    if (IS_INTEL_RDRAND(intel_flags)) {
//    #ifdef HAVE_HASHDRBG
//        rng->status = DRBG_OK;
//    #endif
//        return 0;
//    }
//#endif
//
//#ifdef WOLFSSL_XILINX_CRYPT_VERSAL
//    ret = wc_VersalTrngInit(nonce, nonceSz);
//    if (ret) {
//    #ifdef HAVE_HASHDRBG
//        rng->status = DRBG_OK;
//    #endif
//        return ret;
//    }
//#endif
//
//#ifdef CUSTOM_RAND_GENERATE_BLOCK
//    ret = 0; /* success */
//#else
//
// /* not CUSTOM_RAND_GENERATE_BLOCK follows */
//#ifdef HAVE_HASHDRBG
//    if (nonceSz == 0) {
//        seedSz = MAX_SEED_SZ;
//    }
//
//    ret = wc_RNG_HealthTestLocal(0, rng->heap, devId);
//    if (ret != 0) {
//        #if defined(DEBUG_WOLFSSL)
//        WOLFSSL_MSG_EX("wc_RNG_HealthTestLocal failed err = %d", ret);
//        #endif
//        ret = DRBG_CONT_FAILURE;
//    }
//    else {
//    #ifndef WOLFSSL_SMALL_STACK
//        byte seed[MAX_SEED_SZ];
//    #else
//        byte* seed = (byte*)XMALLOC(MAX_SEED_SZ, rng->heap,
//            DYNAMIC_TYPE_SEED);
//        if (seed == NULL)
//            return MEMORY_E;
//    #endif
//
//#if !defined(WOLFSSL_NO_MALLOC) || defined(WOLFSSL_STATIC_MEMORY)
//        rng->drbg =
//                (struct DRBG*)XMALLOC(sizeof(DRBG_internal), rng->heap,
//                                                          DYNAMIC_TYPE_RNG);
//        if (rng->drbg == NULL) {
//    #if defined(DEBUG_WOLFSSL)
//            WOLFSSL_MSG_EX("_InitRng XMALLOC failed to allocate %d bytes",
//                           sizeof(DRBG_internal));
//    #endif
//            ret = MEMORY_E;
//            rng->status = DRBG_FAILED;
//        }
//#else
//        rng->drbg = (struct DRBG*)&rng->drbg_data;
//#endif /* WOLFSSL_NO_MALLOC or WOLFSSL_STATIC_MEMORY */
//
//        if (ret != 0) {
//#if defined(DEBUG_WOLFSSL)
//            WOLFSSL_MSG_EX("_InitRng failed. err = ", ret);
//#endif
//        }
//        else {
//#ifdef WC_RNG_SEED_CB
//            if (seedCb == NULL) {
//                ret = DRBG_NO_SEED_CB;
//            }
//            else {
//                ret = seedCb(&rng->seed, seed, seedSz);
//                if (ret != 0) {
//                    ret = DRBG_FAILURE;
//                }
//            }
//#else
//            ret = wc_GenerateSeed(&rng->seed, seed, seedSz);
//#endif /* WC_RNG_SEED_CB */
//            if (ret == 0)
//                ret = wc_RNG_TestSeed(seed, seedSz);
//            else {
//    #if defined(DEBUG_WOLFSSL)
//                WOLFSSL_MSG_EX("wc_RNG_TestSeed failed... %d", ret);
//    #endif
//                ret = DRBG_FAILURE;
//                rng->status = DRBG_FAILED;
//            }
//
//            if (ret == DRBG_SUCCESS)
//                ret = Hash_DRBG_Instantiate((DRBG_internal *)rng->drbg,
//                            seed + SEED_BLOCK_SZ, seedSz - SEED_BLOCK_SZ,
//                            nonce, nonceSz, rng->heap, devId);
//
//            if (ret != DRBG_SUCCESS) {
//            #if !defined(WOLFSSL_NO_MALLOC) || defined(WOLFSSL_STATIC_MEMORY)
//                XFREE(rng->drbg, rng->heap, DYNAMIC_TYPE_RNG);
//            #endif
//                rng->drbg = NULL;
//            }
//        } /* ret == 0 */
//
//        ForceZero(seed, seedSz);
//    #ifdef WOLFSSL_SMALL_STACK
//        XFREE(seed, rng->heap, DYNAMIC_TYPE_SEED);
//    #endif
//    } /* else swc_RNG_HealthTestLocal was successful */
//
//    if (ret == DRBG_SUCCESS) {
//#ifdef WOLFSSL_CHECK_MEM_ZERO
//    #ifdef HAVE_HASHDRBG
//        struct DRBG_internal* drbg = (struct DRBG_internal*)rng->drbg;
//        wc_MemZero_Add("DRBG V", &drbg->V, sizeof(drbg->V));
//        wc_MemZero_Add("DRBG C", &drbg->C, sizeof(drbg->C));
//    #endif
//#endif
//
//        rng->status = DRBG_OK;
//        ret = 0;
//    }
//    else if (ret == DRBG_CONT_FAILURE) {
//        rng->status = DRBG_CONT_FAILED;
//        ret = DRBG_CONT_FIPS_E;
//    }
//    else if (ret == DRBG_FAILURE) {
//        rng->status = DRBG_FAILED;
//        ret = RNG_FAILURE_E;
//    }
//    else {
//        rng->status = DRBG_FAILED;
//    }
//#endif /* HAVE_HASHDRBG */
//#endif /* CUSTOM_RAND_GENERATE_BLOCK */
//
//    return ret;
//}
//
//
//int wc_InitRng(WC_RNG* rng)
//{
//    return _InitRng(rng, NULL, 0, NULL, INVALID_DEVID);
//}
