/*
 * wpa_supplicant - SME
 * Copyright (c) 2009-2014, Jouni Malinen <j@w1.fi>
 *
 * This software may be distributed under the terms of the BSD license.
 * See README for more details.
 */

//#include "includes.h"
//
//#include "common.h"
//#include "utils/eloop.h"
//#include "utils/ext_password.h"
//#include "common/ieee802_11_defs.h"
//#include "common/ieee802_11_common.h"
//#include "common/ocv.h"
//#include "eapol_supp/eapol_supp_sm.h"
//#include "common/wpa_common.h"
//#include "common/sae.h"
//#include "common/dpp.h"
//#include "rsn_supp/wpa.h"
//#include "rsn_supp/pmksa_cache.h"
//#include "config.h"
//#include "wpa_supplicant_i.h"
//#include "driver_i.h"
//#include "wpas_glue.h"
//#include "wps_supplicant.h"
//#include "p2p_supplicant.h"
//#include "notify.h"
//#include "bss.h"
//#include "scan.h"
//#include "sme.h"
//#include "hs20_supplicant.h"

#include "sae.h"
#include "sme.h"
#include "wpa.h"
#include "cryptodef.h"
//#include "../ibss.h"
#include "../wpa3/wolfssl/os.h"
#include "../wpa3/wolfssl/common.h"
#include "anosrand.h"

#define SME_AUTH_TIMEOUT 5
#define SME_ASSOC_TIMEOUT 5

/////鐪嬩唬鐮佸畾涔�
#define CONFIG_SAE


static int index_within_array(const int *array, int idx)
{
	int i;
	for (i = 0; i < idx; i++) {
		if (array[i] <= 0)
			return 0;
	}
	return 1;
}



static int sme_set_sae_group(struct wpa_supplicant *wpa_s)
{
	int *groups = wpa_s->sme.sae_groups;
	int default_groups[] = { 19, 20, 21, 0 };

	if (!groups || groups[0] <= 0)
		groups = default_groups;

	// /* Configuration may have changed, so validate current index */
	// if (!index_within_array(groups, wpa_s->sme.sae_group_index))
	// 	return -1;

	for (;;) {
		int group = groups[wpa_s->sme.sae_group_index];
		if (group <= 0)
			break;
		if (sae_set_group(&wpa_s->sme.sae, group) == 0) {
			printf("SME: Selected SAE group %d\n",wpa_s->sme.sae.group);
			// wpa_s->sme.sae.akmp = external ?
			// 	wpa_s->sme.ext_auth_key_mgmt : wpa_s->key_mgmt;
			wpa_s->sme.sae.akmp = wpa_s->key_mgmt;
			return 0;
		}
		wpa_s->sme.sae_group_index++;
	}

	return -1;
}




// static void sme_send_authentication(wpa_supplicant_t *wpa_s,
// 				    ieee80211_ibss_t* ibss_ptr, wpa_ssid_t *ssid,
// 				    uint8_t start)
// {
// 	wpa_driver_auth_params_t params;

// 	struct wpabuf *resp = NULL;
// //	u8 ext_capab[18];
// 	int ext_capab_len;
// 	// int skip_auth;
// //	u8 *wpa_ie;
// 	size_t wpa_ie_len;


// 	memset(&params, 0, sizeof(wpa_driver_auth_params_t));

// 	params.bssid = ibss_ptr->bssid;
// 	params.ssid = ibss_ptr->ssid;
// 	params.ssid_len = ibss_ptr->ssid_len;

// 	// if (wpa_s->sme.ssid_len != params.ssid_len ||
// 	//     os_memcmp(wpa_s->sme.ssid, params.ssid, params.ssid_len) != 0)
// 	// 	wpa_s->sme.prev_bssid_set = 0;

// 	// wpa_s->sme.freq = params.freq;
// 	os_memcpy(wpa_s->sme.ssid, params.ssid, params.ssid_len);
// 	wpa_s->sme.ssid_len = params.ssid_len;////姝ゅ鍙互鍦ㄥ垵濮嬪寲wpa s鐨勬椂鍊欒祴鍊糹bss

// 	params.auth_alg = IEEE80211_AUTH_OPEN;

