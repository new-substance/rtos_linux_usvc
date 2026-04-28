//--------------------------------------------------------------------------------
/* //-----------------------------------------------------------------------------
 * Organization: XDU				    ██████╗██╗  ██╗███████╗██╗███████╗██████╗
 * Engineer: Chsier                    ██╔════╝██║  ██║██╔════╝██║██╔════╝██╔══██╗
 * E-mail: 1481154662@qq.com           ██║     ███████║███████╗██║█████╗  ██████╔╝
 * Cnblogs: www.cnblogs.com/chsier     ██║     ██╔══██║╚════██║██║██╔══╝  ██╔══██╗
 *                                     ╚██████╗██║  ██║███████║██║███████╗██║  ██║
 * Create Date: 25-03-07 12:41:09
 * File Name: ipv6.h
 * Module Name: ipv6定义
 * Target Devices: *
 * Tool Versions: VScode
 *
 * Versions | Modify
 * ------------------
 * v-alpha  | 25-03-07
 * ------------------
 * Description:
 *
 *
 */
//-----------------------------------------------------------------------------
//---------------------------------------------------------------------------------

#ifndef __IPV6DEF_H_PROTECT
#define __IPV6DEF_H_PROTECT

/*---------------------------*\
		   Include
\*---------------------------*/
#include "anosdef.h"
#include "anosnetdef.h"
#include "ipv4.h"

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

#define IEEE80211_NETDEV_DEST_IPV6 "2001:4567:1111:10::4567"	// 目的ipv6地址
#define IEEE80211_NETDEV_GATEWAY_IPV6 "2001:4567:1111:20::0123" // 网关ipv6地址
#define ETH_IPV6 "2001:20:3333:1::1"
#define ETH_REMOTE_IPV6 "2001:20:3333:2::2"

	extern struct avl_tree routingtree;

#define IPV6_HDR_LEN sizeof(ipv6_hdr_t)
#define ANOS_IPV6_ADDR_MAXLEN (16U)

#define IPV6_MIN_MTU 68 /* RFC 791 */
#define IPV6_DEFAULT_TTL 255
#define IPV6_PREFIX_LEN 60
#define IPV6_MAX_PREFIX_LEN 128

// ipv6头中next_hdr字段常见值
#define IPV6_NEXTH_HOPBYHOP 0
#define IPV6_NEXTH_TCP 6
#define IPV6_NEXTH_UDP 17
#define IPV6_NEXTH_ENCAPS 41
#define IPV6_NEXTH_ROUTING 43
#define IPV6_NEXTH_FRAGMENT 44
#define IPV6_NEXTH_ICMP6 58
#define IPV6_NEXTH_NONE 59
#define IPV6_NEXTH_DESTOPTS 60
#define IPV6_NEXTH_UDPLITE 136

#define xchar(i) ((i) < 10 ? '0' + (i) : 'A' + (i) - 10)

#define ipv6_hdr_get_version(ipv6_hdr_ptr) ((anos_htonl((ipv6_hdr_ptr)->v_tc_fl) >> 28) & 0x0f)
#define ipv6_hdr_get_traffic_class(ipv6_hdr_ptr) ((anos_htonl((ipv6_hdr_ptr)->v_tc_fl) >> 20) & 0xff)
#define ipv6_hdr_get_flow_label(ipv6_hdr_ptr) ((anos_htonl((ipv6_hdr_ptr)->v_tc_fl)) & 0x000fffff)
#define ipv6_hdr_get_hdr_plen(ipv6_hdr_ptr) ((anos_htons((ipv6_hdr_ptr)->plen)))
#define ipv6_hdr_get_next_hdr(ipv6_hdr_ptr) ((ipv6_hdr_ptr)->next_hdr)
#define ipv6_hdr_get_hop_lim(ipv6_hdr_ptr) ((ipv6_hdr_ptr)->hop_lim)
#define ipv6_hdr_get_src_addr(ipv6_hdr_ptr) ((ipv6_hdr_ptr)->src_addr)
#define ipv6_hdr_get_dest_addr(ipv6_hdr_ptr) ((ipv6_hdr_ptr)->dest_addr)

