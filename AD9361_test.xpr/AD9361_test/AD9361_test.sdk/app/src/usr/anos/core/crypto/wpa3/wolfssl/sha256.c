#include "types.h"
#include "sha256.h"
#include "os.h"
//#include "misc.h"

#define R(x, n)         (((x) & 0xFFFFFFFFU) >> (n))

//word32 rotrFixed(word32 x, word32 y)
//{
//	return y ? _lrotr(x, y) : x;
////	return x;
//}

#define S(x, n)         rotrFixed(x, n)
#define Sigma0(x)       (S(x, 2)  ^ S(x, 13) ^ S(x, 22))
#define Sigma1(x)       (S(x, 6)  ^ S(x, 11) ^ S(x, 25))
#define Gamma0(x)       (S(x, 7)  ^ S(x, 18) ^ R(x, 3))
#define Gamma1(x)       (S(x, 17) ^ S(x, 19) ^ R(x, 10))

#define a(i) S[(0-(i)) & 7]
#define b(i) S[(1-(i)) & 7]
#define c(i) S[(2-(i)) & 7]
#define d(i) S[(3-(i)) & 7]
#define e(i) S[(4-(i)) & 7]
#define f(i) S[(5-(i)) & 7]
#define g(i) S[(6-(i)) & 7]
#define h(i) S[(7-(i)) & 7]

#ifndef XTRANSFORM
	 #define XTRANSFORM(S, D)         Transform_Sha256((S),(D))
#endif

static const word32 K[64] = {
	0x428A2F98L, 0x71374491L, 0xB5C0FBCFL, 0xE9B5DBA5L, 0x3956C25BL,
	0x59F111F1L, 0x923F82A4L, 0xAB1C5ED5L, 0xD807AA98L, 0x12835B01L,
	0x243185BEL, 0x550C7DC3L, 0x72BE5D74L, 0x80DEB1FEL, 0x9BDC06A7L,
	0xC19BF174L, 0xE49B69C1L, 0xEFBE4786L, 0x0FC19DC6L, 0x240CA1CCL,
	0x2DE92C6FL, 0x4A7484AAL, 0x5CB0A9DCL, 0x76F988DAL, 0x983E5152L,
	0xA831C66DL, 0xB00327C8L, 0xBF597FC7L, 0xC6E00BF3L, 0xD5A79147L,
	0x06CA6351L, 0x14292967L, 0x27B70A85L, 0x2E1B2138L, 0x4D2C6DFCL,
	0x53380D13L, 0x650A7354L, 0x766A0ABBL, 0x81C2C92EL, 0x92722C85L,
	0xA2BFE8A1L, 0xA81A664BL, 0xC24B8B70L, 0xC76C51A3L, 0xD192E819L,
	0xD6990624L, 0xF40E3585L, 0x106AA070L, 0x19A4C116L, 0x1E376C08L,
	0x2748774CL, 0x34B0BCB5L, 0x391C0CB3L, 0x4ED8AA4AL, 0x5B9CCA4FL,
	0x682E6FF3L, 0x748F82EEL, 0x78A5636FL, 0x84C87814L, 0x8CC70208L,
	0x90BEFFFAL, 0xA4506CEBL, 0xBEF9A3F7L, 0xC67178F2L
};

#define Ch(x,y,z)       ((z) ^ ((x) & ((y) ^ (z))))
#define Maj(x,y,z)      ((((x) | (y)) & (z)) | ((x) & (y)))


//#ifndef SHA256_MANY_REGISTERS
#define RND(j) \
	 t0 = h(j) + Sigma1(e(j)) + Ch(e(j), f(j), g(j)) + K[i+(j)] + W[i+(j)]; \
	 t1 = Sigma0(a(j)) + Maj(a(j), b(j), c(j)); \
	 d(j) += t0; \
	 h(j)  = t0 + t1



