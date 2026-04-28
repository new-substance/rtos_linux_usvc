//--------------------------------------------------------------------------------
/* //-----------------------------------------------------------------------------
 * Organization: XDU				    ██████╗██╗  ██╗███████╗██╗███████╗██████╗
 * Engineer: Chsier                    ██╔════╝██║  ██║██╔════╝██║██╔════╝██╔══██╗
 * E-mail: 1481154662@qq.com           ██║     ███████║███████╗██║█████╗  ██████╔╝
 * Cnblogs: www.cnblogs.com/chsier     ██║     ██╔══██║╚════██║██║██╔══╝  ██╔══██╗
 *                                     ╚██████╗██║  ██║███████║██║███████╗██║  ██║
 * Create Date: 25-06-06 20:18:06
 * File Name: anos_pktddump.h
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

#ifndef __ANOS_PKTDDUMP_H_PROTECT
#define __ANOS_PKTDDUMP_H_PROTECT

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
 * @brief ANOS_PKTD_QUEUE_CAP_ASSERT_GATE 包队列内监测门限
 */
#define ANOS_PKTD_QUEUE_CAP_ASSERT_GATE (0.05F)

/**
 * @brief ANOS_PKTD_LIST_ASSERT_MAXNUM 包链表内最大节点数检测上限
 */
#define ANOS_PKTD_LIST_ASSERT_MAXNUM ANOS_PBUF_BUFFER_MAXNUM

/**
 * @brief ANOS_PKTD_LIST_CAP_ASSERT_GATE 包链表内存池监测门限
 * @note pktd pool 门限为 (1.0 - ANOS_PKTD_LIST_CAP_ASSERT_GATE)
 */
#define ANOS_PKTD_LIST_CAP_ASSERT_GATE (0.05F)

	/*-------------------------------------------------------*\
					   Enum/Union/Struct
	\*-------------------------------------------------------*/

	/*-------------------------------------------------------*\
				Referential function definition
	\*-------------------------------------------------------*/

	extern void ANOS_Pktd_Resource(void);

#ifdef __cplusplus // Compatible C++
}
#endif
#endif // endif __ANOS_PKTDDUMP_H_PROTECT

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