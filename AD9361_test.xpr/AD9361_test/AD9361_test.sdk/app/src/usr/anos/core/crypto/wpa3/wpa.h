
// #include "../.h"
#include "cryptodef.h"

#include "../wpa3/wolfssl/common.h"
#include "../wpa3/wolfssl/os.h"
#include "sae.h"

/* IEEE 802.11i */
#define PMKID_LEN 16
#define PMK_LEN 32
#define PMK_LEN_SUITE_B_192 48
#define PMK_LEN_MAX 64
#define WPA_REPLAY_COUNTER_LEN 8
#define WPA_NONCE_LEN 32
#define WPA_KEY_RSC_LEN 8
#define WPA_GMK_LEN 32
#define WPA_GTK_MAX_LEN 32
#define WPA_PASN_PMK_LEN 32
#define WPA_PASN_MAX_MIC_LEN 24
#define WPA_MAX_RSNXE_LEN 4

#define WPA_SELECTOR_LEN 4
#define WPA_VERSION 1
#define RSN_SELECTOR_LEN 4
#define RSN_VERSION 1

#define EAPOL_VERSION 2

#define WPA_ENTRY_SIZE 10
#define WPA_MAX_TIME 1000
#define WPA_MAXPENDING_TIME 20

enum frame_encryption {
	FRAME_ENCRYPTION_UNKNOWN = -1,
	FRAME_NOT_ENCRYPTED = 0,
	FRAME_ENCRYPTED = 1
};

enum
{
	EAPOL_KEY_TYPE_RC4 = 1,
	EAPOL_KEY_TYPE_RSN = 2,
	EAPOL_KEY_TYPE_WPA = 254
};

#define IEEE8021X_REPLAY_COUNTER_LEN 8
#define IEEE8021X_KEY_SIGN_LEN 16
#define IEEE8021X_KEY_IV_LEN 16

#define IEEE8021X_KEY_INDEX_FLAG 0x80
#define IEEE8021X_KEY_INDEX_MASK 0x03

#define WPA_PROTO_WPA BIT(0)
#define WPA_PROTO_RSN BIT(1)
#define WPA_PROTO_WAPI BIT(2)
#define WPA_PROTO_OSEN BIT(3)

#define WPA_AUTH_ALG_OPEN BIT(0)
#define WPA_AUTH_ALG_SHARED BIT(1)
#define WPA_AUTH_ALG_LEAP BIT(2)
#define WPA_AUTH_ALG_FT BIT(3)
#define WPA_AUTH_ALG_SAE BIT(4)
#define WPA_AUTH_ALG_FILS BIT(5)
#define WPA_AUTH_ALG_FILS_SK_PFS BIT(6)

enum
{
	IEEE802_1X_TYPE_EAP_PACKET = 0,
	IEEE802_1X_TYPE_EAPOL_START = 1,
	IEEE802_1X_TYPE_EAPOL_LOGOFF = 2,
	IEEE802_1X_TYPE_EAPOL_KEY = 3,
	IEEE802_1X_TYPE_EAPOL_ENCAPSULATED_ASF_ALERT = 4,
	IEEE802_1X_TYPE_EAPOL_MKA = 5,
};

/* IEEE 802.11, 8.5.2 EAPOL-Key frames */
#define WPA_KEY_INFO_TYPE_MASK ((u16)(BIT(0) | BIT(1) | BIT(2)))
#define WPA_KEY_INFO_TYPE_AKM_DEFINED 0
#define WPA_KEY_INFO_TYPE_HMAC_MD5_RC4 BIT(0)
#define WPA_KEY_INFO_TYPE_HMAC_SHA1_AES BIT(1)
#define WPA_KEY_INFO_TYPE_AES_128_CMAC 3
#define WPA_KEY_INFO_KEY_TYPE BIT(3) /* 1 = Pairwise, 0 = Group key */
/* bit4..5 is used in WPA, but is reserved in IEEE 802.11i/RSN */
#define WPA_KEY_INFO_KEY_INDEX_MASK (BIT(4) | BIT(5))
#define WPA_KEY_INFO_KEY_INDEX_SHIFT 4
#define WPA_KEY_INFO_INSTALL BIT(6) /* pairwise */
#define WPA_KEY_INFO_TXRX BIT(6)	/* group */
#define WPA_KEY_INFO_ACK BIT(7)
#define WPA_KEY_INFO_MIC BIT(8)
#define WPA_KEY_INFO_SECURE BIT(9)
#define WPA_KEY_INFO_ERROR BIT(10)
#define WPA_KEY_INFO_REQUEST BIT(11)
#define WPA_KEY_INFO_ENCR_KEY_DATA BIT(12) /* IEEE 802.11i/RSN only */
#define WPA_KEY_INFO_SMK_MESSAGE BIT(13)
#define WPA_KEY_INFO_LAST_MESSAGE BIT(13)