static int Transform_Sha256(wc_Sha256* sha256, const byte* data)
{
	word32 S[8], t0, t1;
	int i;

#ifdef WOLFSSL_SMALL_STACK_CACHE
	word32* W = sha256->W;
	if (W == NULL) {
		W = (word32*)XMALLOC(sizeof(word32) * WC_SHA256_BLOCK_SIZE, NULL,
													   DYNAMIC_TYPE_DIGEST);
		if (W == NULL)
			return MEMORY_E;
		sha256->W = W;
	}
#elif defined(WOLFSSL_SMALL_STACK)
	word32* W;
	W = (word32*)XMALLOC(sizeof(word32) * WC_SHA256_BLOCK_SIZE, NULL,
												   DYNAMIC_TYPE_TMP_BUFFER);
	if (W == NULL)
		return MEMORY_E;
#else
	word32 W[WC_SHA256_BLOCK_SIZE];
#endif

	/* Copy context->state[] to working vars */
	for (i = 0; i < 8; i++)
		S[i] = sha256->digest[i];

	for (i = 0; i < 16; i++)
		W[i] = *((const word32*)&data[i*(int)sizeof(word32)]);

	for (i = 16; i < WC_SHA256_BLOCK_SIZE; i++)
		W[i] = Gamma1(W[i-2]) + W[i-7] + Gamma0(W[i-15]) + W[i-16];

#ifdef USE_SLOW_SHA256
	/* not unrolled - ~2k smaller and ~25% slower */
	for (i = 0; i < WC_SHA256_BLOCK_SIZE; i += 8) {
		int j;
		for (j = 0; j < 8; j++) { /* braces needed here for macros {} */
			RND(j);
		}
	}
#else
	/* partially loop unrolled */
	for (i = 0; i < WC_SHA256_BLOCK_SIZE; i += 8) {
		RND(0); RND(1); RND(2); RND(3);
		RND(4); RND(5); RND(6); RND(7);
	}
#endif /* USE_SLOW_SHA256 */

	/* Add the working vars back into digest state[] */
	for (i = 0; i < 8; i++) {
		sha256->digest[i] += S[i];
	}

#if defined(WOLFSSL_SMALL_STACK) && !defined(WOLFSSL_SMALL_STACK_CACHE)
	ForceZero(W, sizeof(word32) * WC_SHA256_BLOCK_SIZE);
	XFREE(W, NULL, DYNAMIC_TYPE_TMP_BUFFER);
#endif
	return 0;
}


static int InitSha256(wc_Sha256* sha256)
{
   XMEMSET(sha256->digest, 0, sizeof(sha256->digest));
   sha256->digest[0] = 0x6A09E667L;
   sha256->digest[1] = 0xBB67AE85L;
   sha256->digest[2] = 0x3C6EF372L;
   sha256->digest[3] = 0xA54FF53AL;
   sha256->digest[4] = 0x510E527FL;
   sha256->digest[5] = 0x9B05688CL;
   sha256->digest[6] = 0x1F83D9ABL;
   sha256->digest[7] = 0x5BE0CD19L;

   sha256->buffLen = 0;
   sha256->loLen   = 0;
   sha256->hiLen   = 0;
#ifdef WOLFSSL_HASH_FLAGS
   sha256->flags = 0;
#endif
#ifdef WOLFSSL_HASH_KEEP
   sha256->msg  = NULL;
   sha256->len  = 0;
   sha256->used = 0;
#endif

#ifdef WOLF_CRYPTO_CB
   sha256->devId = wc_CryptoCb_DefaultDevID();
#endif

#ifdef WOLFSSL_MAXQ10XX_CRYPTO
   XMEMSET(&sha256->maxq_ctx, 0, sizeof(sha256->maxq_ctx));
#endif

#ifdef HAVE_ARIA
   sha256->hSession = NULL;
#endif

   return 0;
}

int wc_InitSha256(wc_Sha256* sha256)
{
   int devId = INVALID_DEVID;

#ifdef WOLF_CRYPTO_CB
   devId = wc_CryptoCb_DefaultDevID();
#endif
   return wc_InitSha256_ex(sha256, NULL, devId);
}

int wc_InitSha256_ex(wc_Sha256* sha256, void* heap, int devId)
{
	int ret = 0;
	if (sha256 == NULL)
		return BAD_FUNC_ARG;
	ret = InitSha256(sha256);
	if (ret != 0)
		return ret;

	sha256->heap = heap;
#ifdef WOLF_CRYPTO_CB
	sha256->devId = devId;
	sha256->devCtx = NULL;
#endif
#ifdef WOLFSSL_SMALL_STACK_CACHE
	sha256->W = NULL;
#endif

#if defined(WOLFSSL_ASYNC_CRYPT) && defined(WC_ASYNC_ENABLE_SHA256)
	ret = wolfAsync_DevCtxInit(&sha256->asyncDev,
						WOLFSSL_ASYNC_MARKER_SHA256, sha256->heap, devId);
#else
	(void)devId;
#endif /* WOLFSSL_ASYNC_CRYPT */
#ifdef WOLFSSL_IMXRT1170_CAAM
	 ret = wc_CAAM_HashInit(&sha256->hndl, &sha256->ctx, WC_HASH_TYPE_SHA256);
#endif

	return ret;
}








