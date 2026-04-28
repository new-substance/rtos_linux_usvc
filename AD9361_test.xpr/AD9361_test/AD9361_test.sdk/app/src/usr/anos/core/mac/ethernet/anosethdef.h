//--------------------------------------------------------------------------------
/* //-----------------------------------------------------------------------------
 * Organization: XDU				    ██████╗██╗  ██╗███████╗██╗███████╗██████╗
 * Engineer: Chsier                    ██╔════╝██║  ██║██╔════╝██║██╔════╝██╔══██╗
 * E-mail: 1481154662@qq.com           ██║     ███████║███████╗██║█████╗  ██████╔╝
 * Cnblogs: www.cnblogs.com/chsier     ██║     ██╔══██║╚════██║██║██╔══╝  ██╔══██╗
 *                                     ╚██████╗██║  ██║███████║██║███████╗██║  ██║
 * Create Date: 25-03-07 11:09:45
 * File Name: anosethdef.h
 * Module Name: ETH (802.3) Defination
 * Target Devices: *
 * Tool Versions: VScode
 *
 * Versions | Modify
 * ------------------
 * v-alpha  | 25-03-07
 * ------------------
 * Description:
 * 以太网定义文件
 *
 */
//-----------------------------------------------------------------------------
//---------------------------------------------------------------------------------

#ifndef __ANOS_ETHDEF_H_PROTECT
#define __ANOS_ETHDEF_H_PROTECT

/*---------------------------*\
		   Include
\*---------------------------*/
#include "anosdef.h"
#include "anos_usrcfg.h"
#include "anos80211def.h"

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

#define ANOS_ETH_ADDR_LEN (ANOS_HIGH_MAC_ADDR_MAXLEN)

	typedef struct
	{
		uint8_t m_dest_addr[ANOS_ETH_ADDR_LEN];
		uint8_t m_src_addr[ANOS_ETH_ADDR_LEN];
		uint16_t m_type;
	} __anos_packed anos_eth_hdr_t; // 14

#define ANOS_ETH_HDR_LEN sizeof(anos_eth_hdr_t)

#define ANOS_ETH_PAD_SIZE (IEEE80211_MAC_HDR_LEN - ANOS_ETH_HDR_LEN)

	typedef struct
	{
		uint8_t m_padding[ANOS_ETH_PAD_SIZE];
		anos_eth_hdr_t m_ethMacHdr;
	} __anos_packed anos_eth_pad_hdr_t; // 24bytes

#define ANOS_ETH_PAD_HDR_LEN sizeof(anos_eth_pad_hdr_t)

	/*-------------------------------------------------------*\
					   Enum/Union/Struct
	\*-------------------------------------------------------*/
	/**
	 * @ingroup ieee
	 * A list of often ethtypes (although lwIP does not use all of them).
	 * @note 注意大小端(字节序)问题!
	 */
	enum mac_ieee_eth_type
	{
		/** Internet protocol v4 */
		ETHTYPE_IP = 0x0800U,
		/** Address resolution protocol */
		ETHTYPE_ARP = 0x0806U,
		/** Wake on lan */
		ETHTYPE_WOL = 0x0842U,
		/** RARP */
		ETHTYPE_RARP = 0x8035U,
		/** Virtual local area network */
		ETHTYPE_VLAN = 0x8100U,
		/** Internet protocol v6 */
		ETHTYPE_IPV6 = 0x86DDU,
		/** PPP Over Ethernet Discovery Stage */
		ETHTYPE_PPPOEDISC = 0x8863U,
		/** PPP Over Ethernet Session Stage */
		ETHTYPE_PPPOE = 0x8864U,
		/** Jumbo Frames */
		ETHTYPE_JUMBO = 0x8870U,
		/** Process field network */
		ETHTYPE_PROFINET = 0x8892U,
		/** Ethernet for control automation technology */
		ETHTYPE_ETHERCAT = 0x88A4U,
		/** Link layer discovery protocol */
		ETHTYPE_LLDP = 0x88CCU,
		/** Serial real-time communication system */
		ETHTYPE_SERCOS = 0x88CDU,
		/** Media redundancy protocol */
		ETHTYPE_MRP = 0x88E3U,
		/** Precision time protocol */
		ETHTYPE_PTP = 0x88F7U,
		/** Q-in-Q, 802.1ad */
		ETHTYPE_QINQ = 0x9100U
	};

	/*-------------------------------------------------------*\
				Referential function definition
	\*-------------------------------------------------------*/

#ifdef __cplusplus // Compatible C++
}
#endif
#endif // endif __ANOS_ETHDEF_H_PROTECT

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