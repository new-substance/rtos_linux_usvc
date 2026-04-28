#ifndef __NETWORK_IPV4_IPv4_H__
#define __NETWORK_IPV4_IPv4_H__

/*---------------------------*\
		   Include
\*---------------------------*/
#include "anosdef.h"
#include "anosnetdef.h"
#include "anoslist.h"
#include "anoscore.h"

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
#define IPV4_MIN_MTU 68 /* RFC 791 */
#define IPV4_DEFAULT_TTL 255

#define IPV4_HDR_LEN sizeof(ipv4_hdr_t)

	//*Address to accept any incoming messages.* /
#define IP_ADDR_ANY ((ip_addr_t)0x00000000)
/* Address to send to all hosts.  */
#define IP_ADDR_BROADCAST ((ip_addr_t)0xffffffff)
/* Address indicating an error return.  */
#define IP_ADDR_NONE ((ip_addr_t)0xffffffff)
/* Dummy address for source of ICMPv6 errors converted to IPv4 (RFC
   7600).  */
#define IP_ADDR_DUMMY ((ip_addr_t)0xc0000008)

/* Network number for local host loopback.  */
#define IN_LOOPBACKNET 127
/* Address to loopback in software to local host.  */
#ifndef IP_ADDR_LOOPBACK
#define IP_ADDR_LOOPBACK ((ip_addr_t)0x7f000001) /* Inet 127.0.0.1.  */
#endif

/* Defines for Multicast IP_ADDR.  */
#define IP_ADDR_UNSPEC_GROUP ((ip_addr_t)0xe0000000)	  /* 224.0.0.0 */
#define IP_ADDR_ALLHOSTS_GROUP ((ip_addr_t)0xe0000001)	  /* 224.0.0.1 */
#define IP_ADDR_ALLRTRS_GROUP ((ip_addr_t)0xe0000002)	  /* 224.0.0.2 */
#define IP_ADDR_ALLSNOOPERS_GROUP ((ip_addr_t)0xe000006a) /* 224.0.0.106 */
#define IP_ADDR_MAX_LOCAL_GROUP ((ip_addr_t)0xe00000ff)	  /* 224.0.0.255 */

/* IP tos */
#define IPV4_TOS_TOS_MASK 0x1E
#define IPV4_TOS_TOS(tos) ((tos) & IPTOS_TOS_MASK)
#define IPV4_TOS_LOWDELAY 0x10
#define IPV4_TOS_THROUGHPUT 0x08
#define IPV4_TOS_RELIABILITY 0x04
#define IPV4_TOS_MINCOST 0x02

/* IP flags. */
#define IPV4_CE 0x8000	   /* Flag: "Congestion"		*/
#define IPV4_DF 0x4000	   /* Flag: "Don't Fragment"	*/
#define IPV4_MF 0x2000	   /* Flag: "More Fragments"	*/
#define IPV4_OFFSET 0x1FFF /* "Fragment Offset" part	*/

#define ipv4_hdr_get_hdr_len(ip_hdr_ptr) ((ip_hdr_ptr)->ihl * 4)
#define ipv4_hdr_get_tos(ip_hdr_ptr) ((ip_hdr_ptr)->tos)
#define ipv4_hdr_get_tot_len(ip_hdr_ptr) (anos_ntohs((ip_hdr_ptr)->tot_len))
#define ipv4_hdr_get_id(ip_hdr_ptr) (anos_ntohs((ip_hdr_ptr)->id))
#define ipv4_hdr_get_frag_offset(ip_hdr_ptr) (anos_ntohs((ip_hdr_ptr)->frag_offset))
#define ipv4_hdr_get_ttl(ip_hdr_ptr) ((ip_hdr_ptr)->ttl)
#define ipv4_hdr_get_protocol(ip_hdr_ptr) ((ip_hdr_ptr)->protocol)
#define ipv4_hdr_get_chksum(ip_hdr_ptr) (anos_ntohs((ip_hdr_ptr)->chk_sum))
#define ipv4_hdr_get_src_addr(ip_hdr_ptr) (anos_ntohs((ip_hdr_ptr)->src_addr))
#define ipv4_hdr_get_dest_addr(ip_hdr_ptr) (anos_ntohs((ip_hdr_ptr)->dest_addr))

