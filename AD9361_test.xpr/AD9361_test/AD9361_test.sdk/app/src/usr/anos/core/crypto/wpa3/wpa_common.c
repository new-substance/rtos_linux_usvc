#include "wpa.h"

#define CONFIG_SAE

unsigned int wpa_mic_len(int akmp, size_t pmk_len)
{
	switch (akmp)
	{
	case WPA_KEY_MGMT_IEEE8021X_SUITE_B_192:
	case WPA_KEY_MGMT_FT_IEEE8021X_SHA384:
		return 24;
	case WPA_KEY_MGMT_FILS_SHA256:
	case WPA_KEY_MGMT_FILS_SHA384:
	case WPA_KEY_MGMT_FT_FILS_SHA256:
	case WPA_KEY_MGMT_FT_FILS_SHA384:
		return 0;
	case WPA_KEY_MGMT_DPP:
		return pmk_len / 2;
	case WPA_KEY_MGMT_OWE:
		return pmk_len / 2;
	case WPA_KEY_MGMT_SAE_EXT_KEY:
	case WPA_KEY_MGMT_FT_SAE_EXT_KEY:
		return pmk_len / 2;
	default:
		return 16;
	}
}

/**
 * wpa_use_akm_defined - Is AKM-defined Key Descriptor Version used
 * @akmp: WPA_KEY_MGMT_* used in key derivation
 * Returns: 1 if AKM-defined Key Descriptor Version is used; 0 otherwise
 */
int wpa_use_akm_defined(int akmp)
{
	return akmp == WPA_KEY_MGMT_OSEN ||
		   akmp == WPA_KEY_MGMT_OWE ||
		   akmp == WPA_KEY_MGMT_DPP ||
		   akmp == WPA_KEY_MGMT_FT_IEEE8021X_SHA384 ||
		   wpa_key_mgmt_sae(akmp) ||
		   wpa_key_mgmt_suite_b(akmp) ||
		   wpa_key_mgmt_fils(akmp);
}

static unsigned int wpa_kck_len(int akmp, size_t pmk_len)
{
	switch (akmp)
	{
	case WPA_KEY_MGMT_IEEE8021X_SUITE_B_192:
	case WPA_KEY_MGMT_FT_IEEE8021X_SHA384:
		return 24;
	case WPA_KEY_MGMT_FILS_SHA256:
	case WPA_KEY_MGMT_FT_FILS_SHA256:
	case WPA_KEY_MGMT_FILS_SHA384:
	case WPA_KEY_MGMT_FT_FILS_SHA384:
		return 0;
	case WPA_KEY_MGMT_DPP:
		return pmk_len / 2;
	case WPA_KEY_MGMT_OWE:
		return pmk_len / 2;
	case WPA_KEY_MGMT_SAE_EXT_KEY:
	case WPA_KEY_MGMT_FT_SAE_EXT_KEY:
		return pmk_len / 2;
	default:
		return 16;
	}
}

static unsigned int wpa_kek_len(int akmp, size_t pmk_len)
{
	switch (akmp)
	{
	case WPA_KEY_MGMT_FILS_SHA384:
	case WPA_KEY_MGMT_FT_FILS_SHA384:
		return 64;
	case WPA_KEY_MGMT_IEEE8021X_SUITE_B_192:
	case WPA_KEY_MGMT_FILS_SHA256:
	case WPA_KEY_MGMT_FT_FILS_SHA256:
	case WPA_KEY_MGMT_FT_IEEE8021X_SHA384:
		return 32;
	case WPA_KEY_MGMT_DPP:
		return pmk_len <= 32 ? 16 : 32;
	case WPA_KEY_MGMT_OWE:
		return pmk_len <= 32 ? 16 : 32;
	case WPA_KEY_MGMT_SAE_EXT_KEY:
	case WPA_KEY_MGMT_FT_SAE_EXT_KEY:
		return pmk_len <= 32 ? 16 : 32;
	default:
		return 16;
	}
}

int wpa_cipher_key_len(int cipher)
{
	switch (cipher)
	{
	case WPA_CIPHER_CCMP_256:
	case WPA_CIPHER_GCMP_256:
	case WPA_CIPHER_BIP_GMAC_256:
	case WPA_CIPHER_BIP_CMAC_256:
		return 32;
	case WPA_CIPHER_CCMP:
	case WPA_CIPHER_GCMP:
	case WPA_CIPHER_AES_128_CMAC:
	case WPA_CIPHER_BIP_GMAC_128:
		return 16;
	case WPA_CIPHER_TKIP:
		return 32;
	default:
		return 0;
	}
}