/**
* hmac_sha256_vector - HMAC-SHA256 over data vector (RFC 2104)
* @key: Key for HMAC operations
* @key_len: Length of the key in bytes
* @num_elem: Number of elements in the data vector
* @addr: Pointers to the data areas
* @len: Lengths of the data blocks
* @mac: Buffer for the hash (32 bytes)
* Returns: 0 on success, -1 on failure
*/
// int hmac_sha256_vector(const uint8_t *key, size_t key_len, size_t num_elem,
// 		       const uint8_t *addr[], const size_t *len, uint8_t *mac)
// {
// 	unsigned char k_pad[64]; /* padding - key XORd with ipad/opad */
// 	unsigned char tk[32];
// 	const uint8_t *_addr[11];
// 	size_t _len[11], i;
// 	int ret;

// 	if (num_elem > 10) {
// 		/*
// 		 * Fixed limit on the number of fragments to avoid having to
// 		 * allocate memory (which could fail).
// 		 */
// 		return -1;
// 	}

//        /* if key is longer than 64 bytes reset it to key = SHA256(key) */
//        if (key_len > 64) {
// 		if (sha256_vector(1, &key, &key_len, tk) < 0)
// 			return -1;
// 		key = tk;
// 		key_len = 32;
//        }

// 	/* the HMAC_SHA256 transform looks like:
// 	 *
// 	 * SHA256(K XOR opad, SHA256(K XOR ipad, text))
// 	 *
// 	 * where K is an n byte key
// 	 * ipad is the byte 0x36 repeated 64 times
// 	 * opad is the byte 0x5c repeated 64 times
// 	 * and text is the data being protected */

// 	/* start out by storing key in ipad */
// 	os_memset(k_pad, 0, sizeof(k_pad));
// 	os_memcpy(k_pad, key, key_len);
// 	/* XOR key with ipad values */
// 	for (i = 0; i < 64; i++)
// 		k_pad[i] ^= 0x36;

// 	/* perform inner SHA256 */
// 	_addr[0] = k_pad;
// 	_len[0] = 64;
// 	for (i = 0; i < num_elem; i++) {
// 		_addr[i + 1] = addr[i];
// 		_len[i + 1] = len[i];
// 	}
// 	ret = sha256_vector(1 + num_elem, _addr, _len, mac);
// 	if (ret < 0)
// 		goto fail;

// 	os_memset(k_pad, 0, sizeof(k_pad));
// 	os_memcpy(k_pad, key, key_len);
// 	/* XOR key with opad values */
// 	for (i = 0; i < 64; i++)
// 		k_pad[i] ^= 0x5c;

// 	/* perform outer SHA256 */
// 	_addr[0] = k_pad;
// 	_len[0] = 64;
// 	_addr[1] = mac;
// 	_len[1] = SHA256_MAC_LEN;

// 	ret = sha256_vector(2, _addr, _len, mac);

// fail:
// 	forced_memzero(k_pad, sizeof(k_pad));
// 	forced_memzero(tk, sizeof(tk));

// 	return ret;
// }



/**
* hmac_sha256 - HMAC-SHA256 over data buffer (RFC 2104)
* @key: Key for HMAC operations
* @key_len: Length of the key in bytes
* @data: Pointers to the data area
* @data_len: Length of the data area
* @mac: Buffer for the hash (32 bytes)
* Returns: 0 on success, -1 on failure
*/
// int hmac_sha256(const uint8_t *key, size_t key_len, const uint8_t *data,
// 		size_t data_len, uint8_t *mac)
// {
// 	return hmac_sha256_vector(key, key_len, 1, &data, &data_len, mac);
// }


