#ifndef _COMMON
#define _COMMON
/*---------------------------*\
		   Include
\*---------------------------*/
#include "anosdef.h"
#include "anoslist.h"
#include "anos_hmacdef.h"
#include "anospktd.h"

#ifdef __cplusplus
extern "C"
{
#endif // Compatible C++
#ifdef DEBUG_LOCAL_LOG_OUTPUT
#undef DEBUG_LOCAL_LOG_OUTPUT
#endif
#ifdef LOCAL_PRINTF
#undef LOCAL_PRINTF
#endif
#define DEBUG_LOCAL_LOG_OUTPUT 0
#if (DEBUG_LOCAL_LOG_OUTPUT == 1)
#define LOCAL_PRINTF LOG_PRINTF
#else
#define LOCAL_PRINTF
#endif

/*-------------------------------------------------------*\
						 Define
\*-------------------------------------------------------*/
#define IEEE80211_NETDEV_DEST_IPV6_1 "2001:4567:1111:2000::9999"
#define IEEE80211_NETDEV_DEST_IPV6_2 "2001:4567:1111:2000::0123"
#define ETH_NETDEV_DEST_IPV6_3 "2001:20::2"
#define ETH_NETDEV_DEST_IPV6_4 "2001:20::1"

#define ARP_ENTRY_SIZE 32

#define ARP_FLAG_MUST 1
#define ARP_FLAG_TRY 2

#define ARP_MAX_TIME 300
#define ARP_MAXPENDING_TIME 5
	/*-------------------------------------------------------*\
						Enum/Union/Struct
	\*-------------------------------------------------------*/
	/** ARP states */
	enum arp_state
	{
		ARP_STATE_EMPTY = 0,
		ARP_STATE_PENDING,
		ARP_STATE_STABLE
	};

	// ARP message types (opcodes)
	enum arp_opcode
	{
		ARP_REQUEST = 1,
		ARP_RESPONSE
	};

	enum arp_updata_type
	{
		ARP_TYPE_RESP = 1,
		ARP_TYPE_EMPTY,
		ARP_TYPE_PENDING,
		ARP_TYPE_STABLE
	};

	struct arp_entry
	{
		anos_list_t pending_packet;
		uint8_t mac_addr[6];

		ipv6_addr_t ip_addr;

		uint16_t time;
		uint16_t state;
	} __anos_align(4);
	typedef struct arp_entry arp_entry_t;

	// ipv6静态arp条目
	struct ipv6_arp_entry
	{
		uint8_t mac_addr[6];
		/* IPv6 address */
		ipv6_addr_t ip_addr;
	} __anos_align(4);
	typedef struct ipv6_arp_entry ipv6_arp_entry_t;

	/* ARP Header */
	struct arp_hdr
	{
		// eth_hdr_t				eth_hdr;

		uint16_t hw_type;		 // 1
		uint16_t proto_type;	 // 0x0800
		uint8_t hw_addr_len;	 // 6
		uint32_t proto_addr_len; // 4
		uint16_t opcode;
	} __anos_align(2); // 8 bytes
	typedef struct arp_hdr arp_hdr_t;

/* ARP packet */
#define ANOS_IP_ADDR_LEN 4U
	struct arp_packet
	{
		arp_hdr_t hdr;

		uint8_t src_mac_addr[ANOS_HIGH_MAC_ADDR_MAXLEN];
		uint32_t src_ip_addr[ANOS_IP_ADDR_LEN];

		uint8_t dest_mac_addr[ANOS_HIGH_MAC_ADDR_MAXLEN];
		uint32_t dest_ip_addr[ANOS_IP_ADDR_LEN];

	} __anos_align(4); // 28 bytes
	typedef struct arp_packet arp_packet_t;
	/*-------------------------------------------------------*\
					 Referential function definition
	\*-------------------------------------------------------*/

	extern ipv6_arp_entry_t gl_ipv6_arp_entry[ARP_ENTRY_SIZE];
	extern arp_entry_t g_arp_entry[ARP_ENTRY_SIZE];

	extern void arp_entry_init();
	extern void arp_entry_update(ipv6_addr_t next_ip_addr, uint8_t *mac_addr_ptr, uint16_t flag, uint16_t arp_type);
	// extern void arp_entry_search();
	extern int16_t arp_entry_creat();
	extern void arp_free_entry(int16_t i);
	extern int16_t arp_entry_search_ipaddr(ipv6_addr_t f_ipv6_addr);

	// extern anos_bool_t arp_entry_search(ip_addr_t next_ip_addr,uint8_t* mac_addr);
	// extern void arp_input(anos_pktd_t *pbuf_ptr, anos_netdevd_t *netdev_ptr);
	// extern anos_pktd_t *arp_output(anos_pktd_t *pbuf_ptr, anos_netdevd_t *netdev_ptr, ipv6_addr_t dest_addr);
	// extern anos_pktd_t *arp_retran_output(anos_pktd_t *pbuf_ptr, anos_netdevd_t *netdev_ptr, ipv6_addr_t dest_ip_addr);
	// extern static nos_pbuf_t* build_arp_req(ip_addr_t src_ip_addr,uint8_t* src_mac_addr,ip_addr_t dest_ip_addr);
	// extern static nos_pbuf_t* build_arp_resp(ip_addr_t src_ip_addr,uint8_t* src_mac_addr,ip_addr_t dest_ip_addr,uint8_t* dest_mac_addr);
	// extern void arp_ethernet_timer(anos_netdevd_t *netdev_ptr);
	// extern void arp_80211_timer(anos_netdevd_t *netdev_ptr);

	extern anos_err_t Ipv6_Static_Arp_Entry_Init();
	extern int16_t Ipv6_Arp_Entry_Search(const ipv6_addr_t *ipv6_addr_ptr);
	extern void arp_eth_mac_entry_receive(anos_pktd_t *pbuf_ptr);
	// extern int16_t arp_eth_entry_creat();
	extern int16_t ipv6_find_free_arp_entry();
	extern void nos_mac_map_table();
	extern void arp_mac_entry_create(ipv6_addr_t dest_ip_addr, uint8_t *dest_mac_addr);

#ifdef __cplusplus // Compatible C++
}
#endif
#endif //_COMMON
