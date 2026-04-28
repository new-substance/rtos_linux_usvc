
#include "wpa.h"
// #include "../wpa3/wolfssl/common.h"
#include "sme.h"
#include "anosrand.h"

// wpa_entry_t gl_wpa_entry[WPA_ENTRY_SIZE];

static int wpa_derive_ptk(struct wpa_sm *sm, const unsigned char *src_addr,
						  const struct wpa_eapol_key *key, struct wpa_ptk *ptk, uint8_t flag)
{
	int ret;
	const u8 *z = NULL;
	size_t z_len = 0, kdk_len;
	int akmp;

	// #ifdef CONFIG_IEEE80211R
	// 	if (wpa_key_mgmt_ft(sm->key_mgmt))
	// 		return wpa_derive_ptk_ft(sm, src_addr, key, ptk);
	// #endif /* CONFIG_IEEE80211R */

	// #ifdef CONFIG_DPP2
	// 	if (sm->key_mgmt == WPA_KEY_MGMT_DPP && sm->dpp_z) {
	// 		z = wpabuf_head(sm->dpp_z);
	// 		z_len = wpabuf_len(sm->dpp_z);
	// 	}
	// #endif /* CONFIG_DPP2 */

	akmp = sm->key_mgmt;
	// #ifdef CONFIG_OWE
	// 	if (sm->owe_ptk_workaround && akmp == WPA_KEY_MGMT_OWE &&
	// 	    sm->pmk_len > 32) {
	// 		wpa_printf(MSG_DEBUG,
	// 			   "OWE: Force SHA256 for PTK derivation");
	// 		akmp |= WPA_KEY_MGMT_PSK_SHA256;
	// 	}
	// #endif /* CONFIG_OWE */

	// if (sm->force_kdk_derivation ||
	//     (sm->secure_ltf &&
	//      ieee802_11_rsnx_capab(sm->ap_rsnxe, WLAN_RSNX_CAPAB_SECURE_LTF)))
	// 	kdk_len = WPA_KDK_MAX_LEN;
	// else
	kdk_len = 0;

	// kck kek tk all saved in parameter struct wpa_ptk *ptk
	if (flag == 0)
	{ // AP
		ret = wpa_pmk_to_ptk(sm->pmk, sm->pmk_len, "Pairwise key expansion",
							 sm->own_addr, src_addr, sm->anonce,
							 key->key_nonce, ptk, akmp,
							 sm->pairwise_cipher, z, z_len,
							 kdk_len);
	}
	else
	{ // STA
		ret = wpa_pmk_to_ptk(sm->pmk, sm->pmk_len, "Pairwise key expansion",
							 sm->own_addr, src_addr, sm->snonce,
							 key->key_nonce, ptk, akmp,
							 sm->pairwise_cipher, z, z_len,
							 kdk_len);
	}

	// ret = wpa_pmk_to_ptk(sm->pmk, sm->pmk_len, "Pairwise key expansion",
	// 		     sm->own_addr, src_addr, sm->snonce,
	// 		     key->key_nonce, ptk, akmp,
	// 		     sm->pairwise_cipher, z, z_len,
	// 		     kdk_len);
	if (ret)
	{
		printf("WPA: PTK derivation failed");
		return ret;
	}

	sm->ptk_set = 1;

	return ret;
}

/**
 * wpa_eapol_key_mic - Calculate EAPOL-Key MIC
 * @key: EAPOL-Key Key Confirmation Key (KCK)
 * @key_len: KCK length in octets
 * @akmp: WPA_KEY_MGMT_* used in key derivation
 * @ver: Key descriptor version (WPA_KEY_INFO_TYPE_*)
 * @buf: Pointer to the beginning of the EAPOL header (version field)
 * @len: Length of the EAPOL frame (from EAPOL header to the end of the frame)
 * @mic: Pointer to the buffer to which the EAPOL-Key MIC is written
 * Returns: 0 on success, -1 on failure
 *
 * Calculate EAPOL-Key MIC for an EAPOL-Key packet. The EAPOL-Key MIC field has
 * to be cleared (all zeroes) when calling this function.
 *
 * Note: 'IEEE Std 802.11i-2004 - 8.5.2 EAPOL-Key frames' has an error in the
 * description of the Key MIC calculation. It includes packet data from the
 * beginning of the EAPOL-Key header, not EAPOL header. This incorrect change
 * happened during final editing of the standard and the correct behavior is
 * defined in the last draft (IEEE 802.11i/D10).
 */
int wpa_eapol_key_mic(const u8 *key, size_t key_len, int akmp, int ver,
					  const u8 *buf, size_t len, u8 *mic)
{
	u8 hash[64];

	if (key_len == 0)
	{
		// wpa_printf(MSG_DEBUG,
		// 	   "WPA: KCK not set - cannot calculate MIC");
		return -1;
	}

	switch (ver)
	{

	case WPA_KEY_INFO_TYPE_AES_128_CMAC:
		xil_printf("WPA: EAPOL-Key MIC using AES-CMAC\n");
		return omac1_aes_128(key, buf, len, mic);
	case WPA_KEY_INFO_TYPE_AKM_DEFINED:
		switch (akmp)
		{
			// #ifdef CONFIG_SAE
		case WPA_KEY_MGMT_SAE:
		case WPA_KEY_MGMT_FT_SAE:
			xil_printf("WPA: EAPOL-Key MIC using AES-CMAC (AKM-defined - SAE)\n");
			return omac1_aes_128(key, buf, len, mic);
		case WPA_KEY_MGMT_SAE_EXT_KEY:
		case WPA_KEY_MGMT_FT_SAE_EXT_KEY:
			xil_printf("WPA: EAPOL-Key MIC using HMAC-SHA%u (AKM-defined - SAE-EXT-KEY)\n",
					   (unsigned int)key_len * 8 * 2);
			if (key_len == 128 / 8)
			{
				if (hmac_sha256(key, key_len, buf, len, hash))
					return -1;
			}
			else
			{
				xil_printf("SAE: Unsupported KCK length: %u\n",
						   (unsigned int)key_len);
				return -1;
			}
			os_memcpy(mic, hash, key_len);
			break;
			// #endif /* CONFIG_SAE */

		default:
			xil_printf("WPA: EAPOL-Key MIC algorithm not known (AKM-defined - akmp=0x%x)\n",
					   akmp);
			return -1;
		}
		break;
	default:
		xil_printf("WPA: EAPOL-Key MIC algorithm not known (ver=%d)\n",
				   ver);
		return -1;
	}

	return 0;
}

