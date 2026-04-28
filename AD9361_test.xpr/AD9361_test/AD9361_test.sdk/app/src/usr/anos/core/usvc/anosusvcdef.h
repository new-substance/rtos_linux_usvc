//--------------------------------------------------------------------------------
/* //-----------------------------------------------------------------------------
 * Organization: XDU				    ██████╗██╗  ██╗███████╗██╗███████╗██████╗
 * Engineer: Chsier                    ██╔════╝██║  ██║██╔════╝██║██╔════╝██╔══██╗
 * E-mail: 1481154662@qq.com           ██║     ███████║███████╗██║█████╗  ██████╔╝
 * Cnblogs: www.cnblogs.com/chsier     ██║     ██╔══██║╚════██║██║██╔══╝  ██╔══██╗
 *                                     ╚██████╗██║  ██║███████║██║███████╗██║  ██║
 * Create Date: 25-04-03 14:27:49
 * File Name: anosusvcdef.h
 * Module Name:
 * Target Devices: *
 * Tool Versions: VScode
 *
 * Versions | Modify
 * ------------------
 * v-alpha  | 25-04-03
 * ------------------
 * Description:
 *
 *
 */
//-----------------------------------------------------------------------------
//---------------------------------------------------------------------------------

#ifndef __ANOSUSVCDEF_H_PROTECT
#define __ANOSUSVCDEF_H_PROTECT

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

	/**
	 * @note ANOS 基础服务ID表
	 */
/**/ #define ANOS_USVC_POT_ID (0U)	  // 上电测试服务 ID
/**/ #define ANOS_USVC_HA_TRX_ID (1U) // HY Hw接收分流/发送务 ID
/**/ #define ANOS_USVC_HA_NIC_ID (2U) // HA-网卡服务 ID
/**/ #define ANOS_USVC_E0_TRX_ID (3U) // ETH0 Hw接收分流/发送服务 ID
/**/ #define ANOS_USVC_E0_NIC_ID (4U) // ETH0-网卡服务 ID
/**/ #define ANOS_USVC_NSTACK_ID (5U) // 网络协议栈服务 ID
/**/ #define ANOS_USVC_HA_MAC_ID (6U) // HA-MAC层入网服务 ID
/**/ #define ANOS_USVC_TOS_ID (7U)	  // 资源监视表服务 ID
	 #define ANOS_USVC_LINUX_OS_ID (8U)	  // 资源监视表服务 ID

	// 8 ~ 256 内核预留服务
	// 257 ~ 65280 用户服务(非IP协议栈等)
	// 65281 ~ 65534 特殊服务(使用会导致严重警告)
	// 65535 广播服务(禁止使用)

	/*-------------------------------------------------------*\
					   Enum/Union/Struct
	\*-------------------------------------------------------*/

	/*-------------------------------------------------------*\
				Referential function definition
	\*-------------------------------------------------------*/

#ifdef __cplusplus // Compatible C++
}
#endif
#endif // endif __ANOSUSVCDEF_H_PROTECT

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