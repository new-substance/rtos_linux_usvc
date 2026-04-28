//--------------------------------------------------------------------------------
/* //-----------------------------------------------------------------------------
 * Organization: XDU				    ██████╗██╗  ██╗███████╗██╗███████╗██████╗
 * Engineer: Chsier                    ██╔════╝██║  ██║██╔════╝██║██╔════╝██╔══██╗
 * E-mail: 1481154662@qq.com           ██║     ███████║███████╗██║█████╗  ██████╔╝
 * Cnblogs: www.cnblogs.com/chsier     ██║     ██╔══██║╚════██║██║██╔══╝  ██╔══██╗
 *                                     ╚██████╗██║  ██║███████║██║███████╗██║  ██║
 * Create Date: 25-05-24 13:55:54
 * File Name: anos_ha_lmacdef.c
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

/*---------------------------*\
			Include
\*---------------------------*/
#include "anos_ha_lmacdef.h"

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
	 * @brief Hybrid Access 本机MAC地址(Addr2)
	 */
	const uint8_t const g_anos_ha_macAddr[ANOS_LOW_MAC_ADDR_MAXLEN] = ANOS_LOW_MAC_ADDR2;

	/**
	 * @brief Hybrid Access 广播地址
	 */
	const uint8_t const g_anos_broadcast_macAddr[ANOS_LOW_MAC_ADDR_MAXLEN] = ANOS_BROADCAST_ADDR;

	/**
	 * @brief Hybrid Access 全0地址
	 */
	const uint8_t const g_anos_all_zero_macAddr[ANOS_LOW_MAC_ADDR_MAXLEN] = ANOS_ZERO_ADDR;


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

#ifdef __cplusplus
}
#endif // Compatible C++