// 	if (ssid->auth_alg) {
// 		params.auth_alg = ssid->auth_alg;
// //		wpa_dbg(wpa_s, MSG_DEBUG, "Overriding auth_alg selection: "
// //			"0x%x", params.auth_alg);
// 	}
// #ifdef CONFIG_SAE
// 	// // wpa_s->sme.sae_pmksa_caching = 0;
// 	// if (wpa_key_mgmt_sae(ssid->key_mgmt)) {	//鍒ゆ柇缁欏畾鐨勫瘑閽ョ鐞嗙被鍨� akm 鏄惁灞炰簬SAE璁よ瘉鐨勪竴閮ㄥ垎
// 	// 	const u8 *rsn;
// 	// 	struct wpa_ie_data ied;

// 	// 	rsn = wpa_bss_get_ie(bss, WLAN_EID_RSN);
// 	// 	if (!rsn) {
// 	// 		wpa_dbg(wpa_s, MSG_DEBUG,
// 	// 			"SAE enabled, but target BSS does not advertise RSN");

// 	// 	} else if (wpa_parse_wpa_ie(rsn, 2 + rsn[1], &ied) == 0 &&
// 	// 		   wpa_key_mgmt_sae(ied.key_mgmt)) {
// 	// 		if (wpas_is_sae_avoided(wpa_s, ssid, &ied)) {
// 	// 			wpa_dbg(wpa_s, MSG_DEBUG,
// 	// 				"SAE enabled, but disallowing SAE auth_alg without PMF");
// 	// 		} else {
// 	// 			wpa_dbg(wpa_s, MSG_DEBUG, "Using SAE auth_alg");
// 	// 			params.auth_alg = WPA_AUTH_ALG_SAE;
// 	// 		}
// 	// 	} else {
// 	// 		wpa_dbg(wpa_s, MSG_DEBUG,
// 	// 			"SAE enabled, but target BSS does not advertise SAE AKM for RSN");
// 	// 	}
// 	// }
// #endif /* CONFIG_SAE */


// #ifdef CONFIG_SAE

// 	if (params.auth_alg == IEEE80211_AUTH_SAE) {
// 		if (start)////////////////
// 			resp = sme_auth_build_sae_commit(wpa_s, ssid,
// 							 ibss_ptr->bssid,
// 							 start == 2);
// 		else
// 			resp = sme_auth_build_sae_confirm(wpa_s, 0);
// 		if (resp == NULL) {
// //			wpas_connection_failed(wpa_s, ibss_ptr->bssid);
// 			return;
// 		}
// 		params.auth_data = wpabuf_head(resp);
// 		params.auth_data_len = wpabuf_len(resp);
// 		wpa_s->sme.sae.state = start ? SAE_COMMITTED : SAE_CONFIRMED;
// 	}
// #endif /* CONFIG_SAE */


// 	wpa_s->sme.auth_alg = params.auth_alg;
// //	if (wpa_drv_authenticate(wpa_s, &params) < 0) {//鍙戦�佽甯�
// //		wpa_msg(wpa_s, MSG_INFO, "SME: Authentication request to the "
// //			"driver failed");
// //		wpas_connection_failed(wpa_s, bss->bssid);
// //		wpa_supplicant_mark_disassoc(wpa_s);
// //		wpabuf_free(resp);
// //		wpas_connect_work_done(wpa_s);
// //		return;
// //	}

// //	eloop_register_timeout(SME_AUTH_TIMEOUT, 0, sme_auth_timer, wpa_s,
// //			       NULL);//璁句釜瀹氭椂鍣紝閬垮厤姘歌繙绛夊緟

// 	/*
// 	 * Association will be started based on the authentication event from
// 	 * the driver.
// 	 */

// 	wpabuf_free(resp);
// }