// set v_tc_fl
#define IPV6_VTCFL_SET(hdr, v, tc, fl) (hdr)->v_tc_fl = (anos_htonl((((uint32_t)(v)) << 28) | (((uint32_t)(tc)) << 20) | (fl)))
/** Copy IPv6 address - faster than ip6_addr_set: no NULL check */
#define ipv6_addr_copy(dest, src)       \
	do                                  \
	{                                   \
		(dest).addr[0] = (src).addr[0]; \
		(dest).addr[1] = (src).addr[1]; \
		(dest).addr[2] = (src).addr[2]; \
		(dest).addr[3] = (src).addr[3]; \
	} while (0)

#define ipv6_addr_isany_val(ip6addr_ptr) ((((ipv6_addr_t *)(ip6addr_ptr))->addr[0] == 0) && \
										  (((ipv6_addr_t *)(ip6addr_ptr))->addr[1] == 0) && \
										  (((ipv6_addr_t *)(ip6addr_ptr))->addr[2] == 0) && \
										  (((ipv6_addr_t *)(ip6addr_ptr))->addr[3] == 0))

// host byte order
#define ipv6_addr_is_equal(addr1_ptr, addr2_ptr) ((((ipv6_addr_t *)(addr1_ptr))->addr[0] == ((ipv6_addr_t *)(addr2_ptr))->addr[0]) && \
												  (((ipv6_addr_t *)(addr1_ptr))->addr[1] == ((ipv6_addr_t *)(addr2_ptr))->addr[1]) && \
												  (((ipv6_addr_t *)(addr1_ptr))->addr[2] == ((ipv6_addr_t *)(addr2_ptr))->addr[2]) && \
												  (((ipv6_addr_t *)(addr1_ptr))->addr[3] == ((ipv6_addr_t *)(addr2_ptr))->addr[3]))

// olsr ipv6地址比较
#define olsr_ipv6_addr_is_equal(addr1_ptr, addr2_ptr) ((((union olsr_ip_addr *)(addr1_ptr))->v6.u.Word[0] == ((union olsr_ip_addr *)(addr2_ptr))->v6.u.Word[0]) && \
													   (((union olsr_ip_addr *)(addr1_ptr))->v6.u.Word[1] == ((union olsr_ip_addr *)(addr2_ptr))->v6.u.Word[1]) && \
													   (((union olsr_ip_addr *)(addr1_ptr))->v6.u.Word[2] == ((union olsr_ip_addr *)(addr2_ptr))->v6.u.Word[2]) && \
													   (((union olsr_ip_addr *)(addr1_ptr))->v6.u.Word[3] == ((union olsr_ip_addr *)(addr2_ptr))->v6.u.Word[3]) && \
													   (((union olsr_ip_addr *)(addr1_ptr))->v6.u.Word[4] == ((union olsr_ip_addr *)(addr2_ptr))->v6.u.Word[4]) && \
													   (((union olsr_ip_addr *)(addr1_ptr))->v6.u.Word[5] == ((union olsr_ip_addr *)(addr2_ptr))->v6.u.Word[5]) && \
													   (((union olsr_ip_addr *)(addr1_ptr))->v6.u.Word[6] == ((union olsr_ip_addr *)(addr2_ptr))->v6.u.Word[6]) && \
													   (((union olsr_ip_addr *)(addr1_ptr))->v6.u.Word[7] == ((union olsr_ip_addr *)(addr2_ptr))->v6.u.Word[7]))

// 老版比较前64位
//  #define ipv6_network_is_equal(addr1, addr2) ( ((addr1)->addr[0] == (addr2)->addr[0]) && \
//                                              ((addr1)->addr[1] == (addr2)->addr[1]))

