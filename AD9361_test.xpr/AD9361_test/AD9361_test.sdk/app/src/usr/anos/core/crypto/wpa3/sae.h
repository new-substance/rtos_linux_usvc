/*
 * Simultaneous authentication of equals
 *
 */

#ifndef SAE_H
#define SAE_H

#include "anosdef.h"
#include "anos80211def.h"
#include "anos80211frm.h"
#include "wpabuf.h"

#define SAE_KCK_LEN 32
#define SAE_PMK_LEN 32
#define SAE_PMK_LEN_MAX 64
#define SAE_PMKID_LEN 16
#define SAE_MAX_PRIME_LEN 512
#define SAE_PRIME_LEN 256
#define SAE_ECC_PRIME_LEN 32
#define SAE_MAX_ECC_PRIME_LEN 66
#define SAE_MAX_HASH_LEN 64
#define SAE_COMMIT_MAX_LEN (2 + 3 * SAE_MAX_PRIME_LEN + 255)

#define SAE_CONFIRM_MAX_LEN (2 + SAE_MAX_HASH_LEN)

#define SSID_MAX_LEN 32

/* Special value returned by sae_parse_commit() */
#define SAE_SILENTLY_DISCARD 65535
#define ETH_ALEN ANOS_HIGH_MAC_ADDR_MAXLEN

#define WLAN_EID_EXTENSION 255
#define WLAN_EID_EXT_REJECTED_GROUPS 92
#define WLAN_EID_EXT_PASSWORD_IDENTIFIER 33
#define WLAN_EID_EXT_ANTI_CLOGGING_TOKEN 93
#define WLAN_EID_EXT_AKM_SUITE_SELECTOR 114

struct sae_temporary_data
{
	uint8_t kck[SAE_MAX_HASH_LEN];
	uint32_t kck_len; // bytes
	struct crypto_bignum *own_commit_scalar;
	// struct crypto_bignum *own_commit_element_ffc;
	struct crypto_ec_point *own_commit_element_ecc;
	// struct crypto_bignum *peer_commit_element_ffc;
	struct crypto_ec_point *peer_commit_element_ecc;
	struct crypto_ec_point *pwe_ecc;
	// struct crypto_bignum *pwe_ffc;
	struct crypto_bignum *sae_rand;
	struct crypto_ec *ec;
	uint32_t prime_len; // bytes
	uint32_t order_len; // bytes
	const struct dh_group *dh;
	const struct crypto_bignum *prime;
	const struct crypto_bignum *order;
	// struct crypto_bignum *prime_buf;
	// struct crypto_bignum *order_buf;
	struct wpabuf *anti_clogging_token;
	uint8_t *pw_id;
	uint32_t vlan_id;
	uint8_t bssid[ETH_ALEN];
	struct wpabuf *own_rejected_groups;
	struct wpabuf *peer_rejected_groups;
	uint32_t own_addr_higher : 1;
};

struct sae_pt
{
	struct sae_pt *next;
	uint32_t group;
	struct crypto_ec *ec;
	struct crypto_ec_point *ecc_pt;

	// const struct dh_group *dh;
	// struct crypto_bignum *ffc_pt;
};
typedef struct sae_pt sae_pt_t;

enum sae_state
{
	SAE_NOTHING,
	SAE_COMMITTED,
	SAE_CONFIRMED,
	SAE_ACCEPTED
};

struct sae_data
{
	enum sae_state state;
	uint16_t send_confirm;
	uint8_t pmk[SAE_PMK_LEN];
	uint32_t pmk_len;
	uint32_t akmp; /* WPA_KEY_MGMT_* used in key derivation */
	uint32_t own_akm_suite_selector;
	uint32_t peer_akm_suite_selector;
	uint8_t pmkid[SAE_PMKID_LEN];
	struct crypto_bignum *peer_commit_scalar;
	struct crypto_bignum *peer_commit_scalar_accepted;
	uint32_t group;
	uint32_t sync; /* protocol instance variable: Sync */
	uint16_t rc;  /* protocol instance variable: Rc (received send-confirm) */
	uint32_t h2e : 1;
	uint32_t pk : 1;
	struct sae_temporary_data *tmp;
};

// confige WPA3
enum sae_pwe
{
	SAE_PWE_HUNT_AND_PECK = 0,
	SAE_PWE_HASH_TO_ELEMENT = 1,
	SAE_PWE_BOTH = 2,
	SAE_PWE_FORCE_HUNT_AND_PECK = 3,
	SAE_PWE_NOT_SET = 4,
};