static struct wpabuf * sme_auth_build_sae_commit(struct wpa_supplicant *wpa_s,
						 const uint8_t *bssid,
						 const uint8_t *dest_addr,
						 int reuse)
{
	struct wpabuf *buf;
	uint32_t len;
	// uint8_t *password = NULL;
	uint32_t use_pt = 0;
	// bool use_pk = false;
	uint8_t rsnxe_capa = 0;
	uint32_t key_mgmt = wpa_s->key_mgmt;
	const uint8_t *addr = bssid;

	uint8_t password[32] = "1122334455";

	// anos_rand_bytes(password,32);


// 	if (ssid->sae_password) {
// //		password = os_strdup(ssid->sae_password);
// 	    memcpy(password,ssid->sae_password,32);//SAE_PASSWOED_LEN = 32
// 		if (!password) {
// 			printf( "SAE: Failed to allocate password\n");
// 			goto fail;
// 		}
// 	}

// 	if (!password) {
// 		printf( "SAE: No password available\n");
// 		goto fail;
// 	}

	// if (reuse && wpa_s->sme.sae.tmp &&	/////////////////
	//     os_memcmp(addr, wpa_s->sme.sae.tmp->bssid, ETH_ALEN) == 0) {//the same network
	// 	wpa_printf(MSG_DEBUG,
	// 		   "SAE: Reuse previously generated PWE on a retry with the same AP");
	// 	use_pt = wpa_s->sme.sae.h2e;
	// 	use_pk = wpa_s->sme.sae.pk;
	// 	goto reuse_data;
	// }
	if(wpa_s->sme.sae.tmp->prime_len != 32)
		if (sme_set_sae_group(wpa_s) < 0) {
			printf("SAE: Failed to select group\n");
			goto fail;
		}

	// if (ssid->sae_password_id &&
	//     wpa_s->sae_pwe != SAE_PWE_FORCE_HUNT_AND_PECK)
	// 	use_pt = 1;

	if (!use_pt &&
	    sae_prepare_commit(wpa_s->own_addr, dest_addr,	
			       password, 32,
			       &wpa_s->sme.sae) < 0) {
		printf("SAE: Could not pick PWE\n");
		goto fail;
	}
	if (wpa_s->sme.sae.tmp) {
		memcpy(wpa_s->sme.sae.tmp->bssid, addr, ETH_ALEN);
		// if (use_pt && use_pk)
		// 	wpa_s->sme.sae.pk = 1;
	}

// reuse_data:
	// len = wpa_s->sme.sae_token ? 3 + wpabuf_len(wpa_s->sme.sae_token) : 0;
	len = 0;
	// if (ssid->sae_password_id)
	// 	len += 4 + os_strlen(ssid->sae_password_id);
	// buf = wpabuf_alloc(4 + SAE_COMMIT_MAX_LEN + len);
	buf = wpabuf_alloc(100);

	if (buf == NULL)
		goto fail;
	// if (!external) {
	// 	wpabuf_put_le16(buf, 1); /* Transaction seq# */
	// 	if (use_pk)
	// 		wpabuf_put_le16(buf, WLAN_STATUS_SAE_PK);
	// 	else if (use_pt)
	// 		wpabuf_put_le16(buf, WLAN_STATUS_SAE_HASH_TO_ELEMENT);
	// 	else
	// 		wpabuf_put_le16(buf,WLAN_STATUS_SUCCESS);
	// }
	// if (sae_write_commit(&wpa_s->sme.sae, buf, wpa_s->sme.sae_token,
	// 		     ssid->sae_password_id) < 0) {
	if (sae_write_commit(&wpa_s->sme.sae, buf) < 0) {
		wpabuf_free(buf);
		goto fail;
	}

	// str_clear_free(password);
	return buf;

fail:
	// str_clear_free(password);
	return NULL;
}


static struct wpabuf * sme_auth_build_sae_confirm(struct wpa_supplicant *wpa_s)
{
	struct wpabuf *buf;

	buf = wpabuf_alloc(4 + SAE_CONFIRM_MAX_LEN);
	if (buf == NULL)
		return NULL;

	sae_write_confirm(&wpa_s->sme.sae, buf);

	return buf;
}