static WC_INLINE int Sha256Final(wc_Sha256* sha256)
{
	int ret;
	byte* local;

	/* we'll add a 0x80 byte at the end,
	** so make sure we have appropriate buffer length. */
	if (sha256->buffLen > WC_SHA256_BLOCK_SIZE - 1) {
		/* exit with error code if there's a bad buffer size in buffLen */
		return BAD_STATE_E;
	} /* buffLen check */

	local = (byte*)sha256->buffer;
	local[sha256->buffLen++] = 0x80; /* add 1 */

	/* pad with zeros */
	if (sha256->buffLen > WC_SHA256_PAD_SIZE) {
		if (sha256->buffLen < WC_SHA256_BLOCK_SIZE) {
			XMEMSET(&local[sha256->buffLen], 0,
				WC_SHA256_BLOCK_SIZE - sha256->buffLen);
		}

	#if defined(WOLFSSL_USE_ESP32_CRYPT_HASH_HW) && \
	   !defined(NO_WOLFSSL_ESP32_CRYPT_HASH_SHA256)
		if (sha256->ctx.mode == ESP32_SHA_INIT) {
			esp_sha_try_hw_lock(&sha256->ctx);
		}
	#endif

//	if (SHA256_UPDATE_REV_BYTES(&sha256->ctx)) {
//		ByteReverseWords(sha256->buffer, sha256->buffer,
//			WC_SHA256_BLOCK_SIZE);
//	}
	if (1) {
		ByteReverseWords(sha256->buffer, sha256->buffer,
			WC_SHA256_BLOCK_SIZE);
	}

	#if defined(WOLFSSL_USE_ESP32_CRYPT_HASH_HW) && \
	   !defined(NO_WOLFSSL_ESP32_CRYPT_HASH_SHA256)
		if (sha256->ctx.mode == ESP32_SHA_INIT) {
			esp_sha_try_hw_lock(&sha256->ctx);
		}
		if (sha256->ctx.mode == ESP32_SHA_SW) {
			ret = XTRANSFORM(sha256, (const byte*)local);
		}
		else {
			ret = esp_sha256_process(sha256, (const byte*)local);
		}
	#else
		ret = XTRANSFORM(sha256, (const byte*)local);
	#endif
		if (ret != 0)
			return ret;

		sha256->buffLen = 0;
	}
	XMEMSET(&local[sha256->buffLen], 0,
		WC_SHA256_PAD_SIZE - sha256->buffLen);

	/* put 64 bit length in separate 32 bit parts */
	sha256->hiLen = (sha256->loLen >> (8 * sizeof(sha256->loLen) - 3)) +
													 (sha256->hiLen << 3);
	sha256->loLen = sha256->loLen << 3;

#if defined(WOLFSSL_USE_ESP32_CRYPT_HASH_HW) && \
  !defined(NO_WOLFSSL_ESP32_CRYPT_HASH_SHA256)
	if (sha256->ctx.mode == ESP32_SHA_INIT) {
		esp_sha_try_hw_lock(&sha256->ctx);
	}
#endif

	/* store lengths */
//	if (SHA256_UPDATE_REV_BYTES(&sha256->ctx)) {
//		ByteReverseWords(sha256->buffer, sha256->buffer,
//			WC_SHA256_PAD_SIZE);
//	}
	if (1) {
		ByteReverseWords(sha256->buffer, sha256->buffer,
			WC_SHA256_PAD_SIZE);
	}
	/* ! 64-bit length ordering dependent on digest endian type ! */
	XMEMCPY(&local[WC_SHA256_PAD_SIZE], &sha256->hiLen, sizeof(word32));
	XMEMCPY(&local[WC_SHA256_PAD_SIZE + sizeof(word32)], &sha256->loLen,
			sizeof(word32));

/* Only the ESP32-C3 with HW enabled may need pad size byte order reversal
* depending on HW or SW mode */
#if ( defined(CONFIG_IDF_TARGET_ESP32C2) || \
	  defined(CONFIG_IDF_TARGET_ESP8684) || \
	  defined(CONFIG_IDF_TARGET_ESP32C3) || \
	  defined(CONFIG_IDF_TARGET_ESP32C6)    \
	) && \
	defined(WOLFSSL_ESP32_CRYPT) &&         \
  !defined(NO_WOLFSSL_ESP32_CRYPT_HASH) && \
  !defined(NO_WOLFSSL_ESP32_CRYPT_HASH_SHA256)
	/* For Espressif RISC-V Targets, we *may* need to reverse bytes
	 * depending on if HW is active or not. */
	if (sha256->ctx.mode == ESP32_SHA_HW) {
	#if defined(WOLFSSL_SUPER_VERBOSE_DEBUG)
		ESP_LOGV(TAG, "Start: Reverse PAD SIZE Endianness.");
	#endif
		ByteReverseWords(
			&sha256->buffer[WC_SHA256_PAD_SIZE / sizeof(word32)], /* out */
			&sha256->buffer[WC_SHA256_PAD_SIZE / sizeof(word32)], /* in  */
			2 * sizeof(word32) /* byte count to reverse */
		);
	#if defined(WOLFSSL_SUPER_VERBOSE_DEBUG)
		ESP_LOGV(TAG, "End: Reverse PAD SIZE Endianness.");
	#endif
	} /* end if (sha256->ctx.mode == ESP32_SHA_HW) */