/**
 * wpa_pmk_to_ptk - Calculate PTK from PMK, addresses, and nonces
 * @pmk: Pairwise master key
 * @pmk_len: Length of PMK
 * @label: Label to use in derivation
 * @addr1: AA or SA
 * @addr2: SA or AA
 * @nonce1: ANonce or SNonce
 * @nonce2: SNonce or ANonce
 * @ptk: Buffer for pairwise transient key
 * @akmp: Negotiated AKM
 * @cipher: Negotiated pairwise cipher
 * @kdk_len: The length in octets that should be derived for KDK
 * Returns: 0 on success, -1 on failure
 *
 * IEEE Std 802.11i-2004 - 8.5.1.2 Pairwise key hierarchy
 * PTK = PRF-X(PMK, "Pairwise key expansion",
 *             Min(AA, SA) || Max(AA, SA) ||
 *             Min(ANonce, SNonce) || Max(ANonce, SNonce)
 *             [ || Z.x ])
 *
 * The optional Z.x component is used only with DPP and that part is not defined
 * in IEEE 802.11.
 */
int wpa_pmk_to_ptk(const u8 *pmk, size_t pmk_len, const char *label,
				   const u8 *addr1, const u8 *addr2,
				   const u8 *nonce1, const u8 *nonce2,
				   struct wpa_ptk *ptk, int akmp, int cipher,
				   const u8 *z, size_t z_len, size_t kdk_len)
{
#define MAX_Z_LEN 66 /* with NIST P-521 */
	u8 data[2 * ETH_ALEN + 2 * WPA_NONCE_LEN + MAX_Z_LEN];
	size_t data_len = 2 * ETH_ALEN + 2 * WPA_NONCE_LEN;
	u8 tmp[WPA_KCK_LEN + WPA_KEK_LEN + WPA_TK_LEN +
		   WPA_KDK_MAX_LEN];
	size_t ptk_len;

	if (pmk_len == 0)
	{
		xil_printf("WPA: No PMK set for PTK derivation\n");
		return -1;
	}

	if (z_len > MAX_Z_LEN)
		return -1;

	if (os_memcmp(addr1, addr2, ETH_ALEN) < 0)
	{
		os_memcpy(data, addr1, ETH_ALEN);
		os_memcpy(data + ETH_ALEN, addr2, ETH_ALEN);
	}
	else
	{
		os_memcpy(data, addr2, ETH_ALEN);
		os_memcpy(data + ETH_ALEN, addr1, ETH_ALEN);
	}

	if (os_memcmp(nonce1, nonce2, WPA_NONCE_LEN) < 0)
	{
		os_memcpy(data + 2 * ETH_ALEN, nonce1, WPA_NONCE_LEN);
		os_memcpy(data + 2 * ETH_ALEN + WPA_NONCE_LEN, nonce2,
				  WPA_NONCE_LEN);
	}
	else
	{
		os_memcpy(data + 2 * ETH_ALEN, nonce2, WPA_NONCE_LEN);
		os_memcpy(data + 2 * ETH_ALEN + WPA_NONCE_LEN, nonce1,
				  WPA_NONCE_LEN);
	}

	if (z && z_len)
	{
		os_memcpy(data + 2 * ETH_ALEN + 2 * WPA_NONCE_LEN, z, z_len);
		data_len += z_len;
	}

	if (kdk_len > WPA_KDK_MAX_LEN)
	{
		xil_printf("WPA: KDK len=%zu exceeds max supported len\n",
				   kdk_len);
		return -1;
	}

	ptk->kck_len = wpa_kck_len(akmp, pmk_len); // 16
	ptk->kek_len = wpa_kek_len(akmp, pmk_len); // 16
	ptk->tk_len = wpa_cipher_key_len(cipher);  // 16
	ptk->kdk_len = kdk_len;
	if (ptk->tk_len == 0)
	{
		xil_printf("WPA: Unsupported cipher (0x%x) used in PTK derivation\n",
				   cipher);
		return -1;
	}
	ptk_len = ptk->kck_len + ptk->kek_len + ptk->tk_len + ptk->kdk_len;

	if (wpa_key_mgmt_sha384(akmp))
	{
#if defined(CONFIG_SUITEB192) || defined(CONFIG_FILS)
		wpa_printf(MSG_DEBUG, "WPA: PTK derivation using PRF(SHA384)");
		if (sha384_prf(pmk, pmk_len, label, data, data_len,
					   tmp, ptk_len) < 0)
			return -1;
#else	/* CONFIG_SUITEB192 || CONFIG_FILS */
		return -1;
#endif	/* CONFIG_SUITEB192 || CONFIG_FILS */
		//	} else if (wpa_key_mgmt_sha256(akmp)) {
	}
	else if (akmp == WPA_KEY_INFO_TYPE_AES_128_CMAC)
	{
		xil_printf("WPA: PTK derivation using PRF(SHA256)\n");
		if (sha256_prf(pmk, pmk_len, label, data, data_len,
					   tmp, ptk_len) < 0)
			return -1;
		// #ifdef CONFIG_SAE
	}
	else if (wpa_key_mgmt_sae_ext_key(akmp))
	{ // This one should be chosen
		if (pmk_len == 32)
		{
			xil_printf("SAE: PTK derivation using PRF(SHA256)\n");
			if (sha256_prf(pmk, pmk_len, label, data, data_len,
						   tmp, ptk_len) < 0)
				return -1;
			// #ifdef CONFIG_SHA384
			// 		} else if (pmk_len == 48) {
			// 			wpa_printf(MSG_DEBUG,
			// 				   "SAE: PTK derivation using PRF(SHA384)");
			// 			if (sha384_prf(pmk, pmk_len, label, data, data_len,
			// 				       tmp, ptk_len) < 0)
			// 				return -1;
			// #endif /* CONFIG_SHA384 */
			// #ifdef CONFIG_SHA512
			// 		} else if (pmk_len == 64) {
			// 			wpa_printf(MSG_DEBUG,
			// 				   "SAE: PTK derivation using PRF(SHA512)");
			// 			if (sha512_prf(pmk, pmk_len, label, data, data_len,
			// 				       tmp, ptk_len) < 0)
			// 				return -1;
			// #endif /* CONFIG_SHA512 */
		}
		else
		{
			// wpa_printf(MSG_INFO, "SAE: Unknown PMK length %u",
			// 	   (unsigned int) pmk_len);
			return -1;
		}
		// #endif /* CONFIG_SAE */
	}
	else
	{
		// wpa_printf(MSG_DEBUG, "WPA: PTK derivation using PRF(SHA1)");
		// if (sha1_prf(pmk, pmk_len, label, data, data_len, tmp,
		// 	     ptk_len) < 0)
		return -1;
	}

	// wpa_printf(MSG_DEBUG, "WPA: PTK derivation - A1=" MACSTR " A2=" MACSTR,
	// 	   MAC2STR(addr1), MAC2STR(addr2));
	// wpa_hexdump(MSG_DEBUG, "WPA: Nonce1", nonce1, WPA_NONCE_LEN);
	// wpa_hexdump(MSG_DEBUG, "WPA: Nonce2", nonce2, WPA_NONCE_LEN);
	// if (z && z_len)
	// 	wpa_hexdump_key(MSG_DEBUG, "WPA: Z.x", z, z_len);
	// wpa_hexdump_key(MSG_DEBUG, "WPA: PMK", pmk, pmk_len);
	// wpa_hexdump_key(MSG_DEBUG, "WPA: PTK", tmp, ptk_len);

	os_memcpy(ptk->kck, tmp, ptk->kck_len);
	// wpa_hexdump_key(MSG_DEBUG, "WPA: KCK", ptk->kck, ptk->kck_len);

	os_memcpy(ptk->kek, tmp + ptk->kck_len, ptk->kek_len);
	// wpa_hexdump_key(MSG_DEBUG, "WPA: KEK", ptk->kek, ptk->kek_len);

	os_memcpy(ptk->tk, tmp + ptk->kck_len + ptk->kek_len, ptk->tk_len);
	// wpa_hexdump_key(MSG_DEBUG, "WPA: TK", ptk->tk, ptk->tk_len);

	if (kdk_len)
	{
		os_memcpy(ptk->kdk, tmp + ptk->kck_len + ptk->kek_len + ptk->tk_len, ptk->kdk_len);
		// wpa_hexdump_key(MSG_DEBUG, "WPA: KDK", ptk->kdk, ptk->kdk_len);
	}

	ptk->kek2_len = 0;
	ptk->kck2_len = 0;

	os_memset(tmp, 0, sizeof(tmp));
	os_memset(data, 0, data_len);
	return 0;
}