//
////ieee80211_ibss_t* ibss_ptr,	nos_pbuf_t* pbuf_ptr
//void sme_event_auth(struct wpa_supplicant *wpa_s,
//					ieee80211_ibss_t* ibss_ptr,
//					nos_pbuf_t* pbuf_ptr)
//{
//	// struct wpa_ssid *ssid = wpa_s->current_ssid;
//	int ie_offset = 0;
//
//	// if (ssid == NULL) {
//	// 	wpa_dbg(wpa_s, MSG_DEBUG, "SME: Ignore authentication event "
//	// 		"when network is not selected");
//	// 	return;
//	// }
//
//	// if (wpa_s->wpa_state != WPA_AUTHENTICATING) {
//	// 	wpa_dbg(wpa_s, MSG_DEBUG, "SME: Ignore authentication event "
//	// 		"when not in authenticating state");
//	// 	return;
//	// }
//
//	// if (os_memcmp(wpa_s->pending_bssid, data->auth.peer, ETH_ALEN) != 0 &&
//	//     !(wpa_s->valid_links &&
//	//       os_memcmp(wpa_s->ap_mld_addr, data->auth.peer, ETH_ALEN) == 0)) {
//	// 	wpa_dbg(wpa_s, MSG_DEBUG, "SME: Ignore authentication with "
//	// 		"unexpected peer " MACSTR,
//	// 		MAC2STR(data->auth.peer));
//	// 	return;
//	// }
//
//	// wpa_dbg(wpa_s, MSG_DEBUG, "SME: Authentication response: peer=" MACSTR
//	// 	" auth_type=%d auth_transaction=%d status_code=%d",
//	// 	MAC2STR(data->auth.peer), data->auth.auth_type,
//	// 	data->auth.auth_transaction, data->auth.status_code);
//	// wpa_hexdump(MSG_MSGDUMP, "SME: Authentication response IEs",
//	// 	    data->auth.ies, data->auth.ies_len);
//
////	eloop_cancel_timeout(sme_auth_timer, wpa_s, NULL);
//
//// #ifdef CONFIG_SAE
//	if (data->auth.auth_type == IEEE80211_AUTH_SAE) {
//		const u8 *addr = wpa_s->pending_bssid;
//		int res;
//
//		res = sme_sae_auth(wpa_s, data->auth.auth_transaction,
//				   data->auth.status_code, data->auth.ies,
//				   data->auth.ies_len, 0, data->auth.peer,
//				   &ie_offset);
//		if (res < 0) {
//			wpas_connection_failed(wpa_s, wpa_s->pending_bssid);
//			wpa_supplicant_set_state(wpa_s, WPA_DISCONNECTED);
//
//		}
//		if (res != 1)
//			return;//commit闃舵鐩存帴杩斿洖
//
//		if (wpa_s->valid_links)
//			// addr = wpa_s->ap_mld_addr;
//
//		wpa_printf(MSG_DEBUG, "SME: SAE completed - setting PMK for "
//			   "4-way handshake");//confirm闃舵锛屽紑濮媠et_pmk涓轰笅涓�姝ユ祦绋嬪仛鍑嗗
//
//		if (sme_sae_set_pmk(wpa_s, addr) < 0)
//			return;
//	}
//// #endif /* CONFIG_SAE */
//
//	if (data->auth.status_code != WLAN_STATUS_SUCCESS) {
//		char *ie_txt = NULL;
//
//		if (data->auth.ies && data->auth.ies_len) {
//			size_t buflen = 2 * data->auth.ies_len + 1;
//			ie_txt = os_malloc(buflen);
//			if (ie_txt) {
//				wpa_snprintf_hex(ie_txt, buflen, data->auth.ies,
//						 data->auth.ies_len);
//			}
//		}
//		wpa_msg(wpa_s, MSG_INFO, WPA_EVENT_AUTH_REJECT MACSTR
//			" auth_type=%u auth_transaction=%u status_code=%u%s%s",
//			MAC2STR(data->auth.peer), data->auth.auth_type,
//			data->auth.auth_transaction, data->auth.status_code,
//			ie_txt ? " ie=" : "",
//			ie_txt ? ie_txt : "");
//		os_free(ie_txt);
//
//
//
//		if (data->auth.status_code !=
//		    WLAN_STATUS_NOT_SUPPORTED_AUTH_ALG ||
//		    wpa_s->sme.auth_alg == data->auth.auth_type ||
//		    wpa_s->current_ssid->auth_alg == WPA_AUTH_ALG_LEAP) {
//			wpas_connection_failed(wpa_s, wpa_s->pending_bssid);
//			wpa_supplicant_set_state(wpa_s, WPA_DISCONNECTED);
//			return;
//		}
//
//		wpas_connect_work_done(wpa_s);
//
//		switch (data->auth.auth_type) {
//		case WLAN_AUTH_OPEN:
//			wpa_s->current_ssid->auth_alg = WPA_AUTH_ALG_SHARED;
//
//			wpa_dbg(wpa_s, MSG_DEBUG, "SME: Trying SHARED auth");
//			wpa_supplicant_associate(wpa_s, wpa_s->current_bss,
//						 wpa_s->current_ssid);
//			return;
//
//		case WLAN_AUTH_SHARED_KEY:
//			wpa_s->current_ssid->auth_alg = WPA_AUTH_ALG_LEAP;
//
//			wpa_dbg(wpa_s, MSG_DEBUG, "SME: Trying LEAP auth");
//			wpa_supplicant_associate(wpa_s, wpa_s->current_bss,
//						 wpa_s->current_ssid);
//			return;
//
//		default:
//			return;
//		}
//	}
//
//
//
//
//	// /* TODO: Support additional auth_type values as well */
//	// if (data->auth.auth_type == WLAN_AUTH_OPEN ||
//	//     data->auth.auth_type == WLAN_AUTH_SAE)
//	// 	wpas_sme_ml_auth(wpa_s, data, ie_offset);
//
//	sme_associate(wpa_s, ssid->mode, data->auth.peer,
//		      data->auth.auth_type);//auth鎴愬姛浜嗙殑璇濊皟鐢╯me_associate鍑芥暟锛岃繘鍏ssociate娴佺▼
//}