// n<=128,比较两个ipv6地址前n位是否相等
#define ipv6_prefix_is_equal(addr1_ptr, addr2_ptr, n)                  \
	({                                                                 \
		int32_t __full_words = (n) / 32;                               \
		int32_t __remaining_bits = (n) % 32;                           \
		int32_t __equal = 1;                                           \
		for (int32_t i = 0; i < __full_words; i++)                     \
		{                                                              \
			__equal &= ((addr1_ptr)->addr[i] == (addr2_ptr)->addr[i]); \
		}                                                              \
		if (__remaining_bits > 0 && __equal)                           \
		{                                                              \
			uint32_t __mask = 0xFFFFFFFF << (32 - __remaining_bits);   \
			__equal &= (((addr1_ptr)->addr[__full_words] & __mask) ==  \
						((addr2_ptr)->addr[__full_words] & __mask));   \
		}                                                              \
		__equal;                                                       \
	})

/* 判断是否为全球单播地址 (2000::/3) */
#define ipv6_addr_is_global(ip6addr_ptr) (((ip6addr_ptr)->addr[0] & anos_htonl(0xe0000000UL)) == anos_htonl(0x20000000UL))

/* 判断是否为链路本地地址 (fe80::/10) */
#define ipv6_addr_is_linklocal(ip6addr_ptr) (((ip6addr_ptr)->addr[0] & anos_htonl(0xffc00000UL)) == anos_htonl(0xfe800000UL))

/* 判断是否为站点本地地址 (fec0::/10,已废弃) */
#define ipv6_addr_is_sitelocal(ip6addr_ptr) (((ip6addr_ptr)->addr[0] & anos_htonl(0xffc00000UL)) == anos_htonl(0xfec00000UL))

/* 判断是否为唯一本地地址 (fc00::/7) */
#define ipv6_addr_is_uniquelocal(ip6addr_ptr) (((ip6addr_ptr)->addr[0] & anos_htonl(0xfe000000UL)) == anos_htonl(0xfc000000UL))

/* 判断是否为多播地址 (ff00::/8) */
#define ipv6_addr_is_multicast(ip6addr_ptr) (((ip6addr_ptr)->addr[0] & anos_htonl(0xff000000)) == anos_htonl(0xff000000))

// 判断是否是olsr包的组播地址
#define ipv6_addr_is_olsr_multicast(ip6addr_ptr)           \
	(((ip6addr_ptr)->addr[0] == anos_htonl(0xFF020000)) && \
	 ((ip6addr_ptr)->addr[1] == anos_htonl(0x00000000)) && \
	 ((ip6addr_ptr)->addr[2] == anos_htonl(0x00000000)) && \
	 ((ip6addr_ptr)->addr[3] == anos_htonl(0x0000006D)))

/* 判断是否为接口本地全节点多播地址 (ff01::1) */
#define ipv6_addr_isallnodes_iflocal(ip6addr_ptr) (((ip6addr_ptr)->addr[0] == anos_htonl(0xff010000UL)) && \
												   ((ip6addr_ptr)->addr[1] == 0UL) &&                      \
												   ((ip6addr_ptr)->addr[2] == 0UL) &&                      \
												   ((ip6addr_ptr)->addr[3] == anos_htonl(0x00000001UL)))

/* 判断是否为链路本地全节点多播地址 (ff02::1) */
#define ipv6_addr_isallnodes_linklocal(ip6addr_ptr) (((ip6addr_ptr)->addr[0] == anos_htonl(0xff020000UL)) && \
													 ((ip6addr_ptr)->addr[1] == 0UL) &&                      \
													 ((ip6addr_ptr)->addr[2] == 0UL) &&                      \
													 ((ip6addr_ptr)->addr[3] == anos_htonl(0x00000001UL)))

/* 判断是否为回环地址 (::1) */
#define ipv6_addr_is_loopback(ip6addr_ptr) (((ip6addr_ptr)->addr[0] == 0UL) && \
											((ip6addr_ptr)->addr[1] == 0UL) && \
											((ip6addr_ptr)->addr[2] == 0UL) && \
											((ip6addr_ptr)->addr[3] == anos_htonl(0x00000001UL)))

/* 判断是否为 IPv4 映射地址 (::ffff:0.0.0.0/96) */
#define ipv6_addr_is_v4_to_v6(ip6addr_ptr) (((ip6addr_ptr)->addr[0] == 0) && ((ip6addr_ptr)->addr[1] == 0) && (((ip6addr_ptr)->addr[2]) == anos_htonl(0x0000FFFFUL)))