#endif

#if defined(FREESCALE_MMCAU_SHA) || \
	(defined(WOLFSSL_X86_64_BUILD) && defined(USE_INTEL_SPEEDUP) && \
					 (defined(HAVE_INTEL_AVX1) || defined(HAVE_INTEL_AVX2)))
	/* Kinetis requires only these bytes reversed */
	#if defined(WOLFSSL_X86_64_BUILD) && defined(USE_INTEL_SPEEDUP) && \
					  (defined(HAVE_INTEL_AVX1) || defined(HAVE_INTEL_AVX2))
	if (IS_INTEL_AVX1(intel_flags) || IS_INTEL_AVX2(intel_flags))
	#endif
	{
		ByteReverseWords(
			&sha256->buffer[WC_SHA256_PAD_SIZE / sizeof(word32)],
			&sha256->buffer[WC_SHA256_PAD_SIZE / sizeof(word32)],
			2 * sizeof(word32));
	}
#endif

#if defined(WOLFSSL_USE_ESP32_CRYPT_HASH_HW) && \
  !defined(NO_WOLFSSL_ESP32_CRYPT_HASH_SHA256)
	if (sha256->ctx.mode == ESP32_SHA_INIT) {
		esp_sha_try_hw_lock(&sha256->ctx);
	}
	/* depending on architecture and ctx.mode value
	 * we may or may not need default digest */
	if (sha256->ctx.mode == ESP32_SHA_SW) {
		ret = XTRANSFORM(sha256, (const byte*)local);
	}
	else {
		ret = esp_sha256_digest_process(sha256, 1);
	}
#else
	ret = XTRANSFORM(sha256, (const byte*)local);
#endif

	return ret;
}


int wc_Sha256Final(wc_Sha256* sha256, byte* hash)
{
   int ret;

   if (sha256 == NULL || hash == NULL) {
       return BAD_FUNC_ARG;
   }

#ifdef WOLF_CRYPTO_CB
   #ifndef WOLF_CRYPTO_CB_FIND
   if (sha256->devId != INVALID_DEVID)
   #endif
   {
       ret = wc_CryptoCb_Sha256Hash(sha256, NULL, 0, hash);
       if (ret != CRYPTOCB_UNAVAILABLE)
           return ret;
       /* fall-through when unavailable */
   }
#endif

#if defined(WOLFSSL_ASYNC_CRYPT) && defined(WC_ASYNC_ENABLE_SHA256)
   if (sha256->asyncDev.marker == WOLFSSL_ASYNC_MARKER_SHA256) {
   #if defined(HAVE_INTEL_QA)
       return IntelQaSymSha256(&sha256->asyncDev, hash, NULL,
                                       WC_SHA256_DIGEST_SIZE);
   #endif
   }
#endif /* WOLFSSL_ASYNC_CRYPT */

   ret = Sha256Final(sha256);
   if (ret != 0) {
       return ret;
   }

#if defined(LITTLE_ENDIAN_ORDER)
   if (SHA256_REV_BYTES(&sha256->ctx)) {
       ByteReverseWords(sha256->digest, sha256->digest,
           WC_SHA256_DIGEST_SIZE);
   }
#endif
   XMEMCPY(hash, sha256->digest, WC_SHA256_DIGEST_SIZE);

   return InitSha256(sha256);  /* reset state */
}