static int sme_sae_auth(struct wpa_supplicant *wpa_s, uint16_t auth_transaction,
			uint16_t status_code, const uint8_t *data, uint32_t len,
			int external, const uint8_t *sa, int *ie_offset)
{
	int *groups;

	// wpa_dbg(wpa_s, MSG_DEBUG, "SME: SAE authentication transaction %u "
	// 	"status code %u", auth_transaction, status_code);

	if (status_code != e_ieee80211_status_success &&
	    status_code != e_ieee80211_status_sae_hash_to_element ) 
	{
		return -2;
	}

	if (auth_transaction == 1) {//recieve commit
		uint16_t res;

		groups = wpa_s->sme.sae_groups;

		// wpa_dbg(wpa_s, MSG_DEBUG, "SME SAE commit");
		// if ((external && !wpa_s->sme.ext_auth_wpa_ssid) ||
		//     (!external &&
		//      (!wpa_s->current_bss || !wpa_s->current_ssid)))
		// 	return -1;
		if (wpa_s->sme.sae.state != SAE_COMMITTED && wpa_s->sme.sae.state != SAE_NOTHING) {
			printf("SAE: Ignore commit message");
			return 0;
		}
		// if (wpa_s->sme.sae.h2e && status_code == WLAN_STATUS_SUCCESS) {
		// 	wpa_printf(MSG_DEBUG,	//status code搴旇涓篧LAN_STATUS_SAE_HASH_TO_ELEMENT锛�
		// 		   "SAE: Unexpected use of status code 0 in SAE commit when H2E was expected");
		// 	return -1;
		// }
		// if ((!wpa_s->sme.sae.h2e || wpa_s->sme.sae.pk) &&
		//     status_code == WLAN_STATUS_SAE_HASH_TO_ELEMENT) {
		// 	wpa_printf(MSG_DEBUG,
		// 		   "SAE: Unexpected use of status code for H2E in SAE commit when H2E was not expected");
		// 	return -1;
		// }
		// if (!wpa_s->sme.sae.pk &&
		//     status_code == WLAN_STATUS_SAE_PK) {
		// 	wpa_printf(MSG_DEBUG,
		// 		   "SAE: Unexpected use of status code for PK in SAE commit when PK was not expected");
		// 	return -1;
		// }

		if (groups && groups[0] <= 0)
			groups = NULL;
		res = sae_parse_commit(&wpa_s->sme.sae, data, len, NULL, NULL,
				       groups, status_code ==
				       e_ieee80211_status_sae_hash_to_element ||
				       status_code == e_ieee80211_status_sae_pk,
				       ie_offset);
		if (res == SAE_SILENTLY_DISCARD) {
			printf("SAE: Drop commit message due to reflection attack\n");
			return 0;
		}
		if (res != e_ieee80211_status_success)
			return -1;

		// if (wpa_s->sme.sae.tmp &&
		//     sme_check_sae_rejected_groups(
		// 	    wpa_s,
		// 	    wpa_s->sme.sae.tmp->peer_rejected_groups))
		// 	return -1;

		if (sae_process_commit(&wpa_s->sme.sae) < 0) {
			printf("SAE: Failed to process peer commit\n");
			return -1;
		}

		// wpabuf_free(wpa_s->sme.sae_token);
		// wpa_s->sme.sae_token = NULL;

		if (wpa_s->sme.sae.state = SAE_NOTHING) {
			

			struct wpabuf *resp;
			resp = sme_auth_build_sae_confirm(wpa_s);
		}


		// if (wpa_s->sme.sae.state = SAE_COMMITTED) {
		// 	printf("SAE: Ignore commit message");
		// 	return 0;

		struct wpabuf *resp;
		resp = sme_auth_build_sae_confirm(wpa_s);

		// if (!external) {
		// 	sme_send_authentication(wpa_s, wpa_s->current_bss,
		// 				wpa_s->current_ssid, 0);////鍙戦�乧onfirm
		// } else {
		// 	if (wpa_s->sme.ext_ml_auth &&
		// 	    sme_external_ml_auth(wpa_s, data, len, *ie_offset,
		// 				 status_code))
		// 		return -1;

		// 	sme_external_auth_send_sae_confirm(wpa_s, sa);
		// }
		return 0;
	} else if (auth_transaction == 2) {
		if (status_code != e_ieee80211_status_success)
			return -1;
//		wpa_dbg(wpa_s, MSG_DEBUG, "SME SAE confirm");
		if (wpa_s->sme.sae.state != SAE_CONFIRMED)
			return -1;
		if (sae_check_confirm(&wpa_s->sme.sae, data, len,
				      ie_offset) < 0)
			return -1;
		// if (external && wpa_s->sme.ext_ml_auth &&
		//     sme_external_ml_auth(wpa_s, data, len, *ie_offset,
		// 			 status_code))
		// 	return -1;

		wpa_s->sme.sae.state = SAE_ACCEPTED;
		sae_clear_temp_data(&wpa_s->sme.sae);

		// if (external) {
		// 	/* Report success to driver */
		// 	sme_send_external_auth_status(wpa_s,
		// 				      WLAN_STATUS_SUCCESS);
		// }

		return 1;
	}

	return -1;
}


