//--------------------------------------------------------------------------------
/* //-----------------------------------------------------------------------------
 * Organization: XDU				    ██████╗██╗  ██╗███████╗██╗███████╗██████╗
 * Engineer: Chsier                    ██╔════╝██║  ██║██╔════╝██║██╔════╝██╔══██╗
 * E-mail: 1481154662@qq.com           ██║     ███████║███████╗██║█████╗  ██████╔╝
 * Cnblogs: www.cnblogs.com/chsier     ██║     ██╔══██║╚════██║██║██╔══╝  ██╔══██╗
 *                                     ╚██████╗██║  ██║███████║██║███████╗██║  ██║
 * Create Date: 25-05-24 13:55:13
 * File Name: anos_ha_lmacdef.h
 * Module Name: anos hybrid access low mac def
 * Target Devices: *
 * Tool Versions: VScode
 *
 * Versions | Modify
 * ------------------
 * v-alpha  | 25-05-24
 * ------------------
 * Description:
 *
 *
 */
//-----------------------------------------------------------------------------
//---------------------------------------------------------------------------------

#ifndef __ANOS_HA_LMACDEF_H_PROTECT
#define __ANOS_HA_LMACDEF_H_PROTECT

/*---------------------------*\
		   Include
\*---------------------------*/
#include "anosdef.h"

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

#define ANOS_LOW_MAC_ADDR2 ANOS_DEVICE_802_11_MAC_ADDR2
#define ANOS_BROADCAST_ADDR {0xff, 0xff, 0xff, 0xff, 0xff, 0xff}
#define ANOS_ZERO_ADDR {0x00, 0x00, 0x00, 0x00, 0x00, 0x00}

#define ANOS_80211_MAC_HDR_LEN (36U)
#define ANOS_80211_MAC_MANAGE_HDR_LEN (24U) // 管理帧头长度


#define ANOS_LOW_MAC_ADDR_MAXLEN (6U)

// 中断号定义
#define ANOS_CAT_RX_INTC_ID (66U)		// 接收通道正常中断ID(长度上报中断)
#define ANOS_CAT_RX_ERROR_INTC_ID (67U) // 接收通道错误中断ID
#define ARBITER_ERROR_INTC_ID (68U) // 仲裁器错误中断ID
#define ANOS_CAT_TX_ERROR_INTC_ID (69U) // 发送通道错误中断ID
#define ANOS_RAT_TX_DONE_INTC_ID (70U)  // RAT 发送完成中断ID

// Tx 错误中断优先级 中断触发类型
#define ANOS_CAT_TX_ERR_INTC_PRIORITY (0x28)
#define ANOS_CAT_TX_ERR_INTC_TRIGGER (0x01)
// Arbiter 中断优先级 中断触发类型
#define ANOS_CAT_ARBITER_ERR_INTC_PRIORITY (0x20)
#define ANOS_CAT_ARBITER_ERR_INTC_TRIGGER (0x01)
// Rx 错误中断优先级 中断触发类型
#define ANOS_CAT_RX_ERR_INTC_PRIORITY (0x20)
#define ANOS_CAT_RX_ERR_INTC_TRIGGER (0x01)
// Rx 信息上报中断优先级 中断触发类型
#define ANOS_CAT_RX_INFO_INTC_PRIORITY (0x18)
#define ANOS_CAT_RX_INFO_INTC_TRIGGER (0x01)

	/*-------------------------------------------------------*\
					   Enum/Union/Struct
	\*-------------------------------------------------------*/

	extern const uint8_t const g_anos_ha_macAddr[ANOS_LOW_MAC_ADDR_MAXLEN];
	extern const uint8_t const g_anos_broadcast_macAddr[ANOS_LOW_MAC_ADDR_MAXLEN];
	extern const uint8_t const g_anos_all_zero_macAddr[ANOS_LOW_MAC_ADDR_MAXLEN];

	/*-------------------------------------------------------*\
				Referential function definition
	\*-------------------------------------------------------*/

#ifdef __cplusplus // Compatible C++
}
#endif
#endif // endif __ANOS_HA_LMACDEF_H_PROTECT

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