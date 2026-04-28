/*---------------------------*\
			Include
\*---------------------------*/
#include "ipv4_transceiver.h"
#include "anosnet_transceiver_test.h"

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
#define DEBUG_LOCAL_LOG_OUTPUT 1
#if (DEBUG_LOCAL_LOG_OUTPUT == 1)
#define LOCAL_PRINTF LOG_PRINTF
#else
#define LOCAL_PRINTF
#endif
	/*-------------------------------------------------------*\
						  Static PV
	\*-------------------------------------------------------*/
	/////////////////////////////////output/////////////////////////////////////////////////////////
	// temp test
	static uint8_t gl_dest_ip_match_mac_addr[ANOS_HIGH_MAC_ADDR_MAXLEN] = {0xaa, 0xaa, 0xaa, 0xff, 0xcf, 0xd2};

	/////////////////////////////////input/////////////////////////////////////////////////////////
	static uint8_t gl_dest_ip_match_80211_mac_addr[ANOS_HIGH_MAC_ADDR_MAXLEN] = {0x12, 0xaa, 0x34, 0xfe, 0x45, 0x98};
	static uint8_t gl_dest_ip_match_eth_mac_addr[ANOS_HIGH_MAC_ADDR_MAXLEN] = {0x00, 0xE0, 0x70, 0xEB, 0x3D, 0xF2};
	/*-------------------------------------------------------*\
					Static fun declaration
	\*-------------------------------------------------------*/
	////////////////////////////////////output////////////////////////////////////////////////////
	static inline uint16_t csum_fold(uint32_t sum);
	ANOS_INLINE uint16_t ip_fast_csum(const void *iph, uint32_t ihl);
	static void ipv4_send_check(ipv4_hdr_t *ipv4_hdr_ptr);
	static anos_err_t ipv4_transmit_core(anos_pktd_t *f_pbuf_ptr,
										 uint8_t ttl,
										 uint8_t protocol,
										 ip_addr_t src_ip,
										 ip_addr_t dest_ip);
	////////////////////////////////////input////////////////////////////////////////////////////
	static void ipv4_local_deliver(anos_pktd_t *f_pbuf_ptr);
	static void ipv4_receive_core(anos_pktd_t *f_pbuf_ptr);
	/*-------------------------------------------------------*\
					Static function body
	\*-------------------------------------------------------*/

	////////////////////////////////////output////////////////////////////////////////////////////
	/*
	 * 	Fold a partial checksum without adding pseudo headers
	 */
	ANOS_INLINE uint16_t csum_fold(uint32_t sum)
	{
		__asm__(
			"add	%0, %1, %1, ror #16	@ csum_fold"
			: "=r"(sum)
			: "r"(sum)
			: "cc");
		return (uint16_t)(~(uint32_t)sum >> 16);
	}

	/*
	 *	This is a version of ip_compute_csum() optimized for IP headers,
	 *	which always checksum on 4 octet boundaries.
	 */
	ANOS_INLINE uint16_t ip_fast_csum(const void *iph, uint32_t ihl)
	{
		uint32_t tmp1;
		uint32_t sum;

		__asm__ volatile(
			"ldr	%0, [%1], #4		@ ip_fast_csum		\n\r\
	ldr	%3, [%1], #4					\n\r\
	sub	%2, %2, #5					\n\r\
	adds	%0, %0, %3					\n\r\
	ldr	%3, [%1], #4					\n\r\
	adcs	%0, %0, %3					\n\r\
	ldr	%3, [%1], #4					\n\r\
1:	adcs	%0, %0, %3					\n\r\
	ldr	%3, [%1], #4					\n\r\
	tst	%2, #15			@ do this carefully	\n\r\
	subne	%2, %2, #1		@ without destroying	\n\r\
	bne	1b			@ the carry flag	\n\r\
	adcs	%0, %0, %3					\n\r\
	adc	%0, %0, #0"
			: "=r"(sum), "=r"(iph), "=r"(ihl), "=r"(tmp1)
			: "1"(iph), "2"(ihl)
			: "cc", "memory");
		return csum_fold(sum);
	}

	/* Generate a checksum for an outgoing IP datagram. */
	/**
	 * @brief 填充校验和字段
	 * @param ipv4_hdr_ptr ipv4头指针
	 * @note 计算校验和并填充ipv4头指针所指向的校验和字段
	 */
	static void ipv4_send_check(ipv4_hdr_t *ipv4_hdr_ptr)
	{
		ipv4_hdr_ptr->chk_sum = 0;
		ipv4_hdr_ptr->chk_sum = ip_fast_csum((uint8_t *)ipv4_hdr_ptr, ipv4_hdr_ptr->ihl);
	}

	/**
	 * @brief ipv4核心输出函数
	 *
	 * @param f_pbuf_ptr 要发送的pkt指针
	 * @param ttl ipv4 ttl
	 * @param protocol ipv4协议字段
	 * @param src_ip 源ipv4地址
	 * @param dest_ip 目的ipv4地址
	 * @return anos_err_t
	 * @note 封装pkt包的ipv4头,并向下层协议发送
	 */
	static anos_err_t ipv4_transmit_core(anos_pktd_t *f_pbuf_ptr,
										 uint8_t ttl,
										 uint8_t protocol,
										 ip_addr_t src_ip,
										 ip_addr_t dest_ip)
	{
		ipv4_hdr_t *ipv4_hdr_ptr;
		anos_netdevd_t *tmp_netdev_ptr;
		anos_netdevd_t *tx_netdev_ptr = ANOS_NULL;
		uint8_t *dest_mac_addr;
		anos_err_t err;
		uint16_t tmpLen;

		if (__anos_unlikely(!f_pbuf_ptr))
			return ANOS_ERROR;

		// pkt_buf_add_header(f_pbuf_ptr, IP_HDR_LEN);
		tmpLen = anos_htons(IPV4_HDR_LEN + f_pbuf_ptr->m_apploadLen);
		ipv4_hdr_ptr = f_pbuf_ptr->mu_ipHdr_ptr.m_ipv4Hdr_ptr;

		pktgen_net_ipv4_set_version(f_pbuf_ptr, 4);
		pktgen_net_ipv4_set_ihl(f_pbuf_ptr, IPV4_HDR_LEN / 4);
		pktgen_net_ipv4_set_tos(f_pbuf_ptr, 0);
		pktgen_net_ipv4_set_tot_len(f_pbuf_ptr, tmpLen);
		pktgen_net_ipv4_set_ttl(f_pbuf_ptr, ttl);
		pktgen_net_ipv4_set_protocol(f_pbuf_ptr, protocol);
		pktgen_net_ipv4_set_src_addr(f_pbuf_ptr, anos_htonl(src_ip));
		pktgen_net_ipv4_set_dest_addr(f_pbuf_ptr, anos_htonl(dest_ip));
		pktgen_net_ipv4_set_frag_offset(f_pbuf_ptr, anos_htons(IPV4_DF));
		ipv4_send_check(ipv4_hdr_ptr);

		// if src_ip is any, now need to fill with proper addr
		if (ipv4_is_zeronet(src_ip))
		{
			// route
			// this is an example below
			_creat_irqstatus();
			_save_irqstatus();
			// netdev_for_each(tmp_netdev_ptr)
			// {
			//     if (tmp_netdev_ptr->netmask == (dest_ip & IN_CLASSC_NET_MASK))
			//     {
			//         src_ip = tmp_netdev_ptr->ip_addr;
			//         tx_netdev_ptr = tmp_netdev_ptr;
			//         break;
			//     }
			// }
			_restore_irqstatus();
		}
		else
		{
			_creat_irqstatus();
			_save_irqstatus();
			// netdev_for_each(tmp_netdev_ptr)
			// {
			//     if (ipv4_addr_is_equal(tmp_netdev_ptr->ip_addr, src_ip))
			//     {
			//         tx_netdev_ptr = tmp_netdev_ptr;
			//     }
			// }
			_restore_irqstatus();
		}

		// if (!tx_netdev_ptr)
		// {
		//     LOCAL_PRINTF("ERR:ipv4_transmit_core:no proper netdev has been found to tx.\n\r");
		//     return ANOS_ERROR;
		// }

		// 测试时用
		//		ANOS_Transceiver_v4_Output(f_pbuf_ptr);
		return ANOS_EOK;
		//

		// lookup arp table to find mac addr accordingly
		switch (tx_netdev_ptr->m_type)
		{
		case e_type_ieee802:

			// if (!mix_access_bss_xmit_data(f_pbuf_ptr, gl_dest_ip_match_mac_addr))
			// {
			//     LOCAL_PRINTF("xmit data successfully\n\r");
			//     return ANOS_EOK;
			// }
			break;

		case e_type_ether:
			// err = ethernet_output(f_pbuf_ptr, gl_dest_ip_match_mac_addr, ETHTYPE_IP);
			// return err;
			break;

		default:
			break;
		}
		ANOS_Pktd_Free_ItMask(f_pbuf_ptr);
		LOCAL_PRINTF("ERR:ipv4_transmit_core:ipv4_output:drop a pkt!\n\r");
		return ANOS_ERROR;
	}

	////////////////////////////////////input/////////////////////////////////////////////////////

	/**
	 * @brief ipv4向上层协议传递函数
	 * @param f_pbuf_ptr 要接收的pkt指针
	 * @note
	 */
	static void ipv4_local_deliver(anos_pktd_t *f_pbuf_ptr)
	{
		ipv4_hdr_t *ipv4_hdr_ptr;

		ipv4_hdr_ptr = f_pbuf_ptr->mu_ipHdr_ptr.m_ipv4Hdr_ptr;
		/*
		 *	Reassemble IP fragments.
		 */
		if (ipv4_is_fragment(ipv4_hdr_ptr))
		{
			// temporary not support ip frag
			goto TAG_NPKTD_V4_Drop;
		}

		switch (ipv4_hdr_get_protocol(ipv4_hdr_ptr))
		{
		case IPPROTO_TCP:
		{
			LOCAL_PRINTF("WAR:ipv4_local_deliver:local tcp pkt.\n\r");
			ANOS_Pktd_Free_ItMask(f_pbuf_ptr);
			return;
			break;
			// return tcp_receive(f_pbuf_ptr);
		}
		case IPPROTO_UDP:
		{
			Udp_Receive_Ipv4(f_pbuf_ptr);
			return;
			break;
		}
		default:
		{
			break;
		}
		}

	TAG_NPKTD_V4_Drop:

		ANOS_Pktd_Free_ItMask(f_pbuf_ptr);
		LOCAL_PRINTF("ERR:ipv4_local_deliver:pkt type wrong!\n\r");
	}

	/**
	 * @brief ipv4接收核心函数
	 * @param f_pbuf_ptr 要接收的ipv4pkt
	 * @note 检查pkt的ipv4头部字段是否合法,若合法,根据相关信息判断是向上层协议层传递还是转发出去
	 */
	static void ipv4_receive_core(anos_pktd_t *f_pbuf_ptr)
	{
		const ipv4_hdr_t *ip_hdr_ptr;
		anos_netdevd_t *netdev_ptr;
		uint16_t len;
		ip_addr_t dest_addr, dest_80211_addr, dest_eth_addr, next_hop_inroute, w_set_next_addr, eth_to_80211_addr, eth_to_80211_addr_net;
		ip_addr_t next_addr, dest_80211_addr_inroute;
		ip_addr_t src_addr;
		ip_addr_t eth_ip, ieee_80211_ip;
		uint8_t *gl_dest_ip_match_mac_addr;
		anos_err_t err;
		struct rt_entry *route;
		// union olsr_ip_addr olsr_ip; // next_hop_inroute;

		// /* When the interface is in promisc. mode, drop all the crap
		//  * that it receives, do not try to analyse it.
		//  */
		// if (f_pbuf_ptr->pkt_type == PACKET_OTHERHOST)
		// {
		//     goto drop;
		// }

		ip_hdr_ptr = f_pbuf_ptr->mu_ipHdr_ptr.m_ipv4Hdr_ptr;

		/*
		 *	RFC1122: 3.2.1.2 MUST silently discard any IP frame that fails the checksum.
		 *
		 *	Is the datagram acceptable?
		 *
		 *	1.	Length at least the size of an ip header
		 *	2.	Version of 4
		 *	3.	Checksums correctly. [Speed optimisation for later, skip loopback checksums]
		 *	4.	Doesn't have a bogus length
		 */
		if (ip_hdr_ptr->ihl < 5 || ip_hdr_ptr->version != 4)
		{
			goto TAG_iphdr_err;
		}

		if (__anos_unlikely(ip_fast_csum((uint8_t *)ip_hdr_ptr, ip_hdr_ptr->ihl)))
		{
			goto TAG_chksum_err;
		}

		if (ip_hdr_ptr->ihl > 5)
		{
			goto TAG_iphdr_err;
		}

		len = anos_ntohs(ip_hdr_ptr->tot_len);
		// if ((f_pbuf_ptr->m_apploadLen + IPV4_HDR_LEN + UDP_HDR_LEN) < len)
		// {
		//     goto TAG_iphdr_err;
		// }
		if (len < ipv4_hdr_get_hdr_len(ip_hdr_ptr))
		{
			goto TAG_iphdr_err;
		}

		if (ipv4_is_zeronet(anos_ntohl(ip_hdr_ptr->src_addr)) ||
			ipv4_is_broadcast(anos_ntohl(ip_hdr_ptr->src_addr)) ||
			ipv4_is_multicast(anos_ntohl(ip_hdr_ptr->src_addr)) ||
			ipv4_is_loopback(anos_ntohl(ip_hdr_ptr->src_addr)))
		{
			goto TAG_iphdr_err;
		}

		// netdev_for_each(netdev_ptr)
		// {
		//     switch (netdev_ptr->m_type)
		//     {
		//     case e_type_ieee802:
		//     {
		//         ieee_80211_ip = netdev_ptr->ip_addr;
		//         break;
		//     }
		//     case e_type_ether:
		//     {
		//         eth_ip = netdev_ptr->ip_addr;
		//         break;
		//     }
		//     default:
		//     {
		//         LOCAL_PRINTF("ERR:ipv4_receive_core:netdev_ptr type wrong!\n\r");
		//         goto TAG_Ipv4_Recv_drop;
		//         break;
		//     }
		//     }
		// }
		src_addr = anos_ntohl(ip_hdr_ptr->src_addr);
		dest_addr = anos_ntohl(ip_hdr_ptr->dest_addr);
		// match local interface ip addr
		// if (ipv4_addr_is_equal(dest_addr, f_pbuf_ptr->input_netdev_ptr->ip_addr))
		// {
		//     ipv4_local_deliver(f_pbuf_ptr);
		// }
		if (ANOS_FALSE)
		{
			;
		}
		else
		{
			if (ipv4_is_broadcast(dest_addr))
			{
				// // route
				// olsr_input(f_pbuf_ptr, src_addr);
				ipv4_local_deliver(f_pbuf_ptr);
				return;
			}
			// else
			// {
			//     // forward
			//     Ipv4_Atoh(ETH_TO_80211_IP, &eth_to_80211_addr);
			//     Ipv4_Atoh(ETH_TO_80211_IP_NET, &eth_to_80211_addr_net);

			//     // if (((f_pbuf_ptr->input_netdev_ptr->flags & NETDEV_TYPE_MASK) == NETDEV_TYPE_80211))
			//     // {
			//     //     if (ipv4_addr_is_equal((dest_addr & eth_to_80211_addr_net), (eth_ip & eth_to_80211_addr_net)))
			//     //     {
			//     //         err = ethernet_output(f_pbuf_ptr, gl_dest_ip_match_eth_mac_addr, ETHTYPE_IP);
			//     //         if (err)
			//     //         {
			//     //             NOS_DEBUG("ipv4_input:ethernet enqueue error!\n\r");
			//     //             goto TAG_Ipv4_Recv_drop;
			//     //         }
			//     //         return;
			//     //     }
			//     // }

			//     // trans dest_addr to dest_80211_addr by netmask
			//     dest_80211_addr = ((~(dest_addr & eth_to_80211_addr_net)) & eth_to_80211_addr_net) | eth_to_80211_addr;
			//     // look up dest_80211_addr based on ethernet dest address
			//     dest_80211_addr_inroute = anos_htons(dest_80211_addr);
			//     memcpy(&olsr_ip.v4.s_addr, &dest_80211_addr_inroute, sizeof(uint32_t));
			//     route = olsr_lookup_routing_table(&olsr_ip);
			//     if (route==ANOS_NULL)
			//     {
			//         LOCAL_PRINTF("ERR:ipv4_receive_core:this routing is not exist!\n\r");
			//         goto TAG_Ipv4_Recv_drop;
			//     }
			//     // look up arp based on wireless address
			//     memcpy(&next_hop_inroute, &route->rt_nexthop.gateway, sizeof(uint32_t));
			//     next_addr = anos_htons(next_hop_inroute);
			//     //           ipv4_atoh(IEEE80211_NETDEV_NEXT_IP, &w_set_next_addr);
			//     if (!mix_access_bss_xmit_data(f_pbuf_ptr, gl_dest_ip_match_80211_mac_addr))
			//     {
			//         LOCAL_PRINTF("ipv4_receive_core:sdr enqueue data successfully\n\r");
			//         return;
			//     }
			// }
			goto TAG_Ipv4_Recv_drop;
		}
		return;

	TAG_chksum_err:
		// 测试用
		LOCAL_PRINTF("ERR:ipv4_receive_core: ipv4 hdr chksum wrong!\n\r");
		ANOS_Pktd_Free_ItMask(f_pbuf_ptr);
		return;
	TAG_iphdr_err:
		// 测试用
		LOCAL_PRINTF("ERR:ipv4_receive_core: ipv4 hdr wrong!\n\r");
		ANOS_Pktd_Free_ItMask(f_pbuf_ptr);
		return;
	TAG_Ipv4_Recv_drop:
		// 测试用
		LOCAL_PRINTF("DBG:ipv4_receive_core: drop a pkt!\n\r");
		ANOS_Pktd_Free_ItMask(f_pbuf_ptr);
	}

	/*-------------------------------------------------------*\
					Extern function body
	\*-------------------------------------------------------*/
	////////////////////////////////////output////////////////////////////////////////////////////

	/**
	 * @brief 用户调用,ipv4输出函数
	 *
	 * @param f_pbuf_ptr 要发送的pkt指针
	 * @param ttl ipv4 ttl
	 * @param protocol ipv4协议字段
	 * @param src_ip 源ipv4地址
	 * @param dest_ip 目的ipv4地址
	 * @return anos_err_t
	 * @note 封装pkt包的ipv4头,并向下层协议发送
	 */
	anos_err_t Ipv4_Transmit(anos_pktd_t *f_pbuf_ptr,
							 uint8_t ttl,
							 uint8_t protocol,
							 ip_addr_t src_ip,
							 ip_addr_t dest_ip)
	{
		return ipv4_transmit_core(f_pbuf_ptr,
								  ttl,
								  protocol,
								  src_ip,
								  dest_ip);
	}

	////////////////////////////////////input////////////////////////////////////////////////////

	/**
	 * @brief 用户调用,ipv4接收函数
	 * @param f_pbuf_ptr 要接收的ipv4pkt
	 * @note 检查pkt的ipv4头部字段是否合法,若合法,根据相关信息判断是向上层协议层传递还是转发出去
	 */
	anos_err_t Ipv4_Receive(anos_pktd_t *f_pbuf_ptr)
	{
		ipv4_receive_core(f_pbuf_ptr);
	}
#ifdef __cplusplus
}
#endif // Compatible C++