/* 判断是否为请求节点多播地址 (ff02::1:ff00:0/104) */
#define ipv6_addr_is_solicited_node(ip6addr_ptr) (((ip6addr_ptr)->addr[0] == anos_htonl(0xff020000UL)) && \
												  ((ip6addr_ptr)->addr[2] == anos_htonl(0x00000001UL)) && \
												  (((ip6addr_ptr)->addr[3] & anos_htonl(0xff000000UL)) == anos_htonl(0xff000000UL)))

/* 判断是否为全零地址 (::) */
#define ipv6_is_zero(ip6addr_ptr) (((ip6addr_ptr)->addr[0] == 0UL) && \
								   ((ip6addr_ptr)->addr[1] == 0UL) && \
								   ((ip6addr_ptr)->addr[2] == 0UL) && \
								   ((ip6addr_ptr)->addr[3] == 0UL))

/* 快速复制 IPv6 地址(无 空指针 检查) */
#define ipv6_addr_copy_unsafety(f_destV6Addr_ptr, f_srcV6Addr_ptr)                                  \
	do                                                                                              \
	{                                                                                               \
		((ipv6_addr_t *)(f_destV6Addr_ptr))->addr[0] = ((ipv6_addr_t *)(f_srcV6Addr_ptr))->addr[0]; \
		((ipv6_addr_t *)(f_destV6Addr_ptr))->addr[1] = ((ipv6_addr_t *)(f_srcV6Addr_ptr))->addr[1]; \
		((ipv6_addr_t *)(f_destV6Addr_ptr))->addr[2] = ((ipv6_addr_t *)(f_srcV6Addr_ptr))->addr[2]; \
		((ipv6_addr_t *)(f_destV6Addr_ptr))->addr[3] = ((ipv6_addr_t *)(f_srcV6Addr_ptr))->addr[3]; \
	} while (0)

/* 安全复制 IPv6 地址(检查 src 是否为 空指针) */
#define ipv6_addr_set_safety(dest_ptr, src_ptr)                                \
	do                                                                         \
	{                                                                          \
		(dest_ptr)->addr[0] = (src_ptr) == ANOS_NULL ? 0 : (src_ptr)->addr[0]; \
		(dest_ptr)->addr[1] = (src_ptr) == ANOS_NULL ? 0 : (src_ptr)->addr[1]; \
		(dest_ptr)->addr[2] = (src_ptr) == ANOS_NULL ? 0 : (src_ptr)->addr[2]; \
		(dest_ptr)->addr[3] = (src_ptr) == ANOS_NULL ? 0 : (src_ptr)->addr[3]; \
	} while (0)

/* 将地址置为全零 */
#define ipv6_addr_set_zero(ip6addr_ptr)              \
	do                                               \
	{                                                \
		((ipv6_addr_t *)(ip6addr_ptr))->addr[0] = 0; \
		((ipv6_addr_t *)(ip6addr_ptr))->addr[1] = 0; \
		((ipv6_addr_t *)(ip6addr_ptr))->addr[2] = 0; \
		((ipv6_addr_t *)(ip6addr_ptr))->addr[3] = 0; \
	} while (0)

/* 设置为 IPv6 "any" 地址 (::) */
#define ipv6_addr_set_any(ip6addr_ptr) \
	ipv6_addr_set_zero(ip6addr_ptr)

/* 设置为 IPv6 回环地址 (::1) */
#define ipv6_addr_set_loopback(ip6addr_ptr)                \
	do                                                     \
	{                                                      \
		(ip6addr_ptr)->addr[0] = 0;                        \
		(ip6addr_ptr)->addr[1] = 0;                        \
		(ip6addr_ptr)->addr[2] = 0;                        \
		(ip6addr_ptr)->addr[3] = anos_htonl(0x00000001UL); \
	} while (0)