// host byte order
#define ipv4_addr_is_equal(addr1, addr2) ((ip_addr_t)(addr1) == (ip_addr_t)(addr2))
#define ipv4_is_loopback(addr_le) (((addr_le) & 0xff000000) == 0x7f000000)
#define ipv4_is_multicast(addr_le) (((addr_le) & 0xf0000000) == 0xe0000000)
#define ipv4_is_local_multicast(addr_le) (((addr_le) & 0xffffff00) == 0xe0000000)
#define ipv4_is_broadcast(addr_le) ((addr_le) == IP_ADDR_BROADCAST)
#define ipv4_is_all_snoopers(addr_le) ((addr_le) == IP_ADDR_ALLSNOOPERS_GROUP)
#define ipv4_is_zeronet(addr_le) ((addr_le) == 0)
/* Special-Use IPv4 Addresses (RFC3330) */
#define ipv4_is_private_10(addr_le) (((addr_le) & 0xff000000) == 0x0a000000)
#define ipv4_is_private_172(addr_le) (((addr_le) & 0xfff00000) == 0xac100000)
#define ipv4_is_private_192(addr_le) (((addr_le) & 0xffff0000) == 0xc0a80000)
#define ipv4_is_linklocal_169(addr_le) (((addr_le) & 0xffff0000) == 0xa9fe0000)
#define ipv4_is_anycast_6to4(addr_le) (((addr_le) & 0xffffff00) == 0xc0586300)
#define ipv4_is_test_192(addr_le) (((addr_le) & 0xffffff00) == 0xc0000200)
#define ipv4_is_test_198(addr_le) (((addr_le) & 0xfffe0000) == 0xc6120000)

	typedef uint32_t ip_addr_t;
	/*-------------------------------------------------------*\
						Enum/Union/Struct
	\*-------------------------------------------------------*/
	// IPV4头
	struct ip4_hdr
	{
		/* version / header length */
		uint8_t ihl : 4;
		uint8_t version : 4;
		/* type of service */
		uint8_t tos;
		/* total length */
		uint16_t tot_len;
		/* identification */
		uint16_t id;
		/* fragment offset field */
		uint16_t frag_offset;
		/* time to live */
		uint8_t ttl;
		/* protocol*/
		uint8_t protocol;
		/* checksum */
		uint16_t chk_sum;
		/* source and destination IP addresses */
		ip_addr_t src_addr;
		ip_addr_t dest_addr;
		/* not support options temporary */
	} __anos_packed; // 20 bytes
	typedef struct ip4_hdr ipv4_hdr_t;

	/* IPv4地址配置 */
	typedef struct
	{
		ip_addr_t m_in4_addr;  // IPv4地址
		ip_addr_t m_netmask;   // 子网掩码
		ip_addr_t m_broadcast; // 广播地址
	} anos_in4_config_t;

	ANOS_INLINE ipv4_is_fragment(const ipv4_hdr_t *ipv4_hdr_ptr)
	{
		return (ipv4_hdr_ptr->frag_offset & anos_htons(IPV4_MF | IPV4_OFFSET)) != 0;
	}

	struct route_entry
	{
		// anos_netdevd_t *netdev_ptr;

		/* IPv4 address */
		ip_addr_t ip_addr;
		/* Subnet mask */
		ip_addr_t netmask;
		/* Gateway address */
		ip_addr_t gateway;

		anos_list_t route_node;
	} __anos_align(4);
	typedef struct route_entry route_entry_t;

	// struct ipv4_pcb
	// {
	//     /* ip addresses in network byte order */
	//     union
	//     {
	//         ip_addr_t ip4;
	//         ipv6_addr_t ip6;
	//     } local_ip;
	//     union
	//     {
	//         ip_addr_t ip4;
	//         ipv6_addr_t ip6;
	//     } remote_ip;
	//     /* Socket options */
	//     uint8_t socket_opt;
	//     /* Type Of Service */
	//     uint8_t tos;
	//     /* Time To Live */
	//     uint8_t ttl;
	// };
	// typedef struct ipv4_pcb ipv4_pcb_t;

	/*-------------------------------------------------------*\
				Referential function definition
	\*-------------------------------------------------------*/

	extern void Ipv4_Init();
	extern anos_err_t Ipv4_Aton(const uint8_t *ip_string, ip_addr_t *ip_addr_be);
	extern uint8_t *Ipv4_Ntoa(const ip_addr_t *ip_addr_be);
	extern anos_err_t Ipv4_Atoh(const uint8_t *ip_string, ip_addr_t *ip_addr_le);
	extern uint8_t *Ipv4_Htoa(ip_addr_t *ip_addr_le);
	