#define WPA_CIPHER_NONE BIT(0)
#define WPA_CIPHER_WEP40 BIT(1)
#define WPA_CIPHER_WEP104 BIT(2)
#define WPA_CIPHER_TKIP BIT(3)
#define WPA_CIPHER_CCMP BIT(4)
#define WPA_CIPHER_AES_128_CMAC BIT(5)
#define WPA_CIPHER_GCMP BIT(6)
#define WPA_CIPHER_SMS4 BIT(7)
#define WPA_CIPHER_GCMP_256 BIT(8)
#define WPA_CIPHER_CCMP_256 BIT(9)
#define WPA_CIPHER_BIP_GMAC_128 BIT(11)
#define WPA_CIPHER_BIP_GMAC_256 BIT(12)
#define WPA_CIPHER_BIP_CMAC_256 BIT(13)
#define WPA_CIPHER_GTK_NOT_USED BIT(14)

struct ieee802_1x_hdr
{
	u8 version;
	u8 type;
	be16 length;
	/* followed by length octets of data */
};

#define WPA_EAPOL_KEY_MIC_MAX_LEN 32
#define WPA_KCK_LEN 16
#define WPA_KCK_MAX_LEN 32
#define WPA_KEK_LEN 16
#define WPA_KEK_MAX_LEN 64
#define WPA_TK_LEN 16
#define WPA_TK_MAX_LEN 32
#define WPA_KDK_MAX_LEN 32
#define FILS_ICK_MAX_LEN 48
#define FILS_FT_MAX_LEN 48
#define WPA_PASN_KCK_LEN 32
#define WPA_PASN_MIC_MAX_LEN 24
#define WPA_LTF_KEYSEED_MAX_LEN 48

/**
 * struct wpa_ptk - WPA Pairwise Transient Key
 * IEEE Std 802.11i-2004 - 8.5.1.2 Pairwise key hierarchy
 */
struct wpa_ptk
{
	uint8_t kck[WPA_KCK_MAX_LEN];				  /* EAPOL-Key Key Confirmation Key (KCK) */
	uint8_t kek[WPA_KEK_MAX_LEN];				  /* EAPOL-Key Key Encryption Key (KEK) */
	uint8_t tk[WPA_TK_MAX_LEN];					  /* Temporal Key (TK) */
	uint8_t kck2[WPA_KCK_MAX_LEN];				  /* FT reasoc Key Confirmation Key (KCK2) */
	uint8_t kek2[WPA_KEK_MAX_LEN];				  /* FT reassoc Key Encryption Key (KEK2) */
	uint8_t kdk[WPA_KDK_MAX_LEN];				  /* Key Derivation Key */
	uint8_t ltf_keyseed[WPA_LTF_KEYSEED_MAX_LEN]; /* LTF Key seed */
	uint32_t kck_len;
	uint32_t kek_len;
	uint32_t tk_len;
	uint32_t kck2_len;
	uint32_t kek2_len;
	uint32_t kdk_len;
	uint32_t ltf_keyseed_len;
	int installed; /* 1 if key has already been installed to driver */
};

struct wpa_gtk
{
	uint8_t gtk[WPA_GTK_MAX_LEN];
	uint32_t gtk_len;
};

struct wpa_eapol_key
{
	uint8_t type;
	/* Note: key_info, key_length, and key_data_length are unaligned */
	uint8_t key_info[2];   /* big endian */
	uint8_t key_length[2]; /* big endian */
	uint8_t replay_counter[WPA_REPLAY_COUNTER_LEN];
	uint8_t key_nonce[WPA_NONCE_LEN];
	uint8_t key_iv[16];
	uint8_t key_rsc[WPA_KEY_RSC_LEN];
	uint8_t key_id[8]; /* Reserved in IEEE 802.11i/RSN */
					   /* variable length Key MIC field */
					   /* big endian 2-octet Key Data Length field */
					   /* followed by Key Data Length bytes of Key Data */
};

/**
 * struct wpa_sm - Internal WPA state machine data
 */
struct wpa_sm
{
	uint8_t pmk[32];
	size_t pmk_len;
	struct wpa_ptk ptk;
	// struct wpa_ptk tptk;
	// int ptk_set, tptk_set;
	int ptk_set;
	//	bool tk_set; /* Whether any TK is configured to the driver */
	unsigned int msg_3_of_4_ok : 1;
	uint8_t snonce[WPA_NONCE_LEN];
	uint8_t anonce[WPA_NONCE_LEN]; /* ANonce from the last 1/4 msg */
	int renew_snonce;
	uint8_t rx_replay_counter[WPA_REPLAY_COUNTER_LEN];
	int rx_replay_counter_set;
	uint8_t request_counter[WPA_REPLAY_COUNTER_LEN];
	//	struct wpa_gtk gtk;
	//	struct wpa_gtk gtk_wnm_sleep;
	//	struct wpa_igtk igtk;
	//	struct wpa_igtk igtk_wnm_sleep;
	//	struct wpa_bigtk bigtk;
	//	struct wpa_bigtk bigtk_wnm_sleep;