int wpa_supplicant_send_1_of_4(struct wpa_sm *sm, const unsigned char *dst,
							   const u8 *wpa_ie, size_t wpa_ie_len)
{
	size_t mic_len, hdrlen, rlen;
	struct wpa_eapol_key *reply;
	struct ieee802_1x_hdr *hdr_ptr;

	u8 *rbuf, *key_mic;

	u16 key_info = 0;

	//	if (wpa_ie == NULL) {
	//		return -1;
	//	}

	mic_len = wpa_mic_len(sm->key_mgmt, sm->pmk_len);
	hdrlen = sizeof(*hdr_ptr) + sizeof(*reply) + mic_len + 2;

	rbuf = malloc(hdrlen + wpa_ie_len);
	if (rbuf == NULL)
	{
		return -1;
	}

	hdr_ptr = (struct ieee802_1x_hdr *)(rbuf);
	hdr_ptr->version = 2;
	hdr_ptr->type = IEEE802_1X_TYPE_EAPOL_KEY;
	hdr_ptr->length = hdrlen - sizeof(*hdr_ptr);

	//    memcpy(rbuf, hdr_ptr, sizeof(*hdr_ptr));

	rlen = hdrlen + wpa_ie_len; // from version to the end of frame

	reply = (struct wpa_eapol_key *)(rbuf + sizeof((*hdr_ptr)));
	reply->type = (sm->proto == WPA_PROTO_RSN ||
				   sm->proto == WPA_PROTO_OSEN)
					  ? EAPOL_KEY_TYPE_RSN
					  : EAPOL_KEY_TYPE_WPA;
	// ver just have low 3 bits
	key_info |= WPA_KEY_INFO_TYPE_AES_128_CMAC; // MIC encrypt type
	key_info |= WPA_KEY_INFO_KEY_TYPE;			// key type: Pairwise Key

	WPA_PUT_BE16(reply->key_info, key_info);

	WPA_PUT_BE16(reply->key_length, 16);

	os_memcpy(reply->replay_counter, 0,
			  WPA_REPLAY_COUNTER_LEN);

	// key_mic = (u8 *) (reply + 1); // point to MIC(16 bytes)
	key_mic = (u8 *)(rbuf + sizeof(*hdr_ptr) + sizeof(*reply)); // point to MIC(16 bytes)
	WPA_PUT_BE16(key_mic + mic_len, wpa_ie_len);				/* Key Data Length */
	os_memcpy(key_mic + mic_len + 2, wpa_ie, wpa_ie_len);		/* Key Data */

	anos_rand_bytes(sm->anonce, WPA_NONCE_LEN);
	os_memcpy(reply->key_nonce, sm->anonce, WPA_NONCE_LEN);

	os_memset(reply->key_rsc, 0, WPA_KEY_RSC_LEN);
	os_memset(reply->key_iv, 0, 16);
	os_memset(reply->key_id, 0, 8);

	// send eap frame
//	ibss_eapol_send(rbuf, rlen, dst);
	xil_printf("tx EAP frame 1\n");
out:
	os_free(rbuf);
	return 0;
}

/**
 * wpa_supplicant_send_2_of_4 - Send message 2 of WPA/RSN 4-Way Handshake
 * @sm: Pointer to WPA state machine data from wpa_sm_init()
 * @dst: Destination address for the frame
 * @key: Pointer to the EAPOL-Key frame header
 * @ver: Version bits from EAPOL-Key Key Info
 * @nonce: Nonce value for the EAPOL-Key frame
 * @wpa_ie: WPA/RSN IE
 * @wpa_ie_len: Length of the WPA/RSN IE
 * @ptk: PTK to use for keyed hash and encryption
 * Returns: >= 0 on success, < 0 on failure
 */
// STA
int wpa_supplicant_send_2_of_4(struct wpa_sm *sm, const unsigned char *dst,
							   const struct wpa_eapol_key *key,
							   int ver, const u8 *nonce,
							   const u8 *wpa_ie, size_t wpa_ie_len,
							   struct wpa_ptk *ptk)
{
	size_t mic_len, hdrlen, rlen, mic_valid_len;
	struct wpa_eapol_key *reply;
	struct ieee802_1x_hdr *hdr_ptr;

	u8 *rbuf, *key_mic;
	u8 *rsn_ie_buf = NULL;
	u16 key_info = 0;

	// if (wpa_ie == NULL) {
	// 	// wpa_msg(sm->ctx->msg_ctx, MSG_WARNING, "WPA: No wpa_ie set - "
	// 	// 	"cannot generate msg 2/4");
	// 	return -1;
	// }

	// wpa_hexdump(MSG_DEBUG, "WPA: WPA IE for msg 2/4", wpa_ie, wpa_ie_len);

	mic_len = wpa_mic_len(sm->key_mgmt, sm->pmk_len);
	hdrlen = sizeof(*hdr_ptr) + sizeof(*reply) + mic_len + 2;
	mic_valid_len = sizeof(*hdr_ptr) + sizeof(*reply);

	rbuf = malloc(hdrlen + wpa_ie_len);
	if (rbuf == NULL)
	{
		os_free(rsn_ie_buf);
		return -1;
	}

	hdr_ptr = (struct ieee802_1x_hdr *)(rbuf);
	hdr_ptr->version = 2;
	hdr_ptr->type = IEEE802_1X_TYPE_EAPOL_KEY;
	hdr_ptr->length = hdrlen - sizeof(*hdr_ptr);

	// memcpy(rbuf, hdr_ptr, sizeof(*hdr_ptr));

	rlen = hdrlen + wpa_ie_len; // from version to the end of frame