/* 安全将src从主机字节序转换到网络字节序复制给dest,src不改变 */
#define ipv6_addr_set_hton(dest_ptr, src_ptr)                                              \
	do                                                                                     \
	{                                                                                      \
		(dest_ptr)->addr[0] = (src_ptr) == ANOS_NULL ? 0 : anos_htonl((src_ptr)->addr[0]); \
		(dest_ptr)->addr[1] = (src_ptr) == ANOS_NULL ? 0 : anos_htonl((src_ptr)->addr[1]); \
		(dest_ptr)->addr[2] = (src_ptr) == ANOS_NULL ? 0 : anos_htonl((src_ptr)->addr[2]); \
		(dest_ptr)->addr[3] = (src_ptr) == ANOS_NULL ? 0 : anos_htonl((src_ptr)->addr[3]); \
	} while

// 取pkt的v6头
#define pkt_buf_get_ipv6_hdr(f_pbuf_ptr) ((f_pbuf_ptr)->mu_ipHdr_ptr.m_ipv6Hdr_ptr)

	/*-------------------------------------------------------*\
						   Enum/Union/Struct
	\*-------------------------------------------------------*/

	/**
	 * @brief ascll码对应的二进制IPv6地址(已经转换为二进制并已经转换为网络字节序)
	 * @note addr[0]表示网络字节序的ipv6地址的0-31位,addr[1] addr[2] addr[3]以此类推
	 */
	typedef struct
	{
		uint32_t addr[4];
	} ipv6_addr_t;

	/**
	 * @brief IPv6头
	 * @param v_tc_fl 头的version traffic及flow label字段
	 * @param plen 头的负载长度(不包含ipv6头长度)
	 * @param next_hdr 下一层头的类型
	 * @param hop_lim 跳数限制
	 * @param src_addr 源ipv6地址
	 * @param dest_addr 目的ipv6地址
	 * @note
	 */
	typedef struct
	{
		uint32_t v_tc_fl;
		uint16_t plen;
		uint8_t next_hdr;
		uint8_t hop_lim;
		ipv6_addr_t src_addr;
		ipv6_addr_t dest_addr;
	} __anos_packed ipv6_hdr_t; // 40 bytes

	/* IPv6地址配置(支持多地址) */
	typedef struct anos_in6_config anos_in6_config_t;

	// IPv6地址配置(续)
	struct anos_in6_config
	{
		ipv6_addr_t m_in6_addr;				 // IPv6地址
		uint8_t m_prefixLen;				 // 前缀长度
		anos_in6_config_t *m_nextConfig_ptr; // 指向下一个地址
	};

	/**
	 * @brief ip pcb
	 * @param local_ip 本地ip地址
	 * @param remote_ip 远端ip地址
	 * @param socket_opt socket
	 * @param tos 服务类型
	 * @param ttl 跳数
	 * @note
	 */
	struct ip_pcb
	{
		/* ip addresses in network byte order */
		union
		{
			ip_addr_t ip4;
			ipv6_addr_t ip6;
		} local_ip;
		union
		{
			ip_addr_t ip4;
			ipv6_addr_t ip6;
		} remote_ip;
		/* Socket options */
		uint8_t socket_opt;
		/* Type Of Service */
		uint8_t tos;
		/* Time To Live */
		uint8_t ttl;
	};
	typedef struct ip_pcb ip_pcb_t;

	/*-------------------------------------------------------*\
				 Referential function definition
	\*-------------------------------------------------------*/
	extern anos_err_t Ipv6_Addr_Aton(const char *cp, ipv6_addr_t *addr);
	extern uint8_t *Ipv6_Addr_Ntoa_Unsafe(const ipv6_addr_t *addr);
	extern uint8_t *Ipv6_Addr_Ntoa_Safe(const ipv6_addr_t *addr, uint8_t *buf, uint32_t buflen);

	extern void ipv6_init_routing_table();
	extern void anos_ip_add_route();
	extern void ip_alloc_add_rt_entry(const ipv6_addr_t *dest_addr, uint8_t prefix_len, const ipv6_addr_t *gateway_addr);
	extern void ipv6_delete_rt_entry(ipv6_addr_t *dest_addr, ipv6_addr_t *gateway_addr);

	// extern void ipv6_hna_deliver(anos_netdevd_t *netdev_ptr);

#ifdef __cplusplus // Compatible C++
}
#endif
#endif /* __NETWORK_IPV6_H__ */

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