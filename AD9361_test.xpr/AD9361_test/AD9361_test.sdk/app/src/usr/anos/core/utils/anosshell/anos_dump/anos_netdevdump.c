//--------------------------------------------------------------------------------
/* //-----------------------------------------------------------------------------
 * Organization: XDU				    ██████╗██╗  ██╗███████╗██╗███████╗██████╗
 * Engineer: Chsier                    ██╔════╝██║  ██║██╔════╝██║██╔════╝██╔══██╗
 * E-mail: 1481154662@qq.com           ██║     ███████║███████╗██║█████╗  ██████╔╝
 * Cnblogs: www.cnblogs.com/chsier     ██║     ██╔══██║╚════██║██║██╔══╝  ██╔══██╗
 *                                     ╚██████╗██║  ██║███████║██║███████╗██║  ██║
 * Create Date: 25-06-06 21:23:41
 * File Name: anos_netdevdump.c
 * Module Name:
 * Target Devices: *
 * Tool Versions: VScode
 *
 * Versions | Modify
 * ------------------
 * v-alpha  | 25-06-06
 * ------------------
 * Description:
 *
 *
 */
//-----------------------------------------------------------------------------
//---------------------------------------------------------------------------------

/*---------------------------*\
			Include
\*---------------------------*/
#include "anos_netdevdump.h"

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
						  Static PV
	\*-------------------------------------------------------*/

	/*-------------------------------------------------------*\
					Static fun declaration
	\*-------------------------------------------------------*/

	/*-------------------------------------------------------*\
					Static function body
	\*-------------------------------------------------------*/

	/*-------------------------------------------------------*\
					Extern function body
	\*-------------------------------------------------------*/

	/**
	 * @brief 打印网络设备基本信息和统计数据
	 * @param dev 指向网络设备描述符的指针
	 * @return void
	 * @note
	 *       - 通过 LOCAL_PRINTF 将格式化信息输出到终端
	 *       - 处理空设备指针和多个 IPv6 地址
	 *       - 64 位统计数据强制转换为 uint32_t 输出
	 */
	void ANOS_Netdev_Dump(const anos_netdevd_t *dev)
	{
		if (dev == ANOS_NULL)
		{
			LOCAL_PRINTF("NETDEV INFO: Null device\n\r");
			return;
		}

		// Print basic info
		LOCAL_PRINTF("NETDEV INFO [ID: %u]\n\r", dev->m_id);
		LOCAL_PRINTF("    Name: %s\n\r", dev->m_devName);
		LOCAL_PRINTF("    Virtual: %s\n\r", dev->isThisNetDevVirtual ? "Yes" : "No");

		// Flags
		LOCAL_PRINTF("    Flags: ");
		if (dev->m_flags == 0)
		{
			LOCAL_PRINTF("none");
		}
		else
		{
			uint8_t first = 1;
			if (dev->m_flags & e_flag_up)
			{
				LOCAL_PRINTF("%s%s", first ? "" : ",", "up");
				first = 0;
			}
			if (dev->m_flags & e_flag_broadcast)
			{
				LOCAL_PRINTF("%s%s", first ? "" : ",", "broadcast");
				first = 0;
			}
			if (dev->m_flags & e_flag_debug)
			{
				LOCAL_PRINTF("%s%s", first ? "" : ",", "debug");
				first = 0;
			}
			if (dev->m_flags & e_flag_loopback)
			{
				LOCAL_PRINTF("%s%s", first ? "" : ",", "loopback");
				first = 0;
			}
			if (dev->m_flags & e_flag_pointopoint)
			{
				LOCAL_PRINTF("%s%s", first ? "" : ",", "pointopoint");
				first = 0;
			}
			if (dev->m_flags & e_flag_running)
			{
				LOCAL_PRINTF("%s%s", first ? "" : ",", "running");
				first = 0;
			}
			if (dev->m_flags & e_flag_noarp)
			{
				LOCAL_PRINTF("%s%s", first ? "" : ",", "noarp");
				first = 0;
			}
			if (dev->m_flags & e_flag_promisc)
			{
				LOCAL_PRINTF("%s%s", first ? "" : ",", "promisc");
				first = 0;
			}
			if (dev->m_flags & e_flag_allmulti)
			{
				LOCAL_PRINTF("%s%s", first ? "" : ",", "allmulti");
				first = 0;
			}
			if (dev->m_flags & e_flag_master)
			{
				LOCAL_PRINTF("%s%s", first ? "" : ",", "master");
				first = 0;
			}
			if (dev->m_flags & e_flag_slave)
			{
				LOCAL_PRINTF("%s%s", first ? "" : ",", "slave");
				first = 0;
			}
			if (dev->m_flags & e_flag_multicast)
			{
				LOCAL_PRINTF("%s%s", first ? "" : ",", "multicast");
				first = 0;
			}
			if (dev->m_flags & e_flag_automedia)
			{
				LOCAL_PRINTF("%s%s", first ? "" : ",", "automedia");
				first = 0;
			}
			if (dev->m_flags & e_flag_dynamic)
			{
				LOCAL_PRINTF("%s%s", first ? "" : ",", "dynamic");
				first = 0;
			}
		}
		LOCAL_PRINTF("\n\r");

		// Oper state
		const char *state;
		switch (dev->m_operstate)
		{
		case e_oper_unknown:
			state = "unknown";
			break;
		case e_oper_notpresent:
			state = "notpresent";
			break;
		case e_oper_down:
			state = "down";
			break;
		case e_oper_lowerlayerdown:
			state = "lowerlayerdown";
			break;
		case e_oper_testing:
			state = "testing";
			break;
		case e_oper_dormant:
			state = "dormant";
			break;
		case e_oper_up:
			state = "up";
			break;
		default:
			state = "invalid";
			break;
		}
		LOCAL_PRINTF("    Oper State: %s\n\r", state);

		// Type
		const char *type;
		switch (dev->m_type)
		{
		case e_type_ether:
			type = "ether";
			break;
		case e_type_ieee802:
			type = "ieee802";
			break;
		case e_type_void:
			type = "void";
			break;
		default:
			type = "unknown";
			break;
		}
		LOCAL_PRINTF("    Type: %s\n\r", type);

		// MAC address
		LOCAL_PRINTF("    MAC: %02x:%02x:%02x:%02x:%02x:%02x\n\r",
					 dev->m_macAddr[0], dev->m_macAddr[1], dev->m_macAddr[2],
					 dev->m_macAddr[3], dev->m_macAddr[4], dev->m_macAddr[5]);

		// MTU
		LOCAL_PRINTF("    MTU: %u\n\r", dev->mtu);

		// IPv4
		ip_addr_t i4Addr = 0;
		ip_addr_t i4NetMask = 0;
		ip_addr_t i4Broadcast = 0;
		i4Addr = anos_ntohl(dev->m_in4Config.m_in4_addr);
		i4NetMask = anos_ntohl(dev->m_in4Config.m_netmask);
		i4Broadcast = anos_ntohl(dev->m_in4Config.m_broadcast);
		LOCAL_PRINTF("    IPv4: %u.%u.%u.%u/%u.%u.%u.%u Broadcast: %u.%u.%u.%u\n\r",
					 (i4Addr >> 24) & 0xFF,
					 (i4Addr >> 16) & 0xFF,
					 (i4Addr >> 8) & 0xFF,
					 i4Addr & 0xFF,
					 (i4NetMask >> 24) & 0xFF,
					 (i4NetMask >> 16) & 0xFF,
					 (i4NetMask >> 8) & 0xFF,
					 i4NetMask & 0xFF,
					 (i4Broadcast >> 24) & 0xFF,
					 (i4Broadcast >> 16) & 0xFF,
					 (i4Broadcast >> 8) & 0xFF,
					 i4Broadcast & 0xFF);

		// IPv6
		LOCAL_PRINTF("    IPv6: ");
		const anos_in6_config_t *in6 = &dev->m_in6Config;
		uint8_t first = 1;
		while (in6 != ANOS_NULL)
		{
			if (!first)
				LOCAL_PRINTF("          ");
			LOCAL_PRINTF("%04x:%04x:%04x:%04x:%04x:%04x:%04x:%04x/%u\n\r",
						 anos_ntohs((in6->m_in6_addr.addr[0] >> 16) & 0xFFFF),
						 anos_ntohs(in6->m_in6_addr.addr[0] & 0xFFFF),
						 anos_ntohs((in6->m_in6_addr.addr[1] >> 16) & 0xFFFF),
						 anos_ntohs(in6->m_in6_addr.addr[1] & 0xFFFF),
						 anos_ntohs((in6->m_in6_addr.addr[2] >> 16) & 0xFFFF),
						 anos_ntohs(in6->m_in6_addr.addr[2] & 0xFFFF),
						 anos_ntohs((in6->m_in6_addr.addr[3] >> 16) & 0xFFFF),
						 anos_ntohs(in6->m_in6_addr.addr[3] & 0xFFFF),
						 in6->m_prefixLen);
			in6 = in6->m_nextConfig_ptr;
			first = 0;
		}
		if (first)
			LOCAL_PRINTF("none\n\r");

		// Stats
		LOCAL_PRINTF("    Stats:\n\r");
		LOCAL_PRINTF("        RX Pkts: %u TX Pkts: %u\n\r",
					 (uint32_t)dev->m_netDevStatus.m_rxPackets,
					 (uint32_t)dev->m_netDevStatus.m_txPackets);
		LOCAL_PRINTF("        RX Drop: %u TX Drop: %u\n\r",
					 (uint32_t)dev->m_netDevStatus.m_rxFilterDropPackets,
					 (uint32_t)dev->m_netDevStatus.m_txHubDropPackets);
		LOCAL_PRINTF("        RX Bytes: %u TX Bytes: %u\n\r",
					 (uint32_t)dev->m_netDevStatus.m_rxBytes,
					 (uint32_t)dev->m_netDevStatus.m_txBytes);
		LOCAL_PRINTF("        RX Err: %u TX Err: %u\n\r",
					 (uint32_t)dev->m_netDevStatus.m_rxErrNum,
					 (uint32_t)dev->m_netDevStatus.m_txErrNum);
		LOCAL_PRINTF("        Err Callback: %u\n\r",
					 (uint32_t)dev->m_netDevStatus.m_errCallbackNum);
	}

#ifdef __cplusplus
}
#endif // Compatible C++