	reply = (struct wpa_eapol_key *)(rbuf + sizeof((*hdr_ptr)));
	reply->type = (sm->proto == WPA_PROTO_RSN ||
				   sm->proto == WPA_PROTO_OSEN)
					  ? EAPOL_KEY_TYPE_RSN
					  : EAPOL_KEY_TYPE_WPA;
	// ver just have low 3 bits
	key_info = ver | WPA_KEY_INFO_KEY_TYPE; // key type: Pairwise Key
	if (mic_len)
		key_info |= WPA_KEY_INFO_MIC;
	else
		key_info |= WPA_KEY_INFO_ENCR_KEY_DATA;
	WPA_PUT_BE16(reply->key_info, key_info);
	if (sm->proto == WPA_PROTO_RSN || sm->proto == WPA_PROTO_OSEN)
		WPA_PUT_BE16(reply->key_length, 0);
	else
		os_memcpy(reply->key_length, key->key_length, 2);
	os_memcpy(reply->replay_counter, key->replay_counter,
			  WPA_REPLAY_COUNTER_LEN);
	// wpa_hexdump(MSG_DEBUG, "WPA: Replay Counter", reply->replay_counter,
	// 	    WPA_REPLAY_COUNTER_LEN);

	// key_mic = (u8 *) (reply + 1); // point to MIC(16 bytes)
	key_mic = (u8 *)(rbuf + sizeof(*hdr_ptr) + sizeof(*reply)); // point to MIC(16 bytes)
	WPA_PUT_BE16(key_mic + mic_len, wpa_ie_len);				/* Key Data Length */
	os_memcpy(key_mic + mic_len + 2, wpa_ie, wpa_ie_len);		/* Key Data */
	// os_free(rsn_ie_buf);

	os_memcpy(reply->key_nonce, nonce, WPA_NONCE_LEN);

	os_memset(reply->key_rsc, 0, WPA_KEY_RSC_LEN);
	os_memset(reply->key_iv, 0, 16);
	os_memset(reply->key_id, 0, 8);

	// memcpy(rbuf + sizeof(*hdr_ptr), reply, sizeof(*reply));

	// wpa_dbg(sm->ctx->msg_ctx, MSG_INFO, "WPA: Sending EAPOL-Key 2/4");
	// return wpa_eapol_key_send(sm, ptk, ver, dst, ETH_P_EAPOL, rbuf, rlen,
	// 			  key_mic);

	int ret = -1;

	if (mic_len)
	{
		if (key_mic && (!ptk || !ptk->kck_len))
			goto out;

		if (key_mic &&
			wpa_eapol_key_mic(ptk->kck, ptk->kck_len, sm->key_mgmt, ver,
							  rbuf, mic_valid_len, key_mic))
		{

			goto out;
		}
		ret = 0;
	}
	else
	{
		goto out;
	}

	memcpy(rbuf + sizeof(*hdr_ptr) + sizeof(*reply), key_mic, mic_len);

	////send eap frame
//	ibss_eapol_send(rbuf, rlen, dst);
	xil_printf("tx EAP frame 2\n");
out:
	os_free(rbuf);
	return ret;
}

// AP
int wpa_supplicant_send_3_of_4(struct wpa_sm *sm, const unsigned char *dst,
							   const struct wpa_eapol_key *key,
							   int ver, const u8 *nonce,
							   const u8 *wpa_ie, size_t wpa_ie_len,
							   struct wpa_ptk *ptk)
{
	size_t mic_len, hdrlen, rlen, mic_valid_len;
	struct wpa_eapol_key *reply;
	struct ieee802_1x_hdr *hdr_ptr;

	u8 *rbuf, *key_mic;
	u8 *rsn_ie_buf = NULL;
	u16 key_info = 0;

	// if (wpa_ie == NULL) {
	// 	return -1;
	// }

	// wpa_hexdump(MSG_DEBUG, "WPA: WPA IE for msg 2/4", wpa_ie, wpa_ie_len);

	mic_len = wpa_mic_len(sm->key_mgmt, sm->pmk_len);
	hdrlen = sizeof(*hdr_ptr) + sizeof(*reply) + mic_len + 2;
	mic_valid_len = sizeof(*hdr_ptr) + sizeof(*reply);

	rbuf = malloc(hdrlen + wpa_ie_len);
	if (rbuf == NULL)
	{
		os_free(rsn_ie_buf);
		return -1;
	}

	hdr_ptr = (struct ieee802_1x_hdr *)(rbuf);
	hdr_ptr->version = 2;
	hdr_ptr->type = IEEE802_1X_TYPE_EAPOL_KEY;
	hdr_ptr->length = hdrlen - sizeof(*hdr_ptr);

	// memcpy(rbuf, hdr_ptr, sizeof(*hdr_ptr));

	rlen = hdrlen + wpa_ie_len; // from version to the end of frame

	reply = (struct wpa_eapol_key *)(rbuf + sizeof((*hdr_ptr)));
	reply->type = (sm->proto == WPA_PROTO_RSN ||
				   sm->proto == WPA_PROTO_OSEN)
					  ? EAPOL_KEY_TYPE_RSN
					  : EAPOL_KEY_TYPE_WPA;
	// ver just have low 3 bits
	key_info = ver | WPA_KEY_INFO_KEY_TYPE; // key type: Pairwise Key
	key_info |= WPA_KEY_INFO_INSTALL;
	key_info |= WPA_KEY_INFO_ACK;
	key_info |= WPA_KEY_INFO_MIC;
	// key_info |= WPA_KEY_INFO_SECURE;
	key_info |= WPA_KEY_INFO_ENCR_KEY_DATA;
	WPA_PUT_BE16(reply->key_info, key_info);
	if (sm->proto == WPA_PROTO_RSN || sm->proto == WPA_PROTO_OSEN)
		WPA_PUT_BE16(reply->key_length, 16);
	else
		os_memcpy(reply->key_length, key->key_length, 2);
	os_memcpy(reply->replay_counter, key->replay_counter,
			  WPA_REPLAY_COUNTER_LEN);
	// wpa_hexdump(MSG_DEBUG, "WPA: Replay Counter", reply->replay_counter,
	// 	    WPA_REPLAY_COUNTER_LEN);

	// key_mic = (u8 *) (reply + 1); // point to MIC(16 bytes)
	key_mic = (u8 *)(rbuf + sizeof(*hdr_ptr) + sizeof(*reply)); // point to MIC(16 bytes)
	WPA_PUT_BE16(key_mic + mic_len, wpa_ie_len);				/* Key Data Length */
	os_memcpy(key_mic + mic_len + 2, wpa_ie, wpa_ie_len);		/* Key Data */
	os_free(rsn_ie_buf);

	os_memcpy(reply->key_nonce, nonce, WPA_NONCE_LEN);

	os_memset(reply->key_rsc, 0, WPA_KEY_RSC_LEN);
	os_memset(reply->key_iv, 0, 16);
	os_memset(reply->key_id, 0, 8);

	// memcpy(rbuf + sizeof(*hdr_ptr), reply, sizeof(*reply));

	int ret = -1;

	if (mic_len)
	{
		if (key_mic && (!ptk || !ptk->kck_len))
			goto out;

		if (key_mic &&
			wpa_eapol_key_mic(ptk->kck, ptk->kck_len, sm->key_mgmt, ver,
							  rbuf, mic_valid_len, key_mic))
		{

			goto out;
		}
		ret = 0;
	}
	else
	{
		goto out;
	}

	memcpy(rbuf + sizeof(*hdr_ptr) + sizeof(*reply), key_mic, mic_len);

	////send eap frame
//	ibss_eapol_send(rbuf, rlen, dst);
	xil_printf("tx EAP frame 3\n");
out:
	os_free(rbuf);
	return ret;
}

// STA
int wpa_supplicant_send_4_of_4(struct wpa_sm *sm, const unsigned char *dst,
							   const struct wpa_eapol_key *key,
							   int ver, const u8 *nonce,
							   const u8 *wpa_ie, size_t wpa_ie_len,
							   struct wpa_ptk *ptk)
{
	size_t mic_len, hdrlen, rlen, mic_valid_len;
	struct wpa_eapol_key *reply;
	struct ieee802_1x_hdr *hdr_ptr;

	u8 *rbuf, *key_mic;
	u8 *rsn_ie_buf = NULL;
	u16 key_info = 0;

	// if (wpa_ie == NULL) {
	// 	// wpa_msg(sm->ctx->msg_ctx, MSG_WARNING, "WPA: No wpa_ie set - "
	// 	// 	"cannot generate msg 2/4");
	// 	return -1;
	// }

	// wpa_hexdump(MSG_DEBUG, "WPA: WPA IE for msg 2/4", wpa_ie, wpa_ie_len);

	mic_len = wpa_mic_len(sm->key_mgmt, sm->pmk_len);
	hdrlen = sizeof(*hdr_ptr) + sizeof(*reply) + mic_len + 2;
	mic_valid_len = sizeof(*hdr_ptr) + sizeof(*reply);

	rbuf = malloc(hdrlen + wpa_ie_len);
	if (rbuf == NULL)
	{
		os_free(rsn_ie_buf);
		return -1;
	}

	hdr_ptr = (struct ieee802_1x_hdr *)(rbuf);
	hdr_ptr->version = 2;
	hdr_ptr->type = IEEE802_1X_TYPE_EAPOL_KEY;
	hdr_ptr->length = hdrlen - sizeof(*hdr_ptr);

	// memcpy(rbuf, hdr_ptr, sizeof(*hdr_ptr));

	rlen = hdrlen + wpa_ie_len; // from version to the end of frame

	reply = (struct wpa_eapol_key *)(rbuf + sizeof((*hdr_ptr)));
	reply->type = (sm->proto == WPA_PROTO_RSN ||
				   sm->proto == WPA_PROTO_OSEN)
					  ? EAPOL_KEY_TYPE_RSN
					  : EAPOL_KEY_TYPE_WPA;
	// ver just have low 3 bits
	key_info = ver | WPA_KEY_INFO_KEY_TYPE; // key type: Pairwise Key
	key_info |= WPA_KEY_INFO_LAST_MESSAGE;
	if (mic_len)
		key_info |= WPA_KEY_INFO_MIC;
	else
		key_info |= WPA_KEY_INFO_ENCR_KEY_DATA;
	WPA_PUT_BE16(reply->key_info, key_info);
	if (sm->proto == WPA_PROTO_RSN || sm->proto == WPA_PROTO_OSEN)
		WPA_PUT_BE16(reply->key_length, 0);
	else
		os_memcpy(reply->key_length, key->key_length, 2);
	os_memcpy(reply->replay_counter, key->replay_counter,
			  WPA_REPLAY_COUNTER_LEN);
	// wpa_hexdump(MSG_DEBUG, "WPA: Replay Counter", reply->replay_counter,
	// 	    WPA_REPLAY_COUNTER_LEN);

	// key_mic = (u8 *) (reply + 1); // point to MIC(16 bytes)
	key_mic = (u8 *)(rbuf + sizeof(*hdr_ptr) + sizeof(*reply)); // point to MIC(16 bytes)
	WPA_PUT_BE16(key_mic + mic_len, wpa_ie_len);				/* Key Data Length */
	os_memcpy(key_mic + mic_len + 2, wpa_ie, wpa_ie_len);		/* Key Data */
	os_free(rsn_ie_buf);

	os_memcpy(reply->key_nonce, nonce, WPA_NONCE_LEN);

	os_memset(reply->key_rsc, 0, WPA_KEY_RSC_LEN);
	os_memset(reply->key_iv, 0, 16);
	os_memset(reply->key_id, 0, 8);

	int ret = -1;

	if (mic_len)
	{
		if (key_mic && (!ptk || !ptk->kck_len))
			goto out;

		if (key_mic &&
			wpa_eapol_key_mic(ptk->kck, ptk->kck_len, sm->key_mgmt, ver,
							  rbuf, mic_valid_len, key_mic))
		{

			goto out;
		}
		ret = 0;
	}
	else
	{
		goto out;
	}

	memcpy(rbuf + sizeof(*hdr_ptr) + sizeof(*reply), key_mic, mic_len);

	////send eap frame
//	ibss_eapol_send(rbuf, rlen, dst);
	xil_printf("tx EAP frame 4\n");
out:
	os_free(rbuf);
	return ret;
}

