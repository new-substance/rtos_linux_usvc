
/*---------------------------*\
			Include
\*---------------------------*/
#include "arp.h"
#include "ipv6.h"
#include "anos_hmacdef.h"
#include "anosethdef.h"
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
#define DEBUG_LOCAL_LOG_OUTPUT 1
#if (DEBUG_LOCAL_LOG_OUTPUT == 1)
#define LOCAL_PRINTF LOG_PRINTF
#else
#define LOCAL_PRINTF
#endif

	ipv6_arp_entry_t gl_ipv6_arp_entry[ARP_ENTRY_SIZE];
	/*-------------------------------------------------------*\
						  Static PV
	\*-------------------------------------------------------*/

	/*-------------------------------------------------------*\
					Static fun declaration
	\*-------------------------------------------------------*/
	static anos_err_t anos_ipv6_arp_map_table();
	static anos_err_t ipv6_arp_entry_create(ipv6_addr_t *dest_ip_addr_ptr, uint8_t *dest_mac_addr);
	/*-------------------------------------------------------*\
					Static function body
	\*-------------------------------------------------------*/
	// need
	static anos_err_t anos_ipv6_arp_map_table()
	{
		anos_err_t r = ANOS_EOK;
		ipv6_addr_t ip_dest_1, ip_dest_2, ip_dest_3, ip_dest_4;
		ipv6_addr_t ip_dest_5, ip_dest_6, ip_dest_7, ip_dest_8;
		ipv6_addr_t ip_dest_9, ip_dest_10, ip_dest_11, ip_dest_12;
		ipv6_addr_t ip_dest_13, ip_dest_14;
		Ipv6_Addr_Aton(IEEE80211_NETDEV_DEST_IPV6_1, &ip_dest_1); // 鍙︿竴涓粓绔棤绾跨綉鍙ｇ殑ipv6
		Ipv6_Addr_Aton(IEEE80211_NETDEV_DEST_IPV6_2, &ip_dest_2); // 鏈粓绔棤绾跨綉鍙ｇ殑ipv6

		Ipv6_Addr_Aton(ETH_NETDEV_DEST_IPV6_3, &ip_dest_3); // 缁堢鐩磋繛pc ipv6
		Ipv6_Addr_Aton(ETH_NETDEV_DEST_IPV6_4, &ip_dest_4); // 鏈粓绔互澶綉鍙ｇ殑ipv6

		Ipv6_Addr_Aton("2001:4567:2222::0000:0002", &ip_dest_11); // PC1
		Ipv6_Addr_Aton("2001:4567:2222::0000:0001", &ip_dest_5);  // dev1_eth
		Ipv6_Addr_Aton("2001:4567:3333::0000:0001", &ip_dest_6);  // dev1_ha
		Ipv6_Addr_Aton("2001:4567:5555::0000:0002", &ip_dest_7);  // pc2
		Ipv6_Addr_Aton("2001:4567:5555::0000:0001", &ip_dest_8);  // dev2_eth
		Ipv6_Addr_Aton("2001:4567:6666::0000:0001", &ip_dest_9);  // dev2_ha
		Ipv6_Addr_Aton("2001:4567:7777::0000:0002", &ip_dest_12); // Pc3
		Ipv6_Addr_Aton("2001:4567:7777::0000:0001", &ip_dest_13); // dev3_eth
		Ipv6_Addr_Aton("2001:4567:8888::0000:0001", &ip_dest_14); // dev3_ha

		static uint8_t dest_ip_mac_addr_1[ANOS_HIGH_MAC_ADDR_MAXLEN] = {0x28, 0xd0, 0x43, 0x92, 0x68, 0x6d}; // 鍙︿竴涓粓绔棤绾跨綉鍙ｇ殑mac
		static uint8_t dest_ip_mac_addr_2[ANOS_HIGH_MAC_ADDR_MAXLEN] = {0xbb, 0xbb, 0xbb, 0xff, 0xad, 0x73}; // 鏈粓绔棤绾跨綉鍙ｇ殑mac

		static uint8_t dest_ip_mac_addr_3[ANOS_HIGH_MAC_ADDR_MAXLEN] = {0x10, 0xff, 0xe0, 0x5f, 0x11, 0x12}; // 鐩磋繛pc mac
		static uint8_t dest_ip_mac_addr_4[ANOS_HIGH_MAC_ADDR_MAXLEN] = {0xff, 0xff, 0xff, 0xaa, 0xaa, 0xaa}; // 鏈粓绔互澶綉鍙ｇ殑mac

		// static uint8_t dest_ip_mac_addr_11[ANOS_HIGH_MAC_ADDR_MAXLEN] = {0x00, 0xe0, 0x4f, 0x83, 0xdc, 0x0e}; // PC1
		// static uint8_t dest_ip_mac_addr_11[ANOS_HIGH_MAC_ADDR_MAXLEN] = {0x10, 0xff, 0xe0, 0x5f, 0x8b, 0x94}; // PC1
		// static uint8_t dest_ip_mac_addr_11[ANOS_HIGH_MAC_ADDR_MAXLEN] = {0x00, 0xe0, 0x4d, 0x39, 0x07, 0xb4};//PC1
		static uint8_t dest_ip_mac_addr_11[ANOS_HIGH_MAC_ADDR_MAXLEN] = {0x00, 0xe0, 0x4c, 0x1b, 0x2f, 0x08}; // PC1
		static uint8_t dest_ip_mac_addr_5[ANOS_HIGH_MAC_ADDR_MAXLEN] = {0x00, 0x0a, 0x35, 0xa1, 0x02, 0xbb};  // dev1_eth
		static uint8_t dest_ip_mac_addr_6[ANOS_HIGH_MAC_ADDR_MAXLEN] = {0x22, 0xcc, 0x25, 0x71, 0x06, 0xbb};  // dev1_ha

		// static uint8_t dest_ip_mac_addr_7[ANOS_HIGH_MAC_ADDR_MAXLEN] = {0x00, 0xe0, 0x4d, 0x39, 0x07, 0xb4}; // pc2
		// static uint8_t dest_ip_mac_addr_7[ANOS_HIGH_MAC_ADDR_MAXLEN] = {0x00, 0xe0, 0x4f, 0x83, 0xdc, 0x0e}; // pc2
		static uint8_t dest_ip_mac_addr_7[ANOS_HIGH_MAC_ADDR_MAXLEN] = {0x10, 0xff, 0xe0, 0x5c, 0xfe, 0x12}; // pc2
		static uint8_t dest_ip_mac_addr_8[ANOS_HIGH_MAC_ADDR_MAXLEN] = {0x10, 0xff, 0xe0, 0x5c, 0xfe, 0x13}; // dev2_eth
		static uint8_t dest_ip_mac_addr_9[ANOS_HIGH_MAC_ADDR_MAXLEN] = {0x10, 0xff, 0xe0, 0x5c, 0xfe, 0x14}; // dev2_ha

		static uint8_t dest_ip_mac_addr_12[ANOS_HIGH_MAC_ADDR_MAXLEN] = {0x00, 0xe0, 0x4c, 0x1b, 0x2f, 0x08}; // pc3
		static uint8_t dest_ip_mac_addr_13[ANOS_HIGH_MAC_ADDR_MAXLEN] = {0x11, 0x22, 0x33, 0x5c, 0xfe, 0x20}; // dev3_eth
		static uint8_t dest_ip_mac_addr_14[ANOS_HIGH_MAC_ADDR_MAXLEN] = {0x10, 0xff, 0xe0, 0x5c, 0xfe, 0x21}; // dev3_ha

		r |= ipv6_arp_entry_create(&ip_dest_1, dest_ip_mac_addr_1); // 鍙︿竴涓粓绔棤绾跨綉鍙ｇ殑arp

		r |= ipv6_arp_entry_create(&ip_dest_2, dest_ip_mac_addr_2); // 鏈粓绔棤绾跨綉鍙ｇ殑arp

		r |= ipv6_arp_entry_create(&ip_dest_3, dest_ip_mac_addr_3); // 缁堢鐩磋繛pc鐨刟rp
		r |= ipv6_arp_entry_create(&ip_dest_4, dest_ip_mac_addr_4); // 鏈粓绔互澶綉鍙ｇ殑arp

		r |= ipv6_arp_entry_create(&ip_dest_11, dest_ip_mac_addr_11);
		r |= ipv6_arp_entry_create(&ip_dest_5, dest_ip_mac_addr_5);
		r |= ipv6_arp_entry_create(&ip_dest_6, dest_ip_mac_addr_6);
		r |= ipv6_arp_entry_create(&ip_dest_7, dest_ip_mac_addr_7);
		r |= ipv6_arp_entry_create(&ip_dest_8, dest_ip_mac_addr_8);
		r |= ipv6_arp_entry_create(&ip_dest_9, dest_ip_mac_addr_9);

		r |= ipv6_arp_entry_create(&ip_dest_12, dest_ip_mac_addr_12);
		r |= ipv6_arp_entry_create(&ip_dest_13, dest_ip_mac_addr_13);
		r |= ipv6_arp_entry_create(&ip_dest_14, dest_ip_mac_addr_14);
		//		Ipv6_Addr_Aton("2001:4567:1111::1000:0100", &ip_dest_7); // test!!
		//		Ipv6_Addr_Aton("2001:4567:1111::1000:0200", &ip_dest_8);
		//		static uint8_t dest_ip_mac_addr_7[ANOS_HIGH_MAC_ADDR_MAXLEN] = {0x00, 0x0c, 0x29, 0x1c, 0xa8, 0xa4};
		//		static uint8_t dest_ip_mac_addr_8[ANOS_HIGH_MAC_ADDR_MAXLEN] = {0x00, 0x0c, 0x29, 0xb9, 0x9b, 0xb8};
		//		r |= ipv6_arp_entry_create(&ip_dest_7, dest_ip_mac_addr_7);
		//		r |= ipv6_arp_entry_create(&ip_dest_8, dest_ip_mac_addr_8);
		return r;
	}

	// need
	static anos_err_t ipv6_arp_entry_create(ipv6_addr_t *dest_ip_addr_ptr, uint8_t *dest_mac_addr)
	{
		int16_t j;

		if (dest_ip_addr_ptr == ANOS_NULL)
		{
			LOCAL_PRINTF("ERR: ipv6_arp_entry_create:first arg is a nullptr.\n\r");
			return ANOS_ERROR;
		}
		j = ipv6_find_free_arp_entry();

		if (j >= 0 && j < ARP_ENTRY_SIZE)
		{
			memcpy(&gl_ipv6_arp_entry[j].ip_addr, dest_ip_addr_ptr, sizeof(ipv6_addr_t));
			memcpy(&gl_ipv6_arp_entry[j].mac_addr, dest_mac_addr, ANOS_HIGH_MAC_ADDR_MAXLEN);
			return ANOS_EOK;
		}

		return ANOS_ERROR;
	}
	/*-------------------------------------------------------*\
					Extern function body
	\*-------------------------------------------------------*/
	// 初始化全局静态ipv6 arp条目，每个条目的ipv6地址与映射的mac地址初始化为0
	anos_err_t Ipv6_Static_Arp_Entry_Init()
	{
		int32_t i;
		anos_err_t r;
		for (i = 0; i < ARP_ENTRY_SIZE; ++i)
		{
			anos_mac_set_zero_addr(gl_ipv6_arp_entry[i].mac_addr);
			// memset(&gl_ipv6_arp_entry[i].ip_addr, 0, NOS_IP_ADDR_LEN);
			ipv6_addr_set_zero(&gl_ipv6_arp_entry[i].ip_addr);
		}

		r = anos_ipv6_arp_map_table();
		return r;
	}

	// 从本地静态ipv6 arp表中搜索ipv6地址对应的mac地址,找到，则0<i<32
	int16_t Ipv6_Arp_Entry_Search(const ipv6_addr_t *ipv6_addr_ptr)
	{
		int16_t i;

		if (ipv6_addr_ptr == ANOS_NULL)
		{
			LOCAL_PRINTF("ERR:arg is a nullptr.\n\r");
			return ANOS_ERROR;
		}
		for (i = 0; i < ARP_ENTRY_SIZE; ++i)
		{
			if (ipv6_addr_is_equal(ipv6_addr_ptr, &(gl_ipv6_arp_entry[i].ip_addr)))
			{
				return i;
			}
		}
		return ANOS_ERROR;
	}

	void arp_eth_mac_entry_receive(anos_pktd_t *pbuf_ptr)
	{
		int16_t i, j;
		ipv6_hdr_t *ipv6_hdr_ptr;
		// 暂时还没定义以太网mac头
		anos_eth_hdr_t *ipv6_eth_hdr_ptr;

		ipv6_hdr_ptr = pbuf_ptr->mu_ipHdr_ptr.m_ipv6Hdr_ptr;
		j = Ipv6_Arp_Entry_Search(&ipv6_hdr_ptr->src_addr);
		if (j < 0)
		{
			i = ipv6_find_free_arp_entry();

			ipv6_hdr_ptr = pbuf_ptr->mu_ipHdr_ptr.m_ipv6Hdr_ptr;
			// 没定义以太网mac头
			ipv6_eth_hdr_ptr = (anos_eth_hdr_t *)(&pbuf_ptr->mu_macHdr_ptr.ieee8023MacHdr_ptr->m_ethMacHdr);
			memcpy(&gl_ipv6_arp_entry[i].ip_addr, &ipv6_hdr_ptr->src_addr, sizeof(ipv6_addr_t));
			memcpy(&gl_ipv6_arp_entry[i].mac_addr, &ipv6_eth_hdr_ptr->m_src_addr, ANOS_HIGH_MAC_ADDR_MAXLEN);
		}
	}

	int16_t ipv6_find_free_arp_entry()
	{
		int16_t j = -1;
		int16_t i;

		for (i = 0; i < ARP_ENTRY_SIZE; ++i)
		{
			if (ipv6_addr_isany_val(&(gl_ipv6_arp_entry[i].ip_addr)))
			{
				// 找到没有映射到的arp条目下标索引
				j = i;
				return i;
			}
		}

		// 本地ipv6 arp条目已满
		if (j == -1)
		{
			return -1;
		}
	}

#ifdef __cplusplus
}
#endif // Compatible C++
