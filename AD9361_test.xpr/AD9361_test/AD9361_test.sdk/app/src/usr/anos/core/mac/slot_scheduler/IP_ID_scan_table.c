
/*
 * @Organization: XDU
 * @Author: zelda
 * @Date: 2024-07-30 14:47:38
 * @LastEditors: Do not edit
 * @LastEditTime: 2024-07-30 15:43:01
 * @FilePath: \MixedAccess_STABLE\fpga.sdk\Mix_Access\src\core\mac\80211\IP_ID_scan_table.c
 * @Tool Versions: VScode
 * @Description: 根据IP查找ID
 */

/*---------------------------*\
			Include
\*---------------------------*/
#include "IP_ID_scan_table.h"

#ifdef __cplusplus
extern "C"
{
#endif // Compatible C++
	   /*-------------------------------------------------------*\
							 Static PV
	   \*-------------------------------------------------------*/

#define MAX_DEVICES 32

	union olsr_ip_addr device_table[MAX_DEVICES];
	/*-------------------------------------------------------*\
					Static fun declaration
	\*-------------------------------------------------------*/
	uint8_t IPV6_ID_scan_table(union olsr_ip_addr *f_NetDev_Id_Addr_Ptr)
	{
		uint8_t NetDev_ID = 0;
		uint8_t ix;

		inet_pton(AF_INET6, "2001:4567:3333::1", &device_table[0].v6);
		inet_pton(AF_INET6, "2001:4567:6666::1", &device_table[1].v6);
		inet_pton(AF_INET6, "2001:4567:8888::1", &device_table[2].v6);

		// inet_pton(AF_INET6, "2001:4567:1111::1000:1", &device_table[0].v6);
		// inet_pton(AF_INET6, "2608:f0d0:1002:2:1:242:c0a8:6402", &device_table[1].v6);
		// inet_pton(AF_INET6, "2608:f0d0:1002:2:1:242:c0a8:6403", &device_table[2].v6);
		// inet_pton(AF_INET6, "2608:f0d0:1002:2:1:242:c0a8:6404", &device_table[3].v6);
		// inet_pton(AF_INET6, "2608:f0d0:1002:2:1:242:c0a8:6405", &device_table[4].v6);
		// inet_pton(AF_INET6, "2608:f0d0:1002:2:1:242:c0a8:6406", &device_table[5].v6);
		// inet_pton(AF_INET6, "2608:f0d0:1002:2:1:242:c0a8:6407", &device_table[6].v6);
		// inet_pton(AF_INET6, "2608:f0d0:1002:2:1:242:c0a8:6408", &device_table[7].v6);
		// inet_pton(AF_INET6, "2608:f0d0:1002:2:1:242:c0a8:6409", &device_table[8].v6);
		// inet_pton(AF_INET6, "2608:f0d0:1002:2:1:242:c0a8:640a", &device_table[9].v6);
		// inet_pton(AF_INET6, "2608:f0d0:1002:2:1:242:c0a8:640b", &device_table[10].v6);
		// inet_pton(AF_INET6, "2608:f0d0:1002:2:1:242:c0a8:640c", &device_table[11].v6);
		// inet_pton(AF_INET6, "2608:f0d0:1002:2:1:242:c0a8:640d", &device_table[12].v6);
		// inet_pton(AF_INET6, "2608:f0d0:1002:2:1:242:c0a8:640e", &device_table[13].v6);
		// inet_pton(AF_INET6, "2608:f0d0:1002:2:1:242:c0a8:640f", &device_table[14].v6);
		// inet_pton(AF_INET6, "2608:f0d0:1002:2:1:242:c0a8:6410", &device_table[15].v6);

		// inet_pton(AF_INET6, "2001:4567:1111:10::4574", &device_table[15].v6);
		// inet_pton(AF_INET6, "2001:4567:1111:10::4575", &device_table[16].v6);
		// inet_pton(AF_INET6, "2001:4567:1111:10::4576", &device_table[17].v6);
		// inet_pton(AF_INET6, "2001:4567:1111:10::4577", &device_table[18].v6);
		// inet_pton(AF_INET6, "2001:4567:1111:10::4578", &device_table[19].v6);
		// inet_pton(AF_INET6, "2001:4567:1111:10::4579", &device_table[20].v6);
		// inet_pton(AF_INET6, "2001:4567:1111:10::457a", &device_table[21].v6);
		// inet_pton(AF_INET6, "2001:4567:1111:10::457b", &device_table[22].v6);
		// inet_pton(AF_INET6, "2001:4567:1111:10::457c", &device_table[23].v6);
		// inet_pton(AF_INET6, "2001:4567:1111:10::457d", &device_table[24].v6);
		// inet_pton(AF_INET6, "2001:4567:1111:10::457e", &device_table[25].v6);
		// inet_pton(AF_INET6, "2001:4567:1111:10::457f", &device_table[26].v6);
		// inet_pton(AF_INET6, "2001:4567:1111:10::4580", &device_table[27].v6);
		// inet_pton(AF_INET6, "2001:4567:1111:10::4581", &device_table[28].v6);
		// inet_pton(AF_INET6, "2001:4567:1111:10::4582", &device_table[29].v6);
		// inet_pton(AF_INET6, "2001:4567:1111:10::4583", &device_table[30].v6);
		// inet_pton(AF_INET6, "2001:4567:1111:10::4584", &device_table[31].v6);

		// for (uint8_t ix = 0; ix <= MAX_DEVICES; ix++)
		// {
		// 	if (olsr_ipv6_addr_is_equal(f_NetDev_Id_Addr_Ptr, &device_table[ix]))
		// 	{
		// 		NetDev_ID++;
		// 		return NetDev_ID;
		// 	}
		// }

		if (olsr_ipv6_addr_is_equal(f_NetDev_Id_Addr_Ptr, &device_table[0]))
		{
			NetDev_ID = 1;
		}
		else if (olsr_ipv6_addr_is_equal(f_NetDev_Id_Addr_Ptr, &device_table[1]))
		{
			NetDev_ID = 2;
		}
		else if (olsr_ipv6_addr_is_equal(f_NetDev_Id_Addr_Ptr, &device_table[2]))
		{
			NetDev_ID = 3;
		}
		else if (olsr_ipv6_addr_is_equal(f_NetDev_Id_Addr_Ptr, &device_table[3]))
		{
			NetDev_ID = 4;
		}
		else if (olsr_ipv6_addr_is_equal(f_NetDev_Id_Addr_Ptr, &device_table[4]))
		{
			NetDev_ID = 5;
		}
		else if (olsr_ipv6_addr_is_equal(f_NetDev_Id_Addr_Ptr, &device_table[5]))
		{
			NetDev_ID = 6;
		}
		else if (olsr_ipv6_addr_is_equal(f_NetDev_Id_Addr_Ptr, &device_table[6]))
		{
			NetDev_ID = 7;
		}
		else if (olsr_ipv6_addr_is_equal(f_NetDev_Id_Addr_Ptr, &device_table[7]))
		{
			NetDev_ID = 8;
		}
		else if (olsr_ipv6_addr_is_equal(f_NetDev_Id_Addr_Ptr, &device_table[8]))
		{
			NetDev_ID = 9;
		}
		else if (olsr_ipv6_addr_is_equal(f_NetDev_Id_Addr_Ptr, &device_table[9]))
		{
			NetDev_ID = 10;
		}
		else if (olsr_ipv6_addr_is_equal(f_NetDev_Id_Addr_Ptr, &device_table[10]))
		{
			NetDev_ID = 11;
		}
		else if (olsr_ipv6_addr_is_equal(f_NetDev_Id_Addr_Ptr, &device_table[11]))
		{
			NetDev_ID = 12;
		}
		else if (olsr_ipv6_addr_is_equal(f_NetDev_Id_Addr_Ptr, &device_table[12]))
		{
			NetDev_ID = 13;
		}
		else if (olsr_ipv6_addr_is_equal(f_NetDev_Id_Addr_Ptr, &device_table[13]))
		{
			NetDev_ID = 14;
		}
		else if (olsr_ipv6_addr_is_equal(f_NetDev_Id_Addr_Ptr, &device_table[14]))
		{
			NetDev_ID = 15;
		}
		else if (olsr_ipv6_addr_is_equal(f_NetDev_Id_Addr_Ptr, &device_table[15]))
		{
			NetDev_ID = 16;
		}
		else
			NetDev_ID = 0;
		return NetDev_ID;
	}

	// uint8_t IP_ID_scan_table(uint32_t S_addr)
	// {
	// 	uint8_t NetDev_ID;
	// 	uint8_t addr_str[16];
	// 	sprintf(addr_str, "%d.%d.%d.%d", (uint8_t)S_addr, (uint8_t)(S_addr >> 8), (uint8_t)(S_addr >> 16), (uint8_t)(S_addr >> 24));
	// 	if (strncmp(addr_str, "192.168.251.1", strlen("192.168.251.1")) == 0)
	// 		NetDev_ID = 1;
	// 	else if (strncmp(addr_str, "192.168.251.2", strlen("192.168.251.2")) == 0)
	// 		NetDev_ID = 2;
	// 	else if (strncmp(addr_str, "192.168.251.3", strlen("192.168.251.3")) == 0)
	// 		NetDev_ID = 3;
	// 	else if (strncmp(addr_str, "192.168.251.4", strlen("192.168.251.4")) == 0)
	// 		NetDev_ID = 4;
	// 	else if (strncmp(addr_str, "192.168.251.5", strlen("192.168.251.5")) == 0)
	// 		NetDev_ID = 5;
	// 	else if (strncmp(addr_str, "192.168.251.6", strlen("192.168.251.6")) == 0)
	// 		NetDev_ID = 6;
	// 	else if (strncmp(addr_str, "192.168.251.7", strlen("192.168.251.7")) == 0)
	// 		NetDev_ID = 7;
	// 	else if (strncmp(addr_str, "192.168.251.8", strlen("192.168.251.8")) == 0)
	// 		NetDev_ID = 8;
	// 	else if (strncmp(addr_str, "192.168.251.9", strlen("192.168.251.9")) == 0)
	// 		NetDev_ID = 9;
	// 	else if (strncmp(addr_str, "192.168.251.10", strlen("192.168.251.10")) == 0)
	// 		NetDev_ID = 10;
	// 	else if (strncmp(addr_str, "192.168.251.11", strlen("192.168.251.11")) == 0)
	// 		NetDev_ID = 11;
	// 	else if (strncmp(addr_str, "192.168.251.12", strlen("192.168.251.12")) == 0)
	// 		NetDev_ID = 12;
	// 	else if (strncmp(addr_str, "192.168.251.13", strlen("192.168.251.13")) == 0)
	// 		NetDev_ID = 13;
	// 	else if (strncmp(addr_str, "192.168.251.14", strlen("192.168.251.14")) == 0)
	// 		NetDev_ID = 14;
	// 	else if (strncmp(addr_str, "192.168.251.15", strlen("192.168.251.15")) == 0)
	// 		NetDev_ID = 15;
	// 	else if (strncmp(addr_str, "192.168.251.16", strlen("192.168.251.16")) == 0)
	// 		NetDev_ID = 16;
	// 	else if (strncmp(addr_str, "192.168.251.17", strlen("192.168.251.17")) == 0)
	// 		NetDev_ID = 17;
	// 	else if (strncmp(addr_str, "192.168.251.18", strlen("192.168.251.18")) == 0)
	// 		NetDev_ID = 18;
	// 	else if (strncmp(addr_str, "192.168.251.19", strlen("192.168.251.19")) == 0)
	// 		NetDev_ID = 19;
	// 	else if (strncmp(addr_str, "192.168.251.20", strlen("192.168.251.20")) == 0)
	// 		NetDev_ID = 20;
	// 	else if (strncmp(addr_str, "192.168.251.21", strlen("192.168.251.21")) == 0)
	// 		NetDev_ID = 21;
	// 	else if (strncmp(addr_str, "192.168.251.22", strlen("192.168.251.22")) == 0)
	// 		NetDev_ID = 22;
	// 	else if (strncmp(addr_str, "192.168.251.23", strlen("192.168.251.23")) == 0)
	// 		NetDev_ID = 23;
	// 	else if (strncmp(addr_str, "192.168.251.24", strlen("192.168.251.24")) == 0)
	// 		NetDev_ID = 24;
	// 	else if (strncmp(addr_str, "192.168.251.25", strlen("192.168.251.25")) == 0)
	// 		NetDev_ID = 25;
	// 	else if (strncmp(addr_str, "192.168.251.26", strlen("192.168.251.26")) == 0)
	// 		NetDev_ID = 26;
	// 	else if (strncmp(addr_str, "192.168.251.27", strlen("192.168.251.27")) == 0)
	// 		NetDev_ID = 27;
	// 	else if (strncmp(addr_str, "192.168.251.28", strlen("192.168.251.28")) == 0)
	// 		NetDev_ID = 28;
	// 	else if (strncmp(addr_str, "192.168.251.29", strlen("192.168.251.29")) == 0)
	// 		NetDev_ID = 29;
	// 	else if (strncmp(addr_str, "192.168.251.30", strlen("192.168.251.30")) == 0)
	// 		NetDev_ID = 30;
	// 	else if (strncmp(addr_str, "192.168.251.31", strlen("192.168.251.31")) == 0)
	// 		NetDev_ID = 31;
	// 	else if (strncmp(addr_str, "192.168.251.32", strlen("192.168.251.32")) == 0)
	// 		NetDev_ID = 32;
	// 	else
	// 		NetDev_ID = 0;
	// 	return NetDev_ID;
	// }
	/*-------------------------------------------------------*\
				Related referential function body
	\*-------------------------------------------------------*/

#ifdef __cplusplus
}
#endif // Compatible C++