/**
 * struct wpa_supplicant - Internal data for wpa_supplicant interface
 *
 * This structure contains the internal data for core wpa_supplicant code. This
 * should be only used directly from the core code. However, a pointer to this
 * data is used from other files as an arbitrary context pointer in calls to
 * core functions.
 */
struct wpa_supplicant
{
	// struct wpa_bss *current_bss;
	struct
	{
		uint8_t ssid[IEEE80211_SSID_MAXLEN];
		uint32_t ssid_len;
		// uint8_t assoc_req_ie[1500];
		// size_t assoc_req_ie_len;
		// uint32_t mfp;
		// uint32_t ft_used;
		uint8_t mobility_domain[2];
		// uint8_t *ft_ies;
		// uint32_t ft_ies_len;
		// uint8_t prev_bssid[ETH_ALEN];
		// uint32_t prev_bssid_set;
		// uint16_t auth_alg;
		// uint32_t proto;

		// uint32_t sa_query_count; /* number of pending SA Query requests;
		// 		     * 0 = no SA Query in progress */
		// uint32_t sa_query_timed_out;
		// uint8_t *sa_query_trans_id; /* buffer of WLAN_SA_QUERY_TR_ID_LEN *
		// 			* sa_query_count octets of pending
		// 			* SA Query transaction identifiers */
		// struct os_reltime sa_query_start;
		// struct os_reltime last_unprot_disconnect;
		// enum { HT_SEC_CHAN_UNKNOWN,
		//        HT_SEC_CHAN_ABOVE,
		//        HT_SEC_CHAN_BELOW } ht_sec_chan;
		// uint8_t sched_obss_scan;
		// uint16_t obss_scan_int;
		// uint16_t bss_max_idle_period;

		struct sae_data sae;
		// struct wpabuf *sae_token;
		int sae_group_index;
		// unsigned int sae_pmksa_caching:1;
		// uint16_t seq_num;
		// uint8_t ext_auth_bssid[ETH_ALEN];
		// struct wpa_ssid *ext_auth_wpa_ssid;
		// uint8_t ext_auth_ssid[SSID_MAX_LEN];
		// size_t ext_auth_ssid_len;
		// int ext_auth_key_mgmt;
		// uint8_t ext_auth_ap_mld_addr[ETH_ALEN];
		//		bool ext_ml_auth;
		// int *sae_rejected_groups;

		//////////add new parameters
		int *sae_groups;
	} sme;

	int key_mgmt;
	uint8_t own_addr[ETH_ALEN];
	/**
	 * sae_pwe - SAE mechanism for PWE derivation
	 * 0 = hunting-and-pecking loop only
	 * 1 = hash-to-element only
	 * 2 = both hunting-and-pecking loop and hash-to-element enabled
	 */
	enum sae_pwe sae_pwe;
};
typedef struct wpa_supplicant wpa_supplicant_t;

wpa_supplicant_t gl_wpa_supplicant;

/**
 * struct wpa_driver_auth_params - Authentication parameters
 * Data for struct wpa_driver_ops::authenticate().
 */
struct wpa_driver_auth_params
{
	const uint8_t *bssid;
	const uint8_t *ssid;
	uint32_t ssid_len;
	uint16_t auth_alg;
	const uint8_t *ie;
	uint32_t ie_len;
	// int local_state_change;

	/**
	 * auth_data - Additional elements for Authentication frame
	 *
	 * This buffer starts with the Authentication transaction sequence
	 * number field. If no special handling of such elements is needed, this
	 * pointer is %NULL. This is used with SAE and FILS.
	 */
	const uint8_t *auth_data;

	/**
	 * auth_data_len - Length of auth_data buffer in octets
	 */
	uint32_t auth_data_len;
};
typedef struct wpa_driver_auth_params wpa_driver_auth_params_t;

/**
 * struct wpa_ssid - Network configuration data
 *
 * This structure includes all the configuration variables for a network. This
 * data is included in the per-interface configuration data as an element of
 * the network list, struct wpa_config::ssid. Each network block in the
 * configuration is mapped to a struct wpa_ssid instance.
 */
struct wpa_ssid
{
	/**
	 * key_mgmt - Bitfield of allowed key management protocols
	 *
	 * WPA_KEY_MGMT_*
	 */
	uint32_t key_mgmt;
	uint16_t auth_alg;