#ifdef __cplusplus // Compatible C++
}
#endif
#endif // endif __NETWORK_IPV4_IPv4_H__

/*-------------------------------------------------------*\
					Example Helper
\*-------------------------------------------------------*/

/* Documents for direct replication */

/*
 * name:/
 * des:/
 * how2use:/
 * other:/
 */
/*
...
*/

// void ipv4_init();
// anos_err_t ipv4_aton(const uint8_t *ip_string, ip_addr_t *ip_addr_be);
// uint8_t *ipv4_ntoa(const ip_addr_t *ip_addr_be);
// anos_err_t ipv4_atoh(const uint8_t *ip_string, ip_addr_t *ip_addr_le);
// uint8_t *ipv4_htoa(ip_addr_t *ip_addr_le);

// /**
//  * @brief
//  *
//  * @param pbuf_ptr
//  * @return anos_err_t
//  */
// anos_err_t ipv4_receive(anos_pktd_t *pbuf_ptr);

// /**
//  * @brief
//  *
//  * @param pbuf_ptr
//  * @param ttl
//  * @param protocol
//  * @param src_ip
//  * @param dest_ip
//  * @return anos_err_t
//  */
// anos_err_t ipv4_transmit(anos_pktd_t *pbuf_ptr,
//                         uint8_t ttl,
//                         uint8_t protocol,
//                         ip_addr_t src_ip,
//                         ip_addr_t dest_ip);

// /*
//  * 	Fold a partial checksum without adding pseudo headers
//  */
// static inline uint16_t csum_fold(nos_u32_t sum)
// {
//     __asm__(
//         "add	%0, %1, %1, ror #16	@ csum_fold"
//         : "=r"(sum)
//         : "r"(sum)
//         : "cc");
//     return (uint16_t)(~(nos_u32_t)sum >> 16);
// }

// /*
//  *	This is a version of ip_compute_csum() optimized for IP headers,
//  *	which always checksum on 4 octet boundaries.
//  */
// static inline uint16_t ip_fast_csum(const void *iph, nos_u32_t ihl)
// {
//     nos_u32_t tmp1;
//     nos_u32_t sum;

//     __asm__ volatile(
//         "ldr	%0, [%1], #4		@ ip_fast_csum		\n\r\
// 	ldr	%3, [%1], #4					\n\r\
// 	sub	%2, %2, #5					\n\r\
// 	adds	%0, %0, %3					\n\r\
// 	ldr	%3, [%1], #4					\n\r\
// 	adcs	%0, %0, %3					\n\r\
// 	ldr	%3, [%1], #4					\n\r\
// 1:	adcs	%0, %0, %3					\n\r\
// 	ldr	%3, [%1], #4					\n\r\
// 	tst	%2, #15			@ do this carefully	\n\r\
// 	subne	%2, %2, #1		@ without destroying	\n\r\
// 	bne	1b			@ the carry flag	\n\r\
// 	adcs	%0, %0, %3					\n\r\
// 	adc	%0, %0, #0"
//         : "=r"(sum), "=r"(iph), "=r"(ihl), "=r"(tmp1)
//         : "1"(iph), "2"(ihl)
//         : "cc", "memory");
//     return csum_fold(sum);
// }
