/*---------------------------*\
			Include
\*---------------------------*/
#include "udp.h"
#include "udp_transceiver.h"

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

	// udp协议控制块队列
	// ipv4
	anos_list_t fg_anos_Ipv4_UdpPcbList;
	anos_list_t *fg_anos_Ipv4_UdpPcbList_ptr = &fg_anos_Ipv4_UdpPcbList;

	// ipv6
	anos_list_t fg_anos_Ipv6_UdpPcbList;
	anos_list_t *fg_anos_Ipv6_UdpPcbList_ptr = &fg_anos_Ipv6_UdpPcbList;

	static anos_bool_t fg_udp_local_port_map[UDP_LOCAL_PORT_NUM_MAX] = {ANOS_FALSE};
	
	/*-------------------------------------------------------*\
					Static fun declaration
	\*-------------------------------------------------------*/

	static uint16_t udp_alloc_local_port();
	static void udp_free_local_port(uint16_t m_local_port);
	static udp_pcb_t *udp_pcb_alloc(void);

	/*-------------------------------------------------------*\
						Static function body
	\*-------------------------------------------------------*/

	/**
	 * @brief 为pcb从本地端口缓存map中分配一个未使用的端口号,返回的是下标索引
	 * @return uint16_t
	 */
	static uint16_t udp_alloc_local_port()
	{
		uint32_t i;

		for (i = 0; i < UDP_LOCAL_PORT_NUM_MAX; i++)
		{
			if (fg_udp_local_port_map[i] == ANOS_FALSE)
			{
				fg_udp_local_port_map[i] == ANOS_TRUE;
				return INDEX_TO_LOCAL_PORT(i);
			}
		}

		LOCAL_PRINTF("udp_alloc_local_port: allocating local port run out\n\r");
		return 0; // 如果本地端口缓存map全都已经被使用了,为了防止出现非法端口,只能覆盖第一个端口号,故返回下表索引0
	}

	/**
	 * @brief 为pcb从本地端口缓存map中分配一个未使用的端口号,返回的是下标索引
	 * @param m_local_port 将本地端口map的特定端口号标志位清0,表示未使用
	 */
	static void udp_free_local_port(uint16_t m_local_port)
	{
		if (!udp_local_port_is_valid(m_local_port))
			return;

		fg_udp_local_port_map[LOCAL_PORT_TO_INDEX(m_local_port)] = ANOS_FALSE;
	}

	/**
	 * @brief 使用anos_malloc开辟一块pcb空间
	 */
	static udp_pcb_t *udp_pcb_alloc(void)
	{
		udp_pcb_t *pcb_ptr;

		pcb_ptr = (udp_pcb_t *)anos_calloc(1, sizeof(udp_pcb_t));
		if (pcb_ptr == ANOS_NULL)
		{
			LOCAL_PRINTF("udp_pcb_new: no free space for allocating udp_pcb\n\r");
			return ANOS_NULL;
		}

		pcb_ptr->m_ip_pcb.ttl = UDP_TTL;
		pcb_ptr->m_recv_fn_ptr = ANOS_NULL;
		pcb_ptr->m_fn_para_ptr = ANOS_NULL;
		ANOS_LIST_INIT_NODE(&(pcb_ptr->m_udp_pcb_node));

		return pcb_ptr;
	}

	/*-------------------------------------------------------*\
					Extern function body
	\*-------------------------------------------------------*/
	void ANOS_Udp_Init()
	{
		ANOS_LIST_INIT_NODE(fg_anos_Ipv4_UdpPcbList_ptr);
		ANOS_LIST_INIT_NODE(fg_anos_Ipv6_UdpPcbList_ptr);
	}

	/**
	 * @brief 将已经从pcb管理链表中删除的pcb释放
	 * @param pcb_ptr 要释放的pcb指针
	 */
	// free前应确保该pcb已经从pcb链表中删除
	void Udp_Pcb_Free(udp_pcb_t *pcb_ptr)
	{
		if (__anos_unlikely(!pcb_ptr))
		{
			return;
		}

		// 如果是本地端口是自动分配的,需要将本地端口map对应的端口标志清空
		if (pcb_ptr->m_local_port >= UDP_LOCAL_PORT_RANGE_START)
		{
			udp_free_local_port(pcb_ptr->m_local_port);
		}
		if (pcb_ptr->m_fn_para_ptr != ANOS_NULL)
		{
			anos_free(pcb_ptr->m_fn_para_ptr);
		}
		anos_free(pcb_ptr);
	}

	/**
	 * @brief 将申请到的新的pcb绑定本地ip地址和本地端口号,并注册对应的回调函数和函数参数
	 * @param local_ip_addr 本地ip地址
	 * @param m_local_port 本地端口号
	 * @param recv_fn 回调函数指针
	 * @param fn_arg 函数参数指针
	 * @return udp_pcb_t *
	 */
	// //申请一个IPv4的pcb协议控制块,并绑定本地端口和ip地址,注册回调函数
	udp_pcb_t *Udp_Bind_Ipv4(ip_addr_t local_ip_addr,
							 uint16_t m_local_port,
							 udp_recv_fn_ptr recv_fn,
							 void *fn_arg)
	{
		uint16_t port;
		udp_pcb_t *pcb_ptr;
		udp_pcb_t *itPcb_ptr;
		udp_pcb_t *tmpCPcb_ptr;
		anos_bool_t autoport;

		autoport = ANOS_FALSE;

		if (__anos_unlikely(!local_ip_addr))
		{
			return ANOS_NULL;
		}

		// 用户不显示绑定本地端口就给0,显示绑定本地端口,则端口范围应该是1~UDP_LOCAL_PORT_RANGE_START-1,
		// 方便后期free pcb时能分清是用户显示自己绑定的还是自动分配的,若是自动分配的,则将fg_udp_local_port_map中对应的位置的标志位归位
		if (m_local_port >= UDP_LOCAL_PORT_RANGE_START)
		{
			LOCAL_PRINTF("ERR:Udp_Bind_Ipv4: m_local_port wrong\n\r");
			return ANOS_NULL;
		}
		// 绑定本地ipv4地址时,本地ip地址应该是个单播地址,本地地址不应该是广播地址 多播地址 换回地址中的任意一个
		if (ipv4_is_broadcast(local_ip_addr) ||
			ipv4_is_multicast(local_ip_addr) ||
			ipv4_is_loopback(local_ip_addr))
		{
			return ANOS_NULL;
		}

		pcb_ptr = udp_pcb_alloc();
		if (pcb_ptr == ANOS_NULL)
		{
			LOCAL_PRINTF("ERR:Udp_Bind_Ipv4: allocating udp_pcb fail\n\r");
			return ANOS_NULL;
		}

		// 传0表示用户不指定特定端口号,使用默认分配出来的
		if (m_local_port == 0)
		{
			port = udp_alloc_local_port();
			// 如果是用户默认使用自动分配的端口号,则直接分配即可,
			// 不用再次检查分配出来的端口号和pcb链表中的是否冲突的了,因为如果pcb使用的是默认的,会将标志位置为anos_true
			if (port == 0)
			{
				// 没有多余的端口给新alloc出来的pcb了
				LOCAL_PRINTF("ERR:Udp_Bind_Ipv4: allocating local port fail\n\r");
				free(pcb_ptr);
				return ANOS_NULL;
			}
			pcb_ptr->m_local_port = port;
		}
		else
		{
			// 这里应该foreach fg_anos_Ipv4_UdpPcbList_ptr,检查本地udp链表中每个结点的localport是否重复,遍历完后如果不重复则直接使用用户给的port,如果相同直接break,并使用自动分配的
			anos_udp_pcb_list_foreach_entry_safe(fg_anos_Ipv4_UdpPcbList_ptr, itPcb_ptr, tmpCPcb_ptr)
			{
				// 和本地ipv4的pcb链表节点中的本地端口号冲突,不使用用户设置的,使用自动分配的
				if (itPcb_ptr->m_local_port == m_local_port)
				{
					port = udp_alloc_local_port();
					if (port == 0)
					{
						// 没有多余的端口给新alloc出来的pcb了
						LOCAL_PRINTF("ERR:Udp_Bind_Ipv4: allocating local port fail\n\r");
						free(pcb_ptr);
						return ANOS_NULL;
					}
					pcb_ptr->m_local_port = port;
					autoport = ANOS_TRUE;
					break;
				}
			}
			// 没有和pcb链表中的冲突
			if (autoport == ANOS_FALSE)
			{
				pcb_ptr->m_local_port = m_local_port;
			}
		}

		pcb_ptr->m_ip_pcb.local_ip.ip4 = local_ip_addr;
		pcb_ptr->m_recv_fn_ptr = recv_fn;
		pcb_ptr->m_fn_para_ptr = fn_arg;

		UDP_PCB_SET_FLAGS(pcb_ptr, UDP_FLAGS_BINDED);
		// udp_local_port_map_set(pcb_ptr);

		return pcb_ptr;
	}

	/**
	 * @brief 将申请到的新的pcb绑定本地ip地址和本地端口号,并注册对应的回调函数和函数参数
	 * @param local_ip_addr 本地ip地址
	 * @param m_local_port 本地端口号
	 * @param recv_fn 回调函数指针
	 * @param fn_arg 函数参数指针
	 * @return udp_pcb_t *
	 * @note 切记只需bind一次,不可重复bind,否则会一直alloc,导致内存泄漏
	 */
	// 申请一个IPv6的pcb协议控制块,并绑定本地端口和ip地址,注册回调函数
	udp_pcb_t *Udp_Bind_Ipv6(ipv6_addr_t *local_ipv6_addr,
							 uint16_t m_local_port,
							 udp_recv_fn_ptr recv_fn,
							 void *fn_arg)
	{
		uint16_t port;
		udp_pcb_t *pcb_ptr;
		udp_pcb_t *itPcb_ptr;
		udp_pcb_t *tmpCPcb_ptr;
		anos_bool_t autoport;

		autoport = ANOS_FALSE;

		if (__anos_unlikely(!local_ipv6_addr))
		{
			return ANOS_NULL;
		}

		// 用户不显示绑定本地端口就给0,显示绑定本地端口,则端口范围应该是1~UDP_LOCAL_PORT_RANGE_START-1,
		// 方便后期free pcb时能分清是用户显示自己绑定的还是自动分配的,若是自动分配的,则将fg_udp_local_port_map中对应的位置的标志位归位
		if (m_local_port >= UDP_LOCAL_PORT_RANGE_START)
		{
			LOCAL_PRINTF("ERR:Udp_Bind_Ipv4: m_local_port wrong\n\r");
			return ANOS_NULL;
		}

		// 绑定本地ipv6地址时,本地ip地址应该是个单播地址,本地地址不应该是广播地址 多播地址 换回地址中的任意一个
		if (ipv6_addr_is_multicast(local_ipv6_addr) || ipv6_addr_is_loopback(local_ipv6_addr))
		{
			return ANOS_NULL;
		}

		pcb_ptr = udp_pcb_alloc();
		if (pcb_ptr == ANOS_NULL)
		{
			LOCAL_PRINTF("ERR:Udp_Bind_Ipv4: allocating udp_pcb fail\n\r");
			return ANOS_NULL;
		}

		// 传0表示用户不指定特定端口号,使用默认分配出来的
		if (m_local_port == 0)
		{
			port = udp_alloc_local_port();
			// 如果是用户默认使用自动分配的端口号,则直接分配即可,
			// 不用再次检查分配出来的端口号和pcb链表中的是否冲突的了,因为如果pcb使用的是默认的,会将标志位置为anos_true
			if (port == 0)
			{
				// 没有多余的端口给新alloc出来的pcb了
				LOCAL_PRINTF("ERR:Udp_Bind_Ipv4: allocating local port fail\n\r");
				free(pcb_ptr);
				return ANOS_NULL;
			}
			pcb_ptr->m_local_port = port;
		}
		else
		{
			// 这里应该foreach fg_anos_Ipv4_UdpPcbList_ptr,检查本地udp链表中每个结点的localport是否重复,遍历完后如果不重复则直接使用用户给的port,如果相同直接break,并使用自动分配的
			anos_udp_pcb_list_foreach_entry_safe(fg_anos_Ipv6_UdpPcbList_ptr, itPcb_ptr, tmpCPcb_ptr)
			{
				// 和本地ipv4的pcb链表节点中的本地端口号冲突,不使用用户设置的,使用自动分配的
				if (itPcb_ptr->m_local_port == m_local_port)
				{
					port = udp_alloc_local_port();
					if (port == 0)
					{
						// 没有多余的端口给新alloc出来的pcb了
						LOCAL_PRINTF("ERR:Udp_Bind_Ipv4: allocating local port fail\n\r");
						free(pcb_ptr);
						return ANOS_NULL;
					}
					pcb_ptr->m_local_port = port;
					autoport = ANOS_TRUE;
					break;
				}
			}
			// 没有和pcb链表中的冲突
			if (autoport == ANOS_FALSE)
			{
				pcb_ptr->m_local_port = m_local_port;
			}
		}

		ipv6_addr_copy(pcb_ptr->m_ip_pcb.local_ip.ip6, *local_ipv6_addr);
		pcb_ptr->m_recv_fn_ptr = recv_fn;
		pcb_ptr->m_fn_para_ptr = fn_arg;

		UDP_PCB_SET_FLAGS(pcb_ptr, UDP_FLAGS_BINDED);

		return pcb_ptr;
	}

	/**
	 * @brief 将已经绑定好本地ip地址和本地端口号的pcb绑定远端ip地址和远端端口号
	 * @param pcb_ptr pcb指针
	 * @param remote_ip_addr 远端ip地址
	 * @param m_remote_port 远端端口号
	 * @return anos_err_t
	 */
	anos_err_t Udp_Connect_Ipv4(udp_pcb_t *pcb_ptr,
								ip_addr_t remote_ip_addr,
								uint16_t m_remote_port)
	{
		if (__anos_unlikely(!pcb_ptr))
			return ANOS_ERROR;

		if (!UDP_IS_BINDED(pcb_ptr))
		{
			LOCAL_PRINTF("ERR:Udp_Connect_Ipv4:udp_pcb has not been bined with local ip or local port\n\r");
			return ANOS_ERROR;
		}

		if (ipv4_is_zeronet(remote_ip_addr))
		{
			LOCAL_PRINTF("ERR:Udp_Connect_Ipv4:udp_pcb remote ip addr is invalid\n\r");
			return ANOS_EINVAL;
		}

		pcb_ptr->m_ip_pcb.remote_ip.ip4 = remote_ip_addr;
		pcb_ptr->m_remote_port = m_remote_port;
		UDP_PCB_SET_FLAGS(pcb_ptr, UDP_FLAGS_CONNECTED);
		anos_udp_pcb_list_add_tail(fg_anos_Ipv4_UdpPcbList_ptr, &(pcb_ptr->m_udp_pcb_node));

		return ANOS_EOK;
	}

	/**
	 * @brief 将已经绑定好本地ip地址和本地端口号的pcb绑定远端ip地址和远端端口号
	 * @param pcb_ptr pcb指针
	 * @param remote_ip_addr 远端ip地址
	 * @param m_remote_port 远端端口号
	 * @return anos_err_t
	 */
	anos_err_t Udp_Connect_Ipv6(udp_pcb_t *pcb_ptr,
								ipv6_addr_t *remote_ipv6_addr,
								uint16_t m_remote_port)
	{
		udp_pcb_t *tmpCPcb_ptr;
		udp_pcb_t *itPcb_ptr;

		if (__anos_unlikely(!pcb_ptr))
			return ANOS_ERROR;

		if (!UDP_IS_BINDED(pcb_ptr))
		{
			LOCAL_PRINTF("ERR:Udp_Connect_Ipv6:udp_pcb has not been bined with local ip or local port\n\r");
			return ANOS_ERROR;
		}

		// 检查用户是否会重复connect
		anos_udp_pcb_list_foreach_entry_safe(fg_anos_Ipv6_UdpPcbList_ptr, itPcb_ptr, tmpCPcb_ptr)
		{
			if (itPcb_ptr == pcb_ptr)
			{
				// 重复connect并不会导致内存等资源的重复申请,只是不需要再继续下面的操作了,直接返回就好了
				//  LOCAL_PRINTF("ERR:Udp_Connect_Ipv6:user repeat connect the pcb_ptr.\n\r");
				return ANOS_EOK;
			}
		}

		if (ipv6_is_zero(remote_ipv6_addr))
		{
			LOCAL_PRINTF("ERR:Udp_Connect_Ipv6:udp_pcb remote ip addr is invalid\n\r");
			return ANOS_EINVAL;
		}

		ipv6_addr_copy(pcb_ptr->m_ip_pcb.remote_ip.ip6, *remote_ipv6_addr);
		pcb_ptr->m_remote_port = m_remote_port;
		UDP_PCB_SET_FLAGS(pcb_ptr, UDP_FLAGS_CONNECTED);
		anos_udp_pcb_list_add_tail(fg_anos_Ipv6_UdpPcbList_ptr, &(pcb_ptr->m_udp_pcb_node));

		return ANOS_EOK;
	}

	/**
	 * @brief 将已经挂载在pcb管理链表中的pcb从链表中删除,并清空远端ip地址及端口号
	 * @param pcb_ptr pcb指针
	 */
	void Udp_Disconnect_Ipv4(udp_pcb_t *pcb_ptr)
	{
		if (__anos_unlikely(!pcb_ptr))
		{
			return;
		}

		/* mark PCB as unconnected */
		UDP_PCB_CLEAR_FLAG(pcb_ptr, UDP_FLAGS_CONNECTED);
		pcb_ptr->m_remote_port = 0;
		// pcb_ptr->m_ip_pcb.remote_ip.ip4 = IP_ADDR_ANY;
		anos_udp_pcb_list_del(fg_anos_Ipv4_UdpPcbList_ptr, &(pcb_ptr->m_udp_pcb_node));
	}

	/**
	 * @brief 将已经挂载在pcb管理链表中的pcb从链表中删除,并清空远端ip地址及端口号
	 * @param pcb_ptr pcb指针
	 */
	void Udp_Disconnect_Ipv6(udp_pcb_t *pcb_ptr)
	{
		if (__anos_unlikely(!pcb_ptr))
		{
			return;
		}

		/* mark PCB as unconnected */
		UDP_PCB_CLEAR_FLAG(pcb_ptr, UDP_FLAGS_CONNECTED);
		pcb_ptr->m_remote_port = 0;
		ipv6_addr_set_any(&(pcb_ptr->m_ip_pcb.remote_ip.ip6));
		anos_udp_pcb_list_del(fg_anos_Ipv6_UdpPcbList_ptr, &(pcb_ptr->m_udp_pcb_node));
	}

#ifdef __cplusplus
}
#endif // Compatible C++