	/**
	 * sae_password - SAE password
	 *
	 * This parameter can be used to set a password for SAE. By default, the
	 * passphrase value is used if this separate parameter is not used, but
	 * passphrase follows the WPA-PSK constraints (8..63 characters) even
	 * though SAE passwords do not have such constraints.
	 */
	uint8_t *sae_password;

	/**
	 * sae_password_id - SAE password identifier
	 *
	 * This parameter can be used to identify a specific SAE password. If
	 * not included, the default SAE password is used instead.
	 */
	uint8_t *sae_password_id;

	sae_pt_t *pt;
};
typedef struct wpa_ssid wpa_ssid_t;

wpa_ssid_t gl_wpa_ssid;

/*
 * Internal data structure for wpabuf. Please do not touch this directly from
 * elsewhere. This is only defined in header file to allow inline functions
 * from this file to access data.
 */
// struct wpabuf {
//	uint32_t size; /* total size of the allocated buffer */
//	uint32_t used; /* length of data in the buffer */
//	uint8_t *buf; /* pointer to the head of the buffer */
//	uint32_t flags;
//	/* optionally followed by the allocated buffer */
// };

// static inline const void * wpabuf_head(const struct wpabuf *buf)
//{
//	return buf->buf;
// }
//
// static inline uint32_t wpabuf_len(const struct wpabuf *buf)
//{
//	return buf->used;
// }

anos_err_t sae_set_group(struct sae_data *sae, uint32_t group);
void sae_clear_temp_data(struct sae_data *sae);
void sae_clear_data(struct sae_data *sae);

anos_err_t sae_prepare_commit(const uint8_t *addr1, const uint8_t *addr2,
							  const uint8_t *password, uint32_t password_len,
							  struct sae_data *sae);
int sae_prepare_commit_pt(struct sae_data *sae, const struct sae_pt *pt,
						  const uint8_t *addr1, const uint8_t *addr2,
						  int *rejected_groups, const struct sae_pk *pk);
anos_err_t sae_process_commit(struct sae_data *sae);
int sae_write_commit(struct sae_data *sae, struct wpabuf *buf);
uint16_t sae_parse_commit(struct sae_data *sae, const uint8_t *data, uint32_t len,
						   const uint8_t **token, uint32_t *token_len, int *allowed_groups,
						   int h2e, int *ie_offset);
anos_err_t sae_write_confirm(struct sae_data *sae, struct wpabuf *buf);
int sae_check_confirm(struct sae_data *sae, const uint8_t *data, uint32_t len,
					  int *ie_offset);
uint16_t sae_group_allowed(struct sae_data *sae, int *allowed_groups, uint16_t group);
const uint8_t *sae_state_txt(enum sae_state state);
uint32_t sae_ecc_prime_len_2_hash_len(uint32_t prime_len);
uint32_t sae_ffc_prime_len_2_hash_len(uint32_t prime_len);
struct sae_pt *sae_derive_pt(int *groups, const uint8_t *ssid, uint32_t ssid_len,
							 const uint8_t *password, uint32_t password_len,
							 const uint8_t *identifier);
struct crypto_ec_point *
sae_derive_pwe_from_pt_ecc(const struct sae_pt *pt,
						   const uint8_t *addr1, const uint8_t *addr2);
struct crypto_bignum *
sae_derive_pwe_from_pt_ffc(const struct sae_pt *pt,
						   const uint8_t *addr1, const uint8_t *addr2);
void sae_deinit_pt(struct sae_pt *pt);

// static inline bool sae_pk_valid_password(const char *pw)
// {
// 	return false;
// }

char *sae_pk_base32_encode(const uint8_t *src, uint32_t len_bits);
uint8_t *sae_pk_base32_decode(const char *src, uint32_t len, uint32_t *out_len);
anos_err_t sae_pk_set_password(struct sae_data *sae, const char *password);
void sae_deinit_pk(struct sae_pk *pk);
struct sae_pk *sae_parse_pk(const char *val);
anos_err_t sae_write_confirm_pk(struct sae_data *sae, struct wpabuf *buf);
anos_err_t sae_check_confirm_pk(struct sae_data *sae, const uint8_t *ies, uint32_t ies_len);
anos_err_t sae_hash(uint32_t hash_len, const uint8_t *data, uint32_t len, uint8_t *hash);
uint32_t sae_pk_get_be19(const uint8_t *buf);
void sae_pk_buf_shift_left_19(uint8_t *buf, uint32_t len);

#endif /* SAE_H */