	// struct eapol_sm *eapol; /* EAPOL state machine from upper level code */

	// struct rsn_pmksa_cache *pmksa; /* PMKSA cache */
	// struct rsn_pmksa_cache_entry *cur_pmksa; /* current PMKSA entry */
	//	struct dl_list pmksa_candidates;
	//
	//	struct l2_packet_data *l2_preauth;
	//	struct l2_packet_data *l2_preauth_br;
	//	struct l2_packet_data *l2_tdls;
	// uint8_t preauth_bssid[ETH_ALEN]; /* current RSN pre-auth peer or
	// 			     * 00:00:00:00:00:00 if no pre-auth is
	// 			     * in progress */
	// struct eapol_sm *preauth_eapol;

	// struct wpa_sm_ctx *ctx;

	// void *scard_ctx; /* context for smartcard callbacks */
	// int fast_reauth; /* whether EAP fast re-authentication is enabled */

	// void *network_ctx;
	int allowed_pairwise_cipher; /* bitfield of WPA_CIPHER_* */
	// int proactive_key_caching;
	// int eap_workaround;
	// void *eap_conf_ctx;
	uint8_t ssid[32];
	size_t ssid_len;
	// int wpa_ptk_rekey;
	// int wpa_deny_ptk0_rekey:1;
	// int p2p;
	// int wpa_rsc_relaxation;
	// int owe_ptk_workaround;
	// int beacon_prot;
	// int ext_key_id; /* whether Extended Key ID is enabled */
	// int use_ext_key_id; /* whether Extended Key ID has been detected
	//		     * to be used */
	// int keyidx_active; /* Key ID for the active TK */

	/*
	 * If set Key Derivation Key should be derived as part of PMK to
	 * PTK derivation regardless of advertised capabilities.
	 */
	//	bool force_kdk_derivation;

	uint8_t own_addr[ETH_ALEN];
	// const char *ifname;
	// const char *bridge_ifname;
	uint8_t bssid[ETH_ALEN];

	// unsigned int dot11RSNAConfigPMKLifetime;
	// unsigned int dot11RSNAConfigPMKReauthThreshold;
	// unsigned int dot11RSNAConfigSATimeout;

	// unsigned int dot11RSNA4WayHandshakeFailures;

	/* Selected configuration (based on Beacon/ProbeResp WPA IE) */
	unsigned int proto;
	unsigned int pairwise_cipher;
	unsigned int group_cipher;
	unsigned int key_mgmt;
	unsigned int mgmt_group_cipher;

	// int rsn_enabled; /* Whether RSN is enabled in configuration */
	// int mfp; /* 0 = disabled, 1 = optional, 2 = mandatory */
	// int ocv; /* Operating Channel Validation */
	//	enum sae_pwe sae_pwe; /* SAE PWE generation options */

	// unsigned int sae_pk:1; /* whether SAE-PK is used */
	// unsigned int secure_ltf:1;
	// unsigned int secure_rtt:1;
	// unsigned int prot_range_neg:1;

	uint8_t *assoc_wpa_ie; /* Own WPA/RSN IE from (Re)AssocReq */
	size_t assoc_wpa_ie_len;
	// uint8_t *assoc_rsnxe; /* Own RSNXE from (Re)AssocReq */
	// size_t assoc_rsnxe_len;
	// uint8_t *ap_wpa_ie, *ap_rsn_ie, *ap_rsnxe;
	// size_t ap_wpa_ie_len, ap_rsn_ie_len, ap_rsnxe_len;
};
typedef struct wpa_sm wpa_sm_t;

wpa_sm_t gl_sm;

// void *os_memdup(const void *src, size_t len)
//{
//	void *r = malloc(len);
//
//	if (r && src)
//		memcpy(r, src, len);
//	return r;
// }

enum wpa_entry_state
{
	WPA_STATE_EMPTY = 0, // 缂備礁鐭佸▍锝嗘叏閹间礁绠戝〒姘功缁�澶愭偠濞戞牕濡块柕鍥ㄨ壘椤垽濡堕崼娑虫嫹閸愨斂浜滅痪顓炴噹閸樻挳鎮跺鐓庝簵濠电偛娲幃浠嬫晸閿燂�??
	WPA_STATE_PENDING,	 // 闁荤偞绋忛崝搴ㄥΦ閿燂�?? ARP 閻庤鐡曠亸娆戝垝閿熺姴鐭楅柟瀛樼箓濮ｅ霉濠婂啯顥欑紒鏂跨摠缁嬪鏁撻敓�??? ARP 闁荤姴娲弨閬嶆儑娴兼潙绀岄柛婊冨暟缁�锟? 婵炶揪绲藉Λ娆徫ｉ崨濠冧氦婵☆垳绮鎾绘煛閿熺晫鎹勯崫鍕帓闂佺儵鏅╅崰妤呮偉閿燂拷 IP 闂侀潻闄勫妯侯焽閸愨晝鈻旂紓浣股戠花姘舵煟閵娿儱顏╃紒銊ㄥ皺缁敻鏁撻敓锟?
	WPA_STATE_STABLE
};

// design by self
struct wpa_entry
{
	// uint8_t            self_mac_addr[ANOS_HIGH_MAC_ADDR_MAXLEN];
	uint8_t peer_mac_addr[ANOS_HIGH_MAC_ADDR_MAXLEN];

	wpa_supplicant_t wpa_s;
	wpa_sm_t wpa_sm;

	anos_bool_t is_in_ibss;

	uint8_t iv[16];
	uint8_t aad[14];
	uint16_t aad_len;

	uint16_t time;
	uint16_t state;
};
typedef struct wpa_entry wpa_entry_t;

wpa_entry_t gl_wpa_entry[WPA_ENTRY_SIZE];

static inline int wpa_key_mgmt_sha256(int akm)
{
	return !!(akm & (WPA_KEY_MGMT_FT_IEEE8021X |
					 WPA_KEY_MGMT_PSK_SHA256 |
					 WPA_KEY_MGMT_IEEE8021X_SHA256 |
					 WPA_KEY_MGMT_SAE |
					 WPA_KEY_MGMT_FT_SAE |
					 WPA_KEY_MGMT_OSEN |
					 WPA_KEY_MGMT_IEEE8021X_SUITE_B |
					 WPA_KEY_MGMT_FILS_SHA256 |
					 WPA_KEY_MGMT_FT_FILS_SHA256));
}

static inline int wpa_key_mgmt_sha384(int akm)
{
	return !!(akm & (WPA_KEY_MGMT_IEEE8021X_SUITE_B_192 |
					 WPA_KEY_MGMT_FT_IEEE8021X_SHA384 |
					 WPA_KEY_MGMT_FILS_SHA384 |
					 WPA_KEY_MGMT_FT_FILS_SHA384));
}

static inline int wpa_key_mgmt_sae(int akm)
{
	return !!(akm & (WPA_KEY_MGMT_SAE |
					 WPA_KEY_MGMT_SAE_EXT_KEY |
					 WPA_KEY_MGMT_FT_SAE |
					 WPA_KEY_MGMT_FT_SAE_EXT_KEY));
}

static inline int wpa_key_mgmt_suite_b(int akm)
{
	return !!(akm & (WPA_KEY_MGMT_IEEE8021X_SUITE_B |
					 WPA_KEY_MGMT_IEEE8021X_SUITE_B_192));
}

static inline int wpa_key_mgmt_fils(int akm)
{
	return !!(akm & (WPA_KEY_MGMT_FILS_SHA256 |
					 WPA_KEY_MGMT_FILS_SHA384 |
					 WPA_KEY_MGMT_FT_FILS_SHA256 |
					 WPA_KEY_MGMT_FT_FILS_SHA384));
}

///**
// * wpa_use_akm_defined - Is AKM-defined Key Descriptor Version used
// * @akmp: WPA_KEY_MGMT_* used in key derivation
// * Returns: 1 if AKM-defined Key Descriptor Version is used; 0 otherwise
// */
// int wpa_use_akm_defined(int akmp)
//{
//	return akmp == WPA_KEY_MGMT_OSEN ||
//		akmp == WPA_KEY_MGMT_OWE ||
//		akmp == WPA_KEY_MGMT_DPP ||
//		akmp == WPA_KEY_MGMT_FT_IEEE8021X_SHA384 ||
//		wpa_key_mgmt_sae(akmp) ||
//		wpa_key_mgmt_suite_b(akmp) ||
//		wpa_key_mgmt_fils(akmp);
//}

static inline int wpa_key_mgmt_sae_ext_key(int akm)
{
	return !!(akm & (WPA_KEY_MGMT_SAE_EXT_KEY |
					 WPA_KEY_MGMT_FT_SAE_EXT_KEY));
}

int wpa_sm_rx_eapol(const uint8_t *src_addr,
					const uint8_t *buf,
					size_t len,
					enum frame_encryption encrypted);

void wpa_entry_init();
int16_t wpa_entry_search_addr(const uint8_t *src_addr);
void wpa_free_entry(int16_t i);
int16_t wpa_entry_creat();
void wpa_timer();