//鐢ㄤ簬鍦ㄥ畬鎴� SAE 璁よ瘉鍚庤缃� PMK锛屼互渚跨敤浜庡悗缁殑4璺彙鎵嬭繃绋�
int sme_sae_set_pmk(struct wpa_supplicant *wpa_s, const uint8_t *bssid)
{
//	printf("SME: SAE completed - setting PMK for 4-way handshake\n");
//	wpa_sm_set_pmk(wpa_s->wpa, wpa_s->sme.sae.pmk, wpa_s->sme.sae.pmk_len,
//		       wpa_s->sme.sae.pmkid, bssid);
//	if (wpa_s->conf->sae_pmkid_in_assoc) {
//		/* Update the own RSNE contents now that we have set the PMK
//		 * and added a PMKSA cache entry based on the successfully
//		 * completed SAE exchange. In practice, this will add the PMKID
//		 * into RSNE. */
//		if (wpa_s->sme.assoc_req_ie_len + 2 + PMKID_LEN >
//		    sizeof(wpa_s->sme.assoc_req_ie)) {
//			wpa_msg(wpa_s, MSG_WARNING,
//				"RSN: Not enough room for inserting own PMKID into RSNE");
//			return -1;
//		}//鏍规嵁閰嶇疆涓殑閫夐」鍐冲畾鏄惁灏嗙敓鎴愮殑 PMKID 鎻掑叆鍒板叧鑱旇姹備俊鎭厓绱犱腑
//		if (wpa_insert_pmkid(wpa_s->sme.assoc_req_ie,
//				     &wpa_s->sme.assoc_req_ie_len,
//				     wpa_s->sme.sae.pmkid) < 0)
//			return -1;
//		wpa_hexdump(MSG_DEBUG,
//			    "SME: Updated Association Request IEs",
//			    wpa_s->sme.assoc_req_ie,
//			    wpa_s->sme.assoc_req_ie_len);
//	}

	return 0;
}