static int wpa_supplicant_verify_eapol_key_mic(struct wpa_sm *sm,
											   struct wpa_eapol_key *key,
											   u16 ver,
											   const u8 *buf, size_t len)
{
	u8 mic[WPA_EAPOL_KEY_MIC_MAX_LEN];
	int ok = 0;
	size_t mic_len = wpa_mic_len(sm->key_mgmt, sm->pmk_len);
	size_t mic_valid_len = sizeof(struct wpa_eapol_key) + sizeof(struct ieee802_1x_hdr);

	os_memcpy(mic, key + 1, mic_len);
	// if (sm->tptk_set) {//1  AP receive 2/4,or STA receive 3/4
	os_memset(key + 1, 0, mic_len);
	if (wpa_eapol_key_mic(sm->ptk.kck, sm->ptk.kck_len,
						  sm->key_mgmt,
						  ver, buf, mic_valid_len, (u8 *)(key + 1)) < 0 ||
		os_memcmp_const(mic, key + 1, mic_len) != 0)
	{
		xil_printf("verify eapol key failed\n");
		sm->renew_snonce = 1;
		return -1;
	}
	else
	{
		ok = 1;
	}

	if (!ok)
	{
		// wpa_msg(sm->ctx->msg_ctx, MSG_WARNING,
		// 	"WPA: Could not verify EAPOL-Key MIC - "
		// 	"dropping packet");
		return -1;
	}

	os_memcpy(sm->rx_replay_counter, key->replay_counter,
			  WPA_REPLAY_COUNTER_LEN);
	sm->rx_replay_counter_set = 1;
	return 0;
}

// STA
static void wpa_supplicant_process_1_of_4(struct wpa_sm *sm,
										  wpa_supplicant_t *wpa_s,
										  const unsigned char *src_addr,
										  const struct wpa_eapol_key *key,
										  u16 ver, const u8 *key_data,
										  size_t key_data_len,
										  enum frame_encryption encrypted)
{
	struct wpa_ptk *ptk;
	int res;
	u8 *kde, *kde_buf = NULL;
	size_t kde_len;
	size_t mlo_kde_len = 0;
	// wpa_supplicant_t *wpa_s;

	xil_printf("Rx EAP 1\n");

	memcpy(sm->pmk, wpa_s->sme.sae.pmk, SAE_PMK_LEN);

	// wpa_sm_set_state(sm, WPA_4WAY_HANDSHAKE);

	if (sm->renew_snonce)
	{
		anos_rand_bytes(sm->snonce, WPA_NONCE_LEN);
		sm->renew_snonce = 0;
	}

	/* Calculate PTK which will be stored as a temporary PTK until it has
	 * been verified when processing message 3/4. */
	ptk = &sm->ptk;

	// kck kek tk all saved in parameter struct wpa_ptk *ptk(&sm->tptk)
	if (wpa_derive_ptk(sm, src_addr, key, ptk, 1) < 0)
		goto failed;
	//	if (sm->pairwise_cipher == WPA_CIPHER_TKIP)
	// wpas_swap_tkip_mic_keys(ptk);
	// sm->tptk_set = 1;

	/* Add MLO Link KDE and MAC KDE in M2 for ML connection */
	// if (sm->mlo.valid_links)
	// 	mlo_kde_len = wpa_mlo_link_kde_len(sm) +
	// 		RSN_SELECTOR_LEN + ETH_ALEN + 2;

	kde = NULL;
	kde_len = 0;
	// kde_buf = os_malloc(kde_len);
	// 2 + RSN_SELECTOR_LEN + 3 +
	// sm->assoc_rsnxe_len +
	// 2 + RSN_SELECTOR_LEN + 1 +
	// 2 + RSN_SELECTOR_LEN + 2 + mlo_kde_len);

	// if (!kde_buf)
	// 	goto failed;
	// os_memcpy(kde_buf, kde, kde_len);
	// kde = kde_buf;

	// if (sm->assoc_rsnxe && sm->assoc_rsnxe_len) {
	// 	os_memcpy(kde + kde_len, sm->assoc_rsnxe, sm->assoc_rsnxe_len);
	// 	kde_len += sm->assoc_rsnxe_len;
	// }

	// if (sm->mlo.valid_links) {
	// 	// u8 *pos;

	// 	// /* Add MAC KDE */
	// 	// printf("MLO: Add MAC KDE into EAPOL-Key 2/4");
	// 	// pos = kde + kde_len;
	// 	// pos = rsn_add_kde(pos, RSN_KEY_DATA_MAC_ADDR, sm->own_addr,
	// 	// 		  ETH_ALEN);

	// 	// /* Add MLO Link KDE */
	// 	// printf("Add MLO Link KDE(s) into EAPOL-Key 2/4");
	// 	// pos = wpa_mlo_link_kde(sm, pos);
	// 	// kde_len = pos - kde;
	// }

	// if (wpa_supplicant_send_2_of_4(sm, wpa_sm_get_auth_addr(sm), key, ver,
	// 			       sm->snonce, kde, kde_len, ptk) < 0)
	if (wpa_supplicant_send_2_of_4(sm, src_addr, key, ver,
								   sm->snonce, kde, kde_len, ptk) < 0)
		goto failed;

	os_free(kde_buf);
	os_memcpy(sm->anonce, key->key_nonce, WPA_NONCE_LEN);
	return;

failed:
	os_free(kde_buf);
	// wpa_sm_deauthenticate(sm, WLAN_REASON_UNSPECIFIED);
}

// AP
static void wpa_supplicant_process_2_of_4(struct wpa_sm *sm,
										  wpa_supplicant_t *wpa_s,
										  const unsigned char *src_addr,
										  const struct wpa_eapol_key *key,
										  u16 ver, const u8 *key_data,
										  size_t key_data_len,
										  enum frame_encryption encrypted,
										  uint8_t *tmp,
										  size_t data_len)
{
	struct wpa_ptk *ptk;
	int res;
	u8 *kde, *kde_buf = NULL;
	size_t kde_len;
	size_t mlo_kde_len = 0;

	xil_printf("Rx EAP 2\n");

	memcpy(sm->pmk, wpa_s->sme.sae.pmk, SAE_PMK_LEN);

	// wpa_sm_set_state(sm, WPA_4WAY_HANDSHAKE);

	/* Calculate PTK which will be stored as a temporary PTK until it has
	 * been verified when processing message 3/4. */
	ptk = &sm->ptk;

	// kck kek tk all save in parameter struct wpa_ptk *ptk(&sm->ptk)
	if (wpa_derive_ptk(sm, src_addr, key, ptk, 0) < 0)
		goto failed;

	if (wpa_supplicant_verify_eapol_key_mic(sm, key, ver, tmp, data_len))
	{
		xil_printf("Rx EAP 2: MIC verify failed\n");
		goto failed;
	}

	/* Add MLO Link KDE and MAC KDE in M2 for ML connection */
	// if (sm->mlo.valid_links)
	// 	mlo_kde_len = wpa_mlo_link_kde_len(sm) +
	// 		RSN_SELECTOR_LEN + ETH_ALEN + 2;

	kde = NULL;
	kde_len = 0;
	// kde_buf = os_malloc(kde_len);
	// 2 + RSN_SELECTOR_LEN + 3 +
	// sm->assoc_rsnxe_len +
	// 2 + RSN_SELECTOR_LEN + 1 +
	// 2 + RSN_SELECTOR_LEN + 2 + mlo_kde_len);

	// if (!kde_buf)
	// 	goto failed;
	// os_memcpy(kde_buf, kde, kde_len);
	// kde = kde_buf;

	if (wpa_supplicant_send_3_of_4(sm, src_addr, key, ver,
								   sm->anonce, kde, kde_len, ptk) < 0)
		goto failed;

	os_free(kde_buf);
	os_memcpy(sm->anonce, key->key_nonce, WPA_NONCE_LEN);
	return;

failed:
	os_free(kde_buf);
	// wpa_sm_deauthenticate(sm, WLAN_REASON_UNSPECIFIED);
}