static WC_INLINE void AddLength(wc_Sha256* sha256, word32 len)
{
    word32 tmp = sha256->loLen;
    if ((sha256->loLen += len) < tmp) {
        sha256->hiLen++;                       /* carry low to high */
    }
}

word32 min(word32 a, word32 b)
{
    return a > b ? b : a;
}

/* do block size increments/updates */
static WC_INLINE int Sha256Update(wc_Sha256* sha256, const byte* data,
	word32 len)
{
	int ret = 0;
	word32 blocksLen;
	byte* local;

	/* check that internal buffLen is valid */
	if (sha256->buffLen >= WC_SHA256_BLOCK_SIZE) {
		return BUFFER_E;
	}

	/* add length for final */
	AddLength(sha256, len);

	local = (byte*)sha256->buffer;

	/* process any remainder from previous operation */
	if (sha256->buffLen > 0) {
		blocksLen = min(len, WC_SHA256_BLOCK_SIZE - sha256->buffLen);
		XMEMCPY(&local[sha256->buffLen], data, blocksLen);

		sha256->buffLen += blocksLen;
		data            += blocksLen;
		len             -= blocksLen;

		if (sha256->buffLen == WC_SHA256_BLOCK_SIZE) {
		#if defined(WOLFSSL_USE_ESP32_CRYPT_HASH_HW) && \
		   !defined(NO_WOLFSSL_ESP32_CRYPT_HASH_SHA256)
			if (sha256->ctx.mode == ESP32_SHA_INIT) {
				ESP_LOGV(TAG, "Sha256Update try hardware");
				esp_sha_try_hw_lock(&sha256->ctx);
			}
		#endif

//		if (SHA256_UPDATE_REV_BYTES(&sha256->ctx)) {
//			ByteReverseWords(sha256->buffer, sha256->buffer,
//				WC_SHA256_BLOCK_SIZE);
//		}
		if (1) {
			ByteReverseWords(sha256->buffer, sha256->buffer,
				WC_SHA256_BLOCK_SIZE);
		}

		#if defined(WOLFSSL_USE_ESP32_CRYPT_HASH_HW) && \
		   !defined(NO_WOLFSSL_ESP32_CRYPT_HASH_SHA256)
			if (sha256->ctx.mode == ESP32_SHA_SW) {
				#if defined(WOLFSSL_DEBUG_MUTEX)
				{
					ESP_LOGI(TAG, "Sha256Update process software");
				}
				#endif
				#ifdef WOLFSSL_HW_METRICS
				{
					/* Track of # SW during transforms during active HW */
					esp_sw_sha256_count_add();
				}
				#endif /* WOLFSSL_HW_METRICS */
				ret = XTRANSFORM(sha256, (const byte*)local);
			}
			else {
				#if defined(WOLFSSL_DEBUG_MUTEX)
				{
					ESP_LOGI(TAG, "Sha256Update process hardware");
				}
				#endif
				esp_sha256_process(sha256, (const byte*)local);
			}
		#else
			/* Always SW */
			ret = XTRANSFORM(sha256, (const byte*)local);
		#endif
			if (ret == 0)
				sha256->buffLen = 0;
			else
				len = 0; /* error */
		}
	}

	/* process blocks */
#ifdef XTRANSFORM_LEN
	#if defined(WOLFSSL_X86_64_BUILD) && defined(USE_INTEL_SPEEDUP) && \
					  (defined(HAVE_INTEL_AVX1) || defined(HAVE_INTEL_AVX2))
	if (Transform_Sha256_Len_p != NULL)
	#endif
	{
		if (len >= WC_SHA256_BLOCK_SIZE) {
			/* get number of blocks */
			/* 64-1 = 0x3F (~ Inverted = 0xFFFFFFC0) */
			/* len (masked by 0xFFFFFFC0) returns block aligned length */
			blocksLen = len & ~((word32)WC_SHA256_BLOCK_SIZE-1);
			/* Byte reversal and alignment handled in function if required
			 */
			XTRANSFORM_LEN(sha256, data, blocksLen);
			data += blocksLen;
			len  -= blocksLen;
		}
	}
	#if defined(WOLFSSL_X86_64_BUILD) && defined(USE_INTEL_SPEEDUP) && \
					  (defined(HAVE_INTEL_AVX1) || defined(HAVE_INTEL_AVX2))
	else
	#endif
#endif /* XTRANSFORM_LEN */
#if !defined(XTRANSFORM_LEN) || \
	(defined(WOLFSSL_X86_64_BUILD) && defined(USE_INTEL_SPEEDUP) && \
	 (defined(HAVE_INTEL_AVX1) || defined(HAVE_INTEL_AVX2)))
	{
		while (len >= WC_SHA256_BLOCK_SIZE) {
			word32* local32 = sha256->buffer;
			/* optimization to avoid memcpy if data pointer is properly aligned */
			/* Intel transform function requires use of sha256->buffer */
			/* Little Endian requires byte swap, so can't use data directly */
		#if defined(WC_HASH_DATA_ALIGNMENT) && !defined(LITTLE_ENDIAN_ORDER) && \
			!(defined(WOLFSSL_X86_64_BUILD) && \
					 defined(USE_INTEL_SPEEDUP) && \
					 (defined(HAVE_INTEL_AVX1) || defined(HAVE_INTEL_AVX2)))
			if (((wc_ptr_t)data % WC_HASH_DATA_ALIGNMENT) == 0) {
				local32 = (word32*)data;
			}
			else
		#endif
			{
				XMEMCPY(local32, data, WC_SHA256_BLOCK_SIZE);
			}

			data += WC_SHA256_BLOCK_SIZE;
			len  -= WC_SHA256_BLOCK_SIZE;
		#if defined(WOLFSSL_USE_ESP32_CRYPT_HASH_HW) && \
		   !defined( NO_WOLFSSL_ESP32_CRYPT_HASH_SHA256)
			if (sha256->ctx.mode == ESP32_SHA_INIT){
				ESP_LOGV(TAG, "Sha256Update try hardware loop");
				esp_sha_try_hw_lock(&sha256->ctx);
			}
		#endif

//		if (SHA256_UPDATE_REV_BYTES(&sha256->ctx)) {
//			ByteReverseWords(local32, local32, WC_SHA256_BLOCK_SIZE);
//		}
		if (1) {
			ByteReverseWords(local32, local32, WC_SHA256_BLOCK_SIZE);
		}

		#if defined(WOLFSSL_USE_ESP32_CRYPT_HASH_HW) && \
		   !defined(NO_WOLFSSL_ESP32_CRYPT_HASH_SHA256)
			if (sha256->ctx.mode == ESP32_SHA_SW) {
				ESP_LOGV(TAG, "Sha256Update process software loop");
				ret = XTRANSFORM(sha256, (const byte*)local32);
			}
			else {
				ESP_LOGV(TAG, "Sha256Update process hardware");
				esp_sha256_process(sha256, (const byte*)local32);
			}
		#else
			ret = XTRANSFORM(sha256, (const byte*)local32);
		#endif

			if (ret != 0)
				break;
		}
	}
#endif

	/* save remainder */
	if (ret == 0 && len > 0) {
		XMEMCPY(local, data, len);
		sha256->buffLen = len;
	}

	return ret;
}


int wc_Sha256Update(wc_Sha256* sha256, const byte* data, word32 len)
{
	if (sha256 == NULL) {
		return BAD_FUNC_ARG;
	}
	if (data == NULL && len == 0) {
		/* valid, but do nothing */
		return 0;
	}
	if (data == NULL) {
		return BAD_FUNC_ARG;
	}

#ifdef WOLF_CRYPTO_CB
	#ifndef WOLF_CRYPTO_CB_FIND
	if (sha256->devId != INVALID_DEVID)
	#endif
	{
		int ret = wc_CryptoCb_Sha256Hash(sha256, data, len, NULL);
		if (ret != CRYPTOCB_UNAVAILABLE)
			return ret;
		/* fall-through when unavailable */
	}
#endif
#if defined(WOLFSSL_ASYNC_CRYPT) && defined(WC_ASYNC_ENABLE_SHA256)
	if (sha256->asyncDev.marker == WOLFSSL_ASYNC_MARKER_SHA256) {
	#if defined(HAVE_INTEL_QA)
		return IntelQaSymSha256(&sha256->asyncDev, NULL, data, len);
	#endif
	}
#endif /* WOLFSSL_ASYNC_CRYPT */

	return Sha256Update(sha256, data, len);
}