//
//static int sme_check_sae_rejected_groups(struct wpa_supplicant *wpa_s,
//					 const struct wpabuf *groups)
//{
//	size_t i, count;
//	const uint8_t *pos;
//
//	if (!groups)
//		return 0;
//
//	pos = wpabuf_head(groups);
//	count = wpabuf_len(groups) / 2;
//	for (i = 0; i < count; i++) {
//		int enabled;
//		uint16_t group;
//
//		group = WPA_GET_LE16(pos);
//		pos += 2;
//		enabled = sme_sae_is_group_enabled(wpa_s, group);
////		wpa_printf(MSG_DEBUG, "SAE: Rejected group %u is %s",
////			   group, enabled ? "enabled" : "disabled");
//		if (enabled)
//			return 1;
//	}
//
//	return 0;
//}



////鍦⊿AE璁よ瘉杩囩▼涓瀯寤哄苟鍙戦�丆ommit娑堟伅
//static int sme_external_auth_send_sae_commit(struct wpa_supplicant *wpa_s,
//					     const u8 *bssid,
//					     struct wpa_ssid *ssid)
//{
//	struct wpabuf *resp, *buf;
//	int use_pt;
//	bool use_pk;
//	u16 status;
//
//	resp = sme_auth_build_sae_commit(wpa_s, ssid, bssid,
//					 wpa_s->sme.ext_ml_auth ?
//					 wpa_s->sme.ext_auth_ap_mld_addr : NULL,
//					 1, 0, &use_pt, &use_pk);
//	if (!resp) {
//		wpa_printf(MSG_DEBUG, "SAE: Failed to build SAE commit");
//		return -1;
//	}
//
//	wpa_s->sme.sae.state = SAE_COMMITTED;
//	buf = wpabuf_alloc(4 + SAE_COMMIT_MAX_LEN + wpabuf_len(resp) +
//			   (wpa_s->sme.ext_ml_auth ? WPA_AUTH_FRAME_ML_IE_LEN :
//			    0));
//	if (!buf) {
//		wpabuf_free(resp);
//		return -1;
//	}
//
//	wpa_s->sme.seq_num++;
//	if (use_pk)
//		status = WLAN_STATUS_SAE_PK;
//	else if (use_pt)
//		status = WLAN_STATUS_SAE_HASH_TO_ELEMENT;
//	else
//		status = WLAN_STATUS_SUCCESS;
//	sme_external_auth_build_buf(buf, resp, wpa_s->own_addr,
//				    wpa_s->sme.ext_ml_auth ?
//				    wpa_s->sme.ext_auth_ap_mld_addr : bssid, 1,
//				    wpa_s->sme.seq_num, status,
//				    wpa_s->sme.ext_ml_auth ?
//				    wpa_s->own_addr : NULL);//鑷虫锛宐uf 鍚湁auth澶撮儴鍜宑ommit淇℃伅
//	wpa_drv_send_mlme(wpa_s, wpabuf_head(buf), wpabuf_len(buf), 1, 0, 0);//Send management frame from MLME
//	wpabuf_free(resp);
//	wpabuf_free(buf);
//
//	return 0;
//}
//
//
////鍦⊿AE璁よ瘉杩囩▼涓彂閫丆ommit娑堟伅
//static void sme_external_auth_send_sae_confirm(struct wpa_supplicant *wpa_s,
//					       const u8 *da)
//{
//	struct wpabuf *resp, *buf;
//
//	resp = sme_auth_build_sae_confirm(wpa_s, 1);
//	if (!resp) {
//		wpa_printf(MSG_DEBUG, "SAE: Confirm message buf alloc failure");
//		return;
//	}
//
//	wpa_s->sme.sae.state = SAE_CONFIRMED;
//	buf = wpabuf_alloc(4 + SAE_CONFIRM_MAX_LEN + wpabuf_len(resp) +
//			   (wpa_s->sme.ext_ml_auth ? WPA_AUTH_FRAME_ML_IE_LEN :
//			    0));
//	if (!buf) {
//		wpa_printf(MSG_DEBUG, "SAE: Auth Confirm buf alloc failure");
//		wpabuf_free(resp);
//		return;
//	}
//	wpa_s->sme.seq_num++;
//	sme_external_auth_build_buf(buf, resp, wpa_s->own_addr,
//				    da, 2, wpa_s->sme.seq_num,
//				    WLAN_STATUS_SUCCESS,
//				    wpa_s->sme.ext_ml_auth ?
//				    wpa_s->own_addr : NULL);
//
//	wpa_drv_send_mlme(wpa_s, wpabuf_head(buf), wpabuf_len(buf), 1, 0, 0);
//	wpabuf_free(resp);
//	wpabuf_free(buf);
//}