// STA
static void wpa_supplicant_process_3_of_4(struct wpa_sm *sm,
										  const unsigned char *src_addr,
										  const struct wpa_eapol_key *key,
										  u16 ver, const u8 *key_data,
										  size_t key_data_len,
										  int16_t i)
{
	u16 key_info, keylen;
	// int i;
	u8 *kde, *kde_buf = NULL;
	size_t kde_len;

	xil_printf("Rx EAP 3\n");

	key_info = WPA_GET_BE16(key->key_info);

	if (os_memcmp(sm->anonce, key->key_nonce, WPA_NONCE_LEN) != 0)
	{
		// wpa_msg(sm->ctx->msg_ctx, MSG_WARNING,
		// 	"WPA: ANonce from message 1 of 4-Way Handshake "
		// 	"differs from 3 of 4-Way Handshake - drop packet (src="
		// 	MACSTR ")", MAC2STR(sm->bssid));
		goto failed;
	}

	keylen = WPA_GET_BE16(key->key_length);
	if (keylen != wpa_cipher_key_len(sm->pairwise_cipher))
	{
		// wpa_msg(sm->ctx->msg_ctx, MSG_WARNING,
		// 	"WPA: Invalid %s key length %d (src=" MACSTR
		// 	")", wpa_cipher_txt(sm->pairwise_cipher), keylen,
		// 	MAC2STR(sm->bssid));
		goto failed;
	}

	// if (sm->use_ext_key_id &&
	//     wpa_supplicant_install_ptk(sm, key, KEY_FLAG_RX))
	// 	goto failed;

	kde = NULL;
	kde_len = 0;
	// kde_buf = os_malloc(kde_len);
	// 2 + RSN_SELECTOR_LEN + 3 +
	// sm->assoc_rsnxe_len +
	// 2 + RSN_SELECTOR_LEN + 1 +
	// 2 + RSN_SELECTOR_LEN + 2 + mlo_kde_len);

	// if (!kde_buf)
	// 	goto failed;
	// os_memcpy(kde_buf, kde, kde_len);
	// kde = kde_buf;

	if (wpa_supplicant_send_4_of_4(sm, src_addr, key, ver,
								   sm->snonce, kde, kde_len, &sm->ptk) < 0)
		goto failed;

	xil_printf("4ways success\n");

	gl_wpa_entry[i].state = WPA_STATE_STABLE;
	gl_wpa_entry[i].is_in_ibss = 1;

	//	ieee80211_aes_test();
	/* SNonce was successfully used in msg 3/4, so mark it to be renewed
	 * for the next 4-Way Handshake. If msg 3 is received again, the old
	 * SNonce will still be used to avoid changing PTK. */
	sm->renew_snonce = 1;

	if (sm->group_cipher == WPA_CIPHER_GTK_NOT_USED)
		//		wpa_supplicant_key_neg_complete(sm, sm->bssid,
		//						key_info & WPA_KEY_INFO_SECURE);

		sm->msg_3_of_4_ok = 1;
	return;

failed:
	// wpa_sm_deauthenticate(sm, WLAN_REASON_UNSPECIFIED);
	return;
}

// AP
static void wpa_supplicant_process_4_of_4(struct wpa_sm *sm,
										  const unsigned char *src_addr,
										  const struct wpa_eapol_key *key,
										  u16 ver, const u8 *key_data,
										  size_t key_data_len,
										  int16_t i)
{
	u16 key_info, keylen;
	// int i;

	// wpa_sm_set_state(sm, WPA_4WAY_HANDSHAKE);
	xil_printf("Rx EAP 4\n");

	key_info = WPA_GET_BE16(key->key_info);

	if (os_memcmp(sm->anonce, key->key_nonce, WPA_NONCE_LEN) != 0)
	{
		// wpa_msg(sm->ctx->msg_ctx, MSG_WARNING,
		// 	"WPA: ANonce from message 1 of 4-Way Handshake "
		// 	"differs from 3 of 4-Way Handshake - drop packet (src="
		// 	MACSTR ")", MAC2STR(sm->bssid));
		goto failed;
	}

	keylen = WPA_GET_BE16(key->key_length);
	// if (keylen != wpa_cipher_key_len(sm->pairwise_cipher)) {
	// 	// wpa_msg(sm->ctx->msg_ctx, MSG_WARNING,
	// 	// 	"WPA: Invalid %s key length %d (src=" MACSTR
	// 	// 	")", wpa_cipher_txt(sm->pairwise_cipher), keylen,
	// 	// 	MAC2STR(sm->bssid));
	// 	goto failed;
	// }

	xil_printf("4ways success\n");

	gl_wpa_entry[i].state = WPA_STATE_STABLE;
	gl_wpa_entry[i].is_in_ibss = 1;
	/* SNonce was successfully used in msg 3/4, so mark it to be renewed
	 * for the next 4-Way Handshake. If msg 3 is received again, the old
	 * SNonce will still be used to avoid changing PTK. */
	sm->renew_snonce = 1;

//	ieee80211_aes_test();

	if (sm->group_cipher == WPA_CIPHER_GTK_NOT_USED)
		sm->msg_3_of_4_ok = 1;
	return;

failed:
	// wpa_sm_deauthenticate(sm, WLAN_REASON_UNSPECIFIED);
	return;
}

