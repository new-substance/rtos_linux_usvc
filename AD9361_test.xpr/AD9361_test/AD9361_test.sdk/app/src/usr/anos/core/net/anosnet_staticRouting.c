/*---------------------------*\
			Include
\*---------------------------*/
// #include ".h"
#include "anosnet_staticRouting.h"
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

	extern struct olsr_cookie_info *rtp_mem_cookie;
	extern struct olsr_cookie_info *rt_mem_cookie;
	/*-------------------------------------------------------*\
						  Static PV
	\*-------------------------------------------------------*/
	static anos_list_t fg_anos_staticRoutingList;
	static anos_list_t *fg_anos_staticRoutingList_ptr;

	static el_cmdd_5p_t fg_anos_cmd_staticRouting;
	static el_para_type_t fg_anos_cmd_staticRouting_pType[] = {e_elParaType_string, e_elParaType_string, e_elParaType_string,
															   e_elParaType_string, e_elParaType_string};
	const char fg_anos_cmd_staticRouting_help[] = "The addition, deletion, modification and query of static routes";
	/*-------------------------------------------------------*\
					Static fun declaration
	\*-------------------------------------------------------*/

	/*-------------------------------------------------------*\
					Static function body
	\*-------------------------------------------------------*/
	/**
	 * @brief 根据前缀长度清零IPv6地址的主机位
	 * @param addr 指向ipv6地址(16字节数组)的指针
	 * @param prefix_len 前缀长度 (0-128)
	 */
	static void ipv6_clear_host_bits(uint8_t *addr, int prefix_len)
	{
		int num_full_bytes = prefix_len / 8;
		int remaining_bits = prefix_len % 8;
		int i;

		// 1. 清零完整字节之后的所有主机位字节
		for (i = num_full_bytes + 1; i < 16; i++)
		{
			addr[i] = 0;
		}

		// 2. 处理最后一个字节中不属于网络位的那几位
		if (remaining_bits > 0)
		{
			// 创建一个掩码,前 remaining_bits 位是1,后面是0
			// 例如, remaining_bits=4, 则 mask = 1111 0000 (0xF0)
			uint8_t mask = (0xFF << (8 - remaining_bits));
			addr[num_full_bytes] &= mask;
		}
		// 如果 prefix_len 正好是8的倍数,则第一步已经完成了所有工作
	}
	/**
	 * @brief 增加一条本地配置的静态路由.
	 * @param addStaticAddr_ptr 待添加的ipv6地址
	 * @param prefix_len 待添加的ipv6地址前缀长度 (0-128)
	 * @param gatewayAddr_ptr 网关地址
	 */
	static void anosnet_staticRouting_add(const char *addStaticAddr_ptr, uint8_t prefix_len, const char *gatewayAddr_ptr)
	{
		ipv6_addr_t addedAddress;
		if (!Ipv6_Addr_Aton(addStaticAddr_ptr, &addedAddress))
		{
			LOCAL_PRINTF("ERR: anosnet_staticRouting_add : Ipv6_Addr_Aton Error!\n\r");
			return;
		}
		ipv6_clear_host_bits(&addedAddress, prefix_len);

		// 遍历查询是否存在该静态路由
		rt_staticRoutingMd_t *itSRMd_ptr;
		rt_staticRoutingMd_t *tmpSRgMd_ptr;
		anos_staticRoutingMd_list_foreach_entry_safe(fg_anos_staticRoutingList_ptr, itSRMd_ptr, tmpSRgMd_ptr)
		{
			if (itSRMd_ptr->m_prefix_len == prefix_len && !memcmp(&itSRMd_ptr->m_addedAddr, &addedAddress, sizeof(ipv6_addr_t)))
			{
				LOCAL_PRINTF("ERR: exist this static routing!\n\r");
				return;
			}
		}
		// 添加该静态路由
		ipv6_addr_t nextHopAddress;
		rt_staticRoutingMd_t *rt_staticRoutingMd_ptr = anos_calloc(1, sizeof(rt_staticRoutingMd_t));
		rt_staticRoutingMd_ptr->m_prefix_len = prefix_len;
		memcpy(&rt_staticRoutingMd_ptr->m_addedAddr, &addedAddress, sizeof(ipv6_addr_t));
		if (gatewayAddr_ptr)
		{
			if (!Ipv6_Addr_Aton(gatewayAddr_ptr, &nextHopAddress))
			{
				LOCAL_PRINTF("ERR: anosnet_staticRouting_add : Ipv6_Addr_Aton Error!\n\r");
				return;
			}
			rt_staticRoutingMd_ptr->m_nextHopAddress = nextHopAddress;
			anos_staticRoutingMd_list_add_tail(fg_anos_staticRoutingList_ptr, &rt_staticRoutingMd_ptr->m_rt_staticRoutingNode);
		}
		else
		{
			anos_free(rt_staticRoutingMd_ptr);
			LOCAL_PRINTF("ERR: anosnet_staticRouting_add : gatewayAddr_ptr is nullptr!\n\r");
			return;
		}
	}
	/**
	 * @brief 删除一条本地配置的静态路由.
	 * @param delStaticAddr_ptr 待删除的ipv6地址
	 * @param prefix_len 待删除的ipv6地址前缀长度 (0-128)
	 */
	static void anosnet_staticRouting_del(const char *delStaticAddr_ptr, uint8_t prefix_len)
	{
		ipv6_addr_t delAddress;
		if (!Ipv6_Addr_Aton(delStaticAddr_ptr, &delAddress))
		{
			LOCAL_PRINTF("ERR: anosnet_staticRouting_del : Ipv6_Addr_Aton Error!\n\r");
			return;
		}
		ipv6_clear_host_bits(&delAddress, prefix_len);

		rt_staticRoutingMd_t *itSRMd_ptr;
		rt_staticRoutingMd_t *tmpSRgMd_ptr;
		rt_staticRoutingMd_t *foundSRMd_ptr = ANOS_NULL;
		anos_staticRoutingMd_list_foreach_entry_safe(fg_anos_staticRoutingList_ptr, itSRMd_ptr, tmpSRgMd_ptr)
		{
			if (itSRMd_ptr->m_prefix_len == prefix_len && !memcmp(&itSRMd_ptr->m_addedAddr, &delAddress, sizeof(ipv6_addr_t)))
			{
				foundSRMd_ptr = itSRMd_ptr;
				LOCAL_PRINTF("DBG: found delStaticAddr\n\r");
				break;
			}
		}
		if (foundSRMd_ptr == ANOS_NULL)
		{
			LOCAL_PRINTF("ERR: not exist this static routing!\n\r");
			return;
		}
		anos_staticRoutingMd_list_del(fg_anos_staticRoutingList_ptr, &foundSRMd_ptr->m_rt_staticRoutingNode);
		anos_free(foundSRMd_ptr);
		LOCAL_PRINTF("DBG: anosnet_staticRouting_del : The static route has been deleted successfully.\n\r");
	}

	/**
	 * @brief 打印路由表.
	 */
	static void anosnet_staticRouting_print(void)
	{
		struct avl_tree *routingtree_ptr = olsr_get_routing_tree();
		olsr_print_routing_table(routingtree_ptr);
	}

	/**
	 * @brief 解析函数,用于处理静态路由命令
	 *        命令格式: /route -s ipv6 -s <action> [-s <dest>/<prefix> -s via -s <gateway>]
	 *                  /route -s ipv6 -s add -s <dest>/<prefix> -s via -s <gateway>
	 *                  /route -s ipv6 -s del -s <dest>/<prefix> -s _ -s _
	 *                  /route -s ipv6 -s show -s _ -s _ -s _
	 * @param f_ptr 指向参数缓冲区的指针
	 */
	static void anos_cmd_staticRouting_call(void *f_ptr)
	{
		uint8_t *param_buf = (uint8_t *)f_ptr;
		if (param_buf == NULL)
		{
			LOCAL_PRINTF("Error: No parameters provided.\n\r");
			return;
		}
		// 参数0: "ipv6"
		// 参数1: "add", "del", "show"
		// 参数2: "<IPv6地址>/<掩码>"
		// 参数3: "via"
		// 参数4: "<网关地址>"
		char *type_param = (char *)(param_buf + 0 * ELSHELL_CMD_STRING_MAXLEN);
		char *cmd_action = (char *)(param_buf + 1 * ELSHELL_CMD_STRING_MAXLEN);
		char *target_with_prefix = (char *)(param_buf + 2 * ELSHELL_CMD_STRING_MAXLEN);
		char *via_keyword = (char *)(param_buf + 3 * ELSHELL_CMD_STRING_MAXLEN);
		char *gateway_addr = (char *)(param_buf + 4 * ELSHELL_CMD_STRING_MAXLEN);

		// -- 1. 基本验证 --
		// 检查第一个参数是否为 "ipv6"
		if (strcmp(type_param, "ipv6") != 0)
		{
			LOCAL_PRINTF("Error: This command only supports 'ipv6' routes. Got '%s'.\n\r", type_param);
			return;
		}

		// -- 2. 根据动作("add", "del", "show")执行操作 --

		// 处理 "show" 命令
		if (strcmp(cmd_action, "show") == 0)
		{
			LOCAL_PRINTF("Executing: show ipv6 static route\n\r");
			anosnet_staticRouting_print();
			return;
		}

		// 处理 "add" 和 "del" 命令
		if (strcmp(cmd_action, "add") == 0 || strcmp(cmd_action, "del") == 0)
		{
			// 这两个命令都需要目标地址和前缀,所以先解析它们
			char ipv6_addr[40] = {0}; // IPv6地址最长39个字符 + null终止符
			uint8_t prefix_len = 0;

			if (target_with_prefix == NULL || strlen(target_with_prefix) == 0)
			{
				LOCAL_PRINTF("Error: Missing target IPv6 address and prefix for '%s' command.\n\r", cmd_action);
				return;
			}

			char *prefix_ptr = strrchr(target_with_prefix, '/');
			if (prefix_ptr == NULL)
			{
				LOCAL_PRINTF("Error: Invalid format '%s'. Missing prefix length (e.g., /64).\n\r", target_with_prefix);
				return;
			}

			// 复制 IPv6 地址部分
			size_t addr_len = prefix_ptr - target_with_prefix;
			if (addr_len >= sizeof(ipv6_addr))
			{
				LOCAL_PRINTF("Error: IPv6 address is too long.\n");
				return;
			}
			strncpy(ipv6_addr, target_with_prefix, addr_len);
			ipv6_addr[addr_len] = '\0';

			// 转换前缀长度为整数
			prefix_len = (uint8_t)atoi(prefix_ptr + 1);

			if (prefix_len > 128)
			{
				LOCAL_PRINTF("Error: Invalid prefix length '%d'. Must be between 0 and 128.\n\r", prefix_len);
				return;
			}

			// 现在根据是 add 还是 del 执行具体操作
			if (strcmp(cmd_action, "add") == 0)
			{
				// "add" 命令需要检查 "via" 关键字和网关地址
				if (strcmp(via_keyword, "via") == 0 && gateway_addr != NULL && strlen(gateway_addr) > 0)
				{
					LOCAL_PRINTF("Executing: add ipv6 static route for %s/%d via %s\n\r", ipv6_addr, prefix_len, gateway_addr);
					anosnet_staticRouting_add(ipv6_addr, prefix_len, gateway_addr);
				}
				else
				{
					LOCAL_PRINTF("Error: 'add' command requires 'via <gateway_address>'.\n\r");
					LOCAL_PRINTF("Usage: /route -s ipv6 -s add -s <dest>/<prefix> -s via -s <gateway>\n\r");
				}
			}
			else
			{ // cmd_action is "del"
				LOCAL_PRINTF("Executing: delete ipv6 static route for %s/%d\n\r", ipv6_addr, prefix_len);
				anosnet_staticRouting_del(ipv6_addr, prefix_len);
			}
		}
		else
		{
			LOCAL_PRINTF("Error: Unknown action '%s'. Supported actions are 'add', 'del', 'show'.\n\r", cmd_action);
		}
	}
	/*-------------------------------------------------------*\
					Extern function body
	\*-------------------------------------------------------*/
	void anosnet_staticRouting_init(void)
	{
		fg_anos_staticRoutingList_ptr = &fg_anos_staticRoutingList;
		anos_list_init(fg_anos_staticRoutingList_ptr);
	}

	anos_err_t anos_cmd_staticRouting_init(void)
	{
		el_err_t r_el = e_el_eok;
		r_el |= el_cmd_reg(&fg_anos_cmd_staticRouting,
						   "route",
						   e_elCmdType_call,
						   anos_cmd_staticRouting_call,
						   fg_anos_cmd_staticRouting_help,
						   5,
						   fg_anos_cmd_staticRouting_pType);
		if (r_el != e_el_eok)
		{
			return ANOS_ERROR;
		}

		return ANOS_EOK;
	}
	ipv6_addr_t *anosnet_lookup_staticRouting_table(union olsr_ip_addr *dst)
	{
		struct olsr_ip_prefix prefix, tmpPrefix;
		memcpy(&prefix.prefix.v6.u, &dst->v6.u, sizeof(ipv6_addr_t));
		rt_staticRoutingMd_t *itSRMd_ptr;
		rt_staticRoutingMd_t *tmpSRgMd_ptr;
		anos_staticRoutingMd_list_foreach_entry_safe(fg_anos_staticRoutingList_ptr, itSRMd_ptr, tmpSRgMd_ptr)
		{
			if (itSRMd_ptr == ANOS_NULL)
			{
				break;
			}
			tmpPrefix = prefix;
			ipv6_clear_host_bits(&tmpPrefix.prefix.v6.u, itSRMd_ptr->m_prefix_len);

			if (!memcmp(&itSRMd_ptr->m_addedAddr, &tmpPrefix.prefix.v6.u, sizeof(ipv6_addr_t)))
			{
				return &itSRMd_ptr->m_nextHopAddress;
			}
		}
		return ANOS_NULL;
	}
#ifdef __cplusplus
}
#endif // Compatible C++