struct wpabuf * sme_output(uint16_t transaction,const uint8_t *bssid,const uint8_t *dest_addr)
{
	struct wpabuf *resp;
	// struct wpa_buf *buf;

	wpa_supplicant_t *wpa_s;
	int16_t             i = 0;
	// struct wpa_ssid *ssid = &gl_wpa_ssid;

    i = wpa_entry_search_addr(dest_addr);
    if (i == ANOS_ERROR)
    {
		i = wpa_entry_creat();
		memcpy(gl_wpa_entry[i].peer_mac_addr, dest_addr, ANOS_HIGH_MAC_ADDR_MAXLEN);
    }

	wpa_s = &(gl_wpa_entry[i].wpa_s);

	if (transaction == 1)
	{
		resp = sme_auth_build_sae_commit(wpa_s, bssid, dest_addr,	////杩斿洖鍊兼湁闂
						1);
	}
	else
	{
		resp = sme_auth_build_sae_confirm(wpa_s);
	}
	return resp;

}


void sme_external_auth_mgmt_rx(struct wpa_supplicant *wpa_s,
			       ieee80211_mgmt_frm_t* mgmt_frm_ptr, uint32_t len)
{
	// const struct ieee80211_mgmt *header;
	// size_t auth_length;

	// header = (const struct ieee80211_mgmt *) auth_frame;
	// auth_length = IEEE80211_HDRLEN + sizeof(header->u.auth);

	// if (len < auth_length) {
	// 	/* Notify failure to the driver */
	// 	sme_send_external_auth_status(wpa_s,
	// 				      WLAN_STATUS_UNSPECIFIED_FAILURE);
	// 	return;
	// }

	// if (le_to_host16(mgmt_frm_ptr->b) == WLAN_AUTH_SAE) {
	int res;
	int ie_offset = 0;
    uint16_t                   auth_alg;
    uint16_t                   auth_transaction;
    uint16_t                   auth_status;

    auth_alg = mgmt_frm_ptr->frm_body.auth.auth_algthm;
    auth_transaction = mgmt_frm_ptr->frm_body.auth.auth_transaction_seq_num;
    auth_status = mgmt_frm_ptr->frm_body.auth.status_code;

	res = sme_sae_auth(
		wpa_s, auth_transaction,
		auth_status,mgmt_frm_ptr->frm_body.auth.variable,
		len, 1, mgmt_frm_ptr->src_addr, &ie_offset);
	if (res < 0) {
		// /* Notify failure to the driver */
		// sme_send_external_auth_status(
		// 	wpa_s,
		// 	res == -2 ?
		// 	le_to_host16(header->u.auth.status_code) :
		// 	WLAN_STATUS_UNSPECIFIED_FAILURE);
		return;
	}
	if (res != 1)//涓婇潰鏀跺埌commit甯э紝commit闃舵鐩存帴return
		return;

	//鏀跺埌涓�涓猚onfirm锛岀‘璁ゆ棤璇箣鍚庤繘琛岃缃畃mk
//	if (sme_sae_set_pmk(wpa_s,
//				wpa_s->sme.ext_ml_auth ?
//				wpa_s->sme.ext_auth_ap_mld_addr :
//				wpa_s->sme.ext_auth_bssid) < 0)
//		return;
}
// }
