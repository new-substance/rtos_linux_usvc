//--------------------------------------------------------------------------------
/* //-----------------------------------------------------------------------------
 * Organization: XDU				    ██████╗██╗  ██╗███████╗██╗███████╗██████╗
 * Engineer: Chsier                    ██╔════╝██║  ██║██╔════╝██║██╔════╝██╔══██╗
 * E-mail: 1481154662@qq.com           ██║     ███████║███████╗██║█████╗  ██████╔╝
 * Cnblogs: www.cnblogs.com/chsier     ██║     ██╔══██║╚════██║██║██╔══╝  ██╔══██╗
 *                                     ╚██████╗██║  ██║███████║██║███████╗██║  ██║
 * Create Date: 25-06-06 20:04:00
 * File Name: anostimedump.c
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
#include "anos_timedump.h"
#include "anostime.h"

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
	 * @brief 输出相关计时器的参数
	 * @param void 无输入参数
	 * @return void 无返回值,通过 LOCAL_PRINTF 输出
	 * @note
	 *       - 输出全局时间(GTIM) STimer时间(STIM) TSO Timer时间(TTIM)
	 *         内核累积时间(KTIM)以及 tick 值(tTick kTick)
	 *       - 所有 64 位数据以 %u:%u 格式输出,高 32 位和低 32 位分开
	 */
	void ANOS_Time_Dump(void)
	{
		// 全局时间
		LOCAL_PRINTF("GTIM Val In s = %u:%u \n\r", (uint32_t)(anos_get_gtime_s() >> 32), (uint32_t)anos_get_gtime_s());
		LOCAL_PRINTF("GTIM Val In ms = %u:%u \n\r", (uint32_t)(anos_get_gtime_ms() >> 32), (uint32_t)anos_get_gtime_ms());
		LOCAL_PRINTF("GTIM Val In us = %u:%u \n\r", (uint32_t)(anos_get_gtime_us() >> 32), (uint32_t)anos_get_gtime_us());
		LOCAL_PRINTF("GTIM Val In ns = %u:%u \n\r", (uint32_t)(anos_get_gtime_ns() >> 32), (uint32_t)anos_get_gtime_ns());

		// STimer时间
		LOCAL_PRINTF("STIM Val In s = %u:%u \n\r", (uint32_t)(anos_get_stime_s() >> 32), (uint32_t)anos_get_stime_s());
		LOCAL_PRINTF("STIM Val In ms = %u:%u \n\r", (uint32_t)(anos_get_stime_ms() >> 32), (uint32_t)anos_get_stime_ms());
		LOCAL_PRINTF("STIM Val In us = %u:%u \n\r", (uint32_t)(anos_get_stime_us() >> 32), (uint32_t)anos_get_stime_us());
		LOCAL_PRINTF("STIM Val In ns = %u:%u \n\r", (uint32_t)(anos_get_stime_ns() >> 32), (uint32_t)anos_get_stime_ns());

		// TSO Timer时间
		LOCAL_PRINTF("TTIM Val In s = %u:%u \n\r", (uint32_t)(anos_get_ttime_s() >> 32), (uint32_t)anos_get_ttime_s());
		LOCAL_PRINTF("TTIM Val In ms = %u:%u \n\r", (uint32_t)(anos_get_ttime_ms() >> 32), (uint32_t)anos_get_ttime_ms());
		LOCAL_PRINTF("TTIM Val In us = %u:%u \n\r", (uint32_t)(anos_get_ttime_us() >> 32), (uint32_t)anos_get_ttime_us());
		LOCAL_PRINTF("TTIM Val In ns = %u:%u \n\r", (uint32_t)(anos_get_ttime_ns() >> 32), (uint32_t)anos_get_ttime_ns());

		// 内核累积时间
		LOCAL_PRINTF("KTIM Accu In s = %u:%u \n\r", (uint32_t)(anos_get_ktime_accu_s() >> 32), (uint32_t)anos_get_ktime_accu_s());
		LOCAL_PRINTF("KTIM Accu In ms = %u:%u \n\r", (uint32_t)(anos_get_ktime_accu_ms() >> 32), (uint32_t)anos_get_ktime_accu_ms());
		LOCAL_PRINTF("KTIM Accu In us = %u:%u \n\r", (uint32_t)(anos_get_ktime_accu_us() >> 32), (uint32_t)anos_get_ktime_accu_us());
		LOCAL_PRINTF("KTIM Accu In ns = %u:%u \n\r", (uint32_t)(anos_get_ktime_accu_ns() >> 32), (uint32_t)anos_get_ktime_accu_ns());

		// Tick 值
		LOCAL_PRINTF("tTick Val = %u:%u \n\r", (uint32_t)(anos_get_ttick() >> 32), (uint32_t)anos_get_ttick());
		LOCAL_PRINTF("kTick Val = %u:%u \n\r", (uint32_t)(anos_get_ktick() >> 32), (uint32_t)anos_get_ktick());

		return;
	}

#ifdef __cplusplus
}
#endif // Compatible C++