
/*---------------------------*\
			Include
\*---------------------------*/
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
#define DEBUG_LOCAL_LOG_OUTPUT 1
#if (DEBUG_LOCAL_LOG_OUTPUT == 1)
#define LOCAL_PRINTF LOG_PRINTF
#else
#define LOCAL_PRINTF
#endif

	/**
	 * @brief 全局路由表
	 */
	anos_list_t g_route_table;

	/*-------------------------------------------------------*\
						  Static PV
	\*-------------------------------------------------------*/

	/*-------------------------------------------------------*\
					Static fun declaration
	\*-------------------------------------------------------*/

	/*-------------------------------------------------------*\
					Static function body
	\*-------------------------------------------------------*/
	// static anos_err_t ipv4_add_route(anos_netdevd_t *netdev_ptr,
	//                                  ip_addr_t ip_addr,
	//                                  ip_addr_t netmask,
	//                                  ip_addr_t gateway)
	// {
	//     route_entry_t *route_entry_ptr;

	//     if (__anos_unlikely(!netdev_ptr))
	//         return ANOS_ERROR;

	//     route_entry_ptr = (route_entry_t *)malloc(sizeof(route_entry_t));
	//     if (!route_entry_ptr)
	//     {
	//         LOCAL_PRINTF("ERR:ipv4_add_route: no free space for allocating a route entry.\n\r");
	//         return ANOS_ENOMEM;
	//     }

	//     /* Record routing information */
	//     route_entry_ptr->netdev_ptr = netdev_ptr;
	//     route_entry_ptr->ip_addr = ip_addr;
	//     route_entry_ptr->netmask = netmask;
	//     route_entry_ptr->gateway = gateway;

	//     _creat_irqstatus();
	//     _save_irqstatus();
	//     anos_list_add_tail(&g_route_table, &(route_entry_ptr->route_node));
	//     _restore_irqstatus();

	//     return ANOS_EOK;
	// }

	static void ipv4_del_route(route_entry_t *route_entry_ptr)
	{

		if (__anos_unlikely(!route_entry_ptr))
			return;

		_creat_irqstatus();
		_save_irqstatus();
		anos_list_del(&g_route_table, &(route_entry_ptr->route_node));
		_restore_irqstatus();
		free(route_entry_ptr);
	}

	/*-------------------------------------------------------*\
					Extern function body
	\*-------------------------------------------------------*/
	void Ipv4_Init()
	{
		anos_list_init(&g_route_table);
	}

	anos_err_t Ipv4_Aton(const uint8_t *ip_string, ip_addr_t *ip_addr_be)
	{
		const uint8_t *separator = "...";
		uint8_t *addr = (uint8_t *)ip_addr_be;
		uint8_t *endptr;
		unsigned long value;

		while (1)
		{
			value = strtoul(ip_string, &endptr, 0);
			// no digit
			if (ip_string == endptr)
				return ANOS_ERROR;
			if (value > 0xff)
				return ANOS_ERROR;
			*(addr++) = value;
			if (*endptr != *separator)
				return ANOS_ERROR;
			if (!*(separator++))
				return ANOS_EOK;
			// point to next value
			ip_string = (endptr + 1);
		}
	}

	/**
	 * @brief Convert IPv4 address to dotted-quad notation
	 *
	 * @param ip_addr IPv4 address (network byte order)
	 * @return uint8_t* IPv4 address in dotted-quad notation
	 */
	uint8_t *Ipv4_Ntoa(const ip_addr_t *ip_addr_be)
	{
		/* "xxx.xxx.xxx.xxx" */
		uint8_t ip_str[16];
		uint8_t *addr = (uint8_t *)ip_addr_be;

		sprintf(ip_str, "%d.%d.%d.%d", addr[0], addr[1], addr[2], addr[3]);
		return ip_str;
	}

	anos_err_t Ipv4_Atoh(const uint8_t *ip_string, ip_addr_t *ip_addr_le)
	{
		ip_addr_t ip_addr_be;
		anos_err_t err;

		err = Ipv4_Aton(ip_string, &ip_addr_be);
		if (err != ANOS_EOK)
		{
			*ip_addr_le = IP_ADDR_ANY;
			return ANOS_ERROR;
		}

		*ip_addr_le = anos_ntohl(ip_addr_be);
		return ANOS_EOK;
	}

	uint8_t *Ipv4_Htoa(ip_addr_t *ip_addr_le)
	{
		ip_addr_t ip_addr_be;

		ip_addr_be = anos_htonl(*ip_addr_le);
		return Ipv4_Ntoa(&ip_addr_be);
	}
#ifdef __cplusplus
}
#endif // Compatible C++