void *os_memdup(const void *src, size_t len)
{
	void *r = malloc(len);

	if (r && src)
		memcpy(r, src, len);
	return r;
}

/**
 * wpa_sm_rx_eapol - Process received WPA EAPOL frames
 * @sm: Pointer to WPA state machine data from wpa_sm_init()
 * @src_addr: Source MAC address of the EAPOL packet
 * @buf: Pointer to the beginning of the EAPOL data (EAPOL header)
 * @len: Length of the EAPOL frame
 * @encrypted: Whether the frame was encrypted
 * Returns: 1 = WPA EAPOL-Key processed, 0 = not a WPA EAPOL-Key, -1 failure
 *
 * This function is called for each received EAPOL frame. Other than EAPOL-Key
 * frames can be skipped if filtering is done elsewhere. wpa_sm_rx_eapol() is
 * only processing WPA and WPA2 EAPOL-Key frames.
 *
 * The received EAPOL-Key packets are validated and valid packets are replied
 * to. In addition, key material (PTK, GTK) is configured at the end of a
 * successful key handshake.
 */
int wpa_sm_rx_eapol(const uint8_t *src_addr,
					const uint8_t *buf, size_t len, enum frame_encryption encrypted)
{
	struct wpa_sm *sm;
	wpa_supplicant_t *wpa_s;

	size_t plen, data_len, key_data_len;
	const struct ieee802_1x_hdr *hdr;
	struct wpa_eapol_key *key;
	uint16_t key_info, ver;
	uint8_t *tmp = NULL;
	int ret = -1;
	uint8_t *mic, *key_data;
	size_t mic_len, keyhdrlen, pmk_len;
	int16_t i = 0;

	i = wpa_entry_search_addr(src_addr);
	if (i == ANOS_ERROR)
	{
		return 0;
	}

	sm = &(gl_wpa_entry[i].wpa_sm);
	wpa_s = &(gl_wpa_entry[i].wpa_s);

	// pmk_len = sm->pmk_len;
	// if (!pmk_len && sm->cur_pmksa)
	// 	pmk_len = sm->cur_pmksa->pmk_len;
	pmk_len = SAE_PMK_LEN;
	// mic_len = wpa_mic_len(sm->key_mgmt, pmk_len);// 16
	mic_len = 16;
	keyhdrlen = sizeof(*key) + mic_len + 2; // 2是存放key_data_len

	if (len < sizeof(*hdr) + keyhdrlen)
	{
		return 0;
	}

	hdr = (const struct ieee802_1x_hdr *)buf;
	//	plen = nos_ntohs(hdr->length);
	plen = hdr->length;
	data_len = plen + sizeof(*hdr);

	if (hdr->version < EAPOL_VERSION)
	{
		/* TODO: backwards compatibility */
	}
	if (hdr->type != IEEE802_1X_TYPE_EAPOL_KEY)
	{
		ret = 0;
		goto out;
	}
	// wpa_hexdump(MSG_MSGDUMP, "WPA: RX EAPOL-Key", buf, len);
	//	if (plen > len - sizeof(*hdr) || plen < keyhdrlen) {
	//
	//		ret = 0;
	//		goto out;
	//	}
	//	if (data_len < len) {
	//
	//	}

	/*
	 * Make a copy of the frame since we need to modify the buffer during
	 * MAC validation and Key Data decryption.
	 */
	tmp = os_memdup(buf, data_len);
	if (tmp == NULL)
		goto out;
	key = (struct wpa_eapol_key *)(tmp + sizeof(struct ieee802_1x_hdr));
	mic = (uint8_t *)(key + 1);
	key_data = mic + mic_len + 2;

	if (key->type != EAPOL_KEY_TYPE_WPA && key->type != EAPOL_KEY_TYPE_RSN)
	{

		ret = 0;
		goto out;
	}

	// key_data_len = WPA_GET_BE16(mic + mic_len);

	// if (key_data_len > plen - keyhdrlen) {

	// 	goto out;
	// }

	key_info = WPA_GET_BE16(key->key_info);

	if (key->type != EAPOL_KEY_TYPE_RSN)
	{

		goto out;
	}

	ver = key_info & WPA_KEY_INFO_TYPE_MASK;
	if (ver != WPA_KEY_INFO_TYPE_HMAC_MD5_RC4 &&
		ver != WPA_KEY_INFO_TYPE_AES_128_CMAC &&
		ver != WPA_KEY_INFO_TYPE_HMAC_SHA1_AES &&
		!wpa_use_akm_defined(sm->key_mgmt))
	{

		goto out;
	}

	if (ver == WPA_KEY_INFO_TYPE_HMAC_MD5_RC4 &&
		sm->pairwise_cipher != WPA_CIPHER_TKIP)
	{

		goto out;
	}

	// only receive 3/4 and 4/4, verify mic, already have kck
	// When receive 2/4, kck is not calculated, so need verify in wpa_supplicant_process_2_of_4()
	if (((key_info & WPA_KEY_INFO_ENCR_KEY_DATA) || (key_info & WPA_KEY_INFO_LAST_MESSAGE)) && ((key_info & WPA_KEY_INFO_MIC) && sm->ptk_set) &&
		wpa_supplicant_verify_eapol_key_mic(sm, key, ver, tmp, data_len))
		goto out;

	// only receive 3/4
	if ((sm->proto == WPA_PROTO_RSN || sm->proto == WPA_PROTO_OSEN) &&
		(key_info & WPA_KEY_INFO_ENCR_KEY_DATA) && mic_len)
	{
		/*
		 * Only decrypt the Key Data field if the frame's authenticity
		 * was verified. When using AES-SIV (FILS), the MIC flag is not
		 * set, so this check should only be performed if mic_len != 0
		 * which is the case in this code branch.
		 */
		if (!(key_info & WPA_KEY_INFO_MIC))
		{
			// wpa_msg(sm->ctx->msg_ctx, MSG_WARNING,
			// 	"WPA: Ignore EAPOL-Key with encrypted but unauthenticated data");
			goto out;
		}
		// just 3/4 gtk
		//		if (wpa_supplicant_decrypt_key_data(sm, key, mic_len,
		//						    ver, key_data,
		//						    &key_data_len))
		//			goto out;
	}

	if (key_info & WPA_KEY_INFO_KEY_TYPE)
	{
		if (key_info & WPA_KEY_INFO_KEY_INDEX_MASK)
		{
			// wpa_msg(sm->ctx->msg_ctx, MSG_WARNING,
			// 	"RSN: Ignored EAPOL-Key (Pairwise) with non-zero key index");
			goto out;
		}
		if ((key_info & WPA_KEY_INFO_MIC) &&
			(key_info & WPA_KEY_INFO_ENCR_KEY_DATA))
		{
			/* 3/4 4-Way Handshake */
			wpa_supplicant_process_3_of_4(sm, src_addr, key, ver, key_data,
										  key_data_len, i);
		}
		else if ((key_info & (WPA_KEY_INFO_MIC)) && (key_info & (WPA_KEY_INFO_LAST_MESSAGE)))
		{
			/* 4/4 4-Way Handshake */
			wpa_supplicant_process_4_of_4(sm, src_addr, key, ver, key_data,
										  key_data_len, i);
		}
		else if ((key_info & (WPA_KEY_INFO_MIC)) && key->key_nonce)
		{
			/* 2/4 4-Way Handshake */
			wpa_supplicant_process_2_of_4(sm, wpa_s, src_addr, key, ver, key_data,
										  key_data_len, encrypted, tmp, data_len);
			sleep(1);
		}
		else
		{
			/* 1/4 4-Way Handshake */
			wpa_supplicant_process_1_of_4(sm, wpa_s, src_addr, key,
										  ver, key_data,
										  key_data_len,
										  encrypted);
		}
	}
	else
	{
		//		if ((mic_len && (key_info & WPA_KEY_INFO_MIC)) ||
		//		    (!mic_len && (key_info & WPA_KEY_INFO_ENCR_KEY_DATA))) {
		//			/* 1/2 Group Key Handshake */
		//			if (sm->mlo.valid_links)
		//				wpa_supplicant_process_mlo_1_of_2(sm, src_addr,
		//								  key, key_data,
		//								  key_data_len,
		//								  ver);
		//			else
		//				wpa_supplicant_process_1_of_2(sm, src_addr, key,
		//							      key_data,
		//							      key_data_len,
		//							      ver);
		//		} else {
		//			wpa_msg(sm->ctx->msg_ctx, MSG_WARNING,
		//				"RSN: EAPOL-Key (Group) without Mic/Encr bit - dropped");
		//		}
	}

	ret = 1;

out:
	bin_clear_free(tmp, data_len);
	return ret;
}

void wpa_entry_init()
{
	int i;
	struct wpa_sm *sm;
	wpa_supplicant_t *wpa_s;
	uint8_t aad[] = "AdditionalData";
	uint8_t iv[16] = {
		0, 1, 2, 3, 4, 5, 6, 7,
		8, 9, 10, 11, 12, 13, 14, 15};
	//   uint16_t aad_len = sizeof(aad) - 1;

	for (i = 0; i < WPA_ENTRY_SIZE; ++i)
	{
//		nos_mac_set_zero_addr(gl_wpa_entry[i].peer_mac_addr);

		wpa_s = &(gl_wpa_entry[i].wpa_s);
		sm = &(gl_wpa_entry[i].wpa_sm);
//		ieee80211_wpa_supplicant_init(wpa_s);
//		ieee80211_wpa_sm_init(sm);
		gl_wpa_entry[i].is_in_ibss = 0;
		gl_wpa_entry[i].aad_len = sizeof(aad) - 1; // 14

		memset(gl_wpa_entry[i].aad, aad, 14);
		memset(gl_wpa_entry[i].iv, iv, 16);

		gl_wpa_entry[i].time = 0;
		gl_wpa_entry[i].state = WPA_STATE_EMPTY;
	}
}

int16_t wpa_entry_search_addr(const uint8_t *src_addr)
{
	int16_t i;

	for (i = 0; i < WPA_ENTRY_SIZE; ++i)
	{
//		if (nos_mac_addr_is_equal(gl_wpa_entry[i].peer_mac_addr, src_addr))
//		{
//			return i;
//		}
	}
	return ANOS_ERROR;
}

void wpa_free_entry(int16_t i)
{
	struct wpa_sm *sm;
	wpa_supplicant_t *wpa_s;
//	nos_mac_set_zero_addr(gl_wpa_entry[i].peer_mac_addr);

	wpa_s = &(gl_wpa_entry[i].wpa_s);
	sm = &(gl_wpa_entry[i].wpa_sm);
//	ieee80211_wpa_supplicant_init(wpa_s);
//	ieee80211_wpa_sm_init(sm);
	gl_wpa_entry[i].is_in_ibss = 0;
	gl_wpa_entry[i].time = 0;
	gl_wpa_entry[i].state = WPA_STATE_EMPTY;
}

int16_t wpa_entry_creat()
{
	int16_t i = 0;
	int16_t a = 0;
	int16_t time = 0;

	for (i = 0; i < WPA_ENTRY_SIZE; ++i)
	{
//		if (nos_mac_addr_is_zero(gl_wpa_entry[i].peer_mac_addr))
//		{
//			return i;
//		}
	}

	for (i = 0; i < WPA_ENTRY_SIZE; ++i)
	{
		if (gl_wpa_entry[i].time >= time)
		{
			a = i;
			time = gl_wpa_entry[i].time;
		}
	}
	wpa_free_entry(a);

	return a;
}

// void wpa_timer(nos_netdev_t* netdev_ptr)
void wpa_timer()
{
	uint16_t i = 0;

	for (i = 0; i < WPA_ENTRY_SIZE; ++i)
	{
		if (gl_wpa_entry[i].state != WPA_STATE_EMPTY)
		{
			gl_wpa_entry[i].time++;

			if (gl_wpa_entry[i].time >= WPA_MAX_TIME ||
				((gl_wpa_entry[i].state == WPA_STATE_PENDING) &&
				 (gl_wpa_entry[i].time >= WPA_MAXPENDING_TIME)))
			{
				wpa_free_entry(i);
			}
		}
	}
	return;
}
