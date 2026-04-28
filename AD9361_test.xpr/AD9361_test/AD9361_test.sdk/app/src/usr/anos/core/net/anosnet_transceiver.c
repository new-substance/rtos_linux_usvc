/*---------------------------*\
			Include
\*---------------------------*/
#include "anosnet_transceiver.h"
#include "xbsp_emacps.h"
#include "anospktgen.h"
#include "anostime_ex.h"

// #include "ipv4.h"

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

	/*-------------------------------------------------------*\
					Static fun declaration
	\*-------------------------------------------------------*/
	static void network_receive(anos_netdevd_t *f_netdevd_ptr, anos_pktd_t *f_pktd_ptr);
	/*-------------------------------------------------------*\
					Static function body
	\*-------------------------------------------------------*/
	/**
	 * @brief  网络层接收函数,将收到包根据类型分批发送到各自类型的接收函数
	 * @param f_pbuf_ptr 从下层传到网络层的包
	 * @param ip_type 包类型
	 * @return anos_err_t
	 */
	static void network_receive(anos_netdevd_t *f_netdevd_ptr, anos_pktd_t *f_pktd_ptr)
	{
		uint16_t ip_type;

		if (ANOS_NULL == f_netdevd_ptr || ANOS_NULL == f_pktd_ptr)
		{
			LOCAL_PRINTF("ERR:network_receive:param is a nullptr.\n\r");
			return;
		}

		// 无线网卡的包:mac头为80211mac
		if (f_netdevd_ptr == g_hybrid_nic_ptr)
		{
			f_pktd_ptr->mu_ipHdr_ptr.m_ipv6Hdr_ptr = f_pktd_ptr->m_pbuf_start_offset_ptr + PKTGEN_NET_IPV6_HDR_OFFSET;
			Ipv6_Receive(f_pktd_ptr);
			return;
		}

		// 以太网网卡的包:mac头为8023mac
		if (f_netdevd_ptr == g_eth0_nic_ptr || f_netdevd_ptr == g_eth1_nic_ptr)
		{
			ip_type = anos_ntohs(f_pktd_ptr->mu_macHdr_ptr.ieee8023MacHdr_ptr->m_ethMacHdr.m_type);

			switch (ip_type)
			{
			case ETHTYPE_IP:
			{
				f_pktd_ptr->mu_ipHdr_ptr.m_ipv4Hdr_ptr = f_pktd_ptr->m_pbuf_start_offset_ptr + PKTGEN_NET_IPV4_HDR_OFFSET;
				// ipv4接收函数
				Ipv4_Receive(f_pktd_ptr);
				return;
				break;
			}
			case ETHTYPE_IPV6:
			{
				f_pktd_ptr->mu_ipHdr_ptr.m_ipv6Hdr_ptr = f_pktd_ptr->m_pbuf_start_offset_ptr + PKTGEN_NET_IPV6_HDR_OFFSET;
				Ipv6_Receive(f_pktd_ptr);
				return;
				break;
			}
			default:
			{
				// 测试用
				// LOCAL_PRINTF("ERR:NetWork_Receive:ip type is wrong.\n\r");
				// 未知类型,错误
				ANOS_Pktd_Free_ItMask(f_pktd_ptr);
				return;
				break;
			}
			}
		}
	}
	/*-------------------------------------------------------*\
					Extern function body
	\*-------------------------------------------------------*/

	// /**
	//  * @brief  网络层接收函数,将收到包根据类型分批发送到各自类型的接收函数
	//  * @param f_pbuf_ptr 从下层传到网络层的包
	//  * @param ip_type 包类型
	//  * @return anos_err_t
	//  */
	// void NetWork_Receive(anos_tw_taskmd_t *f_thisTwTaskmd_ptr, void *ptr)
	// {
	// 	uint16_t ip_type;
	// 	uint32_t pkt_num, i;
	// 	anos_pktd_t *pktd_ptr, *eth_pkt_temp_ptr;

	// 	_critical_sec_start();
	// 	pkt_num = anos_queue_get_used(g_eth0_rxWaitProcQ_ptr);
	// 	_critical_sec_end();

	// 	for (i = 0; i < pkt_num; i++)
	// 	{
	// 		eth_pkt_temp_ptr = ANOS_Pktd_Eth_Rx_Wait_ProcQ_Deq(g_eth0_rxWaitProcQ_ptr);
	// 		if (eth_pkt_temp_ptr == ANOS_NULL)
	// 		{
	// 			// 测试用
	// 			LOCAL_PRINTF("ERR: the Eth 0 Rx Wait Proc queue is empty!\n\r");
	// 			continue;
	// 		}

	// 		pktd_ptr = eth_pkt_temp_ptr;
	// 		ip_type = anos_ntohs(pktd_ptr->mu_macHdr_ptr.ieee8023MacHdr_ptr->m_ethMacHdr.m_type);

	// 		switch (ip_type)
	// 		{
	// 		case ETHTYPE_IP:
	// 		{
	// 			pktd_ptr->mu_ipHdr_ptr.m_ipv4Hdr_ptr = pktd_ptr->m_pbuf_start_offset_ptr + PKTGEN_NET_IPV4_HDR_OFFSET;
	// 			// ipv4接收函数
	// 			Ipv4_Receive(pktd_ptr);
	// 			break;
	// 		}
	// 		case ETHTYPE_IPV6:
	// 		{
	// 			pktd_ptr->mu_ipHdr_ptr.m_ipv6Hdr_ptr = pktd_ptr->m_pbuf_start_offset_ptr + PKTGEN_NET_IPV6_HDR_OFFSET;
	// 			Ipv6_Receive(pktd_ptr);
	// 			break;
	// 		}
	// 		default:
	// 		{
	// 			// 测试用
	// 			// LOCAL_PRINTF("ERR:NetWork_Receive:ip type is wrong.\n\r");
	// 			// 未知类型,错误
	// 			ANOS_Pktd_Free_ItMask(pktd_ptr);
	// 			break;
	// 		}
	// 		}
	// 	}
	// 	return;
	// }

	// 无线收包定时器任务
	void ANOS_Net_Recv_Netdev_Hybrid_Pkt(anos_tw_taskmd_t *f_thisTwTaskmd_ptr, void *ptr)
	{
		anos_pktd_t *r_pktd_ptr;

		while (1)
		{
			g_hybrid_nic_ptr->m_doRx_ptr(g_hybrid_nic_ptr, &r_pktd_ptr);
			if (ANOS_NULL == r_pktd_ptr)
			{
				return;
			}
			else
			{
				// 共用
				network_receive(g_hybrid_nic_ptr, r_pktd_ptr);
			}
		}
	}

	// ETH0收包定时器任务
	void ANOS_Net_Recv_Netdev_Eth_0_Pkt(anos_tw_taskmd_t *f_thisTwTaskmd_ptr, void *ptr)
	{
		anos_pktd_t *r_pktd_ptr;

		while (1)
		{
			g_eth0_nic_ptr->m_doRx_ptr(g_eth0_nic_ptr, &r_pktd_ptr);
			if (ANOS_NULL == r_pktd_ptr)
			{
				return;
			}
			else
			{
				// 共用
				network_receive(g_eth0_nic_ptr, r_pktd_ptr);
			}
		}
	}

	// ETH1收包定时器任务
	void ANOS_Net_Recv_Netdev_Eth_1_Pkt(anos_tw_taskmd_t *f_thisTwTaskmd_ptr, void *ptr)
	{
		anos_pktd_t *r_pktd_ptr;

		while (1)
		{
			g_eth1_nic_ptr->m_doRx_ptr(g_eth1_nic_ptr, &r_pktd_ptr);
			if (ANOS_NULL == r_pktd_ptr)
			{
				return;
			}
			else
			{
				// 共用
				network_receive(g_eth1_nic_ptr, r_pktd_ptr);
			}
		}
	}

	/**
	 * @brief xxx
	 * @param f_xxx xxx
	 *        有效参数:
	 *        - \b XXX
	 * @return None
	 * @note 未测试
	 */
	void NetWork_Recv_init(void)
	{
		anos_tw_taskmd_t *net_hybrid_recv_ptr, *net_eth0_recv_ptr, *net_eth1_recv_ptr;

		// net_hybrid_recv_ptr = ANOS_Tw_Task_Reg_ItMask("net_hybrid_recv_task",
		// 											  ANOS_Net_Recv_Netdev_Hybrid_Pkt,
		// 											  ANOS_NULL,
		// 											  (anos_tick_t)anos_absolute_ms_to_tick(1000),
		// 											  (anos_tick_t)anos_absolute_ms_to_tick(1000));
		// ANOS_Tw_Task_Add_ItMask(net_hybrid_recv_ptr);

		net_eth0_recv_ptr = ANOS_Tw_Task_Reg_ItMask("net_eth0_recv_task",
													ANOS_Net_Recv_Netdev_Eth_0_Pkt,
													ANOS_NULL,
													(anos_tick_t)anos_absolute_ms_to_tick(1000),
													(anos_tick_t)anos_absolute_ms_to_tick(1000),
													ANOS_NULL,
													ANOS_NULL,
													ANOS_NULL,
													ANOS_NULL);
		ANOS_Tw_Task_Add_ItMask(net_eth0_recv_ptr);
	}

#ifdef __cplusplus
}
#endif // Compatible C